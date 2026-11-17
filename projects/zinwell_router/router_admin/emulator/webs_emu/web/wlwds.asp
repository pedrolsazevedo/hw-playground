<html>
<head>
<meta http-equiv="Content-Type" content="text/html; charset=iso-8859-1">
<title>WDS Settings</title>
<link rel="stylesheet" href="css/aprouter.css" type="text/css">
<script type="text/javascript" src="common.js"> </script>
<script>
function addClick()
{
  var str = document.formWlWdsAdd.mac.value;

  if (!document.formWlWdsAdd.wlanWdsEnabled.checked)
	return true;

  if ( str.length == 0)
  	return true;

  if ( str.length < 12) {
	alert("Input MAC address is not complete. It should be 12 digits in hex.");
	document.formWlWdsAdd.mac.focus();
	return false;
  }

  for (var i=0; i<str.length; i++) {
    if ( (str.charAt(i) >= '0' && str.charAt(i) <= '9') ||
			(str.charAt(i) >= 'a' && str.charAt(i) <= 'f') ||
			(str.charAt(i) >= 'A' && str.charAt(i) <= 'F') )
			continue;

	alert("Invalid MAC address. It should be in hex number (0-9 or a-f).");
	document.formWlWdsAdd.mac.focus();
	return false;
  }
  return true;
}


function deleteClick()
{
  if ( !confirm('Do you really want to delete the selected entry?') ) {
	return false;
  }
  else
	return true;
}

function deleteAllClick()
{
   if ( !confirm('Do you really want to delete the all entries?') ) {
	return false;
  }
  else
	return true;
}

function disableDelButton()
{
	disableButton(document.formWlWdsDel.deleteSelWdsMac);
	disableButton(document.formWlWdsDel.deleteAllWdsMac);
}

function enableWds()
{
  enableTextField(document.formWlWdsAdd.mac);
  enableTextField(document.formWlWdsAdd.comment);
  enableButton(document.formWlWdsAdd.showWep);
  enableButton(document.formWlWdsAdd.showAp);
}

function disableWds()
{
  disableTextField(document.formWlWdsAdd.mac);
  disableTextField(document.formWlWdsAdd.comment);
  
  	disableButton(document.formWlWdsAdd.showWep);
  	disableButton(document.formWlWdsAdd.showAp);
}

function updateState()
{
  wlanDisabled = <% write(getIndex("wlanDisabled")); %> ;
  wlanMode = <% write(getIndex("wlanMode")); %>;
  if(wlanDisabled || wlanMode == 0 || wlanMode ==1){
	disableWds();
	disableTextField(document.formWlWdsAdd.wlanWdsEnabled);
	disableButton(document.formWlWdsAdd.reset);
	disableButton(document.formWlWdsAdd.addWdsMac);
	disableButton(document.formWlWdsDel.reset);
	disableWds();
	disableDelButton();

  }else{
  if (document.formWlWdsAdd.wlanWdsEnabled.checked)
 	enableWds();
  else
  	disableWds();
}
}

function showApClick(url)
{
  if (document.formWlWdsAdd.wlanWdsEnabled.checked)
	openWindow(url, 'showWdsStatistics',620,440 );
}

function showWepClick(url)
{
  if (document.formWlWdsAdd.wlanWdsEnabled.checked)
	openWindow(url, 'showWdsWep',620,340 );
}

</script>
</head>
<body>
<font class="texto_titulo">WDS Settings</font> 
<% if (getIndex("wlan_num") > 1) write("-wlan"+(getIndex("wlan_idx")+1)); %> 
<br>
O WDS (Sistema de Distribui&ccedil;&atilde;o Wireless) &eacute; usado para comunicar-se 
com<br>
outros APs, como o Ethernet . Para fazer isto, voc&ecirc; deve adicionar na tabela<br>
deste AP o endere&ccedil;o MAC do AP que voc&ecirc; quer se comunicar e permitir 
ent&atilde;o<br>
o WDS. 
<br>
<br>
<font class="texto_aviso"><% getInfo("applyInfo"); %></font><br>
<br>
<hr size=1 noshade align=top>
<table border=0 width="500" cellspacing=4 cellpadding=0>
<form action=/goform/formWlWds method=POST name="formWlWdsAdd">
<tr>
   <input type="checkbox" name="wlanWdsEnabled" value="ON" <% if (getIndex("wlanWdsEnabled")) write("checked");
   %> onClick="updateState()">&nbsp;&nbsp;<strong>Ativar WDS</strong><tr>

<tr><td><strong>Adicionar AP WDS:<br>
             Endere&ccedil;o MAC</strong> 
            <input type="text" name="mac" size="15" maxlength="12">
            &nbsp;&nbsp; <strong>Coment&aacute;rio</strong>
            <input type="text" name="comment" size="16" maxlength="20">
<input type="submit" value=" Salvar " name="addWdsMac" onClick="return addClick()">&nbsp;&nbsp;
   <input type="reset" value="Restaurar" name="reset">&nbsp;&nbsp;
   <input type="hidden" value="/wlwds.asp" name="submit-url">&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;

   <input type="button" value="Configurar Seguran&ccedil;a" name="showWep" onClick="showWepClick('/wlwdsenp.asp')">&nbsp;&nbsp
   
   <input type="button" value="Exibir Estat&iacute;sticas" name="showAp" onClick="showApClick('/wlwdstbl.asp')">&nbsp;&nbsp
</td></tr>
</form>
</table>

<form action=/goform/formWlWds method=POST name="formWlWdsDel">
  <table border=0 width=440>
  <tr><td><strong>Lista de APs WDS:</strong></td></tr>
  <% wlWdsList(); %>
  </table>
  <br>
  <input type="submit" value="Deletar Selecionados" name="deleteSelWdsMac" onClick="return deleteClick()">&nbsp;&nbsp;
  <input type="submit" value="Deletar Todos" name="deleteAllWdsMac" onClick="return deleteAllClick()">&nbsp;&nbsp;&nbsp;
  <input type="reset" value="  Restaurar  " name="reset">
  <input type="hidden" value="/wlwds.asp" name="submit-url">
 <script>
   	<% entryNum = getIndex("wlanWdsNum");
   	  if ( entryNum == 0 ) {
      	  	write( "disableDelButton();" );
       	  } %>
	updateState();
 </script>
</form>
</body>
</html>
