<html>
<head>
<meta http-equiv="Content-Type" content="text/html; charset=iso-8859-1">
<title>Salvar/Recuperar Configura&ccedil;&otilde;es</title>
<link rel="stylesheet" href="css/aprouter.css" type="text/css">
<script type="text/javascript" src="common.js"> </script>
<script>
function resetClick()
{
   if ( !confirm('Do you really want to reset the current settings to default?') ) {
	return false;
  }
  else
	return true;
}

function saveClick(url)
{
  if (verifyBrowser() == "ie4" ) {
	window.location.href = url;
	return false;
  }
  else
  	return true;
}

</script>
</head>
<body>
<font class="texto_titulo">Salvar Configura&ccedil;&otilde;es</font><br>
Esta p&aacute;gina aceita você 
salvar as configurações para um arquivo ou rodar as configurações de um arquivo 
que foi salvo anteriormente. Adicionalmente, você pode restaurar as configurações 
de fábrica. 
<hr size=1 noshade align=top>
<table width="540" border="0" cellspacing="4">
<form action=/goform/formSaveConfig method=POST name="saveConfig">
  <tr>
        <td width="45%"><strong>Salvar 
          Configura&ccedil;&otilde;es para Arquivo:</strong></td>
    <td width="41%">
        <input type="submit" value="Salvar..." name="save" onclick="return saveClick('/config.dat')">
   </tr>
  </form>
  <form method="post" action="goform/formSaveConfig" enctype="multipart/form-data" name="saveConfig">
  <tr>
        <td width="45%"><strong>Rodar 
          Configura&ccedil;&atilde;o do Arquivo:</strong></td>
    <td width="41%"><input type="file" name="binary" size=24></td>
    <td width="14%"><input type="submit" value="Upload" name="load"></td>
  </tr>
  <tr>
        <td width="45%"><strong>Restaurar 
          Configura&ccedil;&atilde;o Original:</strong></td>
    <td width="41%"><input type="submit" value="Restaurar" name="reset" onclick="return resetClick()"></td>
   </tr>
</form>   
</table>
</body>
</html>
