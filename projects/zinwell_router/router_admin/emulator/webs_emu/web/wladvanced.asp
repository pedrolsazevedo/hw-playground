<html>
<head>
<meta http-equiv="Content-Type" content="text/html; charset=iso-8859-1">
<link rel="stylesheet" href="css/aprouter.css" type="text/css">
<title>Wireless Advanced Setting</title>
<% language=javascript %>

<SCRIPT>
function validateNum(str)
{
  for (var i=0; i<str.length; i++) {
   	if ( !(str.charAt(i) >='0' && str.charAt(i) <= '9')) {
		alert("Invalid value. It should be in decimal number (0-9).");
		return false;
  	}
  }
  return true;
}
function saveChanges()
{
  if ( validateNum(document.advanceSetup.fragThreshold.value) == 0 ) {
  	document.advanceSetup.fragThreshold.focus();
	return false;
  }
  num = parseInt(document.advanceSetup.fragThreshold.value);
  if (document.advanceSetup.fragThreshold.value == "" || num < 256 || num > 2346) {
  	alert('Invalid value of Fragment Threshold. Input value should be between 256-2346 in decimal.');
  	document.advanceSetup.fragThreshold.focus();
	return false;
  }

  if ( validateNum(document.advanceSetup.rtsThreshold.value) == 0 ) {
  	document.advanceSetup.rtsThreshold.focus();
	return false;
  }
  num = parseInt(document.advanceSetup.rtsThreshold.value);
  if (document.advanceSetup.rtsThreshold.value=="" || num > 2347) {
  	alert('Invalid value of RTS Threshold. Input value should be between 0-2347 in decimal.');
  	document.advanceSetup.rtsThreshold.focus();
	return false;
  }

  if ( validateNum(document.advanceSetup.beaconInterval.value) == 0 ) {
  	document.advanceSetup.beaconInterval.focus();
	return false;
  }
  num = parseInt(document.advanceSetup.beaconInterval.value);
  if (document.advanceSetup.beaconInterval.value=="" || num < 20 || num > 1024) {
  	alert('Invalid value of Beacon Interval. Input value should be between 20-1024 in decimal.');
  	document.advanceSetup.beaconInterval.focus();
	return false;

  }
  return true;
}

</SCRIPT>
<body>
<font class="texto_titulo">Configura&ccedil;&otilde;es Avan&ccedil;adas de Wireless</font> 
<% if (getIndex("wlan_num") > 1) write("-wlan"+(getIndex("wlan_idx")+1)); %><form action=/goform/formAdvanceSetup method=POST name="advanceSetup"><br>
Estes ajustes s&atilde;o somente para usu&aacute;rios tecnicamente avan&ccedil;ados, 
que<br>
tenham conhecimentos suficiente sobre wireless. Estes ajustes n&atilde;o<br>
devem ser alterados a menos que voc&ecirc; tenha conhecimento dos efeitos<br>
que as mudan&ccedil;as ter&atilde;o em seu Access Point. 
<br>
<br>
<font class="texto_aviso"><% getInfo("applyInfo"); %></font><br>
<br>
<hr size=1 noshade align=top>
<form action=/goform/formAdvanceSetup method=POST name="advanceSetup">
    <table border=0 width="533" cellspacing=4 cellpadding=0>
      <tr> 
        <td width="30%"><strong>Tipo 
          de Autentica&ccedil;&atilde;o:</strong></td>
        <td width="70%"> <input type="radio" name="authType" value="open" <% if (getIndex("authType")==0) write("checked"); %>> 
          Sistema Aberto&nbsp;&nbsp; 
          <input type="radio" name="authType" value="shared" <% if (getIndex("authType")==1) write("checked"); %>> 
          Chave Compartilhada&nbsp;&nbsp; 
          <input type="radio" name="authType" value="both" <% if (getIndex("authType")==2) write("checked"); %>> 
          Auto</td>
      </tr>
      <tr> 
        <td width="30%"><strong>Fragment 
          Threshold:</strong></td>
        <td width="70%"><input type="text" name="fragThreshold" size="10" maxlength="4" value=<% getInfo("fragThreshold"); %>> 
          (256-2346)</td>
      </tr>
      <tr> 
        <td width="30%"><strong>RTS 
          Threshold:</strong></td>
        <td width="70%"> <input type="text" name="rtsThreshold" size="10" maxlength="4" value=<% getInfo("rtsThreshold"); %>> 
          (0-2347)</td>
      </tr>
      <tr> 
        <td width="30%"><strong>Intervalo 
          Beacon:</strong></td>
        <td width="70%"> <input type="text" name="beaconInterval" size="10" maxlength="4" value=<% getInfo("beaconInterval"); %>> 
          (20-1024 ms)</td>
      </tr>
      <tr> 
        <td width="30%"><strong>Taxa 
          de Dados:</strong></td>
        <td width="70%"><select size="1" name="txRate">
            <SCRIPT>
	<%
	    band = getIndex("band");
	    auto=getIndex("rateAdaptiveEnabled")
 	    txrate = getIndex("fixTxRate");
	    write ("band=" + band + "\n");
 	    write ("txrate=" + txrate + "\n");
 	    write ("auto=" + auto + "\n");
	%>

	rate_mask = [3,1,1,1,1,2,2,2,2,2,2,2,2];
	rate_name =["Auto","1M","2M","5.5M","11M","6M","9M","12M","18M","24M","36M","48M","54M"];
	mask=0;
	if (auto)
		txrate=0;
	if (band & 1)
		mask |= 1;
	if ((band&2) || (band&4))
		mask |= 2;
	defidx=0;
	for (idx=0, i=0; i<=12; i++) {
		if (rate_mask[i] & mask) {
			if (i == 0)
				rate = 0;
			else
				rate = (1 << (i-1));
			if (txrate == rate)
				defidx = idx;
			document.write('<option value="' + i + '">' + rate_name[i] + '\n');
			idx++;
		}
	}
	document.advanceSetup.txRate.selectedIndex=defidx;

	</SCRIPT>
          </select> </td>
      </tr>
      <tr> 
        <td width="30%"><strong>Tipo 
          de Preamble:</strong></td>
        <td width="70%"> <input type="radio" value="long" name="preamble"<% if (getIndex("preamble")==0) write("checked"); %>> 
          Longo Preamble &nbsp;&nbsp; 
          <input type="radio" name="preamble" value="short"<% if (getIndex("preamble")==1) write("checked"); %>> 
          Curto Preamble </td>
      </tr>
      <tr> 
        <td width="30%"><strong>Broadcast 
          SSID:</strong></td>
        <td width="70%"> <input type="radio" name="hiddenSSID" value="no"<% if (getIndex("hiddenSSID")==0) write("checked"); %>> 
          Ativado<input type="radio" name="hiddenSSID" value="yes"<% if (getIndex("hiddenSSID")==1) write("checked"); %>> 
          Desativado</td>
      </tr>
      <tr>
        <td><strong>Ativar 
          Block Relay:</strong></td>
        <td>
          <input type="radio" name="blockIntraBSS" value="yes"<% if (getIndex("blockIntraBSS")==1) write("checked"); %>>
          Ativado 
          <input type="radio" name="blockIntraBSS" value="no"<% if (getIndex("blockIntraBSS")==0) write("checked"); %>>
          Desativado</td>
      </tr>
      <tr> 
        <td width="30%"><strong>IAPP:</strong></td>
        <td width="70%"> <input type="radio" name="iapp" value="yes"<% if (getIndex("iappDisabled")==0) write("checked"); %>> 
          Ativado <input type="radio" name="iapp" value="no"<% if (getIndex("iappDisabled")==1) write("checked"); %>> 
          Desativado</td>
      </tr>
      <tr> 
        <td width="30%"><strong>Prote&ccedil;&atilde;o 
          802.11g:</strong></td>
        <td width="70%"> <input type="radio" name="11g_protection" value="yes"<% if (getIndex("protectionDisabled")==0) write("checked"); %>> 
          Ativado <input type="radio" name="11g_protection" value="no"<% if (getIndex("protectionDisabled")==1) write("checked"); %>> 
          Desativado</td>
      </tr>
