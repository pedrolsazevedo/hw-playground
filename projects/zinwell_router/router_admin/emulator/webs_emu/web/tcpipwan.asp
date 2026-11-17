<html>
<head>
<meta http-equiv="Content-Type" content="text/html; charset=iso-8859-1">
<link rel="stylesheet" href="css/aprouter.css" type="text/css">
<title>WAN Interface Setup </title>
<style>
.on {display:on}
.off {display:none}
</style>
<% language=javascript %>
<script type="text/javascript" src="common.js"> </script>
<SCRIPT>
var initialDnsMode, pppConnectStatus=0;

function setPPPConnected()
{
   pppConnectStatus = 1;
}
function resetClicked()
{
   if(document.tcpip.wanType.selectedIndex != 0){
	   if(document.tcpip.dnsMode[0].checked)
	      disableDNSinput();
	   else
	      enableDNSinput();
   }

   document.tcpip.reset;
}

function disableDNSinput()
{
   disableTextField(document.tcpip.dns1);
   disableTextField(document.tcpip.dns2);
   disableTextField(document.tcpip.dns3);
}

function enableDNSinput()
{
   enableTextField(document.tcpip.dns1);
   enableTextField(document.tcpip.dns2);
   enableTextField(document.tcpip.dns3);
}

function autoDNSclicked()
{
  disableDNSinput();
}

function manualDNSclicked()
{
  enableDNSinput();
}
function pppConnectClick(connect)
{
  if (document.tcpip.pppConnectType.selectedIndex == 2 && pppConnectStatus==connect) {
      if (document.tcpip.pppUserName.value=="") {
          alert('PPP user name cannot be empty!');
	  document.tcpip.pppUserName.value = document.tcpip.pppUserName.defaultValue;
	  document.tcpip.pppUserName.focus();
	  return false;
      }
      if (document.tcpip.pppPassword.value=="") {
          alert('PPP password cannot be empty!');
	  document.tcpip.pppPassword.value = document.tcpip.pppPassword.defaultValue;
	  document.tcpip.pppPassword.focus();
	  return false;
      }
      return true;
  }
  return false;
}

function pppTypeSelection()
{
  if ( document.tcpip.pppConnectType.selectedIndex == 2) {
  	if (pppConnectStatus==0) {
  		enableButton(document.tcpip.pppConnect);
		disableButton(document.tcpip.pppDisconnect);
	}
	else {
 		disableButton(document.tcpip.pppConnect);
		enableButton(document.tcpip.pppDisconnect);
	}
	disableTextField(document.tcpip.pppIdleTime);
  }
  else {
	disableButton(document.tcpip.pppConnect);
	disableButton(document.tcpip.pppDisconnect);
	if (document.tcpip.pppConnectType.selectedIndex == 1)
		enableTextField(document.tcpip.pppIdleTime);
	else
		disableTextField(document.tcpip.pppIdleTime);
  }
}
function wanTypeSelection(field)
{
  //document.tcpip.submit();
  if(!document.getElementById){
  	alert('Erro! Seu navegador não tem suporte a CSS!');
  	return;
  }
  if(field.selectedIndex == 0){	//static ip
  	wanShowDiv(0 ,1, 0, 0, 1); //pptp, dns, dnsMode, pppoe, static (div)
	enableDNSinput();	
	document.tcpip.dnsMode[1].checked = true ; // dns change to manual mode
  }
  else if(field.selectedIndex == 1){ //Dhcp
  	wanShowDiv(0 ,1, 1, 0, 0);   
	if(document.tcpip.dnsMode[0].checked)
		disableDNSinput();	
  }else if(field.selectedIndex == 2){ //pppoe
  	wanShowDiv(0 ,1, 1, 1, 0); 
	if(document.tcpip.dnsMode[0].checked)
		disableDNSinput();	
  
  }else if(field.selectedIndex == 3){ //pptp
  	wanShowDiv(1, 1, 1, 0, 0); 
	if(document.tcpip.dnsMode[0].checked)
		disableDNSinput();	
  }
  
}


