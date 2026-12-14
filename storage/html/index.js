window.saveSettings = function () {

    var wifi_ssid = document.getElementById("wifi_ssid").value;
    var pass = document.getElementById("wifi_pass").value;
    var time = document.getElementById("interval").value;
    var mode = document.getElementById("wifi_mode").value;
    var broker = document.getElementById("broker").value;
    var lPath = document.getElementById("log_path").value;

    fetch("/config", {
        method: "POST",
        body: JSON.stringify({
            wifi_name: wifi_ssid,
            wifi_password: pass,
            time: parseInt(time, 10),
            wifi_mode: mode,
            mqtt_broker_address: broker,
            log_path: lPath
        }),
        headers: {
            "Content-type": "application/json; charset=UTF-8"
        }
    });
}
