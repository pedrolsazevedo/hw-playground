<html>
<! Copyright (c) Realtek Semiconductor Corp., 2003. All Rights Reserved. ->
<head>
<meta http-equiv="Content-Type" content="text/html; charset=iso-8859-1">
<link rel="stylesheet" href="css/aprouter.css" type="text/css">
<title>Redirecionamento de Portas</title>
<script type="text/javascript" src="common.js"> </script>
<script>

function addClick()
{
  if (!document.formPortFwAdd.enabled.checked)
  	return true;
	
  if (document.formPortFwAdd.ip.value=="" && document.formPortFwAdd.fromPort.value=="" &&
	document.formPortFwAdd.toPort.value=="" && document.formPortFwAdd.comment.value=="" )
	return true;
  if ( checkIpAddr(document.formPortFwAdd.ip, 'Invalid IP address') == false )
	    return false;


  if (document.formPortFwAdd.fromPort.value=="") {
	alert("Port range cannot be empty! You should set a value between 1-65535.");
	document.formPortFwAdd.fromPort.focus();
	return false;
  }
  if ( validateKey( document.formPortFwAdd.fromPort.value ) == 0 ) {
	alert("Invalid port number! It should be the decimal number (0-9).");
	document.formPortFwAdd.fromPort.focus();
	return false;
  }
  d1 = getDigit(document.formPortFwAdd.fromPort.value, 1);
  if (d1 > 65535 || d1 < 1) {
	alert("Invalid port number! You should set a value between 1-65535.");
	document.formPortFwAdd.fromPort.focus();
	return false;
  }
  if (document.formPortFwAdd.toPort.value!="") {
  	if ( validateKey( document.formPortFwAdd.toPort.value ) == 0 ) {
		alert("Invalid port number! It should be the decimal number (0-9).");
		document.formPortFwAdd.toPort.focus();
		return false;
  	}
	d2 = getDigit(document.formPortFwAdd.toPort.value, 1);
 	if (d2 > 65535 || d2 < 1) {
		alert("Invalid port number! You should set a value between 1-65535.");
		document.formPortFwAdd.toPort.focus();
		return false;
  	}
	if (d1 > d2 ) {
		alert("Invalid port range! 1st port value should be less than 2nd value.");
		document.formPortFwAdd.fromPort.focus();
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
	disableButton(document.formPortFwDel.deleteSelPortFw);
	disableButton(document.formPortFwDel.deleteAllPortFw);
}

function updateState()
{
  if (document.formPortFwAdd.enabled.checked) {
 	enableTextField(document.formPortFwAdd.ip);
	enableTextField(document.formPortFwAdd.protocol);
	enableTextField(document.formPortFwAdd.fromPort);
	enableTextField(document.formPortFwAdd.toPort);
	enableTextField(document.formPortFwAdd.comment);
  }
  else {
 	disableTextField(document.formPortFwAdd.ip);
	disableTextField(document.formPortFwAdd.protocol);
	disableTextField(document.formPortFwAdd.fromPort);
	disableTextField(document.formPortFwAdd.toPort);
	disableTextField(document.formPortFwAdd.comment);
  }
}

</script>
</head>

<body>
<font class="texto_titulo">Redirecionamento de Portas</font><br>
As entradas desta tabela permitem que voc&ecirc; redirecione automaticamente servi&ccedil;os 
de rede comuns a uma m&aacute;quina espec&iacute;fica atr&aacute;s do firewall 
NAT. Estes ajustes s&atilde;o somente necess&aacute;rios se voc&ecirc; desejar 
hospedar algum servi&ccedil;o de usu&aacute;rio como um web server ou um mail 
server na rede local atr&aacute;s do firewall NAT. 
<br>
<br>
<font class="texto_aviso"><% getInfo("applyInfo"); %></font><br>
<br>
<hr size=1 noshade align=top>
<table border=0 width="645" cellspacing=4 cellpadding=0>
  <form action=/goform/formPortFw method=POST name="formPortFwAdd">
    <tr>
      <td width="627"><input type="checkbox" name="enabled" value="ON" <% if (getIndex("portFwEnabled")) write("checked");
   	%> ONCLICK=updateState()>
        &nbsp;&nbsp; <strong>Ativar Redirecionamento de Portas</strong></td>
    </tr>
    <tr> 
      <td> <table width="100%" border="0">
          <tr> 
            <td width="23%"><strong>Endere&ccedil;o IP</strong></td>
            <td width="18%"><strong>Protocolo</strong></td>
            <td width="24%"><strong>Intervalo de Portas</strong></td>
            <td width="35%"><strong>Coment&aacute;rio</strong></td>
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
              <input type="text" name="fromPort" size="3">
              - 
              <input type="text" name="toPort" size="3">
              </td>
            <td> 
              <input type="text" name="comment" size="6" maxlength="20">
              </td>
          </tr>
        </table>
        <input type="submit" value=" Salvar " name="addPortFw" onClick="return addClick()">
        &nbsp;&nbsp; <input type="reset" value="Restaurar" name="reset"> <input type="hidden" value="/portfw.asp" name="submit-url"> 
      </td>
    </tr>
    <script> updateState(); </script>
  </form>
</table>
<form action=/goform/formPortFw method=POST name="formPortFwDel">
<table border=0 width=500>
    <tr><strong>Tabela de Port Forwarding Ativo:</strong></tr>
  <% portFwList(); %>
</table>

 <br><input type="submit" value="Apagar Selecionadas" name="deleteSelPortFw" onClick="return deleteClick()">&nbsp;&nbsp;
     <input type="submit" value="Apagar Todos" name="deleteAllPortFw" onClick="return deleteAllClick()">&nbsp;&nbsp;&nbsp;
     <input type="reset" value=" Restaurar " name="reset">
 <script>
   	<% entryNum = getIndex("portFwNum");
   	  if ( entryNum == 0 ) {
      	  	write( "disableDelButton();" );
       	  } %>
 </script>
     <input type="hidden" value="/portfw.asp" name="submit-url">
</form>

</td></tr></table>
</body>
</html>

