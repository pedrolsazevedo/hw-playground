<html>
<head>
<meta http-equiv="Content-Type" content="text/html; charset=iso-8859-1">
<title>MAC Filtering</title>
<link rel="stylesheet" href="css/aprouter.css" type="text/css">
<script type="text/javascript" src="common.js"> </script>
<script>
function addClick()
{
  if (!document.formFilterAdd.enabled.checked)
  	return true;

  if (document.formFilterAdd.mac.value=="" && document.formFilterAdd.comment.value=="" )
	return true;

  var str = document.formFilterAdd.mac.value;
  if ( str.length < 12) {
	alert("Input MAC address is not complete. It should be 12 digits in hex.");
	document.formFilterAdd.mac.focus();
	return false;
  }

  for (var i=0; i<str.length; i++) {
    if ( (str.charAt(i) >= '0' && str.charAt(i) <= '9') ||
			(str.charAt(i) >= 'a' && str.charAt(i) <= 'f') ||
			(str.charAt(i) >= 'A' && str.charAt(i) <= 'F') )
			continue;

	alert("Invalid MAC address. It should be in hex number (0-9 or a-f).");
	document.formFilterAdd.mac.focus();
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
	disableButton(document.formFilterDel.deleteSelFilterMac);
	disableButton(document.formFilterDel.deleteAllFilterMac);
}

function updateState()
{
  if (document.formFilterAdd.enabled.checked) {
 	enableTextField(document.formFilterAdd.mac);
	enableTextField(document.formFilterAdd.comment);
  }
  else {
 	disableTextField(document.formFilterAdd.mac);
	disableTextField(document.formFilterAdd.comment);
  }
}

</script>
</head>

<body>
<font class="texto_titulo">Filtro de Endere&ccedil;o MAC</font><br>
Esta tabela &eacute; usada para restringir tipos de pacotes de sua rede local 
para a<br>
Internet atrav&eacute;s do gateway. O uso desses filtros pode &eacute; &uacute;til 
para restringir os<br>
acessos de sua rede local. 
<br>
<br>
<font class="texto_aviso"><% getInfo("applyInfo"); %></font><br>
<br>
<hr size=1 noshade align=top>
<table border=0 width="500" cellspacing=4 cellpadding=0>
  <form action=/goform/formFilter method=POST name="formFilterAdd">
    <tr> 
      <td><input type="checkbox" name="enabled" value="ON" <% if (getIndex("macFilterEnabled")) write("checked");
   	%> ONCLICK=updateState()>
        &nbsp;&nbsp;<strong>Ativar 
        Filtro de MAC</strong></td>
    </tr>
    <tr> 
      <td> <table width="100%" border="0">
          <tr> 
            <td><strong>Endere&ccedil;o 
              MAC</strong></td>
            <td><strong>Coment&aacute;rio</strong></td>
          </tr>
          <tr> 
            <td><input type="text" name="mac" size="15" maxlength="12">
              </td>
            <td>
              <input type="text" name="comment" size="16" maxlength="20">
              </td>
          </tr>
        </table>
        <input type="submit" value=" Salvar " name="addFilterMac" onClick="return addClick()">
          &nbsp;&nbsp; 
          <input type="reset" value="Restaurar" name="reset">
          <input type="hidden" value="/macfilter.asp" name="submit-url">
        </td>
  </form>
</table>
<form action=/goform/formFilter method=POST name="formFilterDel">
  <table border="0" width=500>
  <tr><strong>Tabela de Filtros Ativos:</strong></tr>
  <% macFilterList(); %>
  </table>
  <br>
  <input type="submit" value="Apagar Selecionado" name="deleteSelFilterMac" onClick="return deleteClick()">&nbsp;&nbsp;
  <input type="submit" value="Apagar Todos" name="deleteAllFilterMac" onClick="return deleteAllClick()">&nbsp;&nbsp;&nbsp;
  <input type="reset" value="Restaurar" name="reset">
  <input type="hidden" value="/macfilter.asp" name="submit-url">
 <script>
   	<% entryNum = getIndex("macFilterNum");
   	  if ( entryNum == 0 ) {
      	  	write( "disableDelButton();" );
       	  } %>
 </script>
</form>
</body>
</html>
