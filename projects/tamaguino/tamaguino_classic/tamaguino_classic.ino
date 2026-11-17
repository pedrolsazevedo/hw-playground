/* Tamaguino Classic -- a virtual pet for ESP32 DevKitV1 (DOIT) + ST7789V
   A Tamagotchi-style pet sim: feed it, play with it, discipline it,
   put it to sleep, watch its stats drift if you ignore it. Menu is a
   row of 8 always-visible color icons (food/game/sleep/clean/doctor/
   discipline/stats/settings) with the selected one highlighted --
   closer to how the real 1996 Tamagotchi's menu works, modernized to
   use the color screen instead of fixed monochrome LCD segments. The
   pet itself is a round cream blob with dot eyes and stub feet (see
   drawPet() near the bottom of this file), drawn procedurally rather
   than from bitmap art. 6 buttons total: 3 for menu navigation
   (open/scroll, select, back) plus 3 hotkeys that jump straight to
   Feed/Play/Discipline without opening the menu at all. See this
   project's own CHANGELOG.md for the full build history.

   Hardware/library notes:
     - Adafruit_ST7789 (240x320 color TFT, hardware SPI).
     - Renders into a GFXcanvas16 at a 128x64 logical resolution, then
       pushCanvas() upscales 2x and blits to the real screen in one
       hardware-SPI burst -- keeps all the drawing/animation code
       working in small, easy integer coordinates.
     - 6 buttons on INPUT_PULLUP (active-LOW) -- no external resistors
       needed.
     - Sound via Arduino-ESP32 3.x's pin-based ledc API
       (ledcAttach/ledcWriteTone(pin, ...)).
     - Motion-based interactions via the MPU6050: shaking the board
       triggers a dance (happiness boost), and a drop-then-impact
       (free-fall followed by a hard landing) triggers a "hurt"
       reaction (health/happiness penalty). See checkMotion()/
       triggerDance()/triggerHurt() below.
     - Runs on an ESP32 DevKitV1 for GPIO headroom (TFT + 6 buttons +
       buzzer + MPU6050) plus a real hardware FPU and 240MHz clock --
       useful for the motion-detection math and dance/hurt animations,
       which lean on sqrt()/sin()/cos() every frame. Pin layout
       confirmed against mischianti.org's DOIT ESP32 DEV KIT V1 pinout
       diagram -- see wiring_esp32_devkitv1.png / wiring_hotkeys.png.
*/

#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

#include "animations.h"

// ============================================================
// TFT — Estardyn ST7789V, 240x320, SPI
// ============================================================
// Pin layout confirmed against mischianti.org's DOIT ESP32 DEV KIT V1
// pinout diagram. Avoids GPIO6-11 (not even broken out on this board's
// header -- internal SPI flash) and the boot-strapping pins (0/2/15).
// No backlight pin -- confirmed on this exact module: BLK is wired on
// internally, always on.
#define TFT_MOSI 23
#define TFT_SCLK 18
#define TFT_CS   5
#define TFT_DC   17
#define TFT_RST  16

Adafruit_ST7789 tft = Adafruit_ST7789(&SPI, TFT_CS, TFT_DC, TFT_RST);

// Logical game canvas at the ORIGINAL 128x64 resolution -- see header
// comment. Upscaled 2x (256x128) and centered on the real 320x240
// screen (landscape, rotation 1) by pushCanvas().
GFXcanvas16 canvas(128, 64);
#define UPSCALE 2
#define REAL_W 320
#define REAL_H 240
#define OFFSET_X ((REAL_W - 128 * UPSCALE) / 2)
#define OFFSET_Y ((REAL_H - 64 * UPSCALE) / 2)

// ============================================================
// Buttons — INPUT_PULLUP (active-LOW), no external resistors needed.
// All safe general-purpose GPIOs with internal pull-up support -- avoids
// GPIO34-39 (input-only, no internal pull-up on this chip) and the
// boot-strapping pins; see this project's own wiring PNG.
// ============================================================
const int button1Pin = 32;  // menu / jump
const int button2Pin = 33;  // select / pause
const int button3Pin = 25;  // back
const int soundPin   = 26;  // piezo buzzer

// Hotkeys -- jump straight to a common action without opening the menu,
// like the real Tamagotchi's 3 buttons double as shortcuts. Same
// INPUT_PULLUP/active-LOW convention as buttons 1-3, on free GPIOs
// confirmed against wiring_esp32_devkitv1.png (not used by TFT/MPU6050/
// buttons 1-3/buzzer, not input-only, not a boot-strapping pin). Wired
// with a pull-up, so this firmware runs fine even before they're
// physically connected -- an unwired pull-up pin just always reads
// "not pressed", it never floats/misfires.
const int button4Pin = 27;  // hotkey: feed (apple)
const int button5Pin = 14;  // hotkey: play (minigame)
const int button6Pin = 4;   // hotkey: discipline

// ============================================================
// MPU6050 — motion-based pet interactions (dance on shake, hurt on drop)
// ============================================================
// GPIO21/22 -- this chip's classic default I2C pins (labeled SDA/SCL
// right on this board's own silkscreen), same ones the original
// Tamaguino project itself uses for its MPU6050.
#define MPU_SDA 21
#define MPU_SCL 22

Adafruit_MPU6050 mpu;
bool mpuOk = false;

bool dancing = false;
unsigned long danceStart = 0;
#define DANCE_DURATION_MS 1500

bool hurt = false;
unsigned long hurtStart = 0;
#define HURT_DURATION_MS 1200

// Shake = accumulated jerk (frame-to-frame change in |accel|) over a
// short decaying window, rather than a single-sample spike -- so a
// deliberate shake registers reliably while one bump doesn't misfire it.
float shakeEnergy = 0;
#define SHAKE_TRIGGER 60.0
#define SHAKE_DECAY 0.9

// Drop = sustained near-zero |accel| (true free-fall reads ~0g on every
// axis) followed by a hard landing spike within a short window after --
// this two-stage check is what tells a real drop apart from a shake or a
// single tap (impact alone, with no preceding weightlessness).
bool falling = false;
unsigned long fallStart = 0;
#define FALL_THRESHOLD 3.0
#define IMPACT_THRESHOLD 20.0
#define FALL_MIN_MS 80
#define FALL_WINDOW_MS 1000

