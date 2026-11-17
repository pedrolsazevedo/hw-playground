<html>
<head>
<meta http-equiv="Content-Type" content="text/html; charset=iso-8859-1">
<title>Seguran&ccedil;a WDS</title>
<link rel="stylesheet" href="css/aprouter.css" type="text/css">
<script type="text/javascript" src="common.js"> </script>
<SCRIPT>
var defPskLen=new Array()
var defPskFormat=new Array();
var wlan_idx= <% write(getIndex("wlan_idx")); %> ;

function setWepKeyLen(form)
{
  if (form.elements["encrypt"+wlan_idx].selectedIndex == 1) {
	if ( form.elements["format"+wlan_idx].selectedIndex == 0) {
		form.elements["wepKey"+wlan_idx].maxLength = 5;
		form.elements["wepKey"+wlan_idx].value = "*****";
	}
	else {
		form.elements["wepKey"+wlan_idx].maxLength = 10;
		form.elements["wepKey"+wlan_idx].value = "**********";
	}
  }
  else {
	if ( form.elements["format"+wlan_idx].selectedIndex == 0) {
		form.elements["wepKey"+wlan_idx].maxLength = 13;
		form.elements["wepKey"+wlan_idx].value = "*************";
	}
	else {
		form.elements["wepKey"+wlan_idx].maxLength = 26;
		form.elements["wepKey"+wlan_idx].value = "**************************";
	}
  }
}

function disableWEP(form)
{
  disableTextField(form.elements["format"+wlan_idx]);
  disableTextField(form.elements["wepKey"+wlan_idx]);
}

function disableWPA(form)
{
  disableTextField(form.elements["pskFormat"+wlan_idx]);
  disableTextField(form.elements["pskValue"+wlan_idx]);
}


function enableWEP(form)
{
  enableTextField(form.elements["format"+wlan_idx]);
  enableTextField(form.elements["wepKey"+wlan_idx]);
}

function enableWPA(form)
{
  enableTextField(form.elements["pskFormat"+wlan_idx]);
  enableTextField(form.elements["pskValue"+wlan_idx]);
}

function updateEncryptState(form)
{
  if (form.elements["encrypt"+wlan_idx].selectedIndex == 0) {
  	disableWEP(form);
	disableWPA(form);
  }
  if (form.elements["encrypt"+wlan_idx].selectedIndex == 1 || form.elements["encrypt"+wlan_idx].selectedIndex == 2) {
	setWepKeyLen(document.formWdsEncrypt);
 	enableWEP(form);
	disableWPA(form);
  }
  if (form.elements["encrypt"+wlan_idx].selectedIndex == 3 || form.elements["encrypt"+wlan_idx].selectedIndex == 4) {
 	disableWEP(form);
	enableWPA(form);
  }
}

function saveChangesWep(form)
{
  var keyLen;
  if (form.elements["encrypt"+wlan_idx].selectedIndex == 1) {
  	if ( form.elements["format"+wlan_idx].selectedIndex == 0)
		keyLen = 5;
	else
		keyLen = 10;
  }
  else {
  	if ( form.elements["format"+wlan_idx].selectedIndex == 0)
		keyLen = 13;
	else
		keyLen = 26;
  }
  if (validateKey_wep(form, -1,form.elements["wepKey"+wlan_idx].value, keyLen, wlan_idx)==0) {
	form.elements["wepKey"+wlan_idx].focus();
	return false;
  }
  return true;
}

function saveChanges(form)
{
  if (form.elements["encrypt"+wlan_idx].selectedIndex == 0)
  	return true;
  else if (form.elements["encrypt"+wlan_idx].selectedIndex == 1 || form.elements["encrypt"+wlan_idx].selectedIndex == 2)
 	return saveChangesWep(form, wlan_idx);
  else
  	return check_wpa_psk(form,wlan_idx );
}

