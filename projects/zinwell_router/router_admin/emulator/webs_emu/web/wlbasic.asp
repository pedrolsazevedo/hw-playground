<html>
<head>
<meta http-equiv="Content-Type" content="text/html; charset=iso-8859-1">
<link rel="stylesheet" href="css/aprouter.css" type="text/css">
<title>WLAN Basic Settings</title>
<script type="text/javascript" src="common.js"> </script>
<style>
.on {display:on}
.off {display:none}
</style>
<SCRIPT>
var regDomain=new Array();
var defaultChan=new Array();
var lastBand=new Array();
var usedBand=new Array();
var RFType=new Array();
var APMode=new Array();
var bandIdx=new Array();
var bandIdxAP=new Array();
var bandIdxClient=new Array();
var startChanIdx=new Array();
var disableSSID=new Array();
var wlan_idx= <% write(getIndex("wlan_idx")); %> ;
var opmode=<% write(getIndex("opMode")); %> ;
lastBand[wlan_idx] = 0;
bandIdxAP[wlan_idx] = -1;
bandIdxClient[wlan_idx] = -1;
startChanIdx[wlan_idx] = 0;
disableSSID[wlan_idx] = 0;

function showMacClick(form, url)
{
  if (!form.elements["wlanDisabled"+wlan_idx].checked 
  && (form.elements["mode"+wlan_idx].selectedIndex==0 ||
  	form.elements["mode"+wlan_idx].selectedIndex==3))
	openWindow(url, 'showWirelessClient', 620, 420 );
}
</SCRIPT>
</head>
<body>
<font class="texto_titulo">Configura&ccedil;&atilde;o B&aacute;sica Wireless</font> 
<% if (getIndex("wlan_num")>1) write("-wlan"+(getIndex("wlan_idx")+1)); 
%><br>
Esta p&aacute;gina &eacute; usada configurarar os par&acirc;metros para os clientes 
wireless<br>
que podem conectar a seu ponto de acesso. Aqui voc&ecirc; pode mudar os<br>
par&acirc;metros da rede wireless. 
<br>
<br>
<font class="texto_aviso"><% getInfo("applyInfo"); %></font><br>
<br>
<hr size=1 noshade align=top>
<form action=/goform/formWlanSetup method=POST name="wlanSetup">
    <table border=0 width="500" cellspacing=4>
      <tr> 
        <td width="100%" colspan=2> 
          <input type="checkbox" name="wlanDisabled<% write(getIndex("wlan_idx")); %>" value="ON" <% if (getIndex("wlanDisabled")) write("checked");
   	%> ONCLICK="updateIputState(document.wlanSetup, wlan_idx)">
          &nbsp;&nbsp;<strong>Desativar 
          Interface Wireless</strong></td>
      </tr>
      <tr>
        <td><strong>Nome do 
          AP:</strong></td>
        <td>
          <input type="text" name="name" size="25" maxlength="30" value="<% getInfo("aliasName"); %>">
          </td>
      </tr>
      <tr> 
        <td width="100%"><strong>Banda:</strong></td>
        <td width="100%"> 
          <select size="1" name="band<% write(getIndex("wlan_idx")); %>" onChange="updateBand(document.wlanSetup, wlan_idx)">
            <SCRIPT>
 	<%  val = getIndex("RFType");
	    write ("RFType[wlan_idx]=" + val + ";\n");
	    val = getIndex("wlanMode");
	    write ("\tAPMode[wlan_idx]=" + val + ";\n");
   	    val = getIndex("band");
	    if (val > 0) val = val-1;
    	    write ("\tbandIdx[wlan_idx]=" + val + ";\n");
  	%>
	if (APMode[wlan_idx]!=1)
		bandIdxAP[wlan_idx]=bandIdx[wlan_idx];
	else
		bandIdxClient[wlan_idx]=bandIdx[wlan_idx];
	showBand(document.wlanSetup, wlan_idx);
     </SCRIPT>
          </select> </td>
      </tr>
      <tr> 
        <td width="100%"><strong>Modo:</strong></td>
        <td width="100%"> 
          <select size="1" name="mode<% write(getIndex("wlan_idx")); %>"	onChange="updateMode(document.wlanSetup, wlan_idx)">
            <%  val = getIndex("wlanMode");
 	  if ( val == 0 ) {
      	  	write( "<option selected value=\"0\">AP</option>" );
   	  	write( "<option value=\"1\">Cliente</option>" );
   	  	write( "<option value=\"2\">WDS</option>" );
   	  	write( "<option value=\"3\">AP+WDS</option>" );
      	  }
	  if ( val == 1 ) {
     	  	write( "<option value=\"0\">AP</option>" );
   	  	write( "<option selected value=\"1\">Cliente </option>" );
 	  	write( "<option value=\"2\">WDS</option>" );
   	  	write( "<option value=\"3\">AP+WDS</option>" );   	  	
   	  }	
	  if ( val == 2 ) {
     	  	write( "<option value=\"0\">AP</option>" );
   	  	write( "<option value=\"1\">Cliente </option>" );
 	  	write( "<option selected value=\"2\">WDS</option>" );
   	  	write( "<option value=\"3\">AP+WDS</option>" );   	  	
   	  }	   	  	
   	  if ( val == 3 ) {
     	  	write( "<option value=\"0\">AP</option>" );
   	  	write( "<option value=\"1\">Cliente </option>" );
 	  	write( "<option value=\"2\">WDS</option>" );
   	  	write( "<option selected value=\"3\">AP+WDS</option>" );  
   	  } %>
          </select></td>
      </tr>
      <tr> 
        <td width="100%"><strong>Tipo 
          de Rede:</strong></td>
        <td width="100%"> 
          <select size="1" name="type<% write(getIndex("wlan_idx")); %>"	onChange="updateType(document.wlanSetup, wlan_idx)">
            <%  val = getIndex("networkType");
   	  if ( val == 0 ) {
      	  	write( "<option selected value=\"0\">Infraestrutura </option>" );
   	  	write( "<option value=\"1\">Ad hoc</option>" );
      	  }

	  if ( val == 1 ) {
     	  	write( "<option value=\"0\">Infrastructure </option>" );
   	  	write( "<option selected value=\"1\">Ad hoc</option>" );
      	  } %>
          </select> </td>
      </tr>
      <tr> 
        <td width="100%"><strong>SSID:</strong></td>
        <td width="100%"> 
          <input type="text" name="ssid<% write(getIndex("wlan_idx")); %>" size="33" maxlength="32" value="<% getInfo("ssid"); %>"> 
        </td>
      </tr>
      <tr> 
        <td width="100%"><strong>Canal:</strong></td>
        <td width="100%"> 
          <select size="1" name="chan<% write(getIndex("wlan_idx")); %>">
          </select></td>
        <SCRIPT>
 	<%  regDomain = getIndex("regDomain");
	    defaultChan = getIndex("channel");
	    write ("regDomain[wlan_idx]=" + regDomain + ";\n");
  	    write ("\tdefaultChan[wlan_idx]=" + defaultChan + ";\n");
	%>
	updateChan(document.wlanSetup, wlan_idx);
    </SCRIPT>
      </tr>
	  <tr> 
        <td width="30%"><strong>Regi&atilde;o de Dom&iacute;nio (Canais) :</strong></td>
        <td width="70%"><select name="regDomain" size="1" id="regDomain">
          <option value="1" selected <% if (getIndex("regDomain")==1) write("selected"); %>>FCC (1-11)</option>
          <option value="6" <% if (getIndex("regDomain")==6) write("selected"); %>>MKK (1-14)</option>
          </select> </td>
      </tr>    
      <tr> 
        <td width="100%"><strong>Clientes 
          Conectados:</strong></td>
        <td width="100%"> 
          <input type="button" value="Exibir Clientes Ativos" name="showMac<% write(getIndex("wlan_idx")); %>" onClick="showMacClick(document.wlanSetup, '/wlstatbl.asp')"> 
        </td>
      </tr>
      <tr> 
        <td width="100%" colspan=2> 
          <input type="checkbox" name="wlanMacClone<% write(getIndex("wlan_idx")); %>" value="ON" <% if (getIndex("wlanMacClone")) write("checked");
   	%> >
          &nbsp; <strong>Clonar Endere&ccedil;o 
          Mac do Cliente (Para um cliente conectado apenas) </strong> </td>
      </tr>
      <script>
  if (!disableSSID[wlan_idx]) {
	document.write("</table>\n");
	document.write("<span id = \"hide_div\" class = \"off\">\n");
	document.write("<table border=\"0\" width=500>\n");
  }
  </script></tr>
      <script>
  if (!disableSSID[wlan_idx]) {
	document.write("</table>\n");
	document.write("</span>\n");
	document.write("<table border=\"0\" width=500>\n");
  }
  </script>
    </table>
  </span>
  <table border=0 width=500 cellspacing=0 cellpadding=0>
  <tr>
     <input type="hidden" value="/wlbasic.asp" name="wlan-url">
     <input type="submit" value=" Salvar " name="save" onClick="return saveChanges_basic(document.wlanSetup, wlan_idx)">&nbsp;&nbsp;
     <input type="reset" value="Restaurar" name="reset">

     <input type="hidden" name="basicrates<% write(getIndex("wlan_idx")); %>" value=0>
     <input type="hidden" name="operrates<% write(getIndex("wlan_idx")); %>" value=0>
  </tr>
  <script>
   <%
    band = getIndex("band");
    write ("usedBand[wlan_idx]=" + band + ";\n");
   %>
   updateIputState(document.wlanSetup, wlan_idx);
  </script>

</table>
</form>
</body>
</html>