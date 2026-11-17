<html>
<head>
<meta http-equiv="Content-Type" content="text/html; charset=iso-8859-1">
<title>Ethers</title>
<link rel="stylesheet" href="css/aprouter.css" type="text/css">
</head>

<body>
<font class="texto_titulo">Editar Arquivo Ethers</font><br>Esta 
p&aacute;gina &eacute; utilizada para edi&ccedil;&atilde;o do arquivo /etc/ethers. 
<br>
<br>
<font class="texto_aviso"><% getInfo("applyInfo"); %></font><br>
<br>
 <hr size=1 noshade align=top>
 <form action=/goform/formEthers method=POST name="formEthers">
  <br>
<textarea rows="25" name="conteudo" cols="80" wrap="virtual"><% ethersPrint(); %></textarea>

    <br>
    <input type="submit" value="Salvar Arquivo" name="apply">
  <input type="hidden" value="/ethers.asp" name="submit-url">
</form>
</body>

</html>


