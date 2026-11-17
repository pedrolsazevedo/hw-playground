<html>
<head>
<meta http-equiv="Content-Type" content="text/html; charset=iso-8859-1">
<link rel="stylesheet" href="css/aprouter.css" type="text/css">
<title>CBU</title>
<script>
function skip () { this.blur(); }
function disableTextField (field) {
  if (document.all || document.getElementById)
    field.disabled = true;
  else {
    field.oldOnFocus = field.onfocus;
    field.onfocus = skip;
  }
}

function enableTextField (field) {
  if (document.all || document.getElementById)
    field.disabled = false;
  else {
    field.onfocus = field.oldOnFocus;
  }
}
function validateKey(str)
{
   for (var i=0; i<str.length; i++) {
    if ( (str.charAt(i) >= '0' && str.charAt(i) <= '9') ||
    		(str.charAt(i) == '.' ) )
			continue;
	return 0;
  }
  return 1;
}

function getDigit(str, num)
{
  i=1;
  if ( num != 1 ) {
  	while (i!=num && str.length!=0) {
		if ( str.charAt(0) == '.' ) {
			i++;
		}
		str = str.substring(1);
  	}
  	if ( i!=num )
  		return -1;
  }
  for (i=0; i<str.length; i++) {
  	if ( str.charAt(i) == '.' ) {
		str = str.substring(0, i);
		break;
	}
  }
  if ( str.length == 0)
  	return -1;
  d = parseInt(str, 10);
  return d;
}

function checkDigitRange(str, num, min, max)
{
  d = getDigit(str,num);
  if ( d > max || d < min )
      	return false;
  return true;
}


function addClick()
{
  if (!document.formCBUAdd.enabled.checked)
  	return true;
	
  if (document.formCBUAdd.ip.value=="" && document.formCBUAdd.rateLan.value=="" &&
	document.formCBUAdd.rateWan.value=="" && document.formCBUAdd.comment.value=="" )
	return true;

  if (document.formCBUAdd.ip.value=="") {
	alert("IP inválido.");
	document.formCBUAdd.ip.focus();
	return false;
  }
  if ( !checkDigitRange(document.formCBUAdd.ip.value,1,0,255) ) {
      	alert('IP inválido.');
	document.formCBUAdd.ip.focus();
	return false;
  }
  if ( !checkDigitRange(document.formCBUAdd.ip.value,2,0,255) ) {
      	alert('IP inválido.');
	document.formCBUAdd.ip.focus();
	return false;
  }
  if ( !checkDigitRange(document.formCBUAdd.ip.value,3,0,255) ) {
      	alert('IP inválido.');
	document.formCBUAdd.ip.focus();
	return false;
  }
  if ( !checkDigitRange(document.formCBUAdd.ip.value,4,0,254) ) {
      	alert('IP inválido.');
	document.formCBUAdd.ip.focus();
	return false;
  }

  if (document.formCBUAdd.rateLan.value=="") {
	alert("Rate na ETH não poder ser vazio.");
	document.formCBUAdd.rateLan.focus();
	return false;
  }
  if ( validateKey( document.formCBUAdd.rateLan.value ) < 0 ) {
	alert("Rate inválido. Deve ser positivo e menor que 56320");
	document.formCBUAdd.rateLan.focus();
	return false;
  }
  d1 = getDigit(document.formCBUAdd.rateLan.value, 1);
  if (d1 > 56320 || d1 < 0) {
	alert("Rate inválido. Deve ser positivo e menor que 56320");
	document.formCBUAdd.rateLan.focus();
	return false;
  }
  if (document.formCBUAdd.rateWan.value!="") {
  	if ( validateKey( document.formCBUAdd.rateWan.value ) < 0 ) {
		alert("Rate inválido. Deve ser menor que 56320");
		document.formCBUAdd.rateWan.focus();
		return false;
  	}
	d2 = getDigit(document.formCBUAdd.rateWan.value, 1);
 	if (d2 > 56320 || d2 < 0) {
		alert("Rate inválid. Deve ser menor que 56320");
		document.formCBUAdd.rateWan.focus();
		return false;
  	}
   }
   return true;
}

