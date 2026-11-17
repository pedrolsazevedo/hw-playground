<html>
<head>
<meta http-equiv="Content-Type" content="text/html; charset=iso-8859-1">
<title>Porta do Servidor WEB </title>
<link rel="stylesheet" href="css/aprouter.css" type="text/css">
</head>
<body>
<font class="texto_titulo">Porta do Servidor WEB</font><br>
Aqui voc&ecirc; pode configurar 
a porta do servidor WEB. Desta meneira, voc&ecirc;<br>
poder&aacute; redirecionar a porta 80 por exemplo, para um servidor WEB em<br>
um endere&ccedil;o atr&aacute;s do r&aacute;dio. NOTA: 
A porta dever&aacute; ser maior do que 80.<br>
<hr size=1 noshade align=top>
<form action=/goform/formWebPort method=POST name="webport">
  <table border="0" cellspacing="4" width="500">
    <tr>  
      <td width="51%"><strong>Porta do Servidor WEB </strong></td>
      <td width="49%"> 
        <input name="webPort" type="text" id="webPort" value=<% getInfo("webPort"); %> size="4" maxlength="5">
        </td>
      </tr>
  </table>
   <input name="webport-url" type="hidden" id="webport-url" value="/webport.asp">
  <input type="submit" value="Salvar" name="salvar">&nbsp;&nbsp;
  <input type="reset" value="  Limpar  " name="reset">
</form>
</body>
</html>