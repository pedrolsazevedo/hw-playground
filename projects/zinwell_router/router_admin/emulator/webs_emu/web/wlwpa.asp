<html>
<head>
<meta http-equiv="Content-Type" content="text/html; charset=iso-8859-1">
<title>Configura&ccedil;&atilde;o de Seguran&ccedil;a Wireless</title>
<link rel="stylesheet" href="css/aprouter.css" type="text/css">
<script type="text/javascript" src="common.js"> </script>
<style>
.on {display:on}
.off {display:none}
</style>
<script>
var defPskLen=new Array()
var defPskFormat=new Array();
var wlan_idx= <% write(getIndex("wlan_idx")); %> ;

function check_radius_state()
{
  form = document.formEncrypt ;
  method = form.elements["method"+wlan_idx];
  use1x = form.elements["use1x"+wlan_idx];
  wpaAuth = form.elements["wpaAuth"+wlan_idx];
  if ((method.selectedIndex!=2 && use1x.checked) ||
	(method.selectedIndex>=2 && wpaAuth[0].checked)) {
	enableTextField(form.elements["radiusPort"+wlan_idx]);
  	enableTextField(form.elements["radiusIP"+wlan_idx]);
  	enableTextField(form.elements["radiusPass"+wlan_idx]);
  }
  else {
  	disableTextField(form.elements["radiusPort"+wlan_idx]);
  	disableTextField(form.elements["radiusIP"+wlan_idx]);
  	disableTextField(form.elements["radiusPass"+wlan_idx]);
  }
}

function check_wepbutton_state()
{
  form = document.formEncrypt ;
  method = form.elements["method"+wlan_idx];
  use1x = form.elements["use1x"+wlan_idx];
  if (method.selectedIndex==1 && !use1x.checked)
	enableButton(form.elements["wepKey"+wlan_idx]);
  else
	disableButton(form.elements["wepKey"+wlan_idx]);
}

function check_nonWpaSupp_state()
{
  check_radius_state();
  check_wepbutton_state();
  check_wepKeyLen_state();
}

function check_wepKeyLen_state()
{
  form = document.formEncrypt ;
  method = form.elements["method"+wlan_idx];
  use1x = form.elements["use1x"+wlan_idx];
  if ((method.selectedIndex==1 && use1x.checked) )
  	enableRadioGroup(form.elements["wepKeyLen"+wlan_idx]);
  else
  	disableRadioGroup(form.elements["wepKeyLen"+wlan_idx]);
}

function disable_wpa()
{
  form = document.formEncrypt ;
  enableCheckBox(form.elements["use1x"+wlan_idx]);
  disableRadioGroup(form.elements["wpaAuth"+wlan_idx]);
  //disableRadioGroup(document.formEncrypt.ciphersuite);

  disableTextField(form.elements["pskFormat"+wlan_idx]);
  disableTextField(form.elements["pskValue"+wlan_idx]);

  check_nonWpaSupp_state();
}

function enable_wpa()
{
  
  form = document.formEncrypt ;
  wpaAuth = form.elements["wpaAuth"+wlan_idx]; 
  disableCheckBox(form.elements["use1x"+wlan_idx]);
  enableRadioGroup(wpaAuth);
 //enableRadioGroup(document.formEncrypt.ciphersuite);
  if (wpaAuth[1].checked) {
	enableTextField(form.elements["pskFormat"+wlan_idx]);
	enableTextField(form.elements["pskValue"+wlan_idx]);
  }
  else {
	disableTextField(form.elements["pskFormat"+wlan_idx]);
	disableTextField(form.elements["pskValue"+wlan_idx]);
  }
  check_nonWpaSupp_state();
}

function disable_all()
{
  form = document.formEncrypt ;
  disableTextField(form.elements["method"+wlan_idx]);
  disableCheckBox(form.elements["use1x"+wlan_idx]);
  disableRadioGroup(form.elements["wpaAuth"+wlan_idx]);
//  disableCheckBox(document.formEncrypt.tkip);
//  disableCheckBox(document.formEncrypt.aes);
//  disableRadioGroup(document.formEncrypt.ciphersuite);
  disableTextField(form.elements["pskFormat"+wlan_idx]);
  disableTextField(form.elements["pskValue"+wlan_idx]);
  disableTextField(form.elements["radiusPort"+wlan_idx]);
  disableTextField(form.elements["radiusIP"+wlan_idx]);
  disableTextField(form.elements["radiusPass"+wlan_idx]);
  disableButton(form.elements["wepKey"+wlan_idx]);
  disableRadioGroup(form.elements["wepKeyLen"+wlan_idx]);
  disableCheckBox(form.elements["preAuth"+wlan_idx]);  
  disableButton(document.formEncrypt.save);
  disableButton(document.formEncrypt.reset);  
}