<tr> 
        <td width="30%"><strong>ACK Timeout :</strong></td>
        <td width="70%"><input type="text" name="ackTimeout" size="5" maxlength="4" value=<% getInfo("ackTimeout"); %>>
          (0-255) default=91 </td>
</tr><!--G-120--><tr> 
<!--G-120--><td width="30%"><strong>Pot&ecirc;ncia de TX (CCK):</strong></td>
<!--G-120--><td width="70%"><select size="1" name="txPowerLevel">
<!--G-120--><option value="26" <% if (getIndex("txPowerLevel")==26) write("selected"); %>>26dbm(400mW)</option>
<!--G-120--><option value="25" <% if (getIndex("txPowerLevel")==25) write("selected"); %>>25dbm(315mW)</option>
<!--G-120--><option value="24" <% if (getIndex("txPowerLevel")==24) write("selected"); %>>24dbm(250mW)</option>
<!--G-120--><option value="23" <% if (getIndex("txPowerLevel")==23) write("selected"); %>>23dbm(200mW)</option>
<!--G-120--><option value="22" <% if (getIndex("txPowerLevel")==22) write("selected"); %>>22dbm(150mW)</option>
<!--G-120--><option value="20" <% if (getIndex("txPowerLevel")==20) write("selected"); %>>20dbm(100mW)</option>
<!--G-120--><option value="18" <% if (getIndex("txPowerLevel")==18) write("selected"); %>>18dbm(63mW)</option>
<!--G-120--><option value="17" <% if (getIndex("txPowerLevel")==17) write("selected"); %>>17dbm(50mW)</option>
<!--G-120--><option value="15" <% if (getIndex("txPowerLevel")==15) write("selected"); %>>15dbm(32mW)</option>
<!--G-120--><option value="12" <% if (getIndex("txPowerLevel")==12) write("selected"); %>>12dbm(16mW)</option>
<!--G-120--></select> </td>
<!--G-120--></tr>    
<!--G-120--><tr> 
<!--G-120--><td width="30%"><strong>Pot&ecirc;ncia de TX (OFDM):</strong></td>
<!--G-120--><td width="70%"> Fixada em 100mW </td>
<!--G-120--></tr>    
	</table>
  <input type="submit" value=" Salvar " name="save" onClick="return saveChanges()">&nbsp;&nbsp;
  <input type="reset" value="  Restaurar  " name="reset">&nbsp;&nbsp;&nbsp;
  <input type="hidden" value="/wladvanced.asp" name="submit-url">
</form>
</body>
</html>