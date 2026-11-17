<html>
<head>
<meta http-equiv="Content-Type" content="text/html; charset=iso-8859-1">
<title>Operation Mode</title>
<link rel="stylesheet" href="css/aprouter.css" type="text/css">
<script type="text/javascript" src="common.js"> </script>
<script>
wlan_num =<% write(getIndex("wlan_num")); %> ;
wispWanId = <% write(getIndex("wispWanId")); %> ;
function opModeClick()
{
	if(wlan_num > 1){
		if(document.fmOpMode.opMode[2].checked)
			enableTextField(document.fmOpMode.wispWanId);
		else
			disableTextField(document.fmOpMode.wispWanId);
	}
}
</script>
</head>
<body>
<font class="texto_titulo">Modo de Opera&ccedil;&atilde;o</font><br>
Voc&ecirc; pode configurar diferentes modos para as interfaces LAN e WLAN, como<br>
fun&ccedil;&otilde;es de NAT ou bridging. 
<br>
<br>
<font class="texto_aviso"><% getInfo("applyInfo"); %></font><br>
<br>
<hr size=1 noshade align=top>
<form action=/goform/formOpMode method=POST name="fmOpMode">
<table border="0" width=519>
	<tr>
		<td width ="23%" valign="top">
		<input type="radio" value="0" name="opMode" onClick="opModeClick()" >
		<strong>Gateway:</strong></td>
		<td width ="77%">Neste modo, o equipamento ir&aacute; receber o sinal de internet via porta ethernet. O NAT ficara habilitado e os PCs 
            conectados na porta LAN compartilham o IP da porta WAN. O tipo de 
            conex&atilde;o da porta WAN pode ser PPPOE, DHCP, PPTP ou IP est&aacute;tico.
          </td>
	</tr>
	<td colspan="2" height="10"></tr>
	<tr>
		<td width ="23%" valign="top">
		<input type="radio" value="1" name="opMode" onClick="opModeClick()" ></input>
		<strong>Bridge:</strong>
		</td>
		<td width ="77%">Neste modo, todas as portas ethernet e 
          a interface wireless far&atilde;o parte de uma bridge e a fun&ccedil;&atilde;o 
          de NAT ser&aacute; desabilitada. Todas as fun&ccedil;&otilde;es ralacionadas 
          a WAN e Firewall n&atilde;o ser&atilde;o suportadas.</td>
	</tr>
	<td colspan="2" height="10"></tr>
	<tr>
		<td width ="23%" valign="top">
		<input type="radio" value="2" name="opMode" onClick="opModeClick()" ></input> 
          <strong>Cliente ISP:</strong></td>
		<td width ="77%">Neste modo, todas as portas ethernet 
            fazem parte de uma bridge e a interface wireless ser&aacute; a porta WAN. O 
            NAT ser&aacute; habilitado para compartilhar o IP entre os PCs conectados 
            as portas ethernet. 
            O tipo de configura&ccedil;&atilde;o da WAN pode usar PPPOE, DHCP, 
            PPTP ou IP est&aacute;tico.          </td>
	</tr>
	<td colspan="2" height="10"></tr>
	<tr>
		<td width ="23%" valign="top">
		<input type="radio" value="3" name="opMode" onClick="opModeClick()" ></input> 
          <strong>Roteador (WAN Ethernet):</strong></td>
		<td width ="77%">Neste modo, o equipamento ir&aacute; receber o sinal de internet via porta ethernet e atuar&aacute; como um roteador. O NAT ficar&aacute; desabilitado. O tipo de 
            conex&atilde;o da porta WAN pode ser PPPOE, DHCP, PPTP ou IP est&aacute;tico.</td>
	</tr>
	<td colspan="2" height="10"></tr>
	<tr>
		<td width ="23%" valign="top">
		<input type="radio" value="4" name="opMode" onClick="opModeClick()" >
		</input> 
          <strong>Roteador (WAN Wireless):</strong></td>
		<td width ="77%">Neste modo, o equipamento ir&aacute; receber o sinal de internet via porta wireless e atuar&aacute; como um roteador. O NAT ficar&aacute; desabilitado. O tipo de 
            conex&atilde;o da porta WAN pode ser PPPOE, DHCP, PPTP ou IP est&aacute;tico.</td>
	</tr>
	<tr>
		<td width ="23%" valign="top"> </td>
		<td width ="77%">
			<script>
			if(wlan_num > 1){
				document.write('<font size=2><b>WAN Interface : </b>');
				document.write('<select size="1" name="wispWanId">');
				for(i=0 ; i < wlan_num ; i++)
					document.write('<option value="'+i+'">wlan'+(i+1)+'</option>');
				document.write('</select>');
			}
			</script>
		</td>
	</tr>
</table>
<script>
	opmode = <% write(getIndex("opMode")); %> ;
	document.fmOpMode.opMode[opmode].defaultChecked= true;
	document.fmOpMode.opMode[opmode].checked= true;
	if(wlan_num > 1){
		document.fmOpMode.wispWanId.defaultSelected= wispWanId;
		document.fmOpMode.wispWanId.selectedIndex= wispWanId;
	}
	opModeClick();
</script>
    <input type="hidden" value="/opmode.asp" name="submit-url">
    <input type="submit" value=" Salvar " name="apply">
&nbsp;&nbsp;
  <input type="reset" value="Restaurar" name="set" >
&nbsp;&nbsp;
</form>
</body>

</html>
