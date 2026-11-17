/* Tamagotchi Retro -- a virtual pet for ESP32 DevKitV1 (DOIT) + ST7789V
   A from-scratch project inspired by the original Bandai Tamagotchi
   line (specifically the egg-shaped Tamagotchi Connection V3): feed
   it, discipline it, clean up after it, play with it, check on it,
   medicate it when it's sick -- 6 icons, always visible in a row,
   matching that toy's real icon set (Feed/Discipline/Bath/Game/
   Attention/Medicine). No separate Sleep or Settings icon: the pet
   sleeps automatically on its own day/night cycle, and sound on/off
   is one more page of the Attention status screen.

   Nothing here is reused from the original Tamaguino/dinosaur game --
   no scrolling mountains/trees/clouds, no side-scrolling obstacle-jump
   minigame, no bitmap food/poop art. The world is a small static room
   (a floor line, a day/night indicator, nothing that scrolls) and the
   pet just walks back and forth in place on it, closer to how the
   real toy's tiny screen actually looked. "Game" is an original
   reaction/catch minigame: a marker sweeps back and forth over a
   track and you press button 1 to catch it inside a target zone --
   miss once and the round ends (same scoring/reward hook the old
   runner used: happiness up, a little health cost, weight settles).
   Food/poop icons are hand-drawn with plain shapes instead of bitmap
   art. The pet itself is a hand-authored pixel-art sprite (solid
   outline, 2-tone shading, big eyes) in a muted retro palette.

   6 buttons total: 3 for menu navigation (open/scroll, select, back)
   plus 3 hotkeys that jump straight to Feed/Play/Discipline without
   opening the menu at all. See this project's own CHANGELOG.md.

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
       buzzer + MPU6050) plus a real hardware FPU and 240MHz clock.
       Pin layout confirmed against mischianti.org's DOIT ESP32 DEV
       KIT V1 pinout diagram -- see wiring_esp32_devkitv1.png /
       wiring_hotkeys.png in ../tamaguino_classic (same hardware).
*/

#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

// ============================================================
// TFT — Estardyn ST7789V, 240x320, SPI
// ============================================================
#define TFT_MOSI 23
#define TFT_SCLK 18
#define TFT_CS   5
#define TFT_DC   17
#define TFT_RST  16

Adafruit_ST7789 tft = Adafruit_ST7789(&SPI, TFT_CS, TFT_DC, TFT_RST);

// Logical game canvas at 128x64 -- upscaled 2x and centered on the
// real 320x240 screen (landscape, rotation 1) by pushCanvas().
GFXcanvas16 canvas(128, 64);
#define UPSCALE 2
#define REAL_W 320
#define REAL_H 240
#define OFFSET_X ((REAL_W - 128 * UPSCALE) / 2)
#define OFFSET_Y ((REAL_H - 64 * UPSCALE) / 2)

// ============================================================
// Buttons — INPUT_PULLUP (active-LOW), no external resistors needed.
// ============================================================
const int button1Pin = 32;  // menu / catch (in the minigame)
const int button2Pin = 33;  // select / pause
const int button3Pin = 25;  // back
const int soundPin   = 26;  // piezo buzzer

// Hotkeys -- jump straight to a common action without opening the menu.
const int button4Pin = 27;  // hotkey: feed (apple)
const int button5Pin = 14;  // hotkey: play (minigame)
const int button6Pin = 4;   // hotkey: discipline

// ============================================================
// MPU6050 — motion-based pet interactions (dance on shake, hurt on drop)
// ============================================================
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

float shakeEnergy = 0;
#define SHAKE_TRIGGER 60.0
#define SHAKE_DECAY 0.9

bool falling = false;
unsigned long fallStart = 0;
#define FALL_THRESHOLD 3.0
#define IMPACT_THRESHOLD 20.0
#define FALL_MIN_MS 80
#define FALL_WINDOW_MS 1000

unsigned long lastGestureMs = 0;
#define GESTURE_COOLDOWN_MS 2000

