<html>
<head>
<meta http-equiv="Content-Type" content="text/html; charset=iso-8859-1">
<title>Auto Discover</title>
<link rel="stylesheet" href="css/aprouter.css" type="text/css">
</head>
<body>
<font class="texto_titulo">Configura&ccedil;&atilde;o do Auto Discover</font><br>
O Auto Discover serve para usar com o software RTLAPConf, que localiza o<br>
AP automaticamene independende de sua configura&ccedil;&atilde;o de IP. 
<br>
<br>
<font class="texto_aviso"><% getInfo("applyInfo"); %></font><br>
<br>
<hr size=1 noshade align=top>
<form action=/goform/formAutoDisc method=POST name="discover">
    <table border="0" width=540>
      <tr> 
        <td width="77%" colspan="2"> 
          <input type="checkbox" name="autoDisc" value="ON" <% if (getIndex("autoDisc")) write("checked"); %>>
          &nbsp;&nbsp;<strong>Ativar 
          Auto Discover</strong></td>
      </tr>
    </table>
  <input type="hidden" value="/discover.asp" name="submit-url">
  <input type="submit" value=" Salvar " name="apply">
&nbsp;&nbsp;
  <input type="reset" value="Restaurar" name="set" >
</form>
</font>
</body>

</html>