function checkState(wlan_id)
{

  form = document.formEncrypt ;
  	if (form.elements["method"+wlan_id].selectedIndex>=2)
  		enable_wpa();
  	else
  		disable_wpa();
  	//wpa2 
  	//if(form.method.selectedIndex==2)
	//	form.ciphersuite.value = "tkip" ;  	
  	//else if(form.method.selectedIndex==3)
	//	form.ciphersuite.value = "aes" ;  	
  	//else if (form.method.selectedIndex==4) // mixed
	//	form.ciphersuite.value = "mixed" ;  	

  	if(form.elements["method"+wlan_id].selectedIndex >= 3 &&
	   wpaAuth[0].checked)
  		enableCheckBox(form.elements["preAuth"+wlan_id]);
  	else
  		disableCheckBox(form.elements["preAuth"+wlan_id]);
}
function wepKeyClick(url)
{
  form = document.formEncrypt ;
  if (form.elements["method"+wlan_idx].selectedIndex==1)
	openWindow(url, 'SetWEPKey', 620, 420 );
}
</script>

</head>

<body>
<font class="texto_titulo">Configura&ccedil;&atilde;o de Seguran&ccedil;a Wireless</font> 
<% if (getIndex("wlan_num") > 1) write("-wlan"+(getIndex("wlan_idx")+1)); %>
<br>
Esta p&aacute;gina permite configurar a seguran&ccedil;a wireless. Ative WEP ou 
WPA<br>
usando chaves de criptografia para impedir todo o acesso desautorizado<br>
a sua rede wireless. 
<br>
<br>
<font class="texto_aviso"><% getInfo("applyInfo"); %></font><br>
<br>
<hr size=1 noshade align=top>
<form action=/goform/formWlEncrypt method=POST name="formEncrypt">
    <table width="587" border=0 cellpadding=0 cellspacing=4>
        <td><strong>Criptografia:&nbsp;</strong>
          <select size="1" name="method<% write(getIndex("wlan_idx")); %>" onChange="checkState(wlan_idx)">
          <option <% choice = getIndex("encrypt"); if (choice == 0) write("selected"); %> value="0">Nenhuma</option>
          <option <% choice = getIndex("encrypt"); if (choice == 1) write("selected"); %> value="1">WEP</option>
          <option <% choice = getIndex("encrypt"); if (choice == 2) write("selected"); %> value="2">WPA (TKIP)</option>
          <option <% choice = getIndex("encrypt"); if (choice == 4) write("selected"); %> value="4">WPA2(AES)</option>
<script>
	val = <% write(getIndex("wlanMode")); %>; 
	if(val == 0 || val == 3) // AP mode
	  document.write('<option <% choice = getIndex("encrypt"); if (choice == 6) write("selected"); %> value="6">WPA2 Mixed</option>');
</script>	  

        </select></td>
        </select>
		<td width="0%">&nbsp;</td>
      <td width="34%">
          <input type="button" value="Configurar WEP" name="wepKey<% write(getIndex("wlan_idx")); %>" onClick="wepKeyClick('wlwep.asp')">
    </tr>
    <tr>
      <td width="35%" onClick="checkState(wlan_idx)"><input type="checkbox" name="use1x<% write(getIndex("wlan_idx")); %>" value="ON"
        <% if (getIndex("enable1X")&1) write("checked");%> >
          <strong>Autentica&ccedil;&atilde;o 
          802.1x</strong></td>
      <td>
	  <input type="radio" name="wepKeyLen<% write(getIndex("wlan_idx")); %>" value="wep64" <% if ( getIndex("wep") != 2) write("checked"); %>>
          <strong>WEP 64bits<br>
         </strong>
          <input type="radio" name="wepKeyLen<% write(getIndex("wlan_idx")); %>" value="wep128"<% if ( getIndex("wep") == 2) write("checked"); %>>
          <strong>WEP 128bits</strong></td>
    </tr>
    <tr>
        <td width="35%"><strong>Modo 
          da Autentica&ccedil;&atilde;o WPA:</strong></td>
	    <td width="31%"> 
          <input type="radio" name="wpaAuth<% write(getIndex("wlan_idx")); %>" value="eap" onClick="checkState(wlan_idx)" <% if (getIndex("wpaAuth") & 1) write("checked"); %>>
          Enterprise (RADIUS)<br>
          <input type="radio" name="wpaAuth<% write(getIndex("wlan_idx")); %>" value="psk" onClick="checkState(wlan_idx)" <% if (getIndex("wpaAuth") & 2) write("checked"); %>>
          Pessoal (Chave Pre-Shared) 
          </td>
    </tr>
