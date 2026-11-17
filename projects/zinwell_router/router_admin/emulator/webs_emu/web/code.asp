<!DOCTYPE HTML PUBLIC "-//W3C//DTD HTML 4.01 Transitional//EN">
<html>
<head>
<title>AP Router New Generation</title>
<link rel="stylesheet" href="css/aprouter.css" type="text/css">
<script type="text/javascript">
// Framebuster script to relocate browser when MSIE bookmarks this
// page instead of the parent frameset.  Set variable relocateURL to
// the index document of your website (relative URLs are ok):
var relocateURL = "/";

if(parent.frames.length == 0) {
  if(document.images) {
    location.replace(relocateURL);
  } else {
    location = relocateURL;
  }
}
</script>

<script type="text/javascript" src="mtmcode.js">
</script>

<script type="text/javascript">
// Morten's JavaScript Tree Menu
// version 2.3.2-macfriendly, dated 2002-06-10
// http://www.treemenu.com/

// Copyright (c) 2001-2002, Morten Wang & contributors
// All rights reserved.

// This software is released under the BSD License which should accompany
// it in the file "COPYING".  If you do not have this file you can access
// the license through the WWW at http://www.treemenu.com/license.txt

// Nearly all user-configurable options are set to their default values.
// Have a look at the section "Setting options" in the installation guide
// for description of each option and their possible values.

MTMDefaultTarget = "view";

/******************************************************************************
* User-configurable list of icons.                                            *
******************************************************************************/

var MTMIconList = null;
MTMIconList = new IconList();
MTMIconList.addIcon(new MTMIcon("menu_link_external.gif", "http://", "pre"));
MTMIconList.addIcon(new MTMIcon("menu_link_pdf.gif", ".pdf", "post"));

/******************************************************************************
* User-configurable menu.                                                     *
******************************************************************************/

// Main menu.
var menu = null;
var wlan_num =  <% write(getIndex("wlan_num")); %> ;
menu = new MTMenu();

menu.addItem("Status", "status.asp", "", "Status do AP Router");
menu.addItem("Assistente", "wizard.asp", "", "Assistente de Configuração");
menu.addItem("Modo de Operação", "opmode.asp", "", "Modo de Operação");
function get_form(page, wlan_id){
	return 'goform/formWlanRedirect?redirect-url='+page+'&wlan_id='+wlan_id ;
}
menu.addItem("Wireless");
wlan = new MTMenu();
/******** wlan0 interface menu *********/
for(i=0; i < wlan_num ; i++){
	wlan_name= "wlan" +(i+1) ;
	if(wlan_num == 1)
		wlan0 = wlan ;
	else{
		wlan.addItem(wlan_name);
	 	wlan0= new MTMenu();
	}
	wlan0.addItem("Básico", get_form("wlbasic.asp",i), "", "Configurações bácicas de wireless");
	wlan0.addItem("Avançado",get_form("wladvanced.asp",i),"", "Configurações avançadas de wireless");
	wlan0.addItem("Segurança", get_form("wlwpa.asp",i), "", "Configurações de segurança wireless");
	wlan0.addItem("Controle de Acesso", get_form("wlactrl.asp",i), "", "Lista de controle de acesso para clientes wireless");
	wlan0.addItem("Configuração WDS", get_form("wlwds.asp",i), "", "Configurações do Sistema de Distribuição Wireless");
	wlan0.addItem("Site Survey", get_form("wlsurvey.asp",i), "",  "Site Survey");
	wlan0.addItem("Sinal", get_form("sinal.asp",i), "",  "Sinal RF");	
	if(wlan_num != 1)
	wlan.makeLastSubmenu(wlan0);
}
	menu.makeLastSubmenu(wlan);

menu.addItem("TCP/IP");
tcpip = new MTMenu();
tcpip.addItem("Interface LAN", "tcpiplan.asp", "", "Configuração da Interface LAN");
tcpip.addItem("Interface WAN", "tcpipwan.asp", "", "Configuração da Interface WAN");
tcpip.addItem("Apelidos de IP", "ipalias.asp", "", "Configuração de Apelidos de IP");
menu.makeLastSubmenu(tcpip);

menu.addItem("Firewall");
firewall = new MTMenu();
firewall.addItem("Filtro de Portas", "portfilter.asp", "", "Configuração de Filtro de Portas");
firewall.addItem("Filtro de IP", "ipfilter.asp", "", "Configurações de Filtro");
firewall.addItem("Filtro de MAC", "macfilter.asp", "", "Configurações de Filtro de MAC");
firewall.addItem("Port Forwarding", "portfw.asp", "", "Configurações de Port Forwarding");
//firewall.addItem("Trigger Port", "trigport.asp", "", "Setup trigger port");
firewall.addItem("DMZ", "dmz.asp", "", "Configuração da DMZ");
menu.makeLastSubmenu(firewall);

menu.addItem("Controle de Banda");
cbu = new MTMenu();
cbu.addItem("Controle de Banda", "bandlimit.asp", "", "Configurações de Controle de Banda");
cbu.addItem("Editar cbu.conf", "cbu.asp", "", "Configurações de Controle de Banda por Edição de Arquivo");
menu.makeLastSubmenu(cbu);

menu.addItem("Gerenciamento");
manage = new MTMenu();
manage.addItem("Estatísticas", "stats.asp", "", "Exibe estatísticas de pacotes");
manage.addItem("Editar Arquivo Ethers", "ethers.asp", "", "Editar Arquivo Ethers");
manage.addItem("Editar Script Pessoal", "script.asp", "", "Editar Script Pessoal");
manage.addItem("Comandos do Sistema", "syscmd.asp", "", "Comandos do Sistema");
manage.addItem("Auto Discover", "discover.asp", "", "Ativa ou Desativa Auto Discover");
manage.addItem("DDNS", "ddns.asp", "", "Configurações do Dynamic DNS");
manage.addItem("Relógio do Sistema", "ntp.asp", "", "Configuração do Relógio do Sistema");
manage.addItem("Log", "syslog.asp", "", "Log do Sistema");
manage.addItem("Atualizar Firmware", "upload.asp", "", "Atualizar a imagem do firmware");
manage.addItem("Watchdog por IP", "watchdog.asp", "", "Watchdog por IP");
manage.addItem("Salvar Configuração", "saveconf.asp", "", "Salvar/rodar configurações correntes");
manage.addItem("Porta HTTP", "webport.asp", "", "Configuração da porta do servidor Web");
manage.addItem("Senha", "password.asp", "", "Configuração de senha de acesso");
manage.addItem("Reiniciar", "reboot.asp", "", "Reinicia o AP");
menu.makeLastSubmenu(manage);
menu.addItem("Upload de Licença", "licenca.asp", "", "Fazer Upload da Licença");
menu.addItem("Aplicar as Modificações", "aplicar.asp", "", "Aplicar todas as mudanças salvas");
userName= '<% getInfo("userName"); %>' ;
if(userName != "")
        menu.addItem("Sair", "logout.asp", "", "Sair do Sistema");

</script>
<meta http-equiv="Content-Type" content="text/html; charset=iso-8859-1"></head>
<body onLoad="MTMStartMenu(true)">
</body>
</html>