unsigned long lastGestureMs = 0;
#define GESTURE_COOLDOWN_MS 2000

// ============================================================
// Colors (RGB565)
// ============================================================
#define COL_BG     0x0000  // black background
#define BLACK      COL_BG  // alias so the original's BLACK/erase calls need no edits
#define COL_FG     0xFFFF  // white -- default line-art color (was WHITE)
#define COL_SUN    0xFEA0  // warm yellow
#define COL_APPLE  0xF800  // red -- apple sprite + notification/game-over accents
#define COL_STEAK  0x8A22  // brown -- steak sprite only
#define COL_DIM    0x7BEF  // gray -- separator lines

// The pet's palette lives with its pixel-grid sprite near the bottom
// of this file (see drawPet(), petGrid[], COL_PET_*).

// Menu icon row (v5) -- one color per category, all drawn all the time
// so the row reads like the real Tamagotchi's always-visible icon strip.
#define COL_ICON_GAME    0x07FF  // cyan
#define COL_ICON_SLEEP   0xA2DB  // purple
#define COL_ICON_CLEAN   0x3D9F  // sky blue
#define COL_ICON_DISC    0xFD20  // orange
#define COL_ICON_STATS   0x07E0  // green
#define COL_ICON_SETTINGS 0x9CD3 // gray
#define COL_MENU_HILITE  0x10A7  // dim navy -- selected icon's background box
#define COL_MENU_ACCENT  0x07FF  // cyan -- selected icon's underline

int button1State = 0;
int button2State = 0;
int button3State = 0;
int button4State = 0;
int button5State = 0;
int button6State = 0;

// Walking
int walkPos=0;
int walkXPos=0;
bool walkAnimReverse=false;
bool walkRight=false;
int walkDirOffset=2;

// Ground
int grassXPos=0;
float treesXPos=-20;
//sky
float couldsXPos=0;
const int sunRadius=3;
bool sunOrMoon = false;
const int moonShadow=2;
float sunXPos=-2*sunRadius;
//clouds
const int cloud1Width=32;
float cloud1XPos=canvas.width()+cloud1Width;

int stars [6][2];

// menus
bool menuOpened = false;
int menu=0;
int subMenu=1;
bool menuDepth=false;
bool justOpened=false;
#define MENUSIZE 8
#define STRING_SIZE 11

const char mainMenu[MENUSIZE][8][STRING_SIZE] PROGMEM = {
    {"food","apple","steak","water",NULL},
    {"game",NULL},
    {"sleep",NULL},
    {"clean",NULL},
    {"doctor",NULL},
    {"discipline",NULL},
    {"stats","hunger","happiness","health","discipline","weight","age",NULL},
    {"settings","sound",
    //"something",
    NULL
    },
};

/* ------- PET STATS ------- */

float hunger=100;
float happiness=100;
float health=100;
float discipline=100;
float weight=1;
float age=0;

//settings
bool soundEnabled=true;

int action=0;
int setting=0;

bool notification = false;
int notificationBlink=0;
bool dead=false;

bool sleeping=false;

//game
bool game=false;
bool paused=false;
bool gameOver=false;
int score = 0;
int hiScore = 0;
int level=0;
bool newHiScore = false;
bool jumping=false;
bool jumpUp=true;
int jumpPos=0;
bool obstacle1show = false;
bool obstacle2show = false;
int obstacle1XPos = 0;
int obstacle2XPos = 0;


float poopometer=0;
int poops [3] = {
    0,0,0
};

void setup() {
    Serial.begin(115200);

    pinMode(button1Pin, INPUT_PULLUP);
    pinMode(button2Pin, INPUT_PULLUP);
    pinMode(button3Pin, INPUT_PULLUP);
    pinMode(button4Pin, INPUT_PULLUP);
    pinMode(button5Pin, INPUT_PULLUP);
    pinMode(button6Pin, INPUT_PULLUP);

    // Sound -- Arduino-ESP32 3.x's ledc API is pin-based, not the
    // original's channel-based ledcSetup/ledcAttachPin (removed in this
    // installed core version). The original's 100000Hz/12-bit combo
    // (carried over as-is during the port) isn't achievable on this
    // chip's LEDC clock -- confirmed by an "E (108) ledc: ... can not be
    // achieved" error at boot. ledcWriteTone() retunes the timer for
    // every actual tone anyway (all well under 2kHz in this game), so
    // the attach-time base frequency barely matters; 2kHz/8-bit is
    // comfortably valid and plenty of duty resolution for a square-wave
    // buzzer tone.
    ledcAttach(soundPin, 2000, 8);

    Wire.begin(MPU_SDA, MPU_SCL);
    mpuOk = mpu.begin();
    if (mpuOk) {
        mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
        mpu.setGyroRange(MPU6050_RANGE_500_DEG);
        mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
        Serial.println("MPU6050 OK -- shake to dance, drop for a hurt reaction");
    } else {
        Serial.println("MPU6050 not found -- motion interactions disabled (SDA=GPIO21, SCL=GPIO22)");
    }

    randomSeed(analogRead(0));

    SPI.begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS);
    // init() takes the panel's native portrait resolution (240x320), not
    // REAL_W/REAL_H (which are the already-rotated landscape size used
    // for the canvas-centering math below) -- passing the rotated size
    // here was a bug (fixed in hw_test first): it makes the driver
    // miscalculate its GRAM column addressing, producing static in
    // vertical lanes at both screen edges.
    tft.init(240, 320);
    tft.setSPISpeed(40000000);
    tft.setRotation(1);
    tft.fillScreen(COL_BG);

    canvas.fillScreen(COL_BG);

    // splash -- just the pet itself, centered, no bitmap credit screen
    canvas.setTextColor(COL_FG);
    canvas.setCursor(20, 4);
    canvas.print(F("tamaguino classic"));
    drawPet(40, 20, 0, true);
    pushCanvas();

    //splash tone

    esp32tone(500,200);
    delay(200);
    esp32tone(1000,200);
    delay(400);
    esp32tone(700,200);
    delay(200);
    esp32tone(1100,200);

    delay(2200);
    // end splash

    
    canvas.fillScreen(COL_BG);
    
}