<!--
    <tr>
      <td width="35%"><font size="2"><b>WPA Cipher Suite:</b></font> </td>
       <td width="65%"><font size="2">
	  <input type="radio" name="ciphersuite" value="tkip" <% if ( getIndex("wpaCipher") != 2) write("checked"); %>>TKIP&nbsp;
	  <input type="radio" name="ciphersuite" value="aes"  <% if ( getIndex("wpaCipher") == 2) write("checked"); %>>AES
       </font></td>
    </tr>
-->
    <tr>
        <td width="35%"><strong>Formato 
          da Pre-Shared Key:</strong></td>
      <td width="31%"><select size="1" name="pskFormat<% write(getIndex("wlan_idx")); %>">
          <option value="0" <% if (getIndex("pskFormat")==0) write("selected");%>>Passphrase</option>
          <option value="1" <% if (getIndex("pskFormat")) write("selected");%>>Hex (64 characters)</option>
        </select></td>
    </tr>
    <tr>
        <td width="35%"><strong>Chave 
          Pre-Shared:</strong></td>
      <td width="31%"><input type="text" name="pskValue<% write(getIndex("wlan_idx")); %>" size="32" maxlength="64" value=<% getInfo("pskValue");%>></td>
    </tr>
    <tr>
    	<td width="35%"><input type="checkbox" name="preAuth<% write(getIndex("wlan_idx")); %>" value="ON"
	<% if (getIndex("preAuth")&1) write("checked");%>>
          <strong>Ativar Pre-Autentica&ccedil;&atilde;o</strong></td>
    </tr>
    <tr></tr><tr></tr><tr></tr>
    <tr>
        <td width="35%"><strong>Autentica&ccedil;&atilde;o 
          RADIUS:<strong></td>
        <td width="31%"><strong>Porta</strong>
          <input type="text" name="radiusPort<% write(getIndex("wlan_idx")); %>" size="4" value=<% getInfo("rsPort"); %>>
          &nbsp;<strong> IP </strong>&nbsp;
<input type="text" name="radiusIP<% write(getIndex("wlan_idx")); %>" size="10" value=<% getInfo("rsIp"); %>>
          &nbsp;&nbsp; Senha 
          <input type="password" name="radiusPass<% write(getIndex("wlan_idx")); %>" size="8" maxlength="31" value=<% getInfo("rsPassword"); %>></td>
    </tr>
    <tr><td colspan="2" height="55"><em>
    <script>
    		document.write("Nota: Quando a criptografia WEP estiver selecionada, voc&ecirc; deve configurar a chave WEP.");
    </script>       		
    </em></td>
    </tr>
    <tr>
      <input type="hidden" value="" name="ciphersuite<% write(getIndex("wlan_idx")); %>">
      <input type="hidden" value="/wlwpa.asp" name="submit-url">
      <td colspan="2"><input type="submit" value=" Salvar " name="save" onClick="return saveChanges_wpa(document.formEncrypt, wlan_idx)">&nbsp;
        <input type="reset" value="Restaurar" name="reset"></td>
    </tr>
    <script>  
    	checkState(wlan_idx);
	form = document.formEncrypt ;
        defPskLen[wlan_idx] = form.elements["pskValue"+wlan_idx].value.length;
	defPskFormat[wlan_idx] = form.elements["pskFormat"+wlan_idx].selectedIndex;
    </script>
  </table>
</form>
</body>
</html>