</SCRIPT>
</head>
<body>
<font class="texto_titulo">Configura&ccedil;&atilde;o da Interface WAN</font><br>
Esta p&aacute;gina &eacute; usada configurar os par&acirc;metros para a rede de 
Internet que<br>
conecta a porta WAN de seu AP. Aqui voc&ecirc; pode mudar o m&eacute;todo de<br>
acesso para IP est&aacute;tico, DHCP, PPPoE ou PPTP. 
<br>
<br>
<font class="texto_aviso"><% getInfo("applyInfo"); %></font><br>
<br>
<hr size=1 noshade align=top>
<form action=/goform/formWanTcpipSetup method=POST name="tcpip">
 <input type="hidden" value="pptp" name="ipMode">
  <table border="0" width=480>
    <tr>
        <td width="41%" height=40><strong>Tipo 
          do Acesso WAN:</strong></td>
       <td width="59%"><select size="1" name="wanType" onChange="wanTypeSelection(this)">
        <option  <% if (getIndex("wanDhcp")==0) write("selected"); %> value="fixedIp">IP Estático</option>
	<option <% if (getIndex("wanDhcp")==1) write("selected"); %> value="autoIp">Cliente DHCP</option>
 	<option <% if (getIndex("wanDhcp")==3) write("selected"); %> value="ppp">PPPoE</option>
	<option <% if (getIndex("wanDhcp")==4) write("selected"); %> value="pptp">PPTP</option>
	</select></td>
    <tr>
  </table>
  <span id = "static_div" class = "off" >  
  <table border="0" width=480>
    <tr>
        <td width="41%"><strong>Endere&ccedil; 
          IP:</strong></td>
       <td width="59%">
        <input type="text" name="wan_ip" size="18" maxlength="15" value="<% getInfo("wan-ip-rom"); %>">
      </td>
    </tr>
    <tr>
        <td width="41%"><strong>Subnet 
          Mask:</strong></td>
      <td width="59%">
<input type="text" name="wan_mask" size="18" maxlength="15" value="<% getInfo("wan-mask-rom"); %>"></td>
    </tr>
    <tr>
        <td width="41%"><strong>Gateway Padr&atilde;o:</strong></td>
      <td width="59%">
<input type="text" name="wan_gateway" size="18" maxlength="15" value="<% getInfo("wan-gateway-rom"); %>"></td>
    </tr>
  </table>  
  </span>

  <span id = "pppoe_div" class = "off" >  
  <table border="0" width=480>
     <tr>
        <td width="41%"><strong>Usu&aacute;rio:</strong></td>
      <td width="59%">
<input type="text" name="pppUserName" size="18" maxlength="30" value="<% getInfo("pppUserName"); %>"></td>
    </tr>
    <tr>
        <td width="41%"><strong>Senha:</strong></td>
      <td width="59%">
<input type="password" name="pppPassword" size="18" maxlength="30" value="<% getInfo("pppPassword"); %>"></td>
    </tr>
     <tr>
        <td width="41%"><strong>Service Name:</strong></td>
       <td width="59%">
<input type="text" name="pppServiceName" size="15" maxlength="30" value="<% getInfo("pppServiceName"); %>">
(Deixe em branco por padr&atilde;o) </td>
    </tr>
    <tr>
        <td width="41%"><strong>Tipo 
          de Conex&atilde;o:</strong></td>
      <td width="59%">
