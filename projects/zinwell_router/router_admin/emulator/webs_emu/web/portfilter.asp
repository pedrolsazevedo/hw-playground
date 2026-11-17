<html>
<head>
<meta http-equiv="Content-Type" content="text/html; charset=iso-8859-1">
<link rel="stylesheet" href="css/aprouter.css" type="text/css">
<title>Port Filtering</title>
<script type="text/javascript" src="common.js"> </script>
<script>
function addClick()
{
  if (!document.formFilterAdd.enabled.checked)
  	return true;

  if (document.formFilterAdd.fromPort.value=="" && document.formFilterAdd.toPort.value==""
  		&& document.formFilterAdd.comment.value=="" )
	return true;

  if (document.formFilterAdd.fromPort.value=="") {
  	alert("You should set a port range for adding in an entry.");
	document.formFilterAdd.fromPort.focus();
	return false;
  }
  if ( validateKey( document.formFilterAdd.fromPort.value ) == 0 ) {
	alert("Invalid port number! It should be the decimal number (0-9).");
	document.formFilterAdd.fromPort.focus();
	return false;
  }
  d1 = getDigit(document.formFilterAdd.fromPort.value, 1);
  if (d1 > 65535 || d1 < 1) {
	alert("Invalid port number! You should set a value between 1-65535.");
	document.formFilterAdd.fromPort.focus();
	return false;
  }
  if (document.formFilterAdd.toPort.value!="") {
  	if ( validateKey( document.formFilterAdd.toPort.value ) == 0 ) {
		alert("Invalid port number! It should be the decimal number (0-9).");
		document.formFilterAdd.toPort.focus();
		return false;
  	}
	d2 = getDigit(document.formFilterAdd.toPort.value, 1);
 	if (d2 > 65535 || d2 < 1) {
		alert("Invalid port number! You should set a value between 1-65535.");
		document.formFilterAdd.toPort.focus();
		return false;
  	}
	if (d1 > d2 ) {
		alert("Invalid port range! 1st port value should be less than 2nd value.");
		document.formFilterAdd.fromPort.focus();
		return false;

	}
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
	disableButton(document.formFilterDel.deleteSelFilterPort);
	disableButton(document.formFilterDel.deleteAllFilterPort);
}

function updateState()
{
  if (document.formFilterAdd.enabled.checked) {
 	enableTextField(document.formFilterAdd.fromPort);
 	enableTextField(document.formFilterAdd.toPort);
	enableTextField(document.formFilterAdd.protocol);
 	enableTextField(document.formFilterAdd.comment);
  }
  else {
 	disableTextField(document.formFilterAdd.fromPort);
 	disableTextField(document.formFilterAdd.toPort);
 	disableTextField(document.formFilterAdd.protocol);
	disableTextField(document.formFilterAdd.comment);
  }
}

</script>
</head>

<body>
<font class="texto_titulo">Filtro de Portas</font><br>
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
<table border=0 width="548" cellspacing=4 cellpadding=0>
  <form action=/goform/formFilter method=POST name="formFilterAdd">
    <tr> 
      <td width="540"> 
        <input type="checkbox" name="enabled" value="ON" <% if (getIndex("portFilterEnabled")) write("checked");
   	%> ONCLICK=updateState()>
        &nbsp;&nbsp; <strong>Ativar 
        Filtro de Portas</strong></td>
    </tr>
    <tr> 
      <td> <table width="100%" border="0">
          <tr> 
            <td width="33%"><strong>Range 
              de Portas</strong></td>
            <td width="30%"><strong>Protocolo</strong></td>
            <td width="37%"><strong>Coment&aacute;rio</strong></td>
          </tr>
          <tr> 
            <td><input type="text" name="fromPort" size="4"> <b>-</b> <input type="text" name="toPort" size="4"> 
              &nbsp;</td>
            <td><select name="protocol">
                <option select value="0">Todos</option>
                <option value="1">TCP</option>
                <option value="2">UDP</option>
              </select></td>
            <td><input type="text" name="comment" size="16" maxlength="20"></td>
          </tr>
        </table>
       <input type="submit" value=" Salvar " name="addFilterPort" onClick="return addClick()">
          &nbsp;&nbsp; 
          <input type="reset" value="Restaurar" name="reset">
          <input type="hidden" value="/portfilter.asp" name="submit-url">
        </p>
        <script> updateState(); </script> </td>
  </form>
</table>

<br>
<form action=/goform/formFilter method=POST name="formFilterDel">
  <table border="0" width=500>
  <tr><strong>Tabela de Filtros Ativos:</strong></tr>
  <% portFilterList(); %>
  </table>
  <input type="submit" value="Apagar Selecionados" name="deleteSelFilterPort" onClick="return deleteClick()">&nbsp;&nbsp;
  <input type="submit" value="Apagar Todos" name="deleteAllFilterPort" onClick="return deleteAllClick()">&nbsp;&nbsp;&nbsp;
  <input type="reset" value=" Restaurar " name="reset">
  <input type="hidden" value="/portfilter.asp" name="submit-url">
 <script>
   	<% entryNum = getIndex("portFilterNum");
   	  if ( entryNum == 0 ) {
      	  	write( "disableDelButton();" );
       	  } %>
 </script>
</form>
</body>
</html>
