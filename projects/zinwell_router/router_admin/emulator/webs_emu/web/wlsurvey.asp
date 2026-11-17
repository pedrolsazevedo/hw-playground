<html>
<! Copyright (c) Realtek Semiconductor Corp., 2003. All Rights Reserved. ->
<head>
<meta http-equiv="Content-Type" content="text/html; charset=iso-8859-1">
<link rel="stylesheet" href="css/aprouter.css" type="text/css">
<title>Wireless Site Survey</title>
<script type="text/javascript" src="common.js"> </script>
<script>
var connectEnabled=1;

function enableConnect()
{ 
  enableButton(document.formWlSiteSurvey.connect);
  connectEnabled=1;
}

function connectClick()
{
  if (connectEnabled==1)
	return true;
  else
  	return false;
}

</script>
</head>
<body>
<font class="texto_titulo">Wireless Site Survey</font> 
<% if (getIndex("wlan_num") > 1) write("-wlan"+(getIndex("wlan_idx")+1)); %><br>
Esta p&aacute;gina fornece a ferramenta para fazer a varredura da rede wireless. 
Se<br>
qualquer ponto de acesso ou IBSS forem encontrados, voc&ecirc; podera escolher<br>
e conect&aacute;-lo manualmente quando a modalidade do cliente &eacute; permitida. 
<hr size=1 noshade align=top>
<form action=/goform/formWlSiteSurvey method=POST name="formWlSiteSurvey">
  <table border="1" width=500>
  <% wlSiteSurveyTbl(); %>
  </table>
  <br>
  <input type="submit" value="Atualizar" name="refresh">&nbsp;&nbsp;
  <input type="submit" value="Conectar" name="connect" onClick="return connectClick()">
  <input type="hidden" value="/wlsurvey.asp" name="submit-url">
 <script>
   	<% 	
   		if (getIndex("wlanDisabled"))
     	  	write( "disableButton(document.formWlSiteSurvey.refresh);" );
 	 %>
 </script>
</form>
</body>
</html>