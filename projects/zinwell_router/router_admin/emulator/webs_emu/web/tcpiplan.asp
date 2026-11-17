<html>
<head>
<meta http-equiv="Content-Type" content="text/html; charset=iso-8859-1">
<link rel="stylesheet" href="css/aprouter.css" type="text/css">
<title>LAN Interface Setup </title>
<% language=javascript %>
<script type="text/javascript" src="common.js"> </script>
<SCRIPT>
var initialDhcp;
function dhcpChange(index)
{
  if ( index != 2 ) {
	  disableTextField(document.tcpip.dhcpRangeStart);
   	  disableTextField(document.tcpip.dhcpRangeEnd);
   	  enableTextField(document.tcpip.lan_gateway);
	  disableButton( document.tcpip.dhcpClientTbl );
  }
  else {
   	  enableTextField(document.tcpip.dhcpRangeStart);
   	  enableTextField(document.tcpip.dhcpRangeEnd);
   	  disableTextField(document.tcpip.lan_gateway);
	  enableButton( document.tcpip.dhcpClientTbl );
  }
  if ( index == 1 ) {
 	  disableTextField(document.tcpip.lan_ip);
	  disableTextField(document.tcpip.lan_mask);
	  disableTextField(document.tcpip.lan_gateway);
  }
  else {
 	  enableTextField(document.tcpip.lan_ip);
	  enableTextField(document.tcpip.lan_mask);
   	  enableTextField(document.tcpip.lan_gateway);
  }
}

function resetClick()
{
   dhcpChange( initialDhcp );
   document.tcpip.reset;
}


function checkClientRange(start,end)
{
  start_d = getDigit(start,4);
  start_d += getDigit(start,3)*256;
  start_d += getDigit(start,2)*256;
  start_d += getDigit(start,1)*256;

  end_d = getDigit(end,4);
  end_d += getDigit(end,3)*256;
  end_d += getDigit(end,2)*256;
  end_d += getDigit(end,1)*256;

  if ( start_d < end_d )
	return true;

  return false;
}


function saveChanges()
{

  if ( checkIpAddr(document.tcpip.lan_ip, 'Valor invalido do Endereço IP! ') == false )
	    return false;

  if (checkIPMask(document.tcpip.lan_mask) == false)
  	return false ;

  if ( document.tcpip.dhcp.selectedIndex == 1) {
  	if ( checkIpAddr(document.tcpip.dhcpRangeStart, 'Endereço inicial Invalido do cliente DHCP! ') == false )
	    return false;

	if ( !checkSubnet(document.tcpip.lan_ip.value,document.tcpip.lan_mask.value,document.tcpip.dhcpRangeStart.value)) {
		alert('Endereço inicial Inválido do cliente DHCP!\nDeve ser fixado o endereço da mesma rede do IP da interface.');
		document.tcpip.dhcpRangeStart.value = document.tcpip.dhcpRangeStart.defaultValue;
		document.tcpip.dhcpRangeStart.focus();
		return false;
	}
  	if ( checkIpAddr(document.tcpip.dhcpRangeEnd, 'Endereço final Invalido do cliente DHCP! ') == false )
	    return false;	

	if ( !checkSubnet(document.tcpip.lan_ip.value,document.tcpip.lan_mask.value,document.tcpip.dhcpRangeEnd.value)) {
		alert('Endereço inicial Inválido do cliente DHCP!\nDeve ser fixado o endereço da mesma rede do IP da interface.');
		document.tcpip.dhcpRangeEnd.value = document.tcpip.dhcpRangeEnd.defaultValue;
		document.tcpip.dhcpRangeEnd.focus();
		return false;
	}
        if ( !checkClientRange(document.tcpip.dhcpRangeStart.value,document.tcpip.dhcpRangeEnd.value) ) {
		alert('Intervalo de endereços DHCP inválido!\nO endereço Final deve ser maior que o endereço Inicial.');
		document.tcpip.dhcpRangeStart.focus();
		return false;
        }
   }
   if ( document.tcpip.dhcp.selectedIndex != 1) {
   	if ( document.tcpip.lan_gateway.value=="")
		document.tcpip.lan_gateway.value = '0.0.0.0';
	
	if (document.tcpip.lan_gateway.value!="0.0.0.0") {
		if ( checkIpAddr(document.tcpip.lan_gateway, 'Invalid DHCP client End address! ') == false )
	    		return false;
	    	if ( !checkSubnet(document.tcpip.lan_ip.value,document.tcpip.lan_mask.value,document.tcpip.lan_gateway.value)) {
			alert('Endereço do Gateway Padrão Inválido!\nDeve ser localizado na mesma rede do endereço IP corrente.');
			document.tcpip.lan_gateway.value = document.tcpip.lan_gateway.defaultValue;
			document.tcpip.lan_gateway.focus();
			return false;
      		}
	}
 }
  return true;
}


