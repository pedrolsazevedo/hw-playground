<html>
<head>
<meta http-equiv="Content-Type" content="text/html; charset=iso-8859-1">
<title>Script Pessoal</title>
<link rel="stylesheet" href="css/aprouter.css" type="text/css">
</head>
<body>
<font class="texto_titulo">Editar Script Pessoal</font><br>
Esta p&aacute;gina &eacute; 
utilizada para edi&ccedil;&atilde;o do seu script pessoal, que ser&aacute; chamado 
de dentro do /etc/init.sh. 
<br>
<br>
<font class="texto_aviso"><% getInfo("applyInfo"); %></font><br>
<br>
<hr size=1 noshade align=top>
<form action=/goform/formScript method=POST name="formScript">
<textarea rows="25" name="conteudo" cols="80" wrap="virtual"><% scriptPrint(); %></textarea><br>
<input type="submit" value="Salvar Arquivo" name="apply">
  <input type="hidden" value="/script.asp" name="submit-url">
</form>
</font>
</body>
</html>