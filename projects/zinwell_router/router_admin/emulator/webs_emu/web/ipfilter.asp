<html>
<head>
<meta http-equiv="Content-Type" content="text/html; charset=iso-8859-1">
<link rel="stylesheet" href="css/aprouter.css" type="text/css">
<title>IP Filtering</title>
<script type="text/javascript" src="common.js"> </script>
<script>
function addClick()
{
  if (!document.formFilterAdd.enabled.checked)
  	return true;

  if (document.formFilterAdd.ip.value=="" && document.formFilterAdd.comment.value=="" )
	return true;

  if ( checkIpAddr(document.formFilterAdd.ip, 'Invalid IP address') == false )
	    return false;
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
	disableButton(document.formFilterDel.deleteSelFilterIp);
	disableButton(document.formFilterDel.deleteAllFilterIp);
}

function updateState()
{
  if (document.formFilterAdd.enabled.checked) {
 	enableTextField(document.formFilterAdd.ip);
	enableTextField(document.formFilterAdd.protocol);
	enableTextField(document.formFilterAdd.comment);
  }
  else {
 	disableTextField(document.formFilterAdd.ip);
  	disableTextField(document.formFilterAdd.protocol);
	disableTextField(document.formFilterAdd.comment);
  }
}


</script>
</head>

<body>
<font class="texto_titulo">Filtros IP</font><br>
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
<table border=0 width="554" cellspacing=4 cellpadding=0>
  <form action=/goform/formFilter method=POST name="formFilterAdd">
    <tr> 
      <td width="525"> 
        <input type="checkbox" name="enabled" value="ON" <% if (getIndex("ipFilterEnabled")) write("checked");
   	%> ONCLICK=updateState()>
        &nbsp;&nbsp;<strong>Ativar 
        Filtro IP</strong></td>
    </tr>
    <tr> 
      <td> <table width="100%" border="0">
          <tr> 
            <td width="30%"><strong>Endere&ccedil;o IP Local</strong></td>
            <td width="31%"><strong>Protocolo</strong></td>
            <td width="39%"><strong>Coment&aacute;rio</strong></td>
          </tr>
          <tr> 
            <td><input type="text" name="ip" size="10" maxlength="15">
              </td>
            <td> 
              <select name="protocol">
                <option select value="0">Todos</option>
                <option value="1">TCP</option>
                <option value="2">UDP</option>
              </select>
              </td>
            <td> 
              <input type="text" name="comment" size="12" maxlength="20">
              </td>
          </tr>
        </table>
         
          <input type="submit" value=" Salvar " name="addFilterIp" onClick="return addClick()">
          &nbsp;&nbsp; 
          <input type="reset" value="Restaurar" name="reset">
          <input type="hidden" value="/ipfilter.asp" name="submit-url">
          </td>
    </tr>
    <script> updateState(); </script>
  </form>
</table>
<form action=/goform/formFilter method=POST name="formFilterDel">
  <table border="0" width=500>
  <tr><strong>Tabela de Filtros:</strong></tr>
  <% ipFilterList(); %>
  </table>
  <input type="submit" value="Apagar Selecionado" name="deleteSelFilterIp" onClick="return deleteClick()">&nbsp;&nbsp;
  <input type="submit" value="Apagar Todos" name="deleteAllFilterIp" onClick="return deleteAllClick()">&nbsp;&nbsp;&nbsp;
  <input type="reset" value="Restaurar" name="reset">
  <input type="hidden" value="/ipfilter.asp" name="submit-url">
 <script>
   	<% entryNum = getIndex("ipFilterNum");
   	  if ( entryNum == 0 ) {
      	  	write( "disableDelButton();" );
       	  } %>
 </script>
</form>
</body>
</html>
