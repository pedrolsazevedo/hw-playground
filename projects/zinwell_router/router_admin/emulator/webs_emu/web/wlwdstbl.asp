<html>
<head>
<meta http-equiv="Content-Type" content="text/html; charset=iso-8859-1">
<title>Status de APs WDS</title>
<link rel="stylesheet" href="css/aprouter.css" type="text/css">
</head>
<body>
<font class="texto_titulo">Status de APs WDS</font> 
<% if (getIndex("wlan_num") > 1) write("-wlan"+(getIndex("wlan_idx")+1)); %>
<br>
Esta tabela mostra o Endere&ccedil;o MAC, a transmiss&atilde;o, os contadores 
de pacotes<br>
e informa&ccedil;&atilde;o de estado para cada WDS configurarado no AP. 
<hr size=1 noshade align=top>
<form action=/goform/formWirelessTbl method=POST name="formWirelessTbl">
    <table width="500" border='1' cellpadding="0" cellspacing="0">
      <tr bgcolor=#7f7f7f>
        <td width="30%" align="center" bgcolor="#999999"><strong>Endere&ccedil;o 
          MAC</strong></td>        
        <td width="15%" align="center" bgcolor="#999999"><strong>Pacotes 
          Tx</strong></td>        
        <td width="15%" align="center" bgcolor="#999999"><strong>Erros 
          Tx</strong></td>        
        <td width="15%" align="center" bgcolor="#999999"><strong>Pacotes 
          Rx</strong></td>        
        <td width="25%" align="center" bgcolor="#999999"><strong>Taxa 
          Tx (Mbps)</strong></td>
      </tr>
<% wdsList(); %>
</table>

<input type="hidden" value="/wlwdstbl.asp" name="submit-url">
  <input type="submit" value="Atualizar" name="refresh">&nbsp;&nbsp;
  <input type="button" value=" Fechar " name="close" onClick="javascript: window.close();">
</form>
</body>
</html>