// ============================================================
// Colors (RGB565) -- a muted, limited "old cartridge" retro palette.
// Every custom value here was computed programmatically (see this
// project's CHANGELOG for why -- a hand-added hex value came out
// wrong more than once) rather than hand-added in hex.
// ============================================================
#define COL_BG     0x0000  // black background
#define BLACK      COL_BG
#define COL_FG     0xCEF7  // pale minty gray-green -- default line art
#define COL_SUN    0xD5AB  // muted gold
#define COL_MOON   0xA2DB  // muted purple
#define COL_APPLE  0xB228  // muted berry red -- food/notification accents
#define COL_STEAK  0x8AE7  // muted brown
#define COL_POOP   0x8AE7  // reuse the same muted brown
#define COL_DIM    0x846D  // muted olive-gray -- separator/floor lines

#define COL_ICON_DISC     0xCC68  // muted amber -- discipline
#define COL_ICON_CLEAN    0x6477  // muted blue -- bath
#define COL_ICON_GAME     0x5D55  // muted teal -- play
#define COL_ICON_STATS    0x7D4D  // muted sage -- attention
#define COL_MENU_HILITE   0x1105  // dark teal -- selected icon's background
#define COL_MENU_ACCENT   0x5D55  // muted teal -- selected icon's underline

int button1State = 0;
int button2State = 0;
int button3State = 0;
int button4State = 0;
int button5State = 0;
int button6State = 0;

// Pet walking in place on the (static, non-scrolling) room floor.
int walkPos=0;
int walkXPos=0;
bool walkAnimReverse=false;
bool walkRight=false;

#define FLOOR_Y 50

// Day/night -- a plain timer instead of a moving sun sweeping across
// a scrolling sky (there's no scrolling sky anymore). A small static
// icon in the corner shows which one it is; the pet sleeps
// automatically at night, same as the real toy's own internal clock.
#define DAY_MS   90000UL
#define NIGHT_MS 45000UL
bool sunOrMoon = false; // false=day, true=night
int stars [6][2];

// menus -- 6 categories, matching the real Tamagotchi Connection V3's
// icon row exactly: Feed, Discipline, Bath, Game, Attention, Medicine.
bool menuOpened = false;
int menu=0;
int subMenu=1;
bool menuDepth=false;
bool justOpened=false;
#define MENUSIZE 6
#define SUBSIZE 9
#define STRING_SIZE 11

const char mainMenu[MENUSIZE][SUBSIZE][STRING_SIZE] PROGMEM = {
    {"food","apple","steak","water",NULL},                                              // 0 feed
    {"discipline",NULL},                                                                  // 1 discipline
    {"clean",NULL},                                                                       // 2 bath
    {"game",NULL},                                                                        // 3 play
    {"attention","hunger","happiness","health","discipline","weight","age","sound",NULL}, // 4 attention
    {"doctor",NULL},                                                                      // 5 medicine
};

/* ------- PET STATS ------- */

float hunger=100;
float happiness=100;
float health=100;
float discipline=100;
float weight=1;
float age=0;

bool soundEnabled=true;

int action=0;
int setting=0;

bool notification = false;
int notificationBlink=0;
bool dead=false;

bool sleeping=false;