void loop() {
    
    button1State = digitalRead(button1Pin);
    button2State = digitalRead(button2Pin);
    button3State = digitalRead(button3Pin);
    button4State = digitalRead(button4Pin);
    button5State = digitalRead(button5Pin);
    button6State = digitalRead(button6Pin);

    //char* str = "";
    
    if(!dead){
        /* -------- MOTION (shake to dance, drop for a hurt reaction) -------- */
        // Only outside the minigame/sleep -- doesn't make sense mid-jump or
        // while the pet's eyes are closed.
        if(mpuOk && !game && !sleeping){
            checkMotion();
        }
        if(dancing && millis()-danceStart >= DANCE_DURATION_MS){
            dancing = false;
        }
        if(hurt && millis()-hurtStart >= HURT_DURATION_MS){
            hurt = false;
        }

        /* -------- MODIFY PET STATS -------- */
        // TODO: different gradients regarding to age
        if(sleeping){
            hunger-=0.00005;
            poopometer+=0.00005;
            if(happiness-0.0001>0){
                happiness-=0.0001;
            }
            health-=0.00005+countPoops()*0.0001;
            if(discipline-0.0001>0){
                discipline-=0.0001;
            }
        }else{
            hunger-=0.00025;
            poopometer+=0.00025;
            if(happiness-0.0002>0){
                happiness-=0.0002;
            }
            health-=0.0001+countPoops()*0.0001;
            if(discipline-0.0002>0){
                discipline-=0.0002;
            }
            //discipline-=0.02;
        }
        age+=0.0000025;

        //diarrhea :) for testing
        //poopometer+=0.005;

        //health-=1;
        //health-=countPoops()*0.0001;
        //health-=countPoops()*0.05;

        if(poopometer>=10){
            poopometer=countPoops();
            // ESP32 uses std's round function which returns a double
            poops[(int)round(poopometer)]=random(20,canvas.width()+32);
            if(soundEnabled){
                esp32tone(200,50);
            }
            poopometer=0;
        }

        if((hunger>19.99975 && hunger<20.00025) || (happiness>19.9998 && happiness<20.0002) || (health>19.9999 && health<20.0001) && soundEnabled){
            if(soundEnabled){
                esp32tone(200,50);
            }
        }
    
        
        if(hunger<=20 || countPoops()>0 || happiness<=20 || health<=20){
            notification=true;    
        }
        if(hunger>20 && countPoops()==0 && happiness>20 && health>20){
            notification=false;    
        }

        if(hunger<=0 || health<=0 || happiness<=0){
            dead=true;
            if(soundEnabled){
                esp32tone(500,500);
                delay(550);
                esp32tone(400,500);
                delay(550);
                esp32tone(300,600);
            }
        }

    
        canvas.fillScreen(COL_BG);
        canvas.setCursor(0,0);
    
    
        /* ------- BUTTON PRESS ACTIONS ------- */
        
        /* ------- BUTTON 1 - MENU ------- */
        if(button1State==LOW){
            
            // JUMP IN GAME
            if(game){

                if(!jumping && !paused){
                    if(soundEnabled){
                        esp32tone(200,50);
                    }
                    jumping=true;
                }
                
            }else{
                // MENU

                if(soundEnabled){
                    esp32tone(300,80);
                }
            
                if(!menuOpened){
                    menuOpened=true;
                }else{
                    if(menuDepth){

                        if((const char*)pgm_read_word(&(mainMenu[menu][subMenu+1]))==NULL){
                            subMenu=1;
                        }else{
                            ++subMenu;
                        }
                        setting=100*(menu+1)+subMenu;
                    }else{
                        if(menu==MENUSIZE-1){
                            menu=0;
                        }else{
                            ++menu;
                        }
                        
                        if((const char*)pgm_read_word(&(mainMenu[menu][1]))!=NULL){
                            subMenu=1;
                            
                            justOpened=true;
                        }
                        setting=100*(menu+1)+subMenu;
                    }
                }

                delay(60);
                
            }
            
        }
        /* ------- BUTTON 2 - SELECT ------- */
        if(button2State==LOW){
            
            if(game){
                if(!gameOver){
                    paused=!paused;
                    if(soundEnabled){
                        esp32tone(600,80);
                    }
                    delay(60);
                }
                
            }else{

                if(soundEnabled){
                    esp32tone(600,80);
                }
                
                if(menuOpened){

                    if(subMenu!=1 && (const char*)pgm_read_word(&(mainMenu[menu][1][0]))!=NULL){
                        action=100*(menu+1)+subMenu; 
                    }
                    if(subMenu==1 && (const char*)pgm_read_word(&(mainMenu[menu][1][0]))==NULL){
                        action=100*(menu+1)+subMenu;
                    }
                    if(subMenu==1 && (const char*)pgm_read_word(&(mainMenu[menu][1][0]))!=NULL && menuDepth){
                        action=100*(menu+1)+subMenu; 
                    }
                    if((const char*)pgm_read_word(&(mainMenu[menu][1][0]))!=NULL){
                        setting=100*(menu+1)+subMenu;
                        menuDepth=true;
                    }
                    
                }else{
                    action=NULL;
                    
                    menuOpened=true;
                    menuDepth=true;
                    subMenu=1;
                    menu=6;
                    action=701;
                    setting=701;
                }
                justOpened=false;

                delay(60);
                
            }
            
        }
        /* ------- BUTTON 3 - BACK ------- */
        if(button3State==LOW){
            if(soundEnabled){
                esp32tone(1000,80);
            }
            
            if(game || gameOver){
                walkPos=0;
                walkXPos=0;
                walkAnimReverse=false;
                walkRight=true;
                walkDirOffset=0;
                treesXPos=-20;
                grassXPos=0;
                obstacle1show=false;
                obstacle2show=false;
                jumping=false;
                jumpPos=0;
                jumpUp=true;
                game=false;
                score=0;
                newHiScore=false;
                gameOver=false;
                level=0;
                paused=false;
            }else{
                if(!menuDepth){
                    menuOpened=false;
                    menu=0;
                    setting=0;
                }else{
                    menuDepth=false;
                    setting=100*(menu+1)+1;
                }
                action=NULL;
                subMenu=1;
            }


            delay(60);
        }

        /* ------- HOTKEYS - instant feed / play / discipline -------
           Same as picking the item from the menu and pressing select,
           just skipping the menu entirely -- only armed when the menu
           is closed and no minigame is running, so a hotkey press can't
           collide with in-progress navigation. */
        if(!menuOpened && !game){
            if(button4State==LOW){
                action=101; // feed: apple
                if(soundEnabled){ esp32tone(600,80); }
                delay(60);
            }
            if(button5State==LOW){
                action=201; // play
                if(soundEnabled){ esp32tone(600,80); }
                delay(60);
            }
            if(button6State==LOW){
                action=601; // discipline
                if(soundEnabled){ esp32tone(600,80); }
                delay(60);
            }
        }



        /* ------- SCENERY AND WALKING ------- */
    
        //draw sun
        sunXPos+=0.1;
        if(sunXPos>canvas.width()+2*sunRadius){
            sunXPos=-2*sunRadius;
            sunOrMoon=!sunOrMoon;
        }
        if(sleeping) {sunOrMoon=true;}
        
        if(sleeping){
            sunOrMoon=true;
        }
        
        if(!sunOrMoon){
            canvas.fillCircle(sunXPos,2*sunRadius,sunRadius,COL_SUN);
        }else{
            canvas.fillCircle(sunXPos,2*sunRadius,sunRadius,COL_SUN);
            canvas.fillCircle(sunXPos-moonShadow,2*sunRadius,sunRadius,BLACK);
            //if(walkPos == 5){
            if((int)round(cloud1XPos) % 5 == 0){
                for(int i=0;i<6;i++){
                    stars[i][0]=random(0,canvas.width());
                    stars[i][1]=random(0,10);
                }
            }else{
                for(int i=0;i<6;i++){
                    
                    canvas.drawPixel(stars[i][0],stars[i][1],COL_FG);
                }
            }
        }
    
        //cloud 1
        cloud1XPos-=0.3;
        if(cloud1XPos<-cloud1Width){
            cloud1XPos=canvas.width()+cloud1Width;
        }
        canvas.drawBitmap(cloud1XPos, 5, cloud2 , cloud1Width, 5, COL_FG);

        
        //mountains
        canvas.drawBitmap(0, 7, mountains , 128, 16, COL_FG);
    
        //walk and move ground perspective

        if(game){

            
            /* ------ GAME -----*/
            level=(int)round(score/10);

            if(jumping && !gameOver && !paused){
                if(jumpUp){
                    jumpPos=jumpPos+1+level;
                    if(jumpPos>=12){
                        jumpUp=false;
                    }
                }else{
                    //jumpPos--;
                    jumpPos=jumpPos-1-level;
                    if(jumpPos<=0){
                        jumpUp=true;
                        jumping=false;
                        if(soundEnabled){
                            esp32tone(100,50);
                        }
                        score+=1;
                    }
                }
            }


            if(!gameOver && !paused){
                if(walkAnimReverse){
                    walkPos-=1;
                    if(walkPos==-1){walkPos=0; walkAnimReverse=false;}
                }else{
                    walkPos+=1;
                    if(walkPos==3){walkPos=2; walkAnimReverse=true;}
                }

                
                
                walkXPos+=2;
                grassXPos+=4;
                treesXPos=treesXPos+1+level;
                obstacle1XPos=obstacle1XPos+2+level;
                obstacle2XPos=obstacle2XPos+2+level;

                
                if(!jumping && 
                        (
                            (obstacle1show && canvas.width()-obstacle1XPos>=20 && canvas.width()-obstacle1XPos<=46)
                            || 
                            (obstacle2show && canvas.width()-obstacle2XPos>=20 && canvas.width()-obstacle2XPos<=46)
                        )
                    ){
                    gameOver=true;
                    jumping=true;
                    jumpPos=-2;
                    if(soundEnabled){
                        esp32tone(500,40);
                        delay(50);
                        esp32tone(350,40);
                        delay(50);
                        esp32tone(200,60);
                    }

                    if(score>hiScore){
                        hiScore=score;
                        newHiScore=true;
                    }
                    if(happiness+15<100){
                        happiness+=15;
                    }else{
                        happiness=100;
                    }
                    health-=1;
                    if(weight-score*0.0025>5){
                        weight-=score*0.0025;
                    }
                    
                    
                }
            }
            
            if(walkXPos==canvas.width()){
                walkXPos=0;
            }
            if(grassXPos==canvas.width()){grassXPos=0;}
            if(treesXPos==canvas.width()){treesXPos=-128;}

            if(jumping){
                drawPetJump(10, 26-jumpPos);
            }else{
                drawPet(10, 26, walkPos, true);
            }

            for(int i=0;i<canvas.width()/4+1;i++){
                canvas.drawBitmap(-walkXPos+i*8, 50, grass , 8, 6, COL_FG);
            }


            // obstacles 1
            
            if(obstacle1XPos-16>=canvas.width()){
                obstacle1XPos=0;
                obstacle1show=false;
            }
            if(!obstacle1show && random(1,10)==1 && obstacle2XPos > 40){
                obstacle1show = true;
                obstacle1XPos=0;
            }
            if(obstacle1show){
                canvas.drawBitmap(canvas.width()-obstacle1XPos, 44, obstacle1 , 16, 6, COL_FG);
            }

            // obstacles 2
            if(obstacle2XPos-16>=canvas.width()){
                obstacle2XPos=0;
                obstacle2show=false;
            }
            if(!obstacle2show && random(1,10)==1 && obstacle1XPos > 40){
                obstacle2show = true;
                obstacle2XPos=0;
            }
            
            if(obstacle2show){
                canvas.drawBitmap(canvas.width()-obstacle2XPos, 44, obstacle2 , 16, 6, COL_FG);
            }


            
            
            //draw front grass
            for(int i=0;i<canvas.width()/16+1;i++){
                canvas.drawBitmap(-grassXPos+i*32, 60, grass_front , 32, 8, COL_FG);
            }
            //draw trees
            canvas.drawBitmap(-treesXPos, 23, trees , 112, 20, COL_FG);

            if(!gameOver){
                canvas.setCursor(0,56);
                canvas.setTextColor(COL_FG);
                canvas.print(F("lvl: "));
                canvas.print(level);
                canvas.setCursor(64,56);
                canvas.setTextColor(COL_FG);
                canvas.print(F("pts: "));
                canvas.print(score);
            }

            if(paused && (int)round(cloud1XPos)%2==0){
                canvas.fillRect(24,11,80,15,BLACK);
                canvas.fillRect(25,12,78,13,COL_FG);
                canvas.setCursor(47,15);
                canvas.setTextColor(BLACK);
                canvas.println(F("PAUSED"));
            }
            
            /* ---------- END GAME ----------*/
            
        }else{
            
            /* ------ NO GAME -----*/
            if(hurt){
                drawHurt();
            }else if(dancing){
                drawDance();
            }else{
                if(!sleeping){
                    drawPet(walkXPos, 26, walkPos, walkRight);
                }else{
                    drawPet(walkXPos, 29, walkPos, walkRight, true);
                    if(walkRight){
                        if((int)round(cloud1XPos) % 3 ==0){
                            canvas.setCursor(walkXPos+48,36);
                            canvas.print(F("Z"));
                        }else{
                            canvas.setCursor(walkXPos+46,38);
                            canvas.print(F("z"));
                        }
                    }else{
                        if((int)round(cloud1XPos) % 3 ==0){
                            canvas.setCursor(walkXPos-4,36);
                            canvas.print(F("Z"));
                        }else{
                            canvas.setCursor(walkXPos-2,38);
                            canvas.print(F("z"));
                        }
                    }
                }
                if(walkRight){
                    if(!sleeping){
                        walkXPos+=1;
                        grassXPos+=2;
                        treesXPos+=0.5;
                    }
                    if(walkXPos>80){walkRight=false; walkDirOffset=3;}
                }else{
                    if(!sleeping){
                        walkXPos-=1;
                        grassXPos-=2;
                        treesXPos-=0.5;
                    }
                    if(walkXPos<0){walkRight=true; walkDirOffset=0;}
                }
            }

            //draw grass (ground)
            for(int i=0;i<2*canvas.width()/4;i++){
                canvas.drawBitmap(-walkXPos+i*8, 50, grass , 8, 6, COL_FG);
            }
            // draw poops
            for(int i=0; i<3; i++){
                if(poops[i]>0){
                    canvas.drawBitmap(-walkXPos+poops[i], 44, poop , 16, 6, COL_FG);
                }
            }
            //draw front grass
            for(int i=0;i<2*canvas.width()/16;i++){
                canvas.drawBitmap(-grassXPos+i*32, 56, grass_front , 32, 8, COL_FG);
            }
            //draw trees
            canvas.drawBitmap(-treesXPos, 23, trees , 112, 20, COL_FG);


                
            if(!sleeping){
                if(walkAnimReverse){
                    --walkPos;
                    if(walkPos==-1){walkPos=0; walkAnimReverse=false;}
                }else{
                    ++walkPos;
                    if(walkPos==3){walkPos=2; walkAnimReverse=true;}
                }
            }
            
        }
    
    
        /* ------- MENUS AND ACTIONS ------- */
        //render menu -- row of 8 always-visible icons, selected one
        //highlighted, like the real Tamagotchi's fixed icon strip
        //(see drawMenuIcons()/drawIcon() near the bottom of this file).
        if(menuOpened and !game){
            canvas.fillRect(0,0,canvas.width(),15,BLACK);
            drawMenuIcons();
            canvas.drawFastHLine(0,15,canvas.width(),COL_DIM);

            canvas.fillRect(0,16,canvas.width(),10,BLACK);
            if(subMenu){
                canvas.setTextColor(COL_FG);
                canvas.setCursor(8,18);
                canvas.setTextSize(1);
                char subItem [STRING_SIZE];
                memcpy_P (&subItem, &mainMenu[menu][subMenu], sizeof subItem);
                canvas.println(subItem);
            }
        }

        //do actions

        if(action>0){


            if((action==101 || action==102 || action==103) && !sleeping && random(1,(11-round(discipline/10)))==1 ){
                //95-100 discipline = 100% chance to feed
                //85-95 discipline = 50% chance
                //75-85 discipline = 33.33% chance
                //65-75 discipline = 25% chance
                //55-65 discipline = 20% chance
                //45-55 discipline = 16.67% chance
                //35-45 discipline = 14.28% chance
                //25-35 discipline = 12.5% chance
                //15-25 discipline = 12.5% chance
                //5-15 discipline = 10% chance
                //0-5 discipline = 9% chance

                //animate eating
                
                canvas.fillRect(0,0,canvas.width(),canvas.height(),BLACK);
                for(int j=0;j<3;j++){
                    for(int i=0; i<4; i++){
                        canvas.fillScreen(COL_BG);
                        switch(action){
                            case 101:
                                //apple
                                canvas.drawBitmap(50,40,apple,24,24,COL_APPLE);
                                if(j>0) canvas.fillCircle(76,54,12,BLACK);
                                if(j==2) canvas.fillCircle(47,55,12,BLACK);
                                break;
                            case 102:
                                //steak
                                canvas.drawBitmap(50,40,steak,24,24,COL_STEAK);
                                if(j>0) canvas.fillCircle(76,59,13,BLACK);
                                if(j==2) canvas.fillCircle(60,63,13,BLACK);
                                break;
                            case 103:
                                //water ripples
                                canvas.drawCircle(80,55,1+1*i,COL_FG);
                                canvas.drawCircle(80,55,5+2*i,COL_FG);
                                canvas.drawCircle(80,55,10+4*i,COL_FG);
                                break;
                            

                        }
                        canvas.drawBitmap(80,24,eating[i],48,40,COL_FG);
                        delay(150);
                        pushCanvas();
                    }
                }
                
                
                
                switch(action){
                    //apple
                    case 101:
                        if(hunger+10>100){
                            hunger=100;
                            weight+=0.1;
                        }else{
                            hunger+=10;
                        }
                        if(health+1<=100){
                            health+=1;
                        }
                        poopometer+=0.02;
                        break;
                    //steak
                    case 102:
                        if(hunger+20>100){
                            hunger=100;
                            weight+=0.2;
                        }else{
                            hunger+=20;
                            weight+=0.1;
                        }
                        if(health-1>0){
                            health-=1;
                        }
                        poopometer+=0.05;
                        break;
                    //water
                    case 103:
                        if(hunger+5<=100){
                            hunger+=5;
                        }
                        poopometer+=0.01;
                        break;

                }
            }else{
                if(action==101 || action==102 || action==103){
                    if(soundEnabled){
                        esp32tone(500,200);
                        delay(250);
                    }
                }
            }

            switch(action){
                case 201:
                    //game
                    if(!sleeping && health>20){
                        game=true;
                        walkPos=0;
                        walkXPos=0;
                        walkAnimReverse=false;
                        walkRight=false;
                        walkDirOffset=2;
                        treesXPos=-20;
                        grassXPos=0;
                    }
                    break;
                case 301:
                    //sleep
                        sleeping=!sleeping;
                        if(!sleeping) {sunOrMoon=false;}else{
                            for(int i=0;i<6;i++){
                                stars[i][0]=random(0,canvas.width());
                                stars[i][1]=random(0,10);
                            }
                        }

                    break;
                case 401:
                    //bath
                        resetPoops();
                    break;
                case 501:
                    //doctor
                        if(health<60){
                            health=100;
                            for(int i=0;i<5;i++){
                                canvas.fillScreen(COL_BG);
                                if(i%2!=0){
                                    canvas.fillRect(32,23,64,16,COL_FG);
                                    canvas.fillRect(56,0,16,64,COL_FG);
                                }
                                pushCanvas();
                                delay(300);
                            }
                        }
                            
                    break;
                case 601:
                    //discipline
                    if(action==601 && !sleeping){
                        if(discipline+12<=100){
                            discipline+=12;
                        }else{
                            discipline=100;
                        }
                        if(happiness-3>0){
                            happiness-=3;
                        }
                        delay(150);
                        for(int i=0;i<5;i++){
                            if(soundEnabled){
                                esp32tone(200*i,100);
                            }
                            canvas.setCursor(100+3*i,32);
                            canvas.print(F("!"));
                            pushCanvas();
                            delay(150);
                        }
                        
                    }
                    break;

                    case 801:
                        soundEnabled=!soundEnabled;    
                    break; 
            }
            action=0;
        }

        //display settings -- same cursor row the subitem name above uses
        //(y=18); a hint string or bar here just overwrites a blank
        //subitem line for categories with no real sub-entries.
        if(setting>0 and !game){
            canvas.setCursor(8,18);
            if(setting==201){
                canvas.println(F("increase happiness"));
            }
            if(setting==301){
                canvas.println(F("get some rest"));
            }
            if(setting==401){
                canvas.println(F("keep it healthy"));
            }
            if(setting==501){
                canvas.println(F("when health is bad"));
            }
            if(setting==601){
                canvas.println(F("get smarter"));
            }
            if(setting==701 || setting==702 || setting==703 || setting==704){
                canvas.drawRect(70,19,52,7,COL_FG);
            }
            if(setting==701){
                drawBar(hunger);
            }
            if(setting==702){
                drawBar(happiness);
            }
            if(setting==703){
                drawBar(health);
            }
            if(setting==704){
                drawBar(discipline);
            }
            if(setting==705 || setting==706 || setting==801){
                canvas.setCursor(80,18);
            }
            if(setting==705){
                canvas.print(weight,1);
                canvas.println(F(" t"));
            }
            if(setting==706){
                canvas.print(age,1);
                canvas.println(F(" y."));
            }
            if(setting==801){
                if(soundEnabled){
                    canvas.println(F("on"));
                }else{
                    canvas.println(F("off"));
                }
            }        
        }
    
        //display notification
        if(notification){
            ++notificationBlink;
            if(notificationBlink==10){
                notificationBlink=0;
            }
            if(notificationBlink!=1){
                canvas.drawRect(117,28,11,11,COL_APPLE);
                canvas.setTextColor(COL_APPLE);
            }else{
                canvas.fillRect(117,28,11,11,COL_APPLE);
                canvas.setTextColor(BLACK);
            }
            canvas.setCursor(120,30);
            canvas.println(F("!"));
        }

        // GAME OVER
        if(gameOver){
            

            
            canvas.fillRect(15,11,98,43,BLACK);
            canvas.drawRect(16,12,96,41,COL_FG);
            canvas.fillRect(16,12,96,13,COL_FG);
            canvas.setCursor(36,15);
            canvas.setTextColor(BLACK);
            canvas.println(F("GAME OVER"));
            canvas.setTextColor(COL_FG);
            canvas.setCursor(21,29);
            if(newHiScore){
                canvas.println(F("NEW HI-SCORE!"));
                canvas.setCursor(21,40);
            }else{
                canvas.println(F("SCORE:"));
                canvas.setCursor(21,40);
            }
            canvas.println(score);
            
            
            
        }

        pushCanvas();
         
    }else{
        //dead...
        canvas.fillScreen(COL_BG);
        canvas.setCursor(0,0);
        canvas.setTextColor(COL_FG);
        canvas.println(F("Pet died...\n\nPress button 1\nto restart"));
        pushCanvas();

        if(button1State==LOW){
            if(soundEnabled){
                esp32tone(300,80);
                delay(200);
            }
            esp32noTone();
            ESP.restart();
        }
    }
}