function addClickMac()
{
  if (!document.formCBUAddMac.enabled.checked)
  	return true;
	
  if (document.formCBUAddMac.mac.value=="" && document.formCBUAddMac.rateLan.value=="" &&
	document.formCBUAddMac.rateWan.value=="" && document.formCBUAddMac.comment.value=="" )
	return true;

  if (document.formCBUAddMac.mac.value=="") {
	alert("Mac inválido.");
	document.formCBUAddMac.mac.focus();
	return false;
  }
   var str = document.formCBUAddMac.mac.value;
   if ( str.length < 12) {
	alert("MAC não completo.");
	document.formCBUAddMac.mac.focus();
	return false;
   }

   for (var i=0; i<str.length; i++) {
     if ( (str.charAt(i) >= '0' && str.charAt(i) <= '9') ||
			(str.charAt(i) >= 'a' && str.charAt(i) <= 'f') ||
			(str.charAt(i) >= 'A' && str.charAt(i) <= 'F') )
			continue;
	alert("MAC inválido.");
	document.formCBUAddMac.mac.focus();
	return false;
   }
  if (document.formCBUAddMac.rateLan.value=="") {
	alert("Rate na ETH não poder ser vazio.");
	document.formCBUAddMac.rateLan.focus();
	return false;
  }
  if ( validateKey( document.formCBUAddMac.rateLan.value ) < 0 ) {
	alert("Rate inválido. Deve ser menor que 56320");
	document.formCBUAddMac.rateLan.focus();
	return false;
  }
  d1 = getDigit(document.formCBUAddMac.rateLan.value, 1);
  if (d1 > 56320 || d1 < 0) {
	alert("Rate inválido. Deve ser menor que 56320");
	document.formCBUAddMac.rateLan.focus();
	return false;
  }
  if (document.formCBUAddMac.rateWan.value!="") {
  	if ( validateKey( document.formCBUAddMac.rateWan.value ) < 0 ) {
		alert("Rate inválido. Deve ser menor que 56320");
		document.formCBUAddMac.rateWan.focus();
		return false;
  	}
	d2 = getDigit(document.formCBUAddMac.rateWan.value, 1);
 	if (d2 > 56320 || d2 < 0) {
		alert("Rate inválido. Deve ser menor que 56320");
		document.formCBUAddMac.rateWan.focus();
		return false;
  	}
   }
   return true;
}
function addClickGrupo()
{
  if (!document.formGRUPOAdd.enabled.checked)
  	return true;
	
  if (document.formGRUPOAdd.numero.value=="" && document.formGRUPOAdd.rateLan.value=="" &&
	document.formGRUPOAdd.rateWan.value=="" && document.formGRUPOAdd.comment.value=="" )
	return true;

  if (document.formGRUPOAdd.numero.value=="") {
	alert("ID do Grupo inválido.");
	document.formGRUPOAdd.numero.focus();
	return false;
  }
  if (document.formGRUPOAdd.rateLan.value=="") {
	alert("Rate na ETH não poder ser vazio.");
	document.formGRUPOAdd.rateLan.focus();
	return false;
  }
  if ( validateKey( document.formGRUPOAdd.rateLan.value ) == 0 ) {
	alert("Rate inválido. Deve ser maior que 0 e menor que 56320");
	document.formGRUPOAdd.rateLan.focus();
	return false;
  }
  d1 = getDigit(document.formGRUPOAdd.rateLan.value, 1);
  if (d1 > 56320 || d1 < 1) {
	alert("Rate inválido. Deve ser maior que 0 e menor que 56320");
	document.formGRUPOAdd.rateLan.focus();
	return false;
  }
  if (document.formGRUPOAdd.rateWan.value!="") {
  	if ( validateKey( document.formGRUPOAdd.rateWan.value ) == 0 ) {
		alert("Rate inválido. Deve ser maior que 0 e menor que 56320");
		document.formGRUPOAdd.rateWan.focus();
		return false;
  	}
	d2 = getDigit(document.formGRUPOAdd.rateWan.value, 1);
 	if (d2 > 56320 || d2 < 1) {
		alert("Rate inválido. Deve ser maior que 0 e menor que 56320");
		document.formGRUPOAdd.rateWan.focus();
		return false;
  	}
   }
   return true;
}
function deleteClick()
{
  if ( !confirm('Você quer realmente apagar ?') ) {
	return false;
  }
  else
	return true;
}

function deleteAllClick()
{
   if ( !confirm('Apagar tudo ?') ) {
	return false;
  }
  else
	return true;
}


function verifyBrowser() {
	var ms = navigator.appVersion.indexOf("MSIE");
	ie4 = (ms>0) && (parseInt(navigator.appVersion.substring(ms+5, ms+6)) >= 4);
	var ns = navigator.appName.indexOf("Netscape");
	ns= (ns>=0) && (parseInt(navigator.appVersion.substring(0,1))>=4);
	if (ie4)
		return "ie4";
	else
		if(ns)
			return "ns";
		else
			return false;
}

