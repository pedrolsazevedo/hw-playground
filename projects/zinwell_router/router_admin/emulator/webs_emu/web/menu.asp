<html>
<head>
<meta http-equiv="Content-Type" content="text/html; charset=iso-8859-1">
<title>menu</title>
<link rel="stylesheet" href="css/aprouter.css" type="text/css">
</head>

<body>
<table border="0" width="100%" font color="#ffffff">
  <tr> 
    <td>&nbsp;&nbsp;<a class="menu" href="status.asp" target="view">Status</a></td>
  </tr>
  <tr> 
    <td>&nbsp;&nbsp;<a class="menu" href="wizard.asp" target="view">Assistente</a></td>
  </tr>
  <tr> 
    <td>&nbsp;&nbsp;<a class="menu" href="opmode.asp" target="view">Modo 
      de Opera&ccedil;&atilde;o</a></td>
  </tr>
  <script>
function get_form(page, wlan_id){
	return 'goform/formWlanRedirect?redirect-url='+page+'&wlan_id='+wlan_id ;
}
wlan_num = <% write(getIndex("wlan_num")); %>; 
for(i=0;i < wlan_num ;i ++){
	document.write('<tr><td><b><font size="2" face="Arial, Helvetica, sans-serif">Wireless '+i+'</b></font></td></tr>\
	<tr><td><font size="2" face="Arial, Helvetica, sans-serif"><a href="'+get_form("wlbasic.asp",i)+ '" target="view">Basic Settings</a></font></td></tr>\
	<tr><td><font size="2" face="Arial, Helvetica, sans-serif"><a href="'+get_form("wladvanced.asp",i)+'" target="view">Advanced Settings</a></font></td></tr>\
	<tr><td><font size="2" face="Arial, Helvetica, sans-serif"><a href="'+get_form("wlwpa.asp",i)+'" target="view">Security</a></font></td></tr>\
	<tr><td><font size="2" face="Arial, Helvetica, sans-serif"><a href="'+get_form("wlactrl.asp",i)+'" target="view">Access Control</a></font></td></tr>\
	<tr><td><font size="2" face="Arial, Helvetica, sans-serif"><a href="'+get_form("wlsurvey.asp",i)+'" target="view">Site Survey</a></font></td></tr>\
	<tr><td><font size="2" face="Arial, Helvetica, sans-serif"><a href="'+get_form("wlwds.asp",i)+'" target="view">WDS Setting</a></font></td></tr>\
	<tr><td><font size="2" face="Arial, Helvetica, sans-serif"><a href="'+get_form("wlautocfg.asp",i)+'" target="view">EasyConfig</a></font></td></tr>');
}
</script>
  <tr> 
    <td><strong>TCP/IP</strong></td>
  </tr>
  <tr> 
    <td>&nbsp;&nbsp;<a class="menu" href="tcpiplan.asp" target="view">Interface 
      LAN</a></td>
  </tr>
  <tr> 
    <td>&nbsp;&nbsp;<a class="menu" href="tcpipwan.asp" target="view">Interface 
      WAN</a></td>
  </tr>
  <tr> 
    <td>&nbsp;&nbsp;<a class="menu" href="ipalias.asp" target="view">Apelidos 
      de IP</a></td>
  </tr>
  <tr> 
    <td><strong>Firewall</strong></td>
  </tr>
  <tr> 
    <td>&nbsp;&nbsp;<a class="menu" href="portfilter.asp" target="view">Filtros 
      de Portas</a></td>
  </tr>
  <tr> 
    <td>&nbsp;&nbsp;<a class="menu" href="ipfilter.asp" target="view">Filtros 
      de IP</a></td>
  </tr>
  <tr> 
    <td>&nbsp;&nbsp;<a class="menu" href="macfilter.asp" target="view">Filtros 
      de MAC</a></td>
  </tr>
  <tr> 
    <td>&nbsp;&nbsp;<a class="menu" href="portfw.asp" target="view">Port 
      Forwarding</a></td>
  </tr>
  <tr> 
    <td>&nbsp;&nbsp;<a class="menu" href="dmz.asp" target="view">DMZ</a></td>
  </tr>
  <!-- 
<tr><td><a href="route.asp" target="view">Route Setup</a></td></tr>
-->
  <tr>
    <td><strong>Controle de Banda</strong></td>
  </tr>
	  <tr> 
    <td>&nbsp;&nbsp;<a class="menu" href="bandlimit.asp" target="view">Controle 
      de Banda</a></td>
  </tr>
	  <tr> 
    <td>&nbsp;&nbsp;<a class="menu" href="cbu.asp" target="view">Editar cbu.conf</a></td>
  </tr>
  <tr> 
    <td><strong>Gerenciamento</strong></td>
  </tr>
  <tr> 
    <td>&nbsp;&nbsp;<a class="menu" href="ethers.asp">Editar 
      Arquivo Ethers</a></td>
  </tr>
  <tr> 
    <td>&nbsp;&nbsp;<a class="menu" href="script.asp">Editar 
      Script Pessoal</a></td>
  </tr>
  <tr> 
    <td>&nbsp;&nbsp;<a class="menu" href="syscmd.asp">Comandos 
      do Sistema</a></td>
  </tr>
  <tr>
    <td>&nbsp;&nbsp;<a class="menu" href="discover.asp" target="view">Auto 
      Discover</a></td>
  </tr>
  <tr> 
    <td>&nbsp;&nbsp;<a class="menu" href="stats.asp" target="view">Estat&iacute;sticas</a></td>
  </tr>
  <tr> 
    <td>&nbsp;&nbsp;<a class="menu" href="ddns.asp" target="view">DDNS</a></td>
  </tr>
  <tr> 
    <td>&nbsp;&nbsp;<a class="menu" href="ntp.asp" target="view">Rel&oacute;gio 
      do Sistema</a></td>
  </tr>
  <tr> 
    <td>&nbsp;&nbsp;<a class="menu" href="syslog.asp" target="view">Log 
      do Sistema</a></td>
  </tr>
  <tr> 
    <td>&nbsp;&nbsp;<a class="menu" href="upload.asp" target="view">Atualizar 
      Firmware</a></td>
  </tr>
  <tr> 
    <td>&nbsp;&nbsp;<a class="menu" href="watchdog.asp" target="view">Watchdog por 
      IP</a></td>
  </tr>
  <tr> 
    <td>&nbsp;&nbsp;<a class="menu" href="saveconf.asp" target="view">Salvar 
      Configura&ccedil;&atilde;o</a></td>
  </tr>
  <tr> 
    <td>&nbsp;&nbsp;<a class="menu" href="licenca.asp">Upload 
      da Licen&ccedil;a</a></td>
  </tr>
<tr> 
    <td>&nbsp;&nbsp;<a class="menu" href="aplicar.asp">Aplicar Modifica&ccedil;&otilde;es Salvas </a></td>
  </tr>
  <tr> 
    <td>&nbsp;&nbsp;<a class="menu" href="webport.asp" target="view">Porta 
      HTTP</a></td>
  </tr>
  <tr> 
    <td>&nbsp;&nbsp;<a class="menu" href="password.asp" target="view">Senha</a></td>
  </tr>
  <tr> 
    <td>&nbsp;&nbsp;<a class="menu" href="reboot.asp" target="view">Reiniciar</a></td>
  </tr>
  <script>
userName= '<% getInfo("userName"); %>' ;
if(userName != "")
document.write('<tr><td><a href="logout.asp" target="view"><font size="2" face="Arial, Helvetica, sans-serif">Logout</font></a></td></tr>');
</script>
</table>

</body>
</html>
