<html>
<head>
<meta http-equiv="Content-Type" content="text/html; charset=iso-8859-1">
<title>Watchdog</title>
<link rel="stylesheet" href="css/aprouter.css" type="text/css">
</head>

<BODY>
<font class="texto_titulo">WatchDog via Software</font><br>
O WatchDog por software nada mais &eacute; que um teste de ping simples, para 
um<br>
endere&ccedil;o IP configurado abaixo. Caso este n&atilde;o responda, o equipamento<br>
reinicia automaticamente. O intervalo de checagem &eacute; em segundos. Para<br>
desativar a fun&ccedil;&atilde;o, basta colocar 0.0.0.0 no campo de endere&ccedil;o 
IP 
<br>
<br>
<font class="texto_aviso"><% getInfo("applyInfo"); %></font><br>
<br>
<hr size=1 noshade>
<form action=/goform/formWatchDog method=POST name="watchdog" id="watchdog">
  <table border="0" cellspacing="4" width="500">
    <tr>  
      <td width="160"><strong>Intervalo de Checagem</strong></td>
      <td width="324"><input name="watchTempo" type="text" id="watchTempo" value=<% getInfo("watchTempo"); %> size="3" maxlength="5">
        </td>
      </tr>
    <tr>  
      <td width="160"><strong>Endere&ccedil;o IP</strong></td>
      <td width="324"><input type="text" name="watchDogIp" size="15" maxlength="15" value=<% getInfo("watchDogIp"); %>>
        </td>
      </tr>
  </table>
  <input type="submit" value="Salvar" name="salvar">&nbsp;&nbsp;
      <input type="reset" value="Limpar" name="reset">
      <input type="hidden" value="/watchdog.asp" name="submit-url">
 </form>
</body>
</html>