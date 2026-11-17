<html>
<head>
<meta http-equiv="Content-Type" content="text/html; charset=iso-8859-1">
<title>Active Wireless Client Table</title>
<link rel="stylesheet" href="css/aprouter.css" type="text/css">
</head>
<body>
<font class="texto_titulo">Clientes Wireless Ativos</font> 
<% if (getIndex("wlan_num") > 1) write("-wlan"+(getIndex("wlan_idx")+1)); %></font><br>
This table shows the MAC address, transmission, receiption packet counters<br>
and encrypted status for each associated wireless client. 
<hr size=1 noshade align=top>
<form action=/goform/formWirelessTbl method=POST name="formWirelessTbl">
    <table width="500" border='1' cellpadding="0" cellspacing="0">
      <tr bgcolor=#999999> 
        <td width="25%" align="center"><strong>Endere&ccedil;o 
          MAC</strong></td>
        <td width="15%" align="center"><strong>Pacotes 
          Tx</strong></td>
        <td width="15%" align="center"><strong>Pacotes 
          Rx</strong></td>
        <td width="15%" align="center"><strong>Tx 
          Rate (Mbps)</strong></td>
        <td width="15%" align="center"><strong>Power 
          Saving</strong></td>
        <td width="15%" align="center"><strong>Tempo 
          Expirado</strong></td>
      </tr>
<% wirelessClientList(); %>
</table>
<input type="hidden" value="/wlstatbl.asp" name="submit-url">
<input type="submit" value="Atualizar" name="refresh">&nbsp;&nbsp;
  <input type="button" value=" Fechar " name="close" onClick="javascript: window.close();">
</form>
</body>
</html>