<select size="1" name="pppConnectType" onChange="pppTypeSelection()">
        <% var type = getIndex("pppConnectType");
	     	if ( type == 0 ) {
	      	  	write( "<option selected value=\"0\">Continua</option>" );
    	   	  	write( "<option value=\"1\">Por Demanda</option>" );
    		  	write( "<option value=\"2\">Manual</option>" );
	     	}
	     	if ( type == 1 ) {
	      	  	write( "<option value=\"0\">Continua</option>" );
    	   	  	write( "<option selected value=\"1\">Por Demanda</option>" );
    		  	write( "<option value=\"2\">Manual</option>" );
	     	}
	     	if ( type == 2 ) {
	      	  	write( "<option value=\"0\">Continua</option>" );
    	   	  	write( "<option value=\"1\">Por Demanda</option>" );
    		  	write( "<option selected value=\"2\">Manual</option>" );
	     	}  %>
        </select>&nbsp;&nbsp;
	<input type="submit" value="Conectar" name="pppConnect" onClick="return pppConnectClick(0)">&nbsp;&nbsp;
	<input type="submit" value="Desconectar" name="pppDisconnect" onClick="return pppConnectClick(1)">
	<% if ( getIndex("pppConnectStatus") ) write("\n<script> setPPPConnected(); </script>\n"); %>
	</td>
    </tr>
    <tr>
        <td width="41%"><strong>Tempo 
          inativo:</strong></td>
      <td width="59%">
<input type="text" name="pppIdleTime" size="10" maxlength="10" value="<% getInfo("wan-ppp-idle"); %>">&nbsp;(1-1000 minutes)</td>
    </tr>
    <tr>
        <td width="41%"><strong>Tamanho 
          do MTU:</strong></td>
      <td width="59%">
<input type="text" name="pppMtuSize" size="10" maxlength="10" value="<% getInfo("pppMtuSize"); %>">&nbsp;(1400-1492 bytes)</td>
    </tr>
  </table>
  </span>
      
  <span id = "pptp_div" class = "off" >  
  <table border="0" width=480>
        <td width="41%"><strong>Endere&ccedil;o 
          IP:</strong></td>
      <td width="59%">
<input type="text" name="pptpIpAddr" size="18" maxlength="30" value="<% getInfo("pptpIp"); %>"></td>
    </tr>
    <tr>
        <td width="41%"><strong>Subnet 
          Mask:</strong></td>
      <td width="59%">
<input type="text" name="pptpSubnetMask" size="18" maxlength="30" value="<% getInfo("pptpSubnet"); %>"></td>
    </tr>
    <tr>
        <td width="41%"><strong>Servidor 
          de Encere&ccedil;o IP:</strong></td>
      <td width="59%">
<input type="text" name="pptpServerIpAddr" size="18" maxlength="30" value="<% getInfo("pptpServerIp"); %>"></td>
    </tr>
    <tr>
        <td width="41%"><strong>Usu&aacute;rio:</strong></td>
      <td width="59%">
<input type="text" name="pptpUserName" size="18" maxlength="30" value="<% getInfo("pptpUserName"); %>"></td>
    </tr>
    <tr>
        <td width="41%"><strong>Senha:</strong></td>
      <td width="59%">
<input type="password" name="pptpPassword" size="18" maxlength="30" value="<% getInfo("pptpPassword"); %>"></td>
    </tr>
     <tr>
        <td width="41%"><strong>Tamanho 
          do MTU:</strong></td>
      <td width="59%">
<input type="text" name="pptpMtuSize" size="10" maxlength="10" value="<% getInfo("pptpMtuSize"); %>">&nbsp;(1400-1492 bytes)</td>
    </tr>
  </table>
  </span>
    
    <span id = "dnsMode_div" class = "off" >
    <table border="0" width=480>
    <!--
    <tr height="35" valign="bottom">
    -->
    <tr>
        <td width="100%" colspan="2">
<input type="radio" value="dnsAuto" name="dnsMode" <% if (getIndex("wanDNS")==0) write("checked"); %> onClick="autoDNSclicked()">
          <strong>Obter DNS Automaticamente</strong>
        </td>
    </tr>
    <tr>
        <td width="100%" colspan="2">
