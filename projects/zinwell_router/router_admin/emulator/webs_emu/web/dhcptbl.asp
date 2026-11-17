<html>
<head>
<meta http-equiv="Content-Type" content="text/html; charset=iso-8859-1">
<title>Tabela de Clientes DHCP</title>
<link rel="stylesheet" href="css/aprouter.css" type="text/css">
</head>

<body>
<font class="texto_titulo">Tabela de Clientes DHCP Ativos</font><br>
Esta tabela mostra os Endere&ccedil;os IPs, o Endere&ccedil;o MAC e o tempo<br>
atribu&iacute;do em que expiraram para cada cliente alocado no Servidor DHCP. 
<hr size=1 noshade align=top>
<form action=/goform/formReflashClientTbl method=POST name="formClientTbl">
    <table width="540" border='1' cellpadding="0" cellspacing="0">
      <tr bgcolor=#7f7f7f> 
        <td width="34%" align="center"><strong>Endere&ccedil;o 
          IP</strong></td>
        <td width="33%" align="center"><strong>Endere&ccedil;os 
          MAC</strong></td>
        <td width="33%" align="center"><strong>Tempo 
          Expirado</strong></td>
      </tr>
<% dhcpClientList(); %>
</table>

<input type="hidden" value="/dhcptbl.asp" name="submit-url">
<input type="submit" value="Atualizar" name="refresh">&nbsp;&nbsp;
  <input type="button" value=" Fechar " name="close" onClick="javascript: window.close();">
</form>
</body>

</html>
