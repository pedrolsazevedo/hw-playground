<html>
<head>
<meta http-equiv="Content-Type" content="text/html; charset=iso-8859-1">
<title>Configura&ccedil;&atilde;o de Chave WEP</title>
<link rel="stylesheet" href="css/aprouter.css" type="text/css">
<script type="text/javascript" src="common.js"> </script>
<script>
var wlan_idx= <% write(getIndex("wlan_idx")); %> ;

function updateFormat(form, wlan_idx)
{
  format= form.elements["format"+wlan_idx];
  if (form.elements["length"+wlan_idx].selectedIndex == 0) {
	format.options[0].text = 'ASCII (5 characters)';
	format.options[1].text = 'Hex (10 characters)';
  }
  else {
	format.options[0].text = 'ASCII (13 characters)';
	format.options[1].text = 'Hex (26 characters)';
  }
  <% type = getIndex("keyType");
     write("format.options[" + type + "].selected = \'true\';");
  %>
  
   setDefaultKeyValue(form, wlan_idx);
}
</script>
</head>
<body>
<font class="texto_titulo">Configura&ccedil;&atilde;o de Chave WEP Wireless</font> 
<% if (getIndex("wlan_num") > 1) write("-wlan"+(getIndex("wlan_idx")+1)); %>
<br>
Esta p&aacute;gina permite voc&ecirc; configurar o valor da chave WEP. Voc&ecirc; 
pode escolher<br>
o uso de 64-bit ou 128-bit como chave de criptografia, e selecionar ASCII ou o<br>
hex como formato do valor da chave. 
<br>
<br>
<font class="texto_aviso"><% getInfo("applyInfo"); %></font><br>
<br>
<hr size=1 noshade align=top>
<form action=/goform/formWep method=POST name="formWep">
<table border=0 width="540" cellspacing=4>
      <input type="hidden" name="wepEnabled<% write(getIndex("wlan_idx")); %>" value="ON" checked>
  <tr>
        <td width="53%"><strong>Tamanho 
          da Chave:</strong></td>
      <td width="47%">
<select size="1" name="length<% write(getIndex("wlan_idx")); %>" ONCHANGE="lengthClick(document.formWep, wlan_idx)">
      			<option value=1 <% if ( getIndex("wep") != 2) write("selected"); %>>64-bit</option>
			<option value=2 <% if ( getIndex("wep") == 2) write("selected"); %>>128-bit</option>
      </select></td>
  </tr>

  <tr>
        <td width="53%"><strong>Formato 
          da Chave:</strong></td>
      <td width="47%">
<select size="1" name="format<% write(getIndex("wlan_idx")); %>" ONCHANGE="setDefaultKeyValue(document.formWep, wlan_idx)">
     	<option value=1>ASCII</option>
	<option value=2>Hex</option>
       </select></td>
  </tr>

  <tr>
        <td width="53%"><strong>Chave 
          Padr&atilde;o Tx:</strong></td>
      <td width="47%"><select size="1" name="defaultTxKeyId<% write(getIndex("wlan_idx")); %>">
      <option <% choice = getIndex("defaultKeyId"); if (choice == 1) write("selected"); %> value="1">Chave 1</option>
      <option <% choice = getIndex("defaultKeyId"); if (choice == 2) write("selected"); %> value="2">Chave 2</option>
      <option <% choice = getIndex("defaultKeyId"); if (choice == 3) write("selected"); %> value="3">Chave 3</option>
      <option <% choice = getIndex("defaultKeyId"); if (choice == 4) write("selected"); %> value="4">Chave 4</option>
      </select></td>
  </tr>
  <tr>
        <td width="53%"><strong>Chave 
          de criptografia 1:</strong></td>
        <td width="47%"> 
          <input type="text" name="key1<% write(getIndex("wlan_idx")); %>" size="26" maxlength="26">
     </td>
  </tr>
  <tr>
        <td width="53%"><strong>Chave 
          de criptografia 2:</strong></td>
        <td width="47%"> 
          <input type="text" name="key2<% write(getIndex("wlan_idx")); %>" size="26" maxlength="26">
     </td>
  </tr>
  <tr>
        <td width="53%"><strong>Chave 
          de criptografia 3:</strong></td>
        <td width="47%"> 
          <input type="text" name="key3<% write(getIndex("wlan_idx")); %>" size="26" maxlength="26">
     </td>
  </tr>
  <tr>
        <td width="53%"><strong>Chave 
          de criptografia 4:</strong></td>
        <td width="47%"> 
          <input type="text" name="key4<% write(getIndex("wlan_idx")); %>" size="26" maxlength="26">
     </td>
  </tr>

  <tr>
     <td colspan=2><br>
     <input type="hidden" value="/wlwep.asp" name="submit-url">
     <input type="submit" value=" Salvar " name="save" onClick="return saveChanges_wep(document.formWep, wlan_idx)">&nbsp;&nbsp;
     <input type="button" value=" Fechar " name="close" OnClick=window.close()>&nbsp;&nbsp;
     <input type="reset" value="Restaurar" name="reset">
     </td>
  </tr>

<script>
   updateFormat(document.formWep, wlan_idx);
</script>


</table>
</form>
</body>
</html>