function disableButton (button) {
  if (document.all || document.getElementById)
    button.disabled = true;
  else if (button) {
    button.oldOnClick = button.onclick;
    button.onclick = null;
    button.oldValue = button.value;
    button.value = 'DISABLED';
  }
}

function disableDelButton()
{
  if (verifyBrowser() != "ns") {
	disableButton(document.formCBUDel.deleteSelCBU);
	disableButton(document.formCBUDel.deleteAllCBU);
  }
}
function disableDelButtonGrupo()
{
  if (verifyBrowser() != "ns") {
	disableButton(document.formGRUPODel.deleteSelGRUPO);
	disableButton(document.formGRUPODel.deleteAllGRUPO);
  }
}

function disableDelButtonMac()
{
  if (verifyBrowser() != "ns") {
	disableButton(document.formCBUDelMac.deleteSelCBUMac);
	disableButton(document.formCBUDelMac.deleteAllCBUMac);
  }
}
function updateState()
{
  if (document.formCBUAdd.enabled.checked) {
 	enableTextField(document.formCBUAdd.ip);
	enableTextField(document.formCBUAdd.rateLan);
	enableTextField(document.formCBUAdd.rateWan);
	enableTextField(document.formCBUAdd.comment);
  }
  else {
 	disableTextField(document.formCBUAdd.ip);
	disableTextField(document.formCBUAdd.rateLan);
	disableTextField(document.formCBUAdd.rateWan);
	disableTextField(document.formCBUAdd.comment);
  }
}
function updateStateMac()
{
  if (document.formCBUAddMac.enabled.checked) {
 	enableTextField(document.formCBUAddMac.mac);
	enableTextField(document.formCBUAddMac.rateLan);
	enableTextField(document.formCBUAddMac.rateWan);
	enableTextField(document.formCBUAddMac.comment);
  }
  else {
 	disableTextField(document.formCBUAddMac.mac);
	disableTextField(document.formCBUAddMac.rateLan);
	disableTextField(document.formCBUAddMac.rateWan);
	disableTextField(document.formCBUAddMac.comment);
  }
}

function updateStateGrupo()
{
  if (document.formGRUPOAdd.enabled.checked) {
 	enableTextField(document.formGRUPOAdd.numero);
	enableTextField(document.formGRUPOAdd.rateLan);
	enableTextField(document.formGRUPOAdd.rateWan);
	enableTextField(document.formGRUPOAdd.comment);
  }
  else {
 	disableTextField(document.formGRUPOAdd.numero);
	disableTextField(document.formGRUPOAdd.rateLan);
	disableTextField(document.formGRUPOAdd.rateWan);
	disableTextField(document.formGRUPOAdd.comment);
  }
}

</script>
</head>

<body>
<font class="texto_titulo">Controle de banda por Interface/IP/MAC<br></font>
 NOTAS: O controle de banda 
        por Interface tem prioridade sobre o controle por IP.<br>Ou seja, para ativar 
        o controle de banda por IP, o controle de banda por Interface<br>deve estar 
        DESATIVADO.
        <br>
      Quando em modo de opera&ccedil;&atilde;o BRIDGE, a interface eth1 ser&aacute; considerada WAN.<br>
      <br>
Esta ferramenta possibilita 
limitar a banda por Interface, IP e/ou MAC
<br>
<br>
<font class="texto_aviso"><% getInfo("applyInfo"); %></font><br>
<br>
<hr size=1 noshade align=top>
<br>
<form action=/goform/formBandLimit method=POST name="bandlimit">
  <table border="0" cellspacing="4" width="557">
    <tr>
		
      <td width="54%"><strong>Limite de Banda por Interface</strong></td>
		<td width="23%">
        <input type="radio" name="bandenable" value="yes"<% if (getIndex("ifcEnabled")==1) write("checked"); %>>
        <strong>Ativado</strong>&nbsp;&nbsp;</td>
		<td width="23%">
        <input type="radio" name="bandenable" value="no"<% if (getIndex("ifcEnabled")==0) write("checked"); %>>
        <strong>Desativado</strong></td>
	</tr>
    <tr>  
      <td width="54%"><strong>Sa&iacute;da da Interface 
        LAN</strong></td>
      <td width="23%"> 
        <input type="text" name="bandlan" size="20" maxlength="30" value=<% getInfo("rateLan"); %>>
      </td>
      <td width="23%"><strong>kbps</strong></td>
    </tr>
    <tr> 
      <td width="54%"><strong>Sa&iacute;da da Interface 
        WAN</strong></td>
      <td width="23%"> 
        <input type="text" name="bandwan" size="20" maxlength="30" value=<% getInfo("rateWan"); %>>
      </td>
      <td width="23%"><strong>kbps</strong></td>
    </tr>
  </table>
   <input type="hidden" value="/bandlimit.asp" name="submit-url">
  <input type="submit" value="Salvar" name="save">&nbsp;&nbsp;
  <input type="reset" value="  Limpar  " name="reset">
