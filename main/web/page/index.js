"use strict";

var last_permille = 0;

function pwr_add(v) {
    last_permille = last_permille + v;
    if (last_permille < 0) last_permille = 0;
    if (last_permille > 1000) last_permille = 1000;
    var xmlHttp = new XMLHttpRequest();
    xmlHttp.open("POST", "/api/pwr" + last_permille, true); // true for asynchronous 
    xmlHttp.send(null);
}

function req_rt_data() {
    var xmlHttp = new XMLHttpRequest();
    xmlHttp.onreadystatechange = function () {
        if (xmlHttp.readyState == 4 && xmlHttp.status == 200)
            rt_data_cb(xmlHttp.responseText);
    }
    xmlHttp.open("GET", "/api/rtd", true); // true for asynchronous 
    xmlHttp.send(null);
}

function logAppend(m) {
    var d = new Date();
    document.getElementById('messageLog').innerHTML += "<a style=\"color:blue;font-size:12px\">" +
        d.toLocaleTimeString('en-US', { hour12: false }) + "." + ('00' + d.getMilliseconds()).slice(-3) +
        ": </a><a style=\"font-size:12px\">" +
        m +
        "</a><br/>";
    var elem = document.getElementById('messageLog');
    elem.scrollTop = elem.scrollHeight;
}

function rt_data_cb(resp) {
    const obj = JSON.parse(resp);

    document.getElementById("rtd_tp0").innerHTML = (obj.tp0).toFixed(0);
    document.getElementById("rtd_tp1").innerHTML = (obj.tp1).toFixed(0);
    document.getElementById("rtd_tp2").innerHTML = (obj.tp2).toFixed(0);
    document.getElementById("rtd_btn").innerHTML = (obj.btn).toFixed(0);
    document.getElementById("rtd_btn_tp0").innerHTML = (obj.btn_tp0).toFixed(0);
    document.getElementById("rtd_btn_tp1").innerHTML = (obj.btn_tp1).toFixed(0);
    document.getElementById("rtd_btn_tp2").innerHTML = (obj.btn_tp2).toFixed(0);
    document.getElementById("rtd_pwr_perc").innerHTML = (obj.pwr_perc * 0.1).toFixed(1) + "%";
    document.getElementById("rtd_pwr").innerHTML = (obj.pwr * 0.1).toFixed(1) + "W";
    last_permille = obj.pwr_perc;

    if (obj.hasOwnProperty("console")) {
        logAppend(obj.console);
    }
}

function startUpload() {
    document.getElementById("status").innerHTML = "Downloading...";
    var otafile = document.getElementById("otafile").files;
    var file = otafile[0];
    var xhr = new XMLHttpRequest();
    xhr.onreadystatechange = function () {
        if (xhr.readyState == 4) {
            if (xhr.status == 200) {
                // document.open();
                // document.write(xhr.responseText);
                document.getElementById("status").innerHTML = xhr.responseText;
                // document.close();
            } else if (xhr.status == 0) {
                alert("Server closed the connection");
                location.reload();
            } else {
                alert(xhr.status + " Error!\n" + xhr.responseText);
                location.reload();
            }
        }
    };
    xhr.upload.onprogress = function (e) { document.getElementById("status").innerHTML = ((e.loaded / e.total * 100).toFixed(0)) + "%"; };
    xhr.open("POST", "/update", true);
    xhr.send(file);
}

window.onload = function () {
    setInterval(req_rt_data, 250);
}

window.startUpload = startUpload;
window.pwr_add = pwr_add;