void drawBar(float value){
    canvas.fillRect(72,21,48*value/100,3,COL_FG);
}

// ============================================================
// MENU ICON ROW (v5) -- 8 always-visible icons, one per 16px-wide slot
// (canvas.width()/MENUSIZE), redrawn every frame the menu is open. The
// selected slot gets a highlight box behind its icon and an underline
// below it -- everything else about the menu (state machine, subitem
// text, action/setting dispatch) is untouched from the original.
// ============================================================
void drawIcon(int index, int x, int y){
    int cx = x + 8, cy = y + 7;
    switch(index){
        case 0: // food -- apple
            canvas.fillCircle(cx, cy+1, 5, COL_APPLE);
            canvas.fillRect(cx-1, cy-5, 2, 3, COL_STEAK);
            break;
        case 1: // game -- play triangle
            canvas.fillTriangle(cx-4, cy-5, cx-4, cy+5, cx+5, cy, COL_ICON_GAME);
            break;
        case 2: // sleep -- crescent moon (same cut-a-circle trick the
                // sky's sun/moon already uses)
            canvas.fillCircle(cx, cy, 5, COL_ICON_SLEEP);
            canvas.fillCircle(cx+2, cy-2, 4, COL_BG);
            break;
        case 3: // clean -- water droplet
            canvas.fillTriangle(cx, cy-6, cx-4, cy+2, cx+4, cy+2, COL_ICON_CLEAN);
            canvas.fillCircle(cx, cy+2, 4, COL_ICON_CLEAN);
            break;
        case 4: // doctor -- white cross on a red disc
            canvas.fillCircle(cx, cy, 6, COL_APPLE);
            canvas.fillRect(cx-1, cy-4, 3, 8, COL_FG);
            canvas.fillRect(cx-4, cy-1, 8, 3, COL_FG);
            break;
        case 5: // discipline -- exclamation mark
            canvas.fillRect(cx-1, cy-6, 3, 7, COL_ICON_DISC);
            canvas.fillRect(cx-1, cy+3, 3, 3, COL_ICON_DISC);
            break;
        case 6: // stats -- ascending bar chart
            canvas.fillRect(cx-5, cy+3, 3, 4, COL_ICON_STATS);
            canvas.fillRect(cx-1, cy, 3, 7, COL_ICON_STATS);
            canvas.fillRect(cx+3, cy-4, 3, 11, COL_ICON_STATS);
            break;
        case 7: // settings -- gear (donut + 4 teeth)
            canvas.fillCircle(cx, cy, 5, COL_ICON_SETTINGS);
            canvas.fillCircle(cx, cy, 2, COL_BG);
            canvas.fillRect(cx-1, cy-7, 2, 2, COL_ICON_SETTINGS);
            canvas.fillRect(cx-1, cy+5, 2, 2, COL_ICON_SETTINGS);
            canvas.fillRect(cx-7, cy-1, 2, 2, COL_ICON_SETTINGS);
            canvas.fillRect(cx+5, cy-1, 2, 2, COL_ICON_SETTINGS);
            break;
    }
}

