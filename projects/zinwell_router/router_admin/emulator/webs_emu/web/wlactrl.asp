<html>
<head>
<meta http-equiv="Content-Type" content="text/html; charset=iso-8859-1">
<title>Wireless Access Control</title>
<link rel="stylesheet" href="css/aprouter.css" type="text/css">
<script type="text/javascript" src="common.js"> </script>
<script>
function addClick()
{
  var str = document.formWlAcAdd.mac.value;

  if (document.formWlAcAdd.wlanAcEnabled.selectedIndex == 0)
	return true;

  if ( str.length == 0)
  	return true;

  if ( str.length < 12) {
	alert("Input MAC address is not complete. It should be 12 digits in hex.");
	document.formWlAcAdd.mac.focus();
	return false;
  }

  for (var i=0; i<str.length; i++) {
    if ( (str.charAt(i) >= '0' && str.charAt(i) <= '9') ||
			(str.charAt(i) >= 'a' && str.charAt(i) <= 'f') ||
			(str.charAt(i) >= 'A' && str.charAt(i) <= 'F') )
			continue;

	alert("Invalid MAC address. It should be in hex number (0-9 or a-f).");
	document.formWlAcAdd.mac.focus();
	return false;
  }
  return true;
}


function deleteClick()
{
  acl_num = <% write(getIndex("wlanAcNum")); %> ;
  delNum = 0 ;
  for(i=1 ; i <= acl_num ; i++){
  	if(document.formWlAcDel.elements["select"+i].checked)
  		delNum ++ ;
  }
  if(document.formWlAcAdd.wlanAcEnabled.selectedIndex==1 && delNum==acl_num){
		if ( !confirm('Delete the all entries will cause all client cannot connect to AP.  Sure?') )
			return false;
   }
  else if ( !confirm('Do you really want to delete the selected entry?') ) {
	return false;
  }
  else
	return true;
}

function deleteAllClick()
{
   if(document.formWlAcAdd.wlanAcEnabled.selectedIndex==1){
		if ( !confirm('Delete the all entries will cause all client cannot connect to AP.  Sure?') )
			return false;
   }else if ( !confirm('Do you really want to delete the all entries?') ) {
	return false;
  }
  else
	return true;
}
function disableDelButton()
{
	disableButton(document.formWlAcDel.deleteSelFilterMac);
	disableButton(document.formWlAcDel.deleteAllFilterMac);
}

function enableAc()
{
  enableTextField(document.formWlAcAdd.mac);
  enableTextField(document.formWlAcAdd.comment);
}

function disableAc()
{
  disableTextField(document.formWlAcAdd.mac);
  disableTextField(document.formWlAcAdd.comment);
}

function updateState()
{
  wlanDisabled = <% write(getIndex("wlanDisabled")); %> ;
  wlanMode = <% write(getIndex("wlanMode")); %>;
  
  if(wlanDisabled || wlanMode == 1 || wlanMode ==2){
	disableDelButton();
	disableButton(document.formWlAcDel.reset);
	disableButton(document.formWlAcAdd.reset);
	disableButton(document.formWlAcAdd.addFilterMac);
  	disableTextField(document.formWlAcAdd.wlanAcEnabled);
  	disableAc();
  } 
  else{
  if (document.formWlAcAdd.wlanAcEnabled.selectedIndex)
 	enableAc();
  else
  	disableAc();
  }

}

</script>
</head>
<body>
<font class="texto_titulo">Controle de Acesso Wireless</font> 
<% if (getIndex("wlan_num") > 1) write("-wlan"+(getIndex("wlan_idx")+1)); %><br>
Habilitando o controle de acesso wireless, apenas os clientes com MAC<br>
cadastrados na lista de controle de acesso poder&atilde;o conectar-se ao AP. 
<br>
<br>
<font class="texto_aviso"><% getInfo("applyInfo"); %></font><br>
<br>
<hr size=1 noshade align=top>
<table border=0 width="500" cellspacing=4 cellpadding=0>
<form action=/goform/formWlAc method=POST name="formWlAcAdd">
<!--
<tr><font size=2><b>
   <input type="checkbox" name="wlanAcEnabled" value="ON" <% if (getIndex("wlanAcEnabled")) write("checked");
   %> onclick="updateState()">&nbsp;&nbsp;Enable Wireless Access Control</b>
</tr>
-->
<tr> <td><strong>
   	Modo do Controle de Acesso Wireless: &nbsp;&nbsp;&nbsp;&nbsp;
	<select size="1" name="wlanAcEnabled" onclick="updateState()">
          <option value="0" >Desativado</option>
          <option value="1" selected >Permitir Listados</option>
          <option value="2" >Bloquear Listados</option>
        </select></strong></td>
	<script>
	document.formWlAcAdd.wlanAcEnabled.selectedIndex = <% write(getIndex("wlanAcEnabled")); %> ;
	</script>
</tr>
<tr>
        <td><strong>Endere&ccedil;o 
            MAC:</strong> 
            <input type="text" name="mac" size="15" maxlength="12">
            &nbsp;&nbsp; <strong>Coment&aacute;rio:</strong>
            <input type="text" name="comment" size="16" maxlength="20"><br>    
     <input type="submit" value=" Salvar " name="addFilterMac" onClick="return addClick()">&nbsp;&nbsp;
        <input type="reset" value="Restaurar" name="reset">&nbsp;&nbsp;&nbsp;
        <input type="hidden" value="/wlactrl.asp" name="submit-url">
     </form>
</table>
<form action=/goform/formWlAc method=POST name="formWlAcDel">
  <table border="0" width=440>
  <tr><td><strong>Lista do Controle de Acesso:</strong></td></tr>
  <% wlAcList(); %>
  </table>
  <input type="submit" value="Deletar Selecionados" name="deleteSelFilterMac" onClick="return deleteClick()">&nbsp;&nbsp;
  <input type="submit" value=" Deletar Todos " name="deleteAllFilterMac" onClick="return deleteAllClick()">&nbsp;&nbsp;&nbsp;
  <input type="reset" value="  Restaurar  " name="reset">
  <input type="hidden" value="/wlactrl.asp" name="submit-url">
 <script>
   	<% entryNum = getIndex("wlanAcNum");
   	  if ( entryNum == 0 ) {
      	  	write( "disableDelButton();" );
       	  } %>
	updateState();
 </script>
</form>
</body>
</html>