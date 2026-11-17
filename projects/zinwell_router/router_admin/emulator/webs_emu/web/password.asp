<html>
<head>
<meta http-equiv="Content-Type" content="text/html; charset=iso-8859-1">
<link rel="stylesheet" href="css/aprouter.css" type="text/css">
<title>Password configuration</title>
<% language=javascript %>
<SCRIPT>

function includeSpace(str)
{
  for (var i=0; i<str.length; i++) {
  	if ( str.charAt(i) == ' ' ) {
	  return true;
	}
  }
  return false;
}

function saveChanges()
{
   if ( document.password.username.value.length == 0 ) {
	if ( !confirm('User account is empty.\nDo you want to disable the password protection?') ) {
		document.password.username.focus();
		return false;
  	}
	else
		return true;
  }

   if ( document.password.newpass.value != document.password.confpass.value) {
	alert('Password is not matched. Please type the same password between \'new\' and \'confirmed\' box.');
	document.password.newpass.focus();
	return false;
  }

  if ( document.password.username.value.length > 0 &&
  		document.password.newpass.value.length == 0 ) {
	alert('Password cannot be empty. Please try it again.');
	document.password.newpass.focus();
	return false;
  }

  if ( includeSpace(document.password.username.value)) {
	alert('Cannot accept space character in user name. Please try it again.');
	document.password.username.focus();
	return false;
  }

  if ( includeSpace(document.password.newpass.value)) {
	alert('Cannot accept space character in password. Please try it again.');
	document.password.newpass.focus();
	return false;
  }

  return true;
}

</SCRIPT>
</head>

<BODY>
<font class="texto_titulo">Configura&ccedil;&atilde;o de Senha</font><br>
Esta p&aacute;gina &eacute; usada para configurar o usu&aacute;rio e senha que 
ter&aacute; acesso ao<br>
gerenciamento do AP. Se deixar esses campos em branco a prote&ccedil;&atilde;o 
ficara<br>
desabilitada. 
<hr size=1 noshade align=top>
<form action=/goform/formPasswordSetup method=POST name="password">
 <table border="0" cellspacing="4" width="500">
    <tr>
      <td width="20%"><strong>Nome 
        de Usu&aacute;rio:</strong></td>
      <td width="50%"><input type="text" name="username" size="20" maxlength="30"></td>
    </tr>
    <tr>
      <td width="20%"><strong>Nova 
        Senha:</strong></td>
      <td width="50%"><input type="password" name="newpass" size="20" maxlength="30"></td>
    </tr>
    <tr>
      <td width="20%"><strong>Confirmar 
        Senha:</strong></td>
      <td width="50%"><input type="password" name="confpass" size="20" maxlength="30"></td>
    </tr>
  </table>
   <input type="hidden" value="/status.asp" name="submit-url">
  <input type="submit" value=" Salvar " name="save" onClick="return saveChanges()">&nbsp;&nbsp;
  <input type="reset" value="Restaurar" name="reset">
</form>
</body>
</html>


