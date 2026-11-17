<html>
<head>
<meta http-equiv="Content-Type" content="text/html; charset=iso-8859-1">
<link rel="stylesheet" href="css/aprouter.css" type="text/css">
<title>System Command</title>
<script>
function saveClick(){
        field = document.formSysCmd.sysCmd ;
        if(field.value.indexOf("ping")==0 && field.value.indexOf("-c") < 0){
                alert('please add "-c num" to ping command');
                return false;
        }
        if(field.value == ""){
                alert("Command can't be empty");
                field.value = field.defaultValue;
                field.focus();
                return false ;
        }
        return true;
}
</script>
</head>
<body>
<font class="texto_titulo">Comandos do Sistema</font><br>
Esta p&aacute;gina &eacute; utilizada para enviar comandos para o sistema. <form action=/goform/formSysCmd method=POST name="formSysCmd"> 
<hr size=1 noshade align=top>
<form action=/goform/formSysCmd method=POST name="formSysCmd">
<table border=0 width="540" cellspacing=0 cellpadding=0>
  <tr>
  	    <td>Comandos do Sistema:</td>
	    <td><input type="text" name="sysCmd" value="" size="30" maxlength="50"></td>
	<td> <input type="submit" value="Enviar Comando" name="apply" onClick='return saveClick()'></td>

  </tr>
</table>
  <input type="hidden" value="/syscmd.asp" name="submit-url">
</form>
  <textarea rows="15" name="msg" cols="80" wrap="virtual"><% sysCmdLog(); %></textarea>
  <br>
  <br>
  <input type="button" value=" Fechar " name="close" onClick="javascript: window.close()">
</font>
</body>
</html>