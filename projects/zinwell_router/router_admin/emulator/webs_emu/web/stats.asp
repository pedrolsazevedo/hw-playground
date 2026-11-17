<html>
<head>
<meta http-equiv="Content-Type" content="text/html; charset=iso-8859-1">
<title>Statisitcs</title>
<link rel="stylesheet" href="css/aprouter.css" type="text/css">
</head>
<body>
<font class="texto_titulo">Estat&iacute;sticas</font><br>
Esta ferramenta exibe as estatísticas 
de tráfego de pacotes em cada interface. 
<hr size=1 noshade align=top>
<form action=/goform/formStats method=POST name="formStats">
    <table width="360" border="1" cellpadding="0" cellspacing="0">
      <script>
	var wlan_num = <% write(getIndex("wlan_num")); %>;
  	var tx_pkt_num =new Array();
  	var rx_pkt_num =new Array();
	<% 
	   var i ;
	   for (i=0; i<getIndex("wlan_num"); i=i+1) 
	     { 
			wlan_name= "wlan"+i+"-status";
			getInfo(wlan_name);
			write("tx_pkt_num["+i+"] =");getInfo("wlanTxPacketNum");write(";\n"); 
			write("rx_pkt_num["+i+"] =");getInfo("wlanRxPacketNum");write(";\n");
	     } 
	%>
	
  	for(i=0 ;i < wlan_num ; i++){
	  document.write(' <tr>\
	    <td width="30%" rowspan="2"><font size="2" face="Arial, Helvetica, sans-serif"><b>Wireless '+<% if (getIndex("wlan_num") > 1)  write("(i+1)+"); %>' LAN</b></td>\
	    <td width="30%"><font size="2" face="Arial, Helvetica, sans-serif"><i>Pacotes Enviados</i></td>\
	    <td width="20%"><font size="2" face="Arial, Helvetica, sans-serif">' + tx_pkt_num[i] +'</td>\
	  </tr>\
	  <tr>\
	    <td width="30%"><font size="2" face="Arial, Helvetica, sans-serif"><i>Pacotes Recebidos</i></td>\
	    <td width="20%"><font size="2" face="Arial, Helvetica, sans-serif">' + rx_pkt_num[i] + '</td>\
	  </tr>');
	 }
  </script>
    <tr>
        <td width="30%" rowspan="2"><strong>Porta 
          LAN</strong></td>
        <td width="30%"><i>Pacotes 
          Enviados</i></td>
    <td width="20%"><% getInfo("lanTxPacketNum"); %></td>
  </tr>
  <tr>
        <td width="30%"><i>Pacotes 
          Recebidos</i></td>
    <td width="20%"><% getInfo("lanRxPacketNum"); %></td>
  </tr>
  <tr>
        <td width="30%" rowspan="2"><strong>Porta 
          WAN</strong></td>
        <td width="30%"><i>Pacotes 
          Enviados</i></td>
    <td width="20%"><% getInfo("wanTxPacketNum"); %></td>
  </tr>
  <tr>
        <td width="30%"><i>Pacotes 
          Recebidos</i></td>
    <td width="20%"><% getInfo("wanRxPacketNum"); %></td>
  </tr>

</table>
  <input type="hidden" value="/stats.asp" name="submit-url">
  <input type="submit" value="Atualizar" name="refresh">
</form>
</body>
</html>