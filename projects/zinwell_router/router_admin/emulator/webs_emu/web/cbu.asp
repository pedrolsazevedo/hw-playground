<html>
<head>
<meta http-equiv="Content-Type" content="text/html; charset=iso-8859-1">
<title>cbu.conf</title>
<link rel="stylesheet" href="css/aprouter.css" type="text/css">
</head>
<body>
<font class="texto_titulo">Editar cbu.conf </font><br>
Esta p&aacute;gina &eacute; 
utilizada para edi&ccedil;&atilde;o do arquivo /etc/cbu.conf, que seria o controle de banda por sistema de arquivo, sem o limite dos 40 registros via menu controle de banda. 
<br>
<br>
<font class="texto_aviso"><% getInfo("applyInfo"); %></font><br>
<br>
<hr size=1 noshade align=top>
<form action=/goform/formCBUFile method=POST name="formCBUFile">
<textarea rows="25" name="conteudo" cols="80" wrap="virtual"><% CBUFilePrint(); %></textarea><br>
<input type="submit" value="Salvar Arquivo" name="apply">
  <input type="hidden" value="/cbu.asp" name="submit-url">
</form>
</font>
</body>
</html>