void drawMenuIcons(){
    int slotW = canvas.width() / MENUSIZE; // 128/8 = 16
    for(int i = 0; i < MENUSIZE; i++){
        int x = i * slotW;
        if(i == menu){
            canvas.fillRect(x+1, 0, slotW-2, 15, COL_MENU_HILITE);
        }
        drawIcon(i, x, 1);
        if(i == menu){
            canvas.fillRect(x+2, 14, slotW-4, 1, COL_MENU_ACCENT);
        }
    }
}

// ============================================================
// THE PET (v7) -- a hand-authored pixel-art sprite (Pokemon-style:
// solid black outline, 2-tone body shading, big eyes, cheek blush)
// instead of smooth-circle "blob" shapes. Same 48x24 footprint the
// original dino sprites/v6 blob used, so every caller's (x,y) anchor
// and the surrounding scenery/ground math needed no changes.
// Designed and confirmed in a Python mockup (preview_pet_pixelart2.py
// in this session's scratchpad) before touching this file.
// ============================================================
#define PET_W 18
#define PET_H 14
// One character per pixel: '.'=transparent 'K'=outline 'B'=body base
// 'S'=shade 'H'=highlight 'W'=eye white 'E'=pupil 'C'=cheek blush.
const char* const petGrid[PET_H] = {
    "....KBK....KBK....",
    "...KBBBK..KBBBK...",
    "..KBBBBBKKBBBBBK..",
    "...KKKKKKKKKKKK...",
    "...KKBBBHHBBBKK...",
    "..KBBBBBHBBBBBBK..",
    "..KBBBBBBBBBBBBK..",
    "..KBWWBBBBBWWBBK..",
    "..KBWEBBBBBWEBBK..",
    "..CBBBBBBBBBBBCK..",
    "..KBBBBBBBBBBBBK..",
    "...KSSSSSSSSSSK...",
    "....KKKSSSSKKK....",
    ".......KKKK.......",
};