// The catch minigame -- a marker sweeps back and forth over a track;
// press button 1 while it's inside the highlighted target zone to
// score a point. Miss once and the round ends -- reuses the exact
// same end-of-round reward hook (happiness/health/weight/hiScore) the
// original obstacle-jump game used.
bool game=false;
bool paused=false;
bool gameOver=false;
int score = 0;
int hiScore = 0;
int level=0;
bool newHiScore = false;
float markerPos = 8;
bool markerDir = true;
int targetStart = 40;
#define TARGET_W 16
#define TRACK_X0 8
#define TRACK_X1 120
unsigned long hitFlashUntil = 0;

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
    tft.init(240, 320);
    tft.setSPISpeed(40000000);
    tft.setRotation(1);
    tft.fillScreen(COL_BG);

    canvas.fillScreen(COL_BG);

    // splash -- just the pet itself, centered
    canvas.setTextColor(COL_FG);
    canvas.setCursor(14, 4);
    canvas.print(F("tamagotchi retro"));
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

    if(!dead){
        /* -------- MOTION (shake to dance, drop for a hurt reaction) -------- */
        if(mpuOk && !game && !sleeping){
            checkMotion();
        }
        if(dancing && millis()-danceStart >= DANCE_DURATION_MS){
            dancing = false;
        }
        if(hurt && millis()-hurtStart >= HURT_DURATION_MS){
            hurt = false;
        }

        /* -------- DAY/NIGHT CYCLE -------- */
        // A plain timer -- no scrolling sky to sweep a sun across
        // anymore, so day/night is just "how far into the cycle are
        // we" instead of "where has this sprite scrolled to".
        unsigned long cyclePos = millis() % (DAY_MS + NIGHT_MS);
        bool nowNight = cyclePos >= DAY_MS;
        if(nowNight && !sunOrMoon){
            for(int i=0;i<6;i++){
                stars[i][0]=random(4,124);
                stars[i][1]=random(4,14);
            }
        }
        sunOrMoon = nowNight;
        sleeping = sunOrMoon;

        /* -------- MODIFY PET STATS -------- */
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
        }
        age+=0.0000025;

        if(poopometer>=10){
            poopometer=countPoops();
            poops[(int)round(poopometer)]=random(12,116);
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

        /* ------- BUTTON 1 - MENU / CATCH ------- */
        if(button1State==LOW){

            if(game){
                // Attempt a catch -- hit inside the target zone scores
                // a point and re-randomizes it; miss ends the round
                // (same reward hook as the old obstacle-jump game).
                if(!gameOver && !paused){
                    if(markerPos>=targetStart && markerPos<=targetStart+TARGET_W){
                        score+=1;
                        hitFlashUntil = millis()+300;
                        if(soundEnabled){ esp32tone(700,60); }
                        targetStart = random(TRACK_X0, TRACK_X1-TARGET_W);
                    }else{
                        gameOver=true;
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
                    // Quick-open straight to Attention (index 4), like
                    // pressing the real toy's status/attention button.
                    action=NULL;

                    menuOpened=true;
                    menuDepth=true;
                    subMenu=1;
                    menu=4;
                    action=501;
                    setting=501;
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
                game=false;
                gameOver=false;
                paused=false;
                score=0;
                newHiScore=false;
                markerPos=TRACK_X0;
                markerDir=true;
                targetStart=random(TRACK_X0, TRACK_X1-TARGET_W);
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

        /* ------- HOTKEYS - instant feed / play / discipline ------- */
        if(!menuOpened && !game){
            if(button4State==LOW){
                action=101; // feed: apple
                if(soundEnabled){ esp32tone(600,80); }
                delay(60);
            }
            if(button5State==LOW){
                action=401; // play
                if(soundEnabled){ esp32tone(600,80); }
                delay(60);
            }
            if(button6State==LOW){
                action=201; // discipline
                if(soundEnabled){ esp32tone(600,80); }
                delay(60);
            }
        }


        /* ------- ROOM -------
           A small static room: a floor line, a day/night icon in the
           corner (plus a few stars at night), nothing that scrolls. */
        canvas.drawFastHLine(0, FLOOR_Y, canvas.width(), COL_DIM);

        if(!sunOrMoon){
            canvas.fillCircle(118, 7, 4, COL_SUN);
        }else{
            canvas.fillCircle(118, 7, 4, COL_MOON);
            canvas.fillCircle(120, 5, 3, COL_BG);
            for(int i=0;i<6;i++){
                canvas.drawPixel(stars[i][0], stars[i][1], COL_FG);
            }
        }

        if(game){

            /* ------ CATCH MINIGAME ------ */
            level = score/5;
            float speed = 0.9 + level*0.2;
            if(speed>3.0) speed=3.0;

            if(!gameOver && !paused){
                if(markerDir){
                    markerPos+=speed;
                    if(markerPos>=TRACK_X1){markerPos=TRACK_X1; markerDir=false;}
                }else{
                    markerPos-=speed;
                    if(markerPos<=TRACK_X0){markerPos=TRACK_X0; markerDir=true;}
                }
            }

            // the pet watches from the side, a slow idle bob
            drawPet(4, 30, (int)(millis()/300)%3, true);

            // track + target zone + marker
            int trackY = 20;
            canvas.drawFastHLine(TRACK_X0, trackY, TRACK_X1-TRACK_X0, COL_DIM);
            canvas.fillRect(targetStart, trackY-2, TARGET_W, 5, COL_ICON_GAME);
            canvas.fillTriangle((int)markerPos, trackY-9, (int)markerPos-4, trackY-3, (int)markerPos+4, trackY-3, COL_FG);

            canvas.setCursor(0,56);
            canvas.setTextColor(COL_FG);
            canvas.print(F("pts:"));
            canvas.print(score);
            canvas.setCursor(70,56);
            canvas.print(F("hi:"));
            canvas.print(hiScore);

            if(millis()<hitFlashUntil){
                canvas.setCursor(52,4);
                canvas.setTextColor(COL_ICON_GAME);
                canvas.print(F("HIT!"));
            }

            if(paused && (millis()/400)%2==0){
                canvas.fillRect(24,11,80,15,BLACK);
                canvas.fillRect(25,12,78,13,COL_FG);
                canvas.setCursor(47,15);
                canvas.setTextColor(BLACK);
                canvas.println(F("PAUSED"));
            }

            /* ---------- END GAME ----------*/

        }else{

            /* ------ THE PET, WALKING IN PLACE ------ */
            if(hurt){
                drawHurt();
            }else if(dancing){
                drawDance();
            }else{
                if(!sleeping){
                    drawPet(walkXPos, FLOOR_Y-24, walkPos, walkRight);
                }else{
                    drawPet(walkXPos, FLOOR_Y-21, walkPos, walkRight, true);
                    if(walkRight){
                        if((millis()/400) % 3 ==0){
                            canvas.setCursor(walkXPos+48,FLOOR_Y-14);
                            canvas.print(F("Z"));
                        }else{
                            canvas.setCursor(walkXPos+46,FLOOR_Y-12);
                            canvas.print(F("z"));
                        }
                    }else{
                        if((millis()/400) % 3 ==0){
                            canvas.setCursor(walkXPos-4,FLOOR_Y-14);
                            canvas.print(F("Z"));
                        }else{
                            canvas.setCursor(walkXPos-2,FLOOR_Y-12);
                            canvas.print(F("z"));
                        }
                    }
                }
                if(walkRight){
                    if(!sleeping){
                        walkXPos+=1;
                    }
                    if(walkXPos>80){walkRight=false;}
                }else{
                    if(!sleeping){
                        walkXPos-=1;
                    }
                    if(walkXPos<0){walkRight=true;}
                }
            }

            // poop -- a small hand-drawn blob instead of bitmap art
            for(int i=0; i<3; i++){
                if(poops[i]>0){
                    drawPoop(poops[i], FLOOR_Y-6);
                }
            }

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
        //render menu -- row of 6 always-visible icons, matching the
        //real Tamagotchi Connection V3's own fixed icon strip.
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
                //animate eating -- hand-drawn food icons instead of bitmaps

                canvas.fillRect(0,0,canvas.width(),canvas.height(),BLACK);
                for(int j=0;j<3;j++){
                    for(int i=0; i<4; i++){
                        canvas.fillScreen(COL_BG);
                        switch(action){
                            case 101:
                                //apple
                                drawFoodBig(0, 62, 52);
                                if(j>0) canvas.fillCircle(76,54,12,BLACK);
                                if(j==2) canvas.fillCircle(47,55,12,BLACK);
                                break;
                            case 102:
                                //steak
                                drawFoodBig(1, 62, 52);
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
                        drawPet(76, 32, i % 3, false); // pet faces left, toward the food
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
                    //discipline
                    if(!sleeping){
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
                case 301:
                    //bath -- clean up poop
                    resetPoops();
                    break;
                case 401:
                    //play
                    if(!sleeping && health>20){
                        game=true;
                        gameOver=false;
                        paused=false;
                        score=0;
                        newHiScore=false;
                        markerPos=TRACK_X0;
                        markerDir=true;
                        targetStart=random(TRACK_X0, TRACK_X1-TARGET_W);
                    }
                    break;
                case 507:
                    //attention -> sound toggle (7th page)
                    soundEnabled=!soundEnabled;
                    break;
                case 601:
                    //medicine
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
            }
            action=0;
        }

        //display settings -- same cursor row the subitem name above uses
        //(y=18); a hint string or bar here just overwrites a blank
        //subitem line for categories with no real sub-entries.
        if(setting>0 and !game){
            canvas.setCursor(8,18);
            if(setting==201){
                canvas.println(F("get smarter"));
            }
            if(setting==301){
                canvas.println(F("keep it healthy"));
            }
            if(setting==401){
                canvas.println(F("increase happiness"));
            }
            if(setting==601){
                canvas.println(F("when health is bad"));
            }
            if(setting==501 || setting==502 || setting==503 || setting==504){
                canvas.drawRect(70,19,52,7,COL_FG);
            }
            if(setting==501){
                drawBar(hunger);
            }
            if(setting==502){
                drawBar(happiness);
            }
            if(setting==503){
                drawBar(health);
            }
            if(setting==504){
                drawBar(discipline);
            }
            if(setting==505 || setting==506 || setting==507){
                canvas.setCursor(80,18);
            }
            if(setting==505){
                canvas.print(weight,1);
                canvas.println(F(" t"));
            }
            if(setting==506){
                canvas.print(age,1);
                canvas.println(F(" y."));
            }
            if(setting==507){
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

// A small hand-drawn poop blob -- two stacked circles, no bitmap art.
void drawPoop(int x, int y){
    canvas.fillCircle(x, y+2, 3, COL_POOP);
    canvas.fillCircle(x, y-1, 2, COL_POOP);
}

// Bigger versions of the food icons for the full-screen feeding
// cutscene (same shapes as the tiny menu icons, scaled up).
void drawFoodBig(int type, int cx, int cy){
    if(type==0){ // apple
        canvas.fillCircle(cx, cy+2, 12, COL_APPLE);
        canvas.fillRect(cx-2, cy-11, 4, 7, COL_STEAK);
    }else{ // steak
        canvas.fillRoundRect(cx-13, cy-9, 26, 18, 8, COL_STEAK);
    }
}

// ============================================================
// MENU ICON ROW -- 6 always-visible icons, one per slot
// (canvas.width()/MENUSIZE), matching the real Tamagotchi Connection
// V3's fixed icon strip exactly: Feed, Discipline, Bath, Game,
// Attention, Medicine.
// ============================================================
void drawIcon(int index, int x, int y){
    int cx = x + 10, cy = y + 7;
    switch(index){
        case 0: // feed -- apple
            canvas.fillCircle(cx, cy+1, 5, COL_APPLE);
            canvas.fillRect(cx-1, cy-5, 2, 3, COL_STEAK);
            break;
        case 1: // discipline -- exclamation mark
            canvas.fillRect(cx-1, cy-6, 3, 7, COL_ICON_DISC);
            canvas.fillRect(cx-1, cy+3, 3, 3, COL_ICON_DISC);
            break;
        case 2: // bath -- water droplet
            canvas.fillTriangle(cx, cy-6, cx-4, cy+2, cx+4, cy+2, COL_ICON_CLEAN);
            canvas.fillCircle(cx, cy+2, 4, COL_ICON_CLEAN);
            break;
        case 3: // game -- play triangle
            canvas.fillTriangle(cx-4, cy-5, cx-4, cy+5, cx+5, cy, COL_ICON_GAME);
            break;
        case 4: // attention -- ascending bar chart (status at a glance)
            canvas.fillRect(cx-5, cy+3, 3, 4, COL_ICON_STATS);
            canvas.fillRect(cx-1, cy, 3, 7, COL_ICON_STATS);
            canvas.fillRect(cx+3, cy-4, 3, 11, COL_ICON_STATS);
            break;
        case 5: // medicine -- white cross on a red disc
            canvas.fillCircle(cx, cy, 6, COL_APPLE);
            canvas.fillRect(cx-1, cy-4, 3, 8, COL_FG);
            canvas.fillRect(cx-4, cy-1, 8, 3, COL_FG);
            break;
    }
}

void drawMenuIcons(){
    int slotW = canvas.width() / MENUSIZE; // 128/6 ~= 21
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
// THE PET -- a hand-authored pixel-art sprite (Pokemon-style: solid
// black outline, 2-tone body shading, big eyes, cheek blush) in this
// project's muted retro palette. Same 48x24 footprint as every other
// project in this repo's family -- see tamaguino_classic's CHANGELOG
// for the original design history and preview_pet_pixelart2.py for
// how the grid itself was generated.
// ============================================================
#define PET_W 18
#define PET_H 14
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
#define COL_PET_BODY    0xDE11  // muted tan
#define COL_PET_SHADE   0xAC6B  // darker tan -- underside
#define COL_PET_HILITE  0xF717  // pale cream -- forehead shine
#define COL_PET_CHEEK   0xD471  // muted rose blush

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

void drawPet(int x, int y, int frame, bool facingRight, bool eyesClosed){
    // This sprite is legless (a round body, no discrete feet), and at
    // this size (18x14 real pixels) a foot-sized detail is too small
    // to read as motion. A gentle side-to-side rock -- 1px left, 1px
    // center-and-up, 1px right -- is legible at this scale and is the
    // same trick real low-resolution Tamagotchi pixel art used instead
    // of animating limbs.
    int lean = eyesClosed ? 0 : (frame == 0 ? -1 : (frame == 2 ? 1 : 0));
    int ox = x + (48 - PET_W) / 2 + lean;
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
// pin directly, not a channel number.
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
void pushCanvas(){
    uint16_t* buf = canvas.getBuffer();
    tft.startWrite();
    tft.setAddrWindow(OFFSET_X, OFFSET_Y, 128 * UPSCALE, 64 * UPSCALE);
    for(int y = 0; y < 64; y++){
        for(int rep = 0; rep < UPSCALE; rep++){
            for(int x = 0; x < 128; x++){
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

void checkMotion(){
    sensors_event_t a, g, temp;
    mpu.getEvent(&a, &g, &temp);
    float mag = sqrt(a.acceleration.x*a.acceleration.x
                    + a.acceleration.y*a.acceleration.y
                    + a.acceleration.z*a.acceleration.z);
    unsigned long now = millis();

    if(now - lastGestureMs < GESTURE_COOLDOWN_MS){
        return;
    }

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
            falling = false;
        }
    }

    static float lastMag = 9.8;
    shakeEnergy = shakeEnergy * SHAKE_DECAY + fabs(mag - lastMag);
    lastMag = mag;
    if(shakeEnergy > SHAKE_TRIGGER){
        triggerDance();
        shakeEnergy = 0;
    }
}

void drawDance(){
    unsigned long elapsed = millis() - danceStart;
    int bounce = (int)(3 * sin(elapsed / 80.0));
    int frame = (elapsed / 120) % 3;
    drawPet(52, FLOOR_Y-24 - bounce, frame, true);

    canvas.setTextColor(COL_SUN);
    canvas.setCursor(52 + (int)(6 * sin(elapsed / 150.0)), 18 - (int)(elapsed / 60) % 10);
    canvas.print(F("*"));
    canvas.setCursor(90 - (int)(6 * sin(elapsed / 170.0)), 20 - (int)(elapsed / 70) % 8);
    canvas.print(F("*"));
}

void drawHurt(){
    unsigned long elapsed = millis() - hurtStart;
    int jitter = ((elapsed / 60) % 2 == 0) ? 1 : -1;
    drawPet(52 + jitter, FLOOR_Y-24, 0, true);

    int cx = 76, cy = FLOOR_Y-30;
    for(int i = 0; i < 3; i++){
        float a = (elapsed / 150.0) + i * 2.094; // 120 degrees apart
        int sx = cx + (int)(10 * cos(a));
        int sy = cy + (int)(4 * sin(a));
        canvas.drawPixel(sx, sy, COL_APPLE);
        canvas.drawPixel(sx + 1, sy, COL_APPLE);
        canvas.drawPixel(sx, sy + 1, COL_APPLE);
    }
}
