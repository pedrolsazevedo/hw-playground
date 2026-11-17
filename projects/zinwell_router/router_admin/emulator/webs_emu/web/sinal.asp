<html>
<meta http-equiv="refresh" content="1">
<head>
<meta http-equiv="Content-Type" content="text/html; charset=iso-8859-1">
<title>Nível de Sinal</title>
<link rel="stylesheet" href="css/aprouter.css" type="text/css">
</head>
<body>
<font color="#000000" size="4" face="Arial, Helvetica, sans-serif"> Nível de Sinal</font><br>
Ferramenta utilizada para visualizar o nível de sinal do rádio. 
<hr size=1 noshade align=top>
  <form action=/goform/formStats method=POST name="formStats">
    <table width="450" border="1" cellpadding="1" cellspacing="0">
      <tr>
        <td><strong>SSID</strong></td>
        <td><strong>RSSI</strong></td>
        <td><strong>TX Rate</strong></td>
      </tr>
      <tr> 
        <td width="30%"> 
          <strong><% getInfo("ssid_drv"); %></strong>
          &nbsp;</td>
        <td width="20%"> 
          <strong><% signalPrint(); %></strong>
          &nbsp;</td>
        <td width="20%"> 
          <strong>
					<script>
				var rate = <% getInfo("txRate"); %>/2;
				document.write(rate);
					</script> Mbps
					</strong>
          &nbsp;</td>
      </tr>
    </table>
  <input type="hidden" value="/sinal.asp" name="submit-url">
</form>
</body>
</html>