#define COL_PET_OUTLINE 0x1082  // near-black
#define COL_PET_BODY    0xFEAB  // warm yellow
#define COL_PET_SHADE   0xD506  // darker yellow -- underside
#define COL_PET_HILITE  0xFF52  // pale yellow -- forehead shine
#define COL_PET_CHEEK   0xFC72  // pink blush

uint16_t petPixelColor(char ch){
    switch(ch){
        case 'K': return COL_PET_OUTLINE;
        case 'B': return COL_PET_BODY;
        case 'S': return COL_PET_SHADE;
        case 'H': return COL_PET_HILITE;
        case 'W': return COL_FG;
        case 'E': return COL_PET_OUTLINE;
        case 'C': return COL_PET_CHEEK;
        default:  return COL_BG; // '.' never drawn, see drawPet()
    }
}

// (x,y) is the top-left of the same 48x24 footprint the old sprites
// used; the grid is centered horizontally and bottom-aligned so its
// feet still land on the same ground line. facingRight mirrors the
// whole grid left-right (mostly symmetric by design, but keeps the
// forehead highlight/cheek placement consistent either way).
// eyesClosed swaps the eye rows for a flat closed-eyelid line.
void drawPet(int x, int y, int frame, bool facingRight, bool eyesClosed){
    int ox = x + (48 - PET_W) / 2;
    int oy = y + 24 - PET_H - (frame == 1 ? 1 : 0); // slight hop on the middle walk frame

    for(int r = 0; r < PET_H; r++){
        for(int c = 0; c < PET_W; c++){
            int sc = facingRight ? c : (PET_W - 1 - c);
            char ch = petGrid[r][sc];
            if(eyesClosed && (ch == 'W' || ch == 'E')){
                ch = 'K';
            }
            if(ch == '.') continue;
            canvas.drawPixel(ox + c, oy + r, petPixelColor(ch));
        }
    }
}
void drawPet(int x, int y, int frame, bool facingRight){
    drawPet(x, y, frame, facingRight, false);
}