function dhcpTblClick(url) {
	if ( document.tcpip.dhcp.selectedIndex == 2) {
		openWindow(url, 'DHCPTbl',600, 400 );
	}
}

</SCRIPT>
</head>

<body>
<font class="texto_titulo">Configura&ccedil;&otilde;es da Interface LAN</font><br>
Esta p&aacute;gina &eacute; usada configurarar os par&acirc;metros para a rede 
local que<br>
conecta na porta LAN de seu AP. Aqui voc&ecirc; pode mudar o ajuste para<br>
Endere&ccedil;o IP, subnet mask, DHCP, etc... 
<br>
<br>
<font class="texto_aviso"><% getInfo("applyInfo"); %></font><br>
<br>
<hr size=1 noshade align=top>
<form action=/goform/formTcpipSetup method=POST name="tcpip">
    <table border=0 width="500" cellspacing=4 cellpadding=0>
      <tr> 
        <td width="34%"><strong>Endere&ccedil;o 
          IP:</strong></td>
        <td width="66%"><input type="text" name="lan_ip" size="15" maxlength="15" value=<% getInfo("ip-rom"); %>></td>
      </tr>
      <tr> 
        <td width="34%"><strong>Subnet 
          Mask:</strong></td>
        <td width="66%"><input type="text" name="lan_mask" size="15" maxlength="15" value="<% getInfo("mask-rom"); %>"></td>
      </tr>
      <tr> 
        <td width="34%"><strong>Default 
          Gateway:</strong></td>
        <td width="66%"><input type="text" name="lan_gateway" size="15" maxlength="15" value="<% getInfo("gateway-rom"); %>"></td>
      </tr>
      <tr> 
        <td width="34%"><strong>DHCP:</strong></td>
        <td width="66%"><select size="1" name="dhcp"
      onChange="dhcpChange(document.tcpip.dhcp.selectedIndex)">
            <%  choice = getIndex("dhcp");
      	  if ( choice == 0 ) {
      	  	write( "<option selected value=\"0\">Desativado</option>" );
		write( "<option value=\"1\">Cliente</option>" );
      	  	write( "<option value=\"2\">Servidor</option>" );
      	  }
     	  if ( choice == 1 ) {
      	  	write( "<option value=\"0\">Desativar</option>" );
		write( "<option selected value=\"1\">Cliente</option>" );
      	  	write( "<option value=\"2\">Servidor</option>" );
      	  }

       	  if ( choice == 2 ) {
      	  	write( "<option value=\"0\">Desativar</option>" );
		write( "<option value=\"1\">Cliente</option>" );
      	  	write( "<option selected value=\"2\">Servidor</option>" );
      	  }
       %>
          </select> </td>
      </tr>
      <tr> 
        <td width="34%"><strong>Intervalo 
          Servidor DHCP:</strong></td>
        <td width="66%"><input type="text" name="dhcpRangeStart" size="12" maxlength="15" value="<% getInfo("dhcpRangeStart"); %>"> 
          - <input type="text" name="dhcpRangeEnd" size="12" maxlength="15" value="<% getInfo("dhcpRangeEnd"); %>">
          &nbsp; <input type="button" value="Exibir Clientes" name="dhcpClientTbl" onClick="dhcpTblClick('/dhcptbl.asp')" > 
        </td>
      </tr>
      <tr> 
        <td width="34%"><strong>802.1d 
          Spanning Tree:</strong></td>
        <td width="66%"><select size="1" name="stp">
            <%  choice = getIndex("stp");
   	  if ( choice == 0 ) {
      	  	write( "<option selected value=\"0\">Desativado</option>" );
   	  		write( "<option value=\"1\">Ativado</option>" );
      	  }
      	  else {
      	  	write( "<option value=\"0\">Desativado</option>" );
   	  		write( "<option selected value=\"1\">Ativar</option>" );
      	  } %>
          </select> </td>
      </tr>
      <SCRIPT>
  	initialDhcp = document.tcpip.dhcp.selectedIndex;
	dhcpChange(initialDhcp);
  </SCRIPT>
    </table>
      <input type="submit" value=" Salvar " name="save" onClick="return saveChanges()">&nbsp;&nbsp;
      <input type="reset" value=" Restaurar " name="reset" onClick="resetClick()">
      <input type="hidden" value="/tcpiplan.asp" name="submit-url">
 </form>
</body>
</html>