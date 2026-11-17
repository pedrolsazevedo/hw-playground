<html>
<head>
<meta http-equiv="Content-Type" content="text/html; charset=iso-8859-1">
<title>DDNS</title>
<link rel="stylesheet" href="css/aprouter.css" type="text/css">
</head>
<script>

function disableButton (button,val) {
  if (document.all || document.getElementById)
    button.disabled = val;
  else if (button) {
    button.oldOnClick = button.onclick;
    button.onclick = null;
    button.oldValue = button.value;
    button.value = 'DISABLED';
  }
}

function disableDdnsButton(val)
{
	disableButton(document.ddns.ddnsType, val);
	disableButton(document.ddns.ddnsDomainName, val);
	disableButton(document.ddns.ddnsUser, val);
	disableButton(document.ddns.ddnsPassword, val);

}

function updateState()
{
	if(document.ddns.ddnsEnabled.checked)
		disableDdnsButton(false);
	else
		disableDdnsButton(true);
}

function ddns_saveChanges()
{
	form = document.ddns ;
	if(form.ddnsEnabled.checked){
		if(form.ddnsDomainName.value == ""){
			alert("Domain Name can't be empty");
			form.ddnsDomainName.value = form.ddnsDomainName.defaultValue;
			form.ddnsDomainName.focus();
			return false ;
		}
		if(form.ddnsUser.value == ""){
			alert("User Name/Email can't be empty");
			form.ddnsUser.value = form.ddnsUser.defaultValue;
			form.ddnsUser.focus();
			return false ;
		}
		if(form.ddnsPassword.value == ""){
			alert("Password/Key can't be empty");
			form.ddnsPassword.value = form.ddnsPassword.defaultValue;
			form.ddnsPassword.focus();
			return false ;
		}
	}
	return true;
}
</script>
<body>
<font class="texto_titulo">Configura&ccedil;&atilde;o do Dynamic DNS</font><br>
O DNS din&acirc;mico &eacute; um servi&ccedil;o que fornece a resolu&ccedil;&atilde;o 
de nomes para IPs<br>
din&acirc;micos simplificando o acesso a estes hosts, assim n&atilde;o &eacute; 
necess&aacute;rio<br>
saber o IP e sim o nome do host. 
<br>
<br>
<font class="texto_aviso"><% getInfo("applyInfo"); %></font><br>
<br>
<hr size=1 noshade align=top>

<form action=/goform/formDdns method=POST name="ddns">
    <table border="0" width=540>
      <tr>
        <td colspan="2"> 
          <input type="checkbox" name="ddnsEnabled" 
		value="ON" 
		<% if (getIndex("ddnsEnabled")) write("checked"); %>
		ONCLICK=updateState()>
          &nbsp;&nbsp;<strong>Ativar 
          DDNS</strong></td>
	</tr>
	<tr ><td height=10> </td> </tr>
	<tr>
	    <td width ="23%"> <strong>  
          Provedor :  </strong> </td>
	<td width ="77%">
		<select name="ddnsType">
			<option value=0 <% if (getIndex("ddnsType") == 0) write("selected"); %>>DynDNS </option>
			<option value=1 <% if (getIndex("ddnsType") == 1) write("selected"); %>>TZO </option>			
		</select>
	</td>
	</tr>
	<tr>
        <td width="23%"><strong>Nome do Host : </strong></td>
	    <td width="77%">
 			<input type="text" name="ddnsDomainName" size="20" maxlength="50"			       value=<% getInfo("ddnsDomainName"); %>>
	    </td>
	</tr>
	<tr>
	    <td width ="23%"><strong>Usu&aacute;rio/Email:</strong>
        </td>
	<td width ="77%">
		<input type="text" name="ddnsUser" size="20" maxlength="50" 
		value="<% getInfo("ddnsUser"); %>"	>
	</td>
	</tr>
	
	<tr>
	    <td width ="23%"> <strong> 
          Senha: </strong> </td>
	<td width ="77%">
		<input type="password" name="ddnsPassword" size="20" maxlength="30"
		value="<% getInfo("ddnsPassword"); %>">
	</td>
	</tr>
	<tr>
		<td  height =5>
		</td>
	</tr>
	<tr>
		<td colspan="2"><i>Nota: Para usar DynDNS, voc&ecirc; devera 
          criar um usu&aacute;rio DynDNS <a href="http://www.dyndns.org/account/">aqui</a> 
          </i></td>
        
	</tr>	
</table>
  <input type="hidden" value="/ddns.asp" name="submit-url">
  <input type="submit" value=" Salvar " name="apply" onClick="return ddns_saveChanges()">
&nbsp;&nbsp;
  <input type="reset" value="Restaurar" name="set" >
<script>
		updateState();
  </script>
</form>
</body>

</html>