// Mid-air pose -- same sprite, no squash/stretch redraw (the jump arc
// itself is conveyed by the caller's y-offset).
void drawPetJump(int x, int y){
    drawPet(x, y, 0, true);
}

char* getItem(int menu, int index){
    char oneItem [STRING_SIZE];
    memcpy_P (&oneItem, &mainMenu[menu][index], sizeof oneItem);    
    return oneItem;
}

int countPoops(){
    int poopsCnt = 0;
    for(int i=0; i<3; i++){
        if(poops[i]>0){
            ++poopsCnt;
        }
    }
    return poopsCnt;
}

void resetPoops(){
    for(int i=0; i<3; i++){
        poops[i]=0;
    }
}

// tone methods for ESP32 -- Arduino-ESP32 3.x's ledc functions take the
// pin directly, not a channel number (see the header comment).
void esp32tone(int frequency, unsigned long duration){
    ledcWriteTone(soundPin, frequency);
    if (duration > 0){
         delay(duration);
         ledcWrite(soundPin,0);
    }
}

void esp32tone(int frequency){
    ledcWriteTone(soundPin, frequency);
}

void esp32noTone(){
    ledcWrite(soundPin,0);
}

// ============================================================
// DISPLAY
// ============================================================
// Nearest-neighbor upscale of the logical 128x64 canvas onto the real
// 320x240 screen, then a single hardware-SPI burst write -- see the
// header comment for why the game itself never touches real-screen
// coordinates.
void pushCanvas(){
    uint16_t* buf = canvas.getBuffer();
    tft.startWrite();
    tft.setAddrWindow(OFFSET_X, OFFSET_Y, 128 * UPSCALE, 64 * UPSCALE);
    for(int y = 0; y < 64; y++){
        for(int rep = 0; rep < UPSCALE; rep++){
            for(int x = 0; x < 128; x++){
                // writeColor(color, UPSCALE) does the horizontal 2x
                // doubling in one batched call instead of two individual
                // pixel writes.
                tft.writeColor(buf[y * 128 + x], UPSCALE);
            }
        }
    }
    tft.endWrite();
}

