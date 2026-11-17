<html>
<head>
<meta http-equiv="Content-Type" content="text/html; charset=iso-8859-1">
<title>Log do Sistema</title>
<link rel="stylesheet" href="css/aprouter.css" type="text/css">
<script type="text/javascript" src="common.js"> </script>
<script>
function saveClick(){
	
  	if ( document.formSysLog.rtLogEnabled.checked && checkIpAddr(document.formSysLog.logServer, 'Invalid Server address! ') == false )
              return false;
	return true;
}
function updateState(){
	if(document.formSysLog.logEnabled.checked){
		enableTextField(document.formSysLog.rtLogEnabled);
		updateStateRemote();
	}
	else {
		disableTextField(document.formSysLog.logServer);
		disableTextField(document.formSysLog.rtLogEnabled);
	}

}
function updateStateRemote(){
	if(document.formSysLog.rtLogEnabled.checked)
		enableTextField(document.formSysLog.logServer);
	else
		disableTextField(document.formSysLog.logServer);

}
function scrollElementToEnd (element) {
   if (typeof element.scrollTop != 'undefined' &&
       typeof element.scrollHeight != 'undefined') {
     element.scrollTop = element.scrollHeight;
   }
}
</script>
</head>
<body>
<font class="texto_titulo">Log do Sistema</font> 
<br>
Esta p&aacute;gina pode ser usada para configurar um servidor de log remoto e 
exibir o log do sistema. 
<br>
<br>
<font class="texto_aviso"><% getInfo("applyInfo"); %></font><br>
<br>
<hr size="1" noshade align="top">
<form action=/goform/formSysLog method=POST name="formSysLog">
<table border=0 width="500" cellspacing=0 cellpadding=0>
  <tr><td colspan=2><input type="checkbox" name="logEnabled" <%log=getIndex("logEnabled"); log=log&1; if (log==1) write("checked"); %> value="ON" onClick="updateState();">
          <strong> Ativar Log</strong>
  </td></tr>
  <tr>
  	<td width="40%">
	  <input type="radio" name="logtype" value="wlanlog" <% log=getIndex("logEnabled"); log=log>>1; log=log&1; if (log == 0) write("checked"); %>>
          <strong>Somente Wireless</strong> 
          </td>	  
	<td width="60%">
	  <input type="radio" name="logtype" value="syslog"<% log=getIndex("logEnabled"); log=log>>1; log=log&1; if (log == 1) write("checked"); %>>
          <strong>Todo o Sistema</strong>
        </td>
  </tr>
  <tr>	<td width="40%"><input type="checkbox" name="rtLogEnabled"  <% if (getIndex("rtLogEnabled")) write("checked"); %> value="ON" onClick="updateStateRemote();">
          <strong>Habilitar log Remoto</strong></td>
   	    <td width="60%"><strong>IP 
          do Servidor de Log</strong> 
          <input type="text" name="logServer" value="<% getInfo("rtLogServer"); %>" size="13" maxlength="16"></td>
  </tr>
   <tr> <td height=10> </td> </tr>
   <tr><td colspan=2><input type="submit" value=" Salvar " name="Apply" onClick="return saveClick();" >&nbsp;&nbsp; </td></tr>
</table>
  <input type="hidden" value="/syslog.asp" name="submit-url">
  <textarea rows="15" name="msg" cols="80" wrap="virtual"><% sysLogList(); %></textarea><br>
  <script>
   scrollElementToEnd(this.formSysLog.msg);
  </script>
  <input type="button" value="Atualizar" name="refresh" onClick="javascript: window.location.reload()">
  &nbsp;&nbsp; <input type="submit" value=" Limpar " name="clear">
</form>
</body>
<script>
	updateState();
</script>
</html>