</form>
<hr size=1 noshade align=top>
<form action=/goform/formGRUPO method=POST name="formGRUPOAdd">
  <table border=0 width="654" cellspacing=4 cellpadding=0>
       <tr> 
        <td colspan="4" > 
          <input type="checkbox" name="enabled" value="yes" <% if (getIndex("grupoEnabled")) write("checked");
   	%> ONCLICK=updateStateGrupo()>
        &nbsp;&nbsp;<strong>Ativar Grupos de QoS</strong><br>
        </b></font></td>
      </tr>
      <tr> 
        
      <td width="25%"><strong>ID do Grupo</strong></td>
      <td width="25%"><strong>Sa&iacute;da LAN</strong></td>
		
      <td width="25%"><strong>Sa&iacute;da WAN</strong></td>
      <td width="25%"><strong>Comentário</strong></td> 
      </tr>
      <tr> 
		<td width="25%"><input name="numero" type="text" id="numero" size="3" maxlength="2"></td>
        <td width="25%"><input type="text" name="rateLan" size="5">
          <strong>kbps</strong></td>
        <td width="25%"><input type="text" name="rateWan" size="5">
          <strong>kbps</strong></td>
        <td width="25%"><input type="text" name="comment" size="20" maxlength="20"></td>
      </tr>
      <tr> 
        <td colspan="4"><input type="submit" value="Salvar" name="addGRUPO" onClick="return addClickGrupo()">
		<input type="reset" value="Limpar" name="reset"><input type="hidden" value="/bandlimit.asp" name="submit-url">
		</td>
      </tr>
      <font face="Arial, Helvetica, sans-serif"> 
      <script> updateStateGrupo(); </script>
      </font> 
  </table>
</form>
<form action=/goform/formGRUPO method=POST name="formGRUPODel">
    <table border=0 width=654>
      <tr><font size=2 face="Arial, Helvetica, sans-serif"><b>Tabela de Grupo
        atual:</b></font></tr>
      <% grupoList(); %>
    </table>

 <br><input type="submit" value="Apagar selecionado" name="deleteSelGRUPO" onClick="return deleteClick()">&nbsp;&nbsp;
     <input type="submit" value="Apagar tudo" name="deleteAllGRUPO" onClick="return deleteAllClick()">&nbsp;&nbsp;&nbsp;
     <input type="reset" value="Limpar" name="reset">
 <script>
   	<% entryNum = getIndex("grupoNum");
   	  if ( entryNum == 0 ) {
      	  	write( "disableDelButtonGrupo();" );
       	  } %>
 </script>
     <input type="hidden" value="/bandlimit.asp" name="submit-url">
</td></tr></table></form> 
<hr size=1 noshade align=top>
<form action=/goform/formCBU method=POST name="formCBUAdd">
  <table border=0 width="654" cellspacing=4 cellpadding=0>
       <tr> 
        <td colspan="5" > 
          <input type="checkbox" name="enabled" value="yes" <% if (getIndex("cbuEnabled")) write("checked");
   	%> ONCLICK=updateState()>
        &nbsp;&nbsp;<strong>Ativar Limite de Banda por IP</strong></td>
      </tr>
      <tr> 
        <td colspan="5" > 
          <input type="checkbox" name="fwenabled" value="yes" <% if (getIndex("cbuFirewall")) write("checked");
   	%>>
        &nbsp;&nbsp;<strong>Ativar Firewall (Somente IP ou MAC cadastrado na tabela 
        de controle de banda ser&aacute; liberado)</strong></td>
      </tr>
      <tr>
        <td width="20%"><b>ID do Grupo*</b></td> 
        <td width="20%"><b>IP</b></td>
        <td width="20%"><b>Sa&iacute;da 
          LAN**</b></td>
		
      <td width="20%"><b>Sa&iacute;da 
        WAN**</b></td> 
		<td width="20%"><b>Comentário</b></td> 
      </tr>
      <tr>
        <td width="20%"><input name="numero" type="text" id="numero" size="3" maxlength="2"></td> 
		<td width="20%"><input type="text" name="ip" size="16" maxlength="15"></td>
        <td width="20%"><input type="text" name="rateLan" size="5">
          <strong>kbps</strong></td>
        <td width="20%"><input type="text" name="rateWan" size="5">
          <strong>kbps</strong></td>
        <td width="20%"><input type="text" name="comment" size="20" maxlength="20"></td>
      </tr>
      <tr> 
        <td colspan="5">
		  <input type="submit" value="Salvar" name="addCBU" onClick="return addClick()">
		  <input type="reset" value="Limpar" name="reset">
		  <input type="hidden" value="/bandlimit.asp" name="submit-url">
		    <br>
        <em>*Coloque 0 para n&atilde;o pertencer a nenhum grupo acima configurado<br>
        **Quando em um grupo, &eacute; considerado o rate m&iacute;nimo para o cliente. Coloque 0 para uma igual divis&atilde;o entre os clientes</em></td>
      </tr>
       <script> updateState(); </script>
      
   
  </table>
