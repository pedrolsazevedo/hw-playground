<html>
<head>
<meta http-equiv="Content-Type" content="text/html; charset=iso-8859-1">
<title>DMZ Host</title>
<link rel="stylesheet" href="css/aprouter.css" type="text/css">
<script type="text/javascript" src="common.js"> </script>
<script>
function saveClick()
{
  if (!document.formDMZ.enabled.checked)
  	return true;

  if (document.formDMZ.ip.value=="")
	return true;

  if ( checkIpAddr(document.formDMZ.ip, 'Invalid IP address') == false )
	    return false;

  return true;
}

function updateState()
{
  if (document.formDMZ.enabled.checked) {
 	enableTextField(document.formDMZ.ip);
  }
  else {
 	disableTextField(document.formDMZ.ip);
  }
}


</script>
</head>

<body>
<font class="texto_titulo">DMZ</font><br>
Uma zona desmilitarizada &eacute; usada para fornecer servi&ccedil;os Internet 
sem<br>
sacrificar o acesso de sua rede local. Tipicamente, o host DMZ contem<br>
servi&ccedil;os acess&iacute;veis ao tr&aacute;fego da Internet, tal como HTTP, 
FTP, SMTP,<br>
POP3 e DNS 
<br>
<br>
<font class="texto_aviso"><% getInfo("applyInfo"); %></font><br>
<br>
<hr size=1 noshade align=top>
<table border=0 width="540" cellspacing=4 cellpadding=0>
  <tr> 
    <td></td>
  </tr>
  <form action=/goform/formDMZ method=POST name="formDMZ">
    <tr>
      <td> 
        <input type="checkbox" name="enabled" value="ON" <% if (getIndex("dmzEnabled")) write("checked");
   	%> ONCLICK=updateState()>
        &nbsp;&nbsp;<strong>Ativar 
        DMZ</strong></td>
    </tr>
    <tr> 
      <td><strong>Endere&ccedil;o 
        IP do Host DMZ:</strong>
        <input type="text" name="ip" size="15" maxlength="15" value=<% getInfo("dmzHost"); %> >
        </td>
    </tr>
    <tr>
      <td><input type="submit" value=" Salvar " name="save" onClick="return saveClick()">
        &nbsp;&nbsp; <input type="reset" value="Restaurar" name="reset"> <input type="hidden" value="/dmz.asp" name="submit-url"> 
      </td>
    </tr>
    <script> updateState(); </script>
  </form>
</table>
</body>
</html>