<input type="radio" value="dnsManual" name="dnsMode" <% if (getIndex("wanDNS")==1) write("checked"); %> onClick="manualDNSclicked()">
          <strong>Configurar DNS Manualmente</strong>
        </td>
    </tr>
    <tr>
    </table>
    </span>
    
    <span id = "dns_div" class = "off" >
    <table border="0" width=480>
        <td width="41%">&nbsp;&nbsp;&nbsp;<strong>DNS 
          1:</strong></td>
       <td width="59%">
<input type="text" name="dns1" size="18" maxlength="15" value=<% getInfo("wan-dns1"); %>></td>
    </tr>
    <tr>
        <td width="41%">&nbsp;&nbsp;&nbsp;<strong>DNS 
          2:</strong></td>
       <td width="59%">
<input type="text" name="dns2" size="18" maxlength="15" value=<% getInfo("wan-dns2"); %>></td>
    </tr>
    <tr>
        <td width="41%">&nbsp;&nbsp;&nbsp;<strong>DNS 
          3:</strong></td>
       <td width="59%">
<input type="text" name="dns3" size="18" maxlength="15" value=<% getInfo("wan-dns3"); %>></td>
    </tr>
    </table>
    </span>
    
    <table border="0" width=480>
      <tr> 
        <td colspan="2"> 
          <input type="checkbox" name="sshEnabled" value="ON" <% if (getIndex("sshEnabled")) write("checked");
           %>>
          &nbsp;&nbsp;<strong>Ativar 
          Servidor SSH2</strong></td>
      </tr>
      <tr> 
        <td colspan="2"> 
          <input type="checkbox" name="meshEnabled" value="ON" <% if (getIndex("meshEnabled")) write("checked");
           %>>
          &nbsp;&nbsp;<strong>Ativar 
          MESH (OLSRD) </strong></td>
      </tr>
      <tr> 
        <td colspan="2"> 
          <input type="checkbox" name="webWanAccess" value="ON" <% if (getIndex("webWanAccess")) write("checked");
           %>>
          &nbsp;&nbsp;<strong>Ativar 
          Gerenciamento pela porta WAN</strong></td>
      </tr>
      <tr> 
        <td colspan="2"> 
          <input type="checkbox" name="pppoeRelay" value="ON" <% if (getIndex("pppoeRelay")) write("checked"); %>>
          &nbsp;&nbsp;<strong>Ativar PPPoE 
          Relay</strong></td>
      </tr>
      <tr> 
        <td colspan="2"> 
          <input type="checkbox" name="dhcpRelay" value="ON" <% if (getIndex("dhcpRelay")) write("checked"); %>>
          &nbsp;&nbsp;<strong>Ativar 
          DHCP Relay</strong></td>
      </tr>
      <tr> 
        <td width="41%"><strong>Servidor 
          DHCP:</strong></td>
        <td width="59%"><input name="dhcpRelayServer" type="text" id="dhcpRelayServer" value=<% getInfo("dhcpRelayServer"); %> size="18" maxlength="15"></td>
      </tr>
      <tr> 
        <td width="41%"><strong>Clonar MAC WAN:</strong></td>
        <td width="59%"><input name="wan_macAddr" type="text" id="wan_macAddr" value=<% getInfo("wanMac"); %> size="13" maxlength="12"></td>
      </tr>
    </table>

   <SCRIPT>
/*
   if(document.tcpip.wanType.selectedIndex != 0){ // static ip
	   group = document.tcpip.dnsMode;
	   for (var r = 0; r < group.length; r++)
		  if (group[r].checked)
		    break;
	   initialDnsMode = r;
	   if (initialDnsMode == 0)
	      disableDNSinput();
   }
*/
   wanTypeSelection(document.tcpip.wanType);
   pppTypeSelection();
  </SCRIPT>

  <br>
  <input type="hidden" value="/tcpipwan.asp" name="submit-url">
 <input type="submit" value=" Salvar " name="save" onClick="return saveChanges_wan(document.tcpip)">&nbsp;&nbsp;
  <input type="reset" value="Restaurar" name="reset" onClick="resetClicked()">
</form>
</body>
</html>
