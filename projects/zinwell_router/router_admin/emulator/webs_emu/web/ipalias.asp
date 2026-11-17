<html>
<head>
<meta http-equiv="Content-Type" content="text/html; charset=iso-8859-1">
<title>Configura interface LAN</title>
<link rel="stylesheet" href="css/aprouter.css" type="text/css">
</head>
<body>
<font class="texto_titulo"> Configura&ccedil;&otilde;es de Apelidos de IP</font><br>Aqui, 
voc&ecirc; pode configurar apelidos de IP da Interface Lan e/ou Wireless. <br>
<br>
NOTA:<br>Coloque 0.0.0.0 para desativar 
o Apelido de IP.
<br>
<br>
<font class="texto_aviso"><% getInfo("applyInfo"); %></font><br>
<br>
<hr size=1 noshade align=top>
<form action=/goform/formAlias method=POST name="alias" id="alias"> 
    <table border=0 width="500" cellspacing=4 cellpadding=0> 
      <tr align="center"> 
        <td colspan="2"><strong>Apelidos 
          para WAN</strong></td> 
      </tr> 
      <tr> 
        <td width="10%"><strong>Alias 1:</strong></td> 
        <td width="70%"> 
          <input name="wa1" type="text" id="wa1" value=<% getInfo("wa1"); %> size="15" maxlength="15"> 
&nbsp;&nbsp; <strong>M&aacute;scara de rede:</strong> 
          <input name="wm1" type="text" id="wm1" value="<% getInfo("wm1"); %>" size="15" maxlength="15"> 
          </td> 
      </tr> 
      <tr> 
        <td><strong>Alias 2:</strong></td> 
        <td><input name="wa2" type="text" id="wa2" value=<% getInfo("wa2"); %> size="15" maxlength="15"> 
&nbsp;&nbsp; <strong>M&aacute;scara de rede:</strong> 
          <input name="wm2" type="text" id="wm2" value="<% getInfo("wm2"); %>" size="15" maxlength="15"> 
         </td> 
      </tr> 
      <tr> 
        <td><strong>Alias 3:</strong></td> 
        <td><input name="wa3" type="text" id="wa3" value=<% getInfo("wa3"); %> size="15" maxlength="15"> 
&nbsp;&nbsp; <strong>M&aacute;scara de rede:</strong>
          <input name="wm3" type="text" id="wm3" value="<% getInfo("wm3"); %>" size="15" maxlength="15"> 
          </td> 
      </tr> 
      <tr> 
        <td><strong>Alias 4:</strong></td> 
        <td><input name="wa4" type="text" id="wa4" value=<% getInfo("wa4"); %> size="15" maxlength="15"> 
&nbsp;&nbsp; <strong>M&aacute;scara de rede:</strong> 
          <input name="wm4" type="text" id="wm4" value="<% getInfo("wm4"); %>" size="15" maxlength="15"> 
          </td> 
      </tr> 
      <tr> 
        <td><strong>Alias 5:</strong></td> 
        <td><input name="wa5" type="text" id="wa5" value=<% getInfo("wa5"); %> size="15" maxlength="15"> 
&nbsp;&nbsp; <b>M&aacute;scara de rede:</b> 
          <input name="wm5" type="text" id="wm5" value="<% getInfo("wm5"); %>" size="15" maxlength="15"> 
          </td> 
      </tr> 
      <tr> 
        <td>&nbsp;</td> 
        <td>&nbsp;</td> 
      </tr> 
      <tr align="center"> 
        <td colspan="2"><strong>Apelidos 
          para LAN</strong></td> 
      </tr> 
      <tr>
        <td><strong>Alias 1:</strong></td>
        <td>
          <input name="la1" type="text" id="la1" value=<% getInfo("la1"); %> size="15" maxlength="15">
&nbsp;&nbsp; <strong>M&aacute;scara de rede:</strong>
    <input name="lm1" type="text" id="lm1" value="<% getInfo("lm1"); %>" size="15" maxlength="15">
        </td>
      </tr>
      <tr>
        <td><strong>Alias 2:</strong></td>
        <td><input name="la2" type="text" id="la2" value=<% getInfo("la2"); %> size="15" maxlength="15">
&nbsp;&nbsp; <strong>M&aacute;scara de rede:</strong>
    <input name="lm2" type="text" id="lm2" value="<% getInfo("lm2"); %>" size="15" maxlength="15">
        </td>
      </tr>
      <tr>
        <td><strong>Alias 3:</strong></td>
        <td><input name="la3" type="text" id="la3" value=<% getInfo("la3"); %> size="15" maxlength="15">
&nbsp;&nbsp; <strong>M&aacute;scara de rede:</strong>
    <input name="lm3" type="text" id="lm3" value="<% getInfo("lm3"); %>" size="15" maxlength="15">
        </td>
      </tr>
      <tr>
        <td><strong>Alias 4:</strong></td>
        <td><input name="la4" type="text" id="la4" value=<% getInfo("la4"); %> size="15" maxlength="15">
&nbsp;&nbsp; <strong>M&aacute;scara de rede:</strong>
    <input name="lm4" type="text" id="lm4" value="<% getInfo("lm4"); %>" size="15" maxlength="15">
        </td>
      </tr>
      <tr>
        <td><strong>Alias 5:</strong></td>
        <td><input name="la5" type="text" id="la5" value=<% getInfo("la5"); %> size="15" maxlength="15">
&nbsp;&nbsp; <strong>M&aacute;scara de rede:</strong>
    <input name="lm5" type="text" id="lm5" value="<% getInfo("lm5"); %>" size="15" maxlength="15">
        </td>
      </tr> 
    </table> 
    <input type="submit" value="Salvar" name="save"> 
&nbsp;&nbsp; 
    <input type="reset" value="Limpar" name="reset"> 
    <input type="hidden" value="/ipalias.asp" name="submit-url"> 
  </form>
</body>
</html>
