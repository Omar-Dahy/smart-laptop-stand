#ifndef WEBPAGE_H
#define WEBPAGE_H

const char* htmlPage = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<title>Smart Stand WiFi Setup</title>
<style>
  body { text-align:center; margin-top:50px; font-family:Arial; }
  #status { font-size: 1.5em; color: blue; margin-top:20px; }
  #ssidName { font-weight:bold; color: green; }
  #status_pass { font-size: 1.2em; color: orange; margin-top:15px; }
  #info_pass { font-size: 1em; color: blue; margin-top:5px; white-space: pre-line; }
</style>
</head>
<body>
<h1>Smart Stand WiFi Setup</h1>

<!-- WiFi Connect Section -->
<p>
SSID: <input type="text" id="ssid"><br><br>
Password: <input type="password" id="password"><br><br>

<button id="connectBtn" onclick="connectWiFi()">Connect</button>
<button id="disconnectBtn" onclick="disconnectWiFi()" disabled>Disconnect</button>
</p>

<p id="status">Status: Idle</p>
<p id="ssidName"></p>

<hr><br>

<!-- Admin Password Section -->
<p>
Admin Password: <input type="text" id="ap_pass" maxlength="8"><br><br>
<button onclick="changeAPPass()">Change Password</button>
</p>

<p id="status_pass"></p>
<p id="info_pass"></p>

<script>
function changeAPPass() {
  let pass = document.getElementById('ap_pass').value;
  let status = document.getElementById('status_pass');
  let info = document.getElementById('info_pass');

  if(pass.length != 8) {
    status.innerText = "Status: Password must be exactly 8 chars";
    status.style.color = "red";
    info.innerText = "";
    return;
  }

  status.innerText = "Status: Changing password...";
  status.style.color = "orange";
  info.innerText = "";

  fetch('/setap?pass=' + encodeURIComponent(pass))
    .then(response => response.text())
    .then(data => {
	  status.innerText = "Status: " + data;
	  status.style.color = "green";

	  info.innerText = "The web page will close.\nReconnect to Smart Stand using the new password.\nPassword has been successfully changed.";

	  location.reload(); // reload immediately
	})
    .catch(error => {
      status.innerText = "Status: Error";
      status.style.color = "red";
      info.innerText = "";
    });
}

function updateButtons() {
  fetch('/status')
    .then(resp => resp.json())
    .then(data => {
      let status = document.getElementById('status');
      if(data.connected) {
        document.getElementById('connectBtn').disabled = true;
        document.getElementById('disconnectBtn').disabled = false;

        document.getElementById('ssidName').innerText =
          "Connected to: " + data.ssid;

        status.innerText =
          "Status: Connected! IP: " + data.ip;
        status.style.color = "green";

      } else {
        document.getElementById('connectBtn').disabled = false;
        document.getElementById('disconnectBtn').disabled = true;

        document.getElementById('ssidName').innerText = "";

        status.innerText = "Status: Idle";
        status.style.color = "blue";
      }
    });
}

function connectWiFi() {
  let ssid = document.getElementById('ssid').value;
  let password = document.getElementById('password').value;
  let status = document.getElementById('status');
  let btn = document.getElementById('connectBtn');

  btn.disabled = true;
  status.innerText = "Status: Connecting...";
  status.style.color = "orange";

  fetch('/connect?ssid=' + encodeURIComponent(ssid) + '&password=' + encodeURIComponent(password))
    .then(response => response.text())
    .then(data => {
      status.innerText = "Status: " + data;
      status.style.color = data.includes("Connected") ? "green" : "red";
      updateButtons();
    })
    .catch(error => {
      status.innerText = "Status: Error";
      status.style.color = "red";
      updateButtons();
    });
}

function disconnectWiFi() {
  let status = document.getElementById('status');
  let btn = document.getElementById('disconnectBtn');

  status.innerText = "Status: Disconnecting...";
  status.style.color = "orange";
  btn.disabled = true;

  fetch('/disconnect')
    .then(response => response.text())
    .then(data => {
      status.innerText = "Status: " + data;
      status.style.color = "red";
      updateButtons();
    })
    .catch(error => {
      status.innerText = "Status: Error";
      status.style.color = "red";
      updateButtons();
    });
}

// update buttons on page load and every second
updateButtons();
setInterval(updateButtons, 1000);
</script>

</body>
</html>
)rawliteral";

#endif