</form>
  <form action=/goform/formCBU method=POST name="formCBUDel">
    <table border=0 width=654>
      <tr><b>Tabela CBU 
        atual:</b></tr>
      <% cbuList(); %>
    </table>

 <br><input type="submit" value="Apagar selecionado" name="deleteSelCBU" onClick="return deleteClick()">&nbsp;&nbsp;
     <input type="submit" value="Apagar tudo" name="deleteAllCBU" onClick="return deleteAllClick()">&nbsp;&nbsp;&nbsp;
     <input type="reset" value="Limpar" name="reset">
 <script>
   	<% entryNum = getIndex("cbuNum");
   	  if ( entryNum == 0 ) {
      	  	write( "disableDelButton();" );
       	  } %>
 </script>
     <input type="hidden" value="/bandlimit.asp" name="submit-url">

</td></tr></table></form>
<hr size=1 noshade align=top>
<form action=/goform/formCBUMac method=POST name="formCBUAddMac">
<table border=0 width="654" cellspacing=4 cellpadding=0>
   <tr>
      <td colspan="5" ><b>
        <input type="checkbox" name="enabled" value="yes" <% if (getIndex("cbuMacEnabled")) write("checked");
   	%> ONCLICK=updateStateMac()>
&nbsp;&nbsp;Ativar Limite de Banda por MAC</b>
      </td>
    </tr>
    <tr>
      <td width="20%"><b>ID do Grupo*</b></td>
      <td width="20%">
        <p><b>MAC</b></td>
      <td width="20%"><b>Sa&iacute;da LAN**</b></td>
      <td width="20%"><b>Sa&iacute;da WAN**</b> </td>
      <td width="20%"><b>Coment&aacute;rio</b></td>
    </tr>
    <tr>
      <td width="20%"><input name="numero" type="text" id="numero" size="3" maxlength="2"></td>
      <td width="20%"><input name="mac" type="text" id="mac" size="12" maxlength="12"></td>
      <td width="20%"><input name="rateLan" type="text" id="rateLan" size="5">
          <strong>kbps</strong></td>
      <td width="20%"><input name="rateWan" type="text" id="rateWan" size="5">
          <strong>kbps</strong></td>
      <td width="20%"><input name="comment" type="text" id="comment" size="20" maxlength="20"></td>
    </tr>
    <tr>
      <td colspan="5"><input name="addCBUMac" type="submit" id="addCBUMac" onClick="return addClickMac()" value="Salvar">
          <input name="reset" type="reset" id="reset" value="Limpar">
          <input name="submit-url" type="hidden" id="submit-url" value="/bandlimit.asp">
			<br>
		    <em>*Coloque 0 para n&atilde;o pertencer a nenhum grupo acima configurado<br>
**Quando em um grupo, &eacute; considerado o rate m&iacute;nimo para o cliente. Coloque 0 para uma igual divis&atilde;o entre os clientes</em></td>
    </tr>
    
    <script> updateStateMac(); </script>
    
</table>
</form>
<form action=/goform/formCBUMac method=POST name="formCBUDelMac">
    <table border=0 width=654>
      <tr><b>Tabela CBU 
        atual:</b></tr>
      <% cbuMacList(); %>
    </table>

 <br><input type="submit" value="Apagar selecionado" name="deleteSelCBUMac" onClick="return deleteClick()">&nbsp;&nbsp;
     <input type="submit" value="Apagar tudo" name="deleteAllCBUMac" onClick="return deleteAllClick()">&nbsp;&nbsp;&nbsp;
     <input type="reset" value="Limpar" name="reset">
 <script>
   	<% entryNum = getIndex("cbuMacNum");
   	  if ( entryNum == 0 ) {
      	  	write( "disableDelButtonMac();" );
       	  } %>
 </script>
     <input type="hidden" value="/bandlimit.asp" name="submit-url">
</form></body>
</html>