</SCRIPT>
</head>
<body>
<font class="texto_titulo">Configura&ccedil;&atilde;o de Seguran&ccedil;a WDS</font> 
<% if (getIndex("wlan_num")>1) write("-wlan"+(getIndex("wlan_idx")+1));
%><br>
Esta p&aacute;gina permite configurar a seguran&ccedil;a wireless para WDS. Quando<br>
habilitado, voc&ecirc; deve certificar-se que cada dispositivo de WDS adotou o<br>
mesmo algoritmo e chave de criptografia. 
<br>
<br>
<font class="texto_aviso"><% getInfo("applyInfo"); %></font><br>
<br>
<hr size=1 noshade align=top>
<form action=/goform/formWdsEncrypt method=POST name="formWdsEncrypt">
<table border=0 width="500" cellspacing=4>
  <tr>
      <td width="30%"><strong>Criptografia:</strong></td>
      <td width="70%">
      	<select size="1" name="encrypt<% write(getIndex("wlan_idx")); %>" onChange="updateEncryptState(document.formWdsEncrypt)">
          <option <% choice = getIndex("wdsEncrypt"); if (choice == 0) write("selected"); %> value="0">None</option>
          <option <% choice = getIndex("wdsEncrypt"); if (choice == 1) write("selected"); %> value="1">WEP 64bits</option>
          <option <% choice = getIndex("wdsEncrypt"); if (choice == 2) write("selected"); %> value="2">WEP 128bits</option>
          <option <% choice = getIndex("wdsEncrypt"); if (choice == 3) write("selected"); %> value="3">WPA (TKIP)</option>
          <option <% choice = getIndex("wdsEncrypt"); if (choice == 4) write("selected"); %> value="4">WPA2 (AES)</option>
      </td>
  </tr>
  <tr>
      <td width="30%"><strong>Formato da Chave WEP:</strong></td>
      <td width="70%"><select size="1" name="format<% write(getIndex("wlan_idx")); %>" ONCHANGE=setWepKeyLen(document.formWdsEncrypt)>
     	<option <% if (getIndex("wdsWepFormat")== 0) write("selected"); %> value=0>ASCII (5 characters)</option>
	<option <% if (getIndex("wdsWepFormat")) write("selected"); %> value=1>Hex (10 characters)</option>
       </select></td>
  </tr>
  <tr>
        <td width="30%"><strong>Chave 
          WEP:</strong></td>
      <td width="70%">
     	<input type="text" name="wepKey<% write(getIndex("wlan_idx")); %>" size="26" maxlength="26">
      </td>
  </tr>
  <tr>
      <td width="30%"><strong>Formato da Chave:</strong></td>
      <td width="70%"><select size="1" name="pskFormat<% write(getIndex("wlan_idx")); %>">
          <option value="0" <% if (getIndex("wdsPskFormat")==0) write("selected");%>>Passphrase</option>
          <option value="1" <% if (getIndex("wdsPskFormat")) write("selected");%>>Hex (64 characters)</option>
      </select></td>
  </tr>
  <tr>
      <td width="30%"><strong>Chave Pré-Compartilhada:</strong></td>
      <td width="70%"><input type="text" name="pskValue<% write(getIndex("wlan_idx")); %>" size="40" maxlength="64" value=<% getInfo("wdsPskValue");%>>
      </td>
  </tr>
  <script>
     	form = document.formWdsEncrypt ;
     updateEncryptState(document.formWdsEncrypt);
	defPskLen[wlan_idx] = form.elements["pskValue"+wlan_idx].value.length;
	defPskFormat[wlan_idx] = form.elements["pskFormat"+wlan_idx].selectedIndex;

  </script>
  <tr>
     <td colspan=2 width="100%"><br>
     <input type="hidden" value="/wlwdsenp.asp" name="submit-url">
     <input type="submit" value=" Salvar " name="save" onClick="return saveChanges(document.formWdsEncrypt)">&nbsp;&nbsp;
     <input type="button" value=" Fechar " name="close" OnClick=window.close()>&nbsp;&nbsp;
     <input type="reset" value="Restaurar" name="reset">
     </td>
  </tr>
</table>
</form>
</body>
</html>
