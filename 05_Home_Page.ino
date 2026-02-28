// ---------------- Web UI (dark theme) ----------------
void HOME_PAGE(EthernetClient &client){
  client.println(F(" <!DOCTYPE html> "));
  client.println(F(" <html>  "));
  client.println(F(" <head>  "));
  client.println(F(" <meta charset='utf-8' />  "));
  client.println(F(" <title>System Sensor Sound & Visual</title> "));
  
  client.println(F(" <style> "));
  client.println(F(" body { background:#0b1220; color:white; font-family:'Segoe UI', Arial, sans-serif; margin:0; padding:0; text-align:center; }  "));
  client.println(F(" .header { background:#0f1b33; padding:25px 0 5px 0; font-size:34px; font-weight:800; letter-spacing:2px; color:#8ab4ff; } "));
  client.println(F(" .subheader { background:#0f1b33; padding-bottom:18px; font-size:16px; color:#6fa3ff; letter-spacing:1px; }  "));
  client.println(F(" .menu-bar { border: 0px solid grey; background:#0d1627; padding:12px 25px; font-size:16px; margin-bottom:25px; display:flex; justify-content:center; align-items:center; }  "));
  client.println(F(" .menu {  margin-left: 10px; margin-right: 10px; border: 0px solid grey; width:250px;  justify-content: center;  display:flex; gap:10px; } "));
  client.println(F(" .menu a { color:#c4d6ff; text-decoration:none; padding:0 8px; } "));
  client.println(F(" .menu a:hover { color:white; }  "));
  client.println(F(" #waktu {  justify-content: center; font-size:16px; color:#9ec0ff; opacity:0.95; letter-spacing:1px; } "));
  client.println(F(" .flex-row { display:flex; justify-content:center; gap:40px; margin-top:20px; flex-wrap:wrap; }  "));
  client.println(F(" .sensor-box { background:#111b2e; width:350px; padding:25px; border-radius:18px; box-shadow:0 0 20px rgba(0,0,0,0.45); text-align:left; } "));
  client.println(F(" .trow { display:table-row; margin-bottom:8px; } "));
  client.println(F(" .tcell { display:table-cell; padding:8px 5px; font-size:20px; } "));
  client.println(F(" .label { width:130px; } "));
  client.println(F(" .colon { width:25px; text-align:center; } "));
  client.println(F(" .value { color:#ffffff; } "));
  client.println(F(" .ht-box { background:#111b2e; width:350px; padding:30px; border-radius:18px; box-shadow:0 0 20px rgba(0,0,0,0.45); display:flex; justify-content:space-between; align-items:center; } "));
  client.println(F(" .humidity { border: 0px solid grey; font-size:32px;  width:170px; height:120px; display: flex; font-weight:bold; color:#7fd3ff;  justify-content:center; align-items: flex-end; } "));
  client.println(F(" .temp { border: 0px solid grey; font-size:90px; width:195px; height:120px; display: flex; color:#ffe4a8; justify-content:center; align-items: center; font-weight:bold; opacity:0.9;  } "));
  client.println(F(" </style>  "));
  
  client.println(F(" <script>  "));
  client.println(F(" function updateData() { "));
  client.println(F("      fetch('/api/sensor')  "));
  client.println(F("      .then(r => r.json())  "));
  client.println(F("      .then(d => {  "));
  
  // --- UPDATE SENSOR ---
  client.println(F("          document.getElementById('audio').textContent  = d.audio;  "));
  client.println(F("          document.getElementById('visual').textContent = d.visual; "));
  client.println(F("          document.getElementById('sx').textContent     = d.sx; "));
  client.println(F("          document.getElementById('sy').textContent     = d.sy; "));
  client.println(F("          document.getElementById('strs').textContent   = d.strs; "));
  client.println(F("          document.getElementById('hum_big').textContent  = d.hum + '%';  "));
  client.println(F("          document.getElementById('temp_big').textContent = d.temp + '°C';  "));

  // --- UPDATE WAKTU DARI JSON ---
  // Pastikan JSON Anda mengirim key "waktu"
  client.println(F("          if(d.waktu) { "));
  client.println(F("             document.getElementById('waktu').textContent = d.waktu; "));
  client.println(F("          } "));
  
  client.println(F("      }); "));
  client.println(F(" } "));
  
  // Hanya menjalankan updateData, fungsi updateTime sudah dihapus
  client.println(F(" setInterval(updateData, 500);  "));
  client.println(F(" </script> "));
  
  client.println(F(" </head> "));
  
  client.println(F(" <body>  "));
  
  client.println(F(" <div class='header'>"));client.println(nambi);client.println(F("</div>  "));
  client.println(F(" <div class='subheader'>SYSTEM SENSOR AV</div> "));
  
  client.println(F(" <div class='menu-bar'>  "));
  client.println(F("      <div class='menu'>  "));
  client.println(F("          <a href='/'>Home</a> |  "));
  client.println(F("          <a href='/setting'>Setting</a> |  "));
  client.println(F("          <a href='/log'>Log</a>  "));
  client.println(F("      </div>  "));
  
  client.println(F("      <div class='menu'>  "));
  // Placeholder awal sebelum data JSON masuk
  client.println(F("      <div id='waktu'>Loading...</div>  "));
  client.println(F("      </div>  "));
  client.println(F(" </div>  "));
  
  
  client.println(F(" <div class='flex-row'>  "));
  
  client.println(F("      "));
  client.println(F("      <div class='sensor-box'>  "));
  
  client.println(F("          <div class='trow'>  "));
  client.println(F("              <div class='tcell label'>Audio</div>  "));
  client.println(F("              <div class='tcell colon'>:</div>  "));
  client.println(F("              <div class='tcell value'><span id='audio'>--</span> dBC</div> "));
  client.println(F("          </div>  "));
  
  client.println(F("          <div class='trow'>  "));
  client.println(F("              <div class='tcell label'>Visual</div> "));
  client.println(F("              <div class='tcell colon'>:</div>  "));
  client.println(F("              <div class='tcell value'><span id='visual'>--</span> FI</div> "));
  client.println(F("          </div>  "));
  
  client.println(F("          <div class='trow'>  "));
  client.println(F("              <div class='tcell label'>Sensor X</div> "));
  client.println(F("              <div class='tcell colon'>:</div>  "));
  client.println(F("              <div class='tcell value'><span id='sx'>--</span></div>  "));
  client.println(F("          </div>  "));
  
  client.println(F("          <div class='trow'>  "));
  client.println(F("              <div class='tcell label'>Sensor Y</div> "));
  client.println(F("              <div class='tcell colon'>:</div>  "));
  client.println(F("              <div class='tcell value'><span id='sy'>--</span></div>  "));
  client.println(F("          </div>  "));
  
  client.println(F("          <div class='trow'>  "));
  client.println(F("              <div class='tcell label'>Run Script</div> "));
  client.println(F("              <div class='tcell colon'>:</div>  "));
  client.println(F("              <div class='tcell value'><span id='strs'>--</span></div>  "));
  client.println(F("          </div>  "));
  
  client.println(F("      </div>  "));
  
  client.println(F("      "));
  client.println(F("      <div class='ht-box'>  "));
  client.println(F("          <div class='temp' id='temp_big'>--°C</div>  "));
  client.println(F("          <div class='humidity' id='hum_big'>--%</div>  "));
  client.println(F("      </div>  "));
  
  client.println(F(" </div>  "));
  
  client.println(F(" </body> "));
  client.println(F(" </html> "));
}