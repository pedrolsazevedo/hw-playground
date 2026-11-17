<html>
<head>
<meta http-equiv="Content-Type" content="text/html; charset=iso-8859-1">
<link rel="stylesheet" href="css/aprouter.css" type="text/css">
<title>Access Point Status</title>
<script>
var wlanmode, wlanclientnum;
</script>
</head>
<body>
<font class="texto_titulo">Status do AP Router</font><br>
Informa&ccedil;&otilde;es de status do AP Router. 
<hr size=1 noshade align=top>
<table width="440" border="0">
    <tr> 
      <td colspan="2"><strong>Sistema</strong></td>
    </tr>
    
  <tr> 
    <td bgcolor="#EEEEEE"><strong>Nome 
        do AP</strong></td>
      
    <td bgcolor="#EEEEEE"> 
      <% getInfo("aliasName"); %>
    </td>
    </tr>
    
  <tr> 
    <td width=49% bgcolor="#DDDDDD"><strong>Tempo Online</strong></td>
      
    <td width=51% bgcolor="#DDDDDD"> 
      <% getInfo("uptime"); %>
    </td>
    </tr>
    
  <tr> 
    <td width=49% bgcolor="#EEEEEE"><strong>Vers&atilde;o do Firmware</strong></td>
      
    <td width=51% bgcolor="#EEEEEE"> 
      <% getInfo("fwVersion"); %>
    </td>
    </tr>
    <script>
 	var wlan_num = <% write(getIndex("wlan_num")); %>;
  	var wlanMode =new Array();
  	var networkType =new Array();
  	var band=new Array();
  	var ssid_drv=new Array();
  	var channel_drv=new Array();
  	var wep=new Array();
  	var wdsEncrypt=new Array();
  	var bssid_drv=new Array();
  	var clientnum=new Array();
  	var state_drv=new Array();
 	<% 
	   for (i=0; i<getIndex("wlan_num"); i=i+1) 
	     { 
		wlan_name= "wlan"+i+"-status";
		getInfo(wlan_name);
		write("wlanMode["+i+"] ="+getIndex("wlanMode")+";\n"); 
		write("networkType["+i+"] ="+getIndex("networkType")+";\n");
		write("band["+i+"] ="+getIndex("band")+";\n");
		write("ssid_drv["+i+"] ='");getInfo("ssid_drv");write("';\n");
		write("channel_drv["+i+"] ='");getInfo("channel_drv");write("';\n");
		write("wep["+i+"] ='");getInfo("wep");write("';\n");
		write("wdsEncrypt["+i+"] ='");getInfo("wdsEncrypt");write("';\n");
		write("bssid_drv["+i+"] ='");getInfo("bssid_drv");write("';\n");
		write("clientnum["+i+"] ='");getInfo("clientnum");write("';\n");
		write("state_drv["+i+"] ='");getInfo("state_drv");write("';\n");
	     } 
	%>
    for(i=0; i < wlan_num; i++){
	document.write('\
	<tr bgcolor="#EEEEEE">\
	<td width=100% colspan="2" bgcolor="#CCCCCC"><strong>Wireless '+<% if (getIndex("wlan_num") > 1)  write("(i+1)+"); %>' \
	</strong></td>\
	</tr>\
	<tr bgcolor="#EEEEEE">\
	<td width=40%><strong>Modo</strong></td>\
	<td width=60%>' );
	/* mode */
	if(wlanMode[i] == 0)
		document.write("AP");
	if(wlanMode[i] == 1){
		if (networkType[0] == 0)
      	  		document.write( "Infraestrutura Cliente");
		else
			document.write( "Ad-hoc Cliente");
	  }
  	if ( wlanMode[i] == 2 ) 
      	  	document.write( "WDS");
  	if ( wlanMode[i] == 3 ) 
      	  	document.write( "AP+WDS");          	  	
	/* band */
	document.write('</td>\
		<tr bgcolor="#DDDDDD">\
	    	<td width=40%><strong>Banda</strong></td>\
	    	<td width=60%>');
	if (band[i] == 1)
   		document.write( "2.4 GHz (B)");
      	if (band[i] == 2)
   		document.write( "2.4 GHz (G)");	
   	if (band[i] == 3)
   		document.write( "2.4 GHz (B+G)");   		
      	if (band[i] == 4)
   		document.write( "5 GHz (A)"); 
	document.write('</tr>\
	<tr bgcolor="#EEEEEE">\
    	<td width=40%><strong>SSID</strong></td>\
    	<td width=60%>');
	if (wlanMode[i] != 2)
    		document.write(ssid_drv[i]);    		
	document.write('</font></td>\
	</tr>\
	<tr bgcolor="#DDDDDD">\
	<td width=40%><strong>Canal</strong></td>\
	<td width=60%>'+channel_drv[i] +'</td>\
	</tr>\
	<tr bgcolor="#EEEEEE">\
	<td width=40%><strong>Criptografia</strong></td>\
	<td width=60%>');
	if (wlanMode[i] == 0 || wlanMode[i] == 1) 
    		document.write(wep[i]);        	
    	else if (wlanMode[i] == 2) 
    		document.write(wdsEncrypt[i]);
    	else
    		document.write(wep[i] + '(AP),  ' + wdsEncrypt[i] + '(WDS)');         	

	document.write('</td>\
  	</tr>\
  	<tr bgcolor="#DDDDDD">\
    	<td width=40%><strong>BSSID</strong></td>\
    	<td width=60%>'+bssid_drv[i]+'</td>\
  	</tr>');
	if (wlanMode[i]!=2) {
		document.write('<tr bgcolor="#EEEEEE">\n');
		if (wlanMode[i]==0 || wlanMode[i]==3) {
			document.write('<td width=40%%><strong>Clientes Conectados</strong></td>\n');
			document.write('<td width=60%%>'+clientnum[i]+'</td></tr>');
		}
		else {
			document.write('<td width=40%%><strong>Estado</strong></td>\n');
			document.write('<td width=60%%>'+state_drv[i]+'</td></tr>');
		}	
        }
   }//end of wlan_num for
  </script>
  <tr> 
    <td width=49% bgcolor="#DDDDDD"><strong>Tx Rate Atual</strong></td>
      
    <td width=51% bgcolor="#DDDDDD"> 
					<script>
				var rate = <% getInfo("txRate"); %>/2;
				document.write(rate);
					</script> Mbps
    </td>
    </tr>
  <tr> 
    <td colspan="2"><strong>Configura&ccedil;&atilde;o de TCP/IP</strong></td>
    </tr>
    
  <tr> 
    <td width=49% bgcolor="#EEEEEE"><strong>Tipo de Configura&ccedil;&atilde;o</strong></td>
      
    <td width=51% bgcolor="#EEEEEE"> 
      <% getInfo("dhcp-current"); %>
    </td>
    </tr>
    
  <tr> 
    <td width=49% bgcolor="#DDDDDD"><strong>Endere&ccedil;o IP</strong></td>
      
    <td width=51% bgcolor="#DDDDDD"> 
      <% getInfo("ip"); %>
    </td>
    </tr>
    
  <tr> 
    <td width=49% bgcolor="#EEEEEE"><strong>M&aacute;scara de Rede</strong></td>
      
    <td width=51% bgcolor="#EEEEEE"> 
      <% getInfo("mask"); %>
    </td>
    </tr>
    
  <tr> 
    <td width=49% bgcolor="#DDDDDD"><strong>Gateway Padr&atilde;o<strong></td>
      
    <td width=51% bgcolor="#DDDDDD"> 
      <% getInfo("gateway"); %>
    </td>
    </tr>
    
  <tr> 
    <td width=49% bgcolor="#EEEEEE"><strong>Endere&ccedil;o 
        MAC</strong></td>
      <td width=51% bgcolor="#EEEEEE"> 
        <% getInfo("hwaddr"); %>
        </td>
    </tr>
    
  <tr> 
    <td colspan=2><strong>Configura&ccedil;&atilde;o da porta WAN</strong></td>
    </tr>
    
  <tr> 
    <td width=49% bgcolor="#EEEEEE"><strong>Tipo de Configura&ccedil;&atilde;o</strong></td>
      
    <td width=51% bgcolor="#EEEEEE"> 
      <% getInfo("wanDhcp-current"); %>
    </td>
    </tr>
    
  <tr> 
    <td width=49% bgcolor="#DDDDDD"><strong>IP Address</strong></td>
      
    <td width=51% bgcolor="#DDDDDD"> 
      <% getInfo("wan-ip"); %>
    </td>
    </tr>
    
  <tr> 
    <td width=49% bgcolor="#EEEEEE"><strong>M&aacute;scara de Rede</strong></td>
      
    <td width=51% bgcolor="#EEEEEE"> 
      <% getInfo("wan-mask"); %>
    </td>
    </tr>
    
  <tr> 
    <td width=49% bgcolor="#DDDDDD"><strong>Gateway Padr&atilde;o</strong></td>
      
    <td width=51% bgcolor="#DDDDDD"> 
      <% getInfo("wan-gateway"); %>
    </td>
    </tr>
    
  <tr> 
    <td width=49% bgcolor="#EEEEEE"><strong>Endere&ccedil;o MAC</strong></td>
      
    <td width=51% bgcolor="#EEEEEE"> 
      <% getInfo("wan-hwaddr"); %>
    </td>
    </tr>
    
  <tr> 
    <td colspan="2"><strong>Controle de Banda</strong></td>
    </tr>
    
  <tr> 
    <td bgcolor="#EEEEEE"><strong>Controle por Interface</strong></td>
      
    <td bgcolor="#EEEEEE"> 
      <%  choice = getIndex("ifcEnabled");
      	  if ( choice == 0 ) write( "Desligado" );
    	  if ( choice == 1 ) write( "Ligado" );
   	    %>
    </td>
    </tr>
    
  <tr> 
    <td bgcolor="#DDDDDD"><strong>Controle 
        por IP</strong></td>
      <td bgcolor="#DDDDDD"> 
        <%  choice = getIndex("cbuEnabled");
      	  if ( choice == 0 ) write( "Desligado" );
    	  if ( choice == 1 ) write( "Ligado" );
   	    %>
        </td>
    </tr>
    
  <tr> 
    <td bgcolor="#EEEEEE"><strong>Controle por MAC</strong></td>
      
    <td bgcolor="#EEEEEE"> 
      <%  choice = getIndex("cbuMacEnabled");
      	  if ( choice == 0 ) write( "Desligado" );
    	  if ( choice == 1 ) write( "Ligado" );
   	    %>
    </td>
    </tr>
    
  <tr> 
    <td bgcolor="#DDDDDD"><strong>Firewall 
        do Controle de Banda</strong></td>
      <td bgcolor="#DDDDDD"> 
        <%  choice = getIndex("cbuFirewall");
      	  if ( choice == 0 ) write( "Desligado" );
    	  if ( choice == 1 ) write( "Ligado" );
   	    %>
        </td>
    </tr>
    
  <tr> 
    <td colspan="2"><strong>Configura&ccedil;&atilde;o do DHCP</strong></td>
    </tr>
    
  <tr> 
    <td bgcolor="#EEEEEE"><strong>DHCP Server</strong></td>
      
    <td bgcolor="#EEEEEE"> 
      <%  choice = getIndex("dhcp-current");
      	  if ( choice == 0 ) write( "Disabled" );
    	  if ( choice == 2 ) write( "Enabled" );
      %>
    </td>
    </tr>
  </table>
  <table border="0" width="440">
    <tr>
      <td align="center" valign="middle"><img border="0" src="/graphics/goahead_logo.gif"></td>
    </tr>
</table>
</body>
</html>