// ============================================================
// MOTION — shake to dance, drop for a hurt reaction
// ============================================================
void triggerDance(){
    dancing = true;
    danceStart = millis();
    lastGestureMs = millis();
    if(happiness+5<=100){happiness+=5;}else{happiness=100;}
    if(soundEnabled){
        esp32tone(400,80); delay(90);
        esp32tone(600,80); delay(90);
        esp32tone(800,120);
    }
}

void triggerHurt(){
    hurt = true;
    hurtStart = millis();
    lastGestureMs = millis();
    if(health-5>0){health-=5;}else{health=0;}
    if(happiness-10>0){happiness-=10;}else{happiness=0;}
    if(soundEnabled){
        esp32tone(300,100); delay(110);
        esp32tone(150,150);
    }
}

// Reads the MPU6050 once and runs both gesture checks. Called once per
// loop (outside the minigame/sleep) from the main !dead block.
void checkMotion(){
    sensors_event_t a, g, temp;
    mpu.getEvent(&a, &g, &temp);
    float mag = sqrt(a.acceleration.x*a.acceleration.x
                    + a.acceleration.y*a.acceleration.y
                    + a.acceleration.z*a.acceleration.z);
    unsigned long now = millis();

    // Cooling down from the last trigger -- avoids the landing shock of
    // a drop also registering as a shake, or a dance re-triggering itself.
    if(now - lastGestureMs < GESTURE_COOLDOWN_MS){
        return;
    }

    // Drop: sustained near-zero |accel| (true free-fall reads ~0g on
    // every axis), then a hard landing spike within a short window after
    // -- this two-stage check is what tells a real drop apart from a
    // shake or a single tap (impact alone, no preceding weightlessness).
    if(!falling && mag < FALL_THRESHOLD){
        falling = true;
        fallStart = now;
    }
    if(falling){
        if(mag > IMPACT_THRESHOLD && now - fallStart >= FALL_MIN_MS && now - fallStart <= FALL_WINDOW_MS){
            triggerHurt();
            falling = false;
            return;
        }
        if(now - fallStart > FALL_WINDOW_MS){
            falling = false; // gave up waiting for a landing
        }
    }

    // Shake: accumulated jerk (frame-to-frame change in |accel|) over a
    // short decaying window, so a deliberate shake registers reliably
    // while a single bump doesn't misfire it.
    static float lastMag = 9.8;
    shakeEnergy = shakeEnergy * SHAKE_DECAY + fabs(mag - lastMag);
    lastMag = mag;
    if(shakeEnergy > SHAKE_TRIGGER){
        triggerDance();
        shakeEnergy = 0;
    }
}

// Pet bobs in place and cycles frames briskly, with a couple of little
// sparkle "notes" popping up beside it.
void drawDance(){
    unsigned long elapsed = millis() - danceStart;
    int bounce = (int)(3 * sin(elapsed / 80.0));
    int frame = (elapsed / 120) % 3;
    drawPet(52, 26 - bounce, frame, true);

    canvas.setTextColor(COL_SUN);
    canvas.setCursor(52 + (int)(6 * sin(elapsed / 150.0)), 18 - (int)(elapsed / 60) % 10);
    canvas.print(F("*"));
    canvas.setCursor(90 - (int)(6 * sin(elapsed / 170.0)), 20 - (int)(elapsed / 70) % 8);
    canvas.print(F("*"));
}

// Pet sits still (dazed) with a small side-to-side jitter and 3 little
// stars circling the head -- the classic "hurt" cartoon reaction.
void drawHurt(){
    unsigned long elapsed = millis() - hurtStart;
    int jitter = ((elapsed / 60) % 2 == 0) ? 1 : -1;
    drawPet(52 + jitter, 26, 0, true);

    int cx = 76, cy = 20;
    for(int i = 0; i < 3; i++){
        float a = (elapsed / 150.0) + i * 2.094; // 120 degrees apart
        int sx = cx + (int)(10 * cos(a));
        int sy = cy + (int)(4 * sin(a));
        canvas.drawPixel(sx, sy, COL_APPLE);
        canvas.drawPixel(sx + 1, sy, COL_APPLE);
        canvas.drawPixel(sx, sy + 1, COL_APPLE);
    }
}
