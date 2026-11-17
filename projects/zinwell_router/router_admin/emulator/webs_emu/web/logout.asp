<html>
<head>
<meta http-equiv="Content-Type" content="text/html; charset=iso-8859-1">
<title>Logout</title>
<link rel="stylesheet" href="css/aprouter.css" type="text/css">
<% language=javascript %>
</head>

<BODY>
<font class="texto_titulo">Logout</font><br>
Esta p&aacute;gina &eacute; usada para fazer logout. 
<hr size=1 noshade align=top>
<form action=/goform/formLogout method=POST name="logout">
<table border=0 width="500" cellspacing=4 cellpadding=0>
  <tr>
      <td><strong>Você deseja 
        fazer logout?</strong></td>
  </tr>
  <tr height=3>
  </tr>
  <tr>
      <td>
        <input type="submit" value="Fazer Logout" name="logout" >
      </td>
  </tr>
</table>
<input type="hidden" value="/status.asp" name="return-url">
</form>
</body>
</html>