void halaman_grafik_leftlow(EthernetClient &client) {
    String labels = "";
    String values = "";
    String limitValues = ""; 
    float lastIndicator = 0.0;
    
    // --- QUERY DATA (LIMIT 30) ---
    if (dbAvailable && xSemaphoreTake(dbMutex, pdMS_TO_TICKS(2000))) {
        sqlite3_stmt *stmt = NULL;
        const char* sql = "SELECT LL FROM logdata ORDER BY rowid DESC LIMIT 30"; 
        
        if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) == SQLITE_OK) {
            bool first = true;
            bool isLatestData = true;

            while (sqlite3_step(stmt) == SQLITE_ROW) {
                const char* rawData = (const char*)sqlite3_column_text(stmt, 0);
                String tStr = "";
                float val = 0.0;
                float currentInd = 0.0;

                // --- LOGIKA PARSING ---
                if (rawData) {
                    String rawStr = String(rawData);
                    int p1 = rawStr.indexOf('|');
                    int p2 = rawStr.indexOf('|', p1 + 1);
                    
                    if (p1 != -1) {
                        tStr = rawStr.substring(0, p1);
                        if(tStr.length() >= 16) {
                           tStr = tStr.substring(8, 10) + "-" + tStr.substring(5, 7) + " " + tStr.substring(11, 16);
                        }

                        if (p2 != -1) {
                            val = rawStr.substring(p1 + 1, p2).toFloat();
                            currentInd = rawStr.substring(p2 + 1).toFloat();
                        } else {
                            val = rawStr.substring(p1 + 1).toFloat();
                        }
                    } else {
                        val = rawStr.toFloat();
                        tStr = "-";
                    }
                }

                if (isLatestData) {
                    lastIndicator = currentInd; 
                    isLatestData = false;
                }

                if (!first) {
                    labels = String("'") + tStr + "'," + labels;
                    values = String(val, 1) + "," + values;
                    limitValues = String(currentInd, 1) + "," + limitValues; 
                } else {
                    labels = String("'") + tStr + "'";
                    values = String(val, 1);
                    limitValues = String(currentInd, 1);
                    first = false;
                }
            }
        }
        sqlite3_finalize(stmt);
        xSemaphoreGive(dbMutex);
    }

    // --- HTML OUTPUT ---
    client.println(F("HTTP/1.1 200 OK"));
    client.println(F("Content-Type: text/html"));
    client.println(F("Connection: close"));
    client.println();
    
    client.println(F("<!DOCTYPE html><html><head>"));
    client.println(F("<meta charset='UTF-8'><meta name='viewport' content='width=device-width, initial-scale=1.0'>"));
    client.println(F("<title>Left Low History</title>"));
    client.println(F("<style>"));
    client.println(F("  body { background-color: #0b1220; color: #fff; font-family: Arial, sans-serif; display: flex; flex-direction: column; align-items: center; margin: 0; padding: 20px; }"));
    client.println(F("  .chart-box { position: relative; width: 100%; max-width: 900px; height: 500px; background: #0f1b33; padding: 10px; border-radius: 10px; box-shadow: 0 0 20px rgba(0,0,0,0.5); }"));
    client.println(F("  canvas { width: 100%; height: 100%; }"));
    client.println(F("  .btn-back { background: #1e90ff; color: white; text-decoration: none; padding: 8px 15px; border-radius: 5px; font-size: 14px; margin-bottom: 20px; display: inline-block; }"));
    client.println(F("</style></head><body>"));
    
    client.println(F("<a href='/log' class='btn-back'>&larr; Kembali</a>"));
    client.println(F("<h2>Left Low History</h2>"));
    
    client.println(F("<div class='chart-box'><canvas id='myChart'></canvas></div>"));

    // --- SCRIPT JAVASCRIPT ---
    client.println(F("<script>"));
    client.print(F("  const lbls = [")); client.print(labels); client.println(F("];"));
    client.print(F("  const vals = [")); client.print(values); client.println(F("];"));
    client.print(F("  const refVals = [")); client.print(limitValues); client.println(F("];"));
    
    client.println(F("  function drawChart() {"));
    client.println(F("    const cvs = document.getElementById('myChart');"));
    client.println(F("    const ctx = cvs.getContext('2d');"));
    client.println(F("    const rect = cvs.getBoundingClientRect();"));
    client.println(F("    cvs.width = rect.width; cvs.height = rect.height;"));
    client.println(F("    const w = cvs.width; const h = cvs.height;"));
    
    client.println(F("    const padLeft=40; const padRight=20; const padTop=40; const padBottom=100;"));
    
    // --- 1. SKALA GRAFIK (Perbaikan Logika Range) ---
    // Cari nilai Max dan Min dari (Ref + 2) dan (Ref - 2)
    client.println(F("    let maxRef = Math.max(...refVals) + 2;")); 
    client.println(F("    let minRef = Math.min(...refVals) - 2;"));
    
    client.println(F("    let maxData = vals.length ? Math.max(...vals) : 100;"));
    client.println(F("    let minData = vals.length ? Math.min(...vals) : 0;"));
    
    // Gabungkan range data dan range limit agar semua masuk frame
    client.println(F("    let max = Math.max(maxData, maxRef) + 3;")); 
    client.println(F("    let min = Math.min(minData, minRef) - 3;"));
    client.println(F("    const range = max - min || 10;"));

    client.println(F("    const getX = (i) => padLeft + (i * (w - padLeft - padRight) / (lbls.length - 1 || 1));"));
    client.println(F("    const getY = (v) => h - padBottom - ((v - min) / range * (h - padBottom - padTop));"));

    // Gambar Grid
    client.println(F("    ctx.fillStyle='#0f1b33'; ctx.fillRect(0,0,w,h);"));
    client.println(F("    ctx.lineWidth=1; ctx.font='11px Arial'; ctx.textAlign='right';"));
    // Grid lebih rapat (dibagi 8) supaya lebih enak dibaca range kecilnya
    client.println(F("    for(let i=0; i<=8; i++){"));
    client.println(F("      let v = min + (range*(i/8)); let y = getY(v);"));
    client.println(F("      ctx.strokeStyle='#333'; ctx.beginPath(); ctx.moveTo(padLeft,y); ctx.lineTo(w-padRight,y); ctx.stroke();"));
    client.println(F("      ctx.fillStyle='#ccc'; ctx.fillText(v.toFixed(1), padLeft-5, y+4);"));
    client.println(F("    }"));

    // --- 2. FUNGSI GARIS LIMIT DINAMIS (FIX LOGIKA) ---
    // offset positif untuk batas atas (+2), negatif untuk batas bawah (-2)
    client.println(F("    function drawDynamicLimit(offset, label) {"));
    client.println(F("      if(refVals.length === 0) return;"));
    client.println(F("      ctx.beginPath();"));
    client.println(F("      ctx.strokeStyle='#ff4444'; ctx.lineWidth=2; ctx.setLineDash([5,5]);"));
    client.println(F("      refVals.forEach((r, i) => {"));
    
    // --- PERBAIKAN DI SINI: DITAMBAH OFFSET, BUKAN DIKALI ---
    client.println(F("          let val = r + offset;")); 
    
    client.println(F("          if(i===0) ctx.moveTo(getX(i), getY(val));"));
    client.println(F("          else ctx.lineTo(getX(i), getY(val));"));
    client.println(F("      });"));
    client.println(F("      ctx.stroke();"));
    // Tulis label kecil di ujung kanan data terakhir
    client.println(F("      let lastVal = refVals[refVals.length-1] + offset;"));
    client.println(F("      ctx.fillStyle='#ff4444'; ctx.textAlign='right'; ctx.fillText(label, w-padRight, getY(lastVal)-5);"));
    client.println(F("    }"));


    // Gambar Limit Atas (Ref + 2) dan Bawah (Ref - 2)
    client.println(F("    drawDynamicLimit( "));client.println(toleransidata);client.println(F("    , '');")); 
    client.println(F("    drawDynamicLimit( "));client.println(-toleransidata);client.println(F("   , '');"));

    // --- 3. GAMBAR DATA (BIRU) ---
    client.println(F("    if(vals.length > 0) {"));
    client.println(F("      ctx.beginPath(); ctx.fillStyle='rgba(0, 210, 255, 0.15)';"));
    client.println(F("      ctx.moveTo(getX(0), h-padBottom);"));
    client.println(F("      vals.forEach((v,i)=>ctx.lineTo(getX(i), getY(v)));"));
    client.println(F("      ctx.lineTo(getX(vals.length-1), h-padBottom); ctx.fill();"));
    
    client.println(F("      ctx.beginPath(); ctx.strokeStyle='#00d2ff'; ctx.lineWidth=2; ctx.setLineDash([]);"));
    client.println(F("      vals.forEach((v,i)=>{ if(i==0) ctx.moveTo(getX(i),getY(v)); else ctx.lineTo(getX(i),getY(v)); }); ctx.stroke();"));
    client.println(F("    }"));

    // --- 4. TITIK & NILAI ---
    client.println(F("    ctx.setLineDash([]); ctx.font='11px Arial';"));
    client.println(F("    vals.forEach((v,i)=>{"));
    client.println(F("      let x=getX(i); let y=getY(v);"));
    client.println(F("      ctx.beginPath(); ctx.fillStyle='#fff'; ctx.arc(x,y,3,0,Math.PI*2); ctx.fill();"));
    
    // Tampilkan Nilai Angka
    client.println(F("      ctx.textAlign='center'; ctx.fillStyle='#fff';"));
    client.println(F("      ctx.fillText(v.toFixed(1), x, y - 12);"));
    
    // Label Waktu
    client.println(F("      ctx.save(); ctx.translate(x, h-padBottom+15); ctx.rotate(-Math.PI/4);"));
    client.println(F("      ctx.textAlign='right'; ctx.fillStyle='#aaa'; ctx.font='10px Arial'; ctx.fillText(lbls[i],0,0); ctx.restore();"));
    client.println(F("    });"));
    client.println(F("  }"));
    
    client.println(F("  window.onload=drawChart; window.onresize=drawChart;"));
    client.println(F("</script></body></html>"));
}

void halaman_grafik_leftmid(EthernetClient &client) {
   String labels = "";
    String values = "";
    String limitValues = ""; 
    float lastIndicator = 0.0;
    
    // --- QUERY DATA (LIMIT 30) ---
    if (dbAvailable && xSemaphoreTake(dbMutex, pdMS_TO_TICKS(2000))) {
        sqlite3_stmt *stmt = NULL;
        const char* sql = "SELECT LM FROM logdata ORDER BY rowid DESC LIMIT 30"; 
        
        if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) == SQLITE_OK) {
            bool first = true;
            bool isLatestData = true;

            while (sqlite3_step(stmt) == SQLITE_ROW) {
                const char* rawData = (const char*)sqlite3_column_text(stmt, 0);
                String tStr = "";
                float val = 0.0;
                float currentInd = 0.0;

                // --- LOGIKA PARSING ---
                if (rawData) {
                    String rawStr = String(rawData);
                    int p1 = rawStr.indexOf('|');
                    int p2 = rawStr.indexOf('|', p1 + 1);
                    
                    if (p1 != -1) {
                        tStr = rawStr.substring(0, p1);
                        if(tStr.length() >= 16) {
                           tStr = tStr.substring(8, 10) + "-" + tStr.substring(5, 7) + " " + tStr.substring(11, 16);
                        }

                        if (p2 != -1) {
                            val = rawStr.substring(p1 + 1, p2).toFloat();
                            currentInd = rawStr.substring(p2 + 1).toFloat();
                        } else {
                            val = rawStr.substring(p1 + 1).toFloat();
                        }
                    } else {
                        val = rawStr.toFloat();
                        tStr = "-";
                    }
                }

                if (isLatestData) {
                    lastIndicator = currentInd; 
                    isLatestData = false;
                }

                if (!first) {
                    labels = String("'") + tStr + "'," + labels;
                    values = String(val, 1) + "," + values;
                    limitValues = String(currentInd, 1) + "," + limitValues; 
                } else {
                    labels = String("'") + tStr + "'";
                    values = String(val, 1);
                    limitValues = String(currentInd, 1);
                    first = false;
                }
            }
        }
        sqlite3_finalize(stmt);
        xSemaphoreGive(dbMutex);
    }

    // --- HTML OUTPUT ---
    client.println(F("HTTP/1.1 200 OK"));
    client.println(F("Content-Type: text/html"));
    client.println(F("Connection: close"));
    client.println();
    
    client.println(F("<!DOCTYPE html><html><head>"));
    client.println(F("<meta charset='UTF-8'><meta name='viewport' content='width=device-width, initial-scale=1.0'>"));
    client.println(F("<title>Left Med History</title>"));
    client.println(F("<style>"));
    client.println(F("  body { background-color: #0b1220; color: #fff; font-family: Arial, sans-serif; display: flex; flex-direction: column; align-items: center; margin: 0; padding: 20px; }"));
    client.println(F("  .chart-box { position: relative; width: 100%; max-width: 900px; height: 500px; background: #0f1b33; padding: 10px; border-radius: 10px; box-shadow: 0 0 20px rgba(0,0,0,0.5); }"));
    client.println(F("  canvas { width: 100%; height: 100%; }"));
    client.println(F("  .btn-back { background: #1e90ff; color: white; text-decoration: none; padding: 8px 15px; border-radius: 5px; font-size: 14px; margin-bottom: 20px; display: inline-block; }"));
    client.println(F("</style></head><body>"));
    
    client.println(F("<a href='/log' class='btn-back'>&larr; Kembali</a>"));
    client.println(F("<h2>Left Med History</h2>"));
    
    client.println(F("<div class='chart-box'><canvas id='myChart'></canvas></div>"));

    // --- SCRIPT JAVASCRIPT ---
    client.println(F("<script>"));
    client.print(F("  const lbls = [")); client.print(labels); client.println(F("];"));
    client.print(F("  const vals = [")); client.print(values); client.println(F("];"));
    client.print(F("  const refVals = [")); client.print(limitValues); client.println(F("];"));
    
    client.println(F("  function drawChart() {"));
    client.println(F("    const cvs = document.getElementById('myChart');"));
    client.println(F("    const ctx = cvs.getContext('2d');"));
    client.println(F("    const rect = cvs.getBoundingClientRect();"));
    client.println(F("    cvs.width = rect.width; cvs.height = rect.height;"));
    client.println(F("    const w = cvs.width; const h = cvs.height;"));
    
    client.println(F("    const padLeft=40; const padRight=20; const padTop=40; const padBottom=100;"));
    
    // --- 1. SKALA GRAFIK (Perbaikan Logika Range) ---
    // Cari nilai Max dan Min dari (Ref + 2) dan (Ref - 2)
    client.println(F("    let maxRef = Math.max(...refVals) + 2;")); 
    client.println(F("    let minRef = Math.min(...refVals) - 2;"));
    
    client.println(F("    let maxData = vals.length ? Math.max(...vals) : 100;"));
    client.println(F("    let minData = vals.length ? Math.min(...vals) : 0;"));
    
    // Gabungkan range data dan range limit agar semua masuk frame
    client.println(F("    let max = Math.max(maxData, maxRef) + 3;")); 
    client.println(F("    let min = Math.min(minData, minRef) - 3;"));
    client.println(F("    const range = max - min || 10;"));

    client.println(F("    const getX = (i) => padLeft + (i * (w - padLeft - padRight) / (lbls.length - 1 || 1));"));
    client.println(F("    const getY = (v) => h - padBottom - ((v - min) / range * (h - padBottom - padTop));"));

    // Gambar Grid
    client.println(F("    ctx.fillStyle='#0f1b33'; ctx.fillRect(0,0,w,h);"));
    client.println(F("    ctx.lineWidth=1; ctx.font='11px Arial'; ctx.textAlign='right';"));
    // Grid lebih rapat (dibagi 8) supaya lebih enak dibaca range kecilnya
    client.println(F("    for(let i=0; i<=8; i++){"));
    client.println(F("      let v = min + (range*(i/8)); let y = getY(v);"));
    client.println(F("      ctx.strokeStyle='#333'; ctx.beginPath(); ctx.moveTo(padLeft,y); ctx.lineTo(w-padRight,y); ctx.stroke();"));
    client.println(F("      ctx.fillStyle='#ccc'; ctx.fillText(v.toFixed(1), padLeft-5, y+4);"));
    client.println(F("    }"));

    // --- 2. FUNGSI GARIS LIMIT DINAMIS (FIX LOGIKA) ---
    // offset positif untuk batas atas (+2), negatif untuk batas bawah (-2)
    client.println(F("    function drawDynamicLimit(offset, label) {"));
    client.println(F("      if(refVals.length === 0) return;"));
    client.println(F("      ctx.beginPath();"));
    client.println(F("      ctx.strokeStyle='#ff4444'; ctx.lineWidth=2; ctx.setLineDash([5,5]);"));
    client.println(F("      refVals.forEach((r, i) => {"));
    
    // --- PERBAIKAN DI SINI: DITAMBAH OFFSET, BUKAN DIKALI ---
    client.println(F("          let val = r + offset;")); 
    
    client.println(F("          if(i===0) ctx.moveTo(getX(i), getY(val));"));
    client.println(F("          else ctx.lineTo(getX(i), getY(val));"));
    client.println(F("      });"));
    client.println(F("      ctx.stroke();"));
    // Tulis label kecil di ujung kanan data terakhir
    client.println(F("      let lastVal = refVals[refVals.length-1] + offset;"));
    client.println(F("      ctx.fillStyle='#ff4444'; ctx.textAlign='right'; ctx.fillText(label, w-padRight, getY(lastVal)-5);"));
    client.println(F("    }"));

    // Gambar Limit Atas (Ref + 2) dan Bawah (Ref - 2)
    client.println(F("    drawDynamicLimit(2, '');")); 
    client.println(F("    drawDynamicLimit(-2, '');"));

    // --- 3. GAMBAR DATA (BIRU) ---
    client.println(F("    if(vals.length > 0) {"));
    client.println(F("      ctx.beginPath(); ctx.fillStyle='rgba(0, 210, 255, 0.15)';"));
    client.println(F("      ctx.moveTo(getX(0), h-padBottom);"));
    client.println(F("      vals.forEach((v,i)=>ctx.lineTo(getX(i), getY(v)));"));
    client.println(F("      ctx.lineTo(getX(vals.length-1), h-padBottom); ctx.fill();"));
    
    client.println(F("      ctx.beginPath(); ctx.strokeStyle='#00d2ff'; ctx.lineWidth=2; ctx.setLineDash([]);"));
    client.println(F("      vals.forEach((v,i)=>{ if(i==0) ctx.moveTo(getX(i),getY(v)); else ctx.lineTo(getX(i),getY(v)); }); ctx.stroke();"));
    client.println(F("    }"));

    // --- 4. TITIK & NILAI ---
    client.println(F("    ctx.setLineDash([]); ctx.font='11px Arial';"));
    client.println(F("    vals.forEach((v,i)=>{"));
    client.println(F("      let x=getX(i); let y=getY(v);"));
    client.println(F("      ctx.beginPath(); ctx.fillStyle='#fff'; ctx.arc(x,y,3,0,Math.PI*2); ctx.fill();"));
    
    // Tampilkan Nilai Angka
    client.println(F("      ctx.textAlign='center'; ctx.fillStyle='#fff';"));
    client.println(F("      ctx.fillText(v.toFixed(1), x, y - 12);"));
    
    // Label Waktu
    client.println(F("      ctx.save(); ctx.translate(x, h-padBottom+15); ctx.rotate(-Math.PI/4);"));
    client.println(F("      ctx.textAlign='right'; ctx.fillStyle='#aaa'; ctx.font='10px Arial'; ctx.fillText(lbls[i],0,0); ctx.restore();"));
    client.println(F("    });"));
    client.println(F("  }"));
    
    client.println(F("  window.onload=drawChart; window.onresize=drawChart;"));
    client.println(F("</script></body></html>"));
}

void halaman_grafik_lefthigh(EthernetClient &client) {
    String labels = "";
    String values = "";
    String limitValues = ""; 
    float lastIndicator = 0.0;
    
    // --- QUERY DATA (LIMIT 30) ---
    if (dbAvailable && xSemaphoreTake(dbMutex, pdMS_TO_TICKS(2000))) {
        sqlite3_stmt *stmt = NULL;
        const char* sql = "SELECT LH FROM logdata ORDER BY rowid DESC LIMIT 30"; 
        
        if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) == SQLITE_OK) {
            bool first = true;
            bool isLatestData = true;

            while (sqlite3_step(stmt) == SQLITE_ROW) {
                const char* rawData = (const char*)sqlite3_column_text(stmt, 0);
                String tStr = "";
                float val = 0.0;
                float currentInd = 0.0;

                // --- LOGIKA PARSING ---
                if (rawData) {
                    String rawStr = String(rawData);
                    int p1 = rawStr.indexOf('|');
                    int p2 = rawStr.indexOf('|', p1 + 1);
                    
                    if (p1 != -1) {
                        tStr = rawStr.substring(0, p1);
                        if(tStr.length() >= 16) {
                           tStr = tStr.substring(8, 10) + "-" + tStr.substring(5, 7) + " " + tStr.substring(11, 16);
                        }

                        if (p2 != -1) {
                            val = rawStr.substring(p1 + 1, p2).toFloat();
                            currentInd = rawStr.substring(p2 + 1).toFloat();
                        } else {
                            val = rawStr.substring(p1 + 1).toFloat();
                        }
                    } else {
                        val = rawStr.toFloat();
                        tStr = "-";
                    }
                }

                if (isLatestData) {
                    lastIndicator = currentInd; 
                    isLatestData = false;
                }

                if (!first) {
                    labels = String("'") + tStr + "'," + labels;
                    values = String(val, 1) + "," + values;
                    limitValues = String(currentInd, 1) + "," + limitValues; 
                } else {
                    labels = String("'") + tStr + "'";
                    values = String(val, 1);
                    limitValues = String(currentInd, 1);
                    first = false;
                }
            }
        }
        sqlite3_finalize(stmt);
        xSemaphoreGive(dbMutex);
    }

    // --- HTML OUTPUT ---
    client.println(F("HTTP/1.1 200 OK"));
    client.println(F("Content-Type: text/html"));
    client.println(F("Connection: close"));
    client.println();
    
    client.println(F("<!DOCTYPE html><html><head>"));
    client.println(F("<meta charset='UTF-8'><meta name='viewport' content='width=device-width, initial-scale=1.0'>"));
    client.println(F("<title>Left High History</title>"));
    client.println(F("<style>"));
    client.println(F("  body { background-color: #0b1220; color: #fff; font-family: Arial, sans-serif; display: flex; flex-direction: column; align-items: center; margin: 0; padding: 20px; }"));
    client.println(F("  .chart-box { position: relative; width: 100%; max-width: 900px; height: 500px; background: #0f1b33; padding: 10px; border-radius: 10px; box-shadow: 0 0 20px rgba(0,0,0,0.5); }"));
    client.println(F("  canvas { width: 100%; height: 100%; }"));
    client.println(F("  .btn-back { background: #1e90ff; color: white; text-decoration: none; padding: 8px 15px; border-radius: 5px; font-size: 14px; margin-bottom: 20px; display: inline-block; }"));
    client.println(F("</style></head><body>"));
    
    client.println(F("<a href='/log' class='btn-back'>&larr; Kembali</a>"));
    client.println(F("<h2>Left High History</h2>"));
    
    client.println(F("<div class='chart-box'><canvas id='myChart'></canvas></div>"));

    // --- SCRIPT JAVASCRIPT ---
    client.println(F("<script>"));
    client.print(F("  const lbls = [")); client.print(labels); client.println(F("];"));
    client.print(F("  const vals = [")); client.print(values); client.println(F("];"));
    client.print(F("  const refVals = [")); client.print(limitValues); client.println(F("];"));
    
    client.println(F("  function drawChart() {"));
    client.println(F("    const cvs = document.getElementById('myChart');"));
    client.println(F("    const ctx = cvs.getContext('2d');"));
    client.println(F("    const rect = cvs.getBoundingClientRect();"));
    client.println(F("    cvs.width = rect.width; cvs.height = rect.height;"));
    client.println(F("    const w = cvs.width; const h = cvs.height;"));
    
    client.println(F("    const padLeft=40; const padRight=20; const padTop=40; const padBottom=100;"));
    
    // --- 1. SKALA GRAFIK (Perbaikan Logika Range) ---
    // Cari nilai Max dan Min dari (Ref + 2) dan (Ref - 2)
    client.println(F("    let maxRef = Math.max(...refVals) + 2;")); 
    client.println(F("    let minRef = Math.min(...refVals) - 2;"));
    
    client.println(F("    let maxData = vals.length ? Math.max(...vals) : 100;"));
    client.println(F("    let minData = vals.length ? Math.min(...vals) : 0;"));
    
    // Gabungkan range data dan range limit agar semua masuk frame
    client.println(F("    let max = Math.max(maxData, maxRef) + 3;")); 
    client.println(F("    let min = Math.min(minData, minRef) - 3;"));
    client.println(F("    const range = max - min || 10;"));

    client.println(F("    const getX = (i) => padLeft + (i * (w - padLeft - padRight) / (lbls.length - 1 || 1));"));
    client.println(F("    const getY = (v) => h - padBottom - ((v - min) / range * (h - padBottom - padTop));"));

    // Gambar Grid
    client.println(F("    ctx.fillStyle='#0f1b33'; ctx.fillRect(0,0,w,h);"));
    client.println(F("    ctx.lineWidth=1; ctx.font='11px Arial'; ctx.textAlign='right';"));
    // Grid lebih rapat (dibagi 8) supaya lebih enak dibaca range kecilnya
    client.println(F("    for(let i=0; i<=8; i++){"));
    client.println(F("      let v = min + (range*(i/8)); let y = getY(v);"));
    client.println(F("      ctx.strokeStyle='#333'; ctx.beginPath(); ctx.moveTo(padLeft,y); ctx.lineTo(w-padRight,y); ctx.stroke();"));
    client.println(F("      ctx.fillStyle='#ccc'; ctx.fillText(v.toFixed(1), padLeft-5, y+4);"));
    client.println(F("    }"));

    // --- 2. FUNGSI GARIS LIMIT DINAMIS (FIX LOGIKA) ---
    // offset positif untuk batas atas (+2), negatif untuk batas bawah (-2)
    client.println(F("    function drawDynamicLimit(offset, label) {"));
    client.println(F("      if(refVals.length === 0) return;"));
    client.println(F("      ctx.beginPath();"));
    client.println(F("      ctx.strokeStyle='#ff4444'; ctx.lineWidth=2; ctx.setLineDash([5,5]);"));
    client.println(F("      refVals.forEach((r, i) => {"));
    
    // --- PERBAIKAN DI SINI: DITAMBAH OFFSET, BUKAN DIKALI ---
    client.println(F("          let val = r + offset;")); 
    
    client.println(F("          if(i===0) ctx.moveTo(getX(i), getY(val));"));
    client.println(F("          else ctx.lineTo(getX(i), getY(val));"));
    client.println(F("      });"));
    client.println(F("      ctx.stroke();"));
    // Tulis label kecil di ujung kanan data terakhir
    client.println(F("      let lastVal = refVals[refVals.length-1] + offset;"));
    client.println(F("      ctx.fillStyle='#ff4444'; ctx.textAlign='right'; ctx.fillText(label, w-padRight, getY(lastVal)-5);"));
    client.println(F("    }"));

    // Gambar Limit Atas (Ref + 2) dan Bawah (Ref - 2)
    client.println(F("    drawDynamicLimit(2, '');")); 
    client.println(F("    drawDynamicLimit(-2, '');"));

    // --- 3. GAMBAR DATA (BIRU) ---
    client.println(F("    if(vals.length > 0) {"));
    client.println(F("      ctx.beginPath(); ctx.fillStyle='rgba(0, 210, 255, 0.15)';"));
    client.println(F("      ctx.moveTo(getX(0), h-padBottom);"));
    client.println(F("      vals.forEach((v,i)=>ctx.lineTo(getX(i), getY(v)));"));
    client.println(F("      ctx.lineTo(getX(vals.length-1), h-padBottom); ctx.fill();"));
    
    client.println(F("      ctx.beginPath(); ctx.strokeStyle='#00d2ff'; ctx.lineWidth=2; ctx.setLineDash([]);"));
    client.println(F("      vals.forEach((v,i)=>{ if(i==0) ctx.moveTo(getX(i),getY(v)); else ctx.lineTo(getX(i),getY(v)); }); ctx.stroke();"));
    client.println(F("    }"));

    // --- 4. TITIK & NILAI ---
    client.println(F("    ctx.setLineDash([]); ctx.font='11px Arial';"));
    client.println(F("    vals.forEach((v,i)=>{"));
    client.println(F("      let x=getX(i); let y=getY(v);"));
    client.println(F("      ctx.beginPath(); ctx.fillStyle='#fff'; ctx.arc(x,y,3,0,Math.PI*2); ctx.fill();"));
    
    // Tampilkan Nilai Angka
    client.println(F("      ctx.textAlign='center'; ctx.fillStyle='#fff';"));
    client.println(F("      ctx.fillText(v.toFixed(1), x, y - 12);"));
    
    // Label Waktu
    client.println(F("      ctx.save(); ctx.translate(x, h-padBottom+15); ctx.rotate(-Math.PI/4);"));
    client.println(F("      ctx.textAlign='right'; ctx.fillStyle='#aaa'; ctx.font='10px Arial'; ctx.fillText(lbls[i],0,0); ctx.restore();"));
    client.println(F("    });"));
    client.println(F("  }"));
    
    client.println(F("  window.onload=drawChart; window.onresize=drawChart;"));
    client.println(F("</script></body></html>"));
}

void halaman_grafik_leftveryhigh(EthernetClient &client) {
     String labels = "";
    String values = "";
    String limitValues = ""; 
    float lastIndicator = 0.0;
    
    // --- QUERY DATA (LIMIT 30) ---
    if (dbAvailable && xSemaphoreTake(dbMutex, pdMS_TO_TICKS(2000))) {
        sqlite3_stmt *stmt = NULL;
        const char* sql = "SELECT LVH FROM logdata ORDER BY rowid DESC LIMIT 30"; 
        
        if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) == SQLITE_OK) {
            bool first = true;
            bool isLatestData = true;

            while (sqlite3_step(stmt) == SQLITE_ROW) {
                const char* rawData = (const char*)sqlite3_column_text(stmt, 0);
                String tStr = "";
                float val = 0.0;
                float currentInd = 0.0;

                // --- LOGIKA PARSING ---
                if (rawData) {
                    String rawStr = String(rawData);
                    int p1 = rawStr.indexOf('|');
                    int p2 = rawStr.indexOf('|', p1 + 1);
                    
                    if (p1 != -1) {
                        tStr = rawStr.substring(0, p1);
                        if(tStr.length() >= 16) {
                           tStr = tStr.substring(8, 10) + "-" + tStr.substring(5, 7) + " " + tStr.substring(11, 16);
                        }

                        if (p2 != -1) {
                            val = rawStr.substring(p1 + 1, p2).toFloat();
                            currentInd = rawStr.substring(p2 + 1).toFloat();
                        } else {
                            val = rawStr.substring(p1 + 1).toFloat();
                        }
                    } else {
                        val = rawStr.toFloat();
                        tStr = "-";
                    }
                }

                if (isLatestData) {
                    lastIndicator = currentInd; 
                    isLatestData = false;
                }

                if (!first) {
                    labels = String("'") + tStr + "'," + labels;
                    values = String(val, 1) + "," + values;
                    limitValues = String(currentInd, 1) + "," + limitValues; 
                } else {
                    labels = String("'") + tStr + "'";
                    values = String(val, 1);
                    limitValues = String(currentInd, 1);
                    first = false;
                }
            }
        }
        sqlite3_finalize(stmt);
        xSemaphoreGive(dbMutex);
    }

    // --- HTML OUTPUT ---
    client.println(F("HTTP/1.1 200 OK"));
    client.println(F("Content-Type: text/html"));
    client.println(F("Connection: close"));
    client.println();
    
    client.println(F("<!DOCTYPE html><html><head>"));
    client.println(F("<meta charset='UTF-8'><meta name='viewport' content='width=device-width, initial-scale=1.0'>"));
    client.println(F("<title>Left Very High History</title>"));
    client.println(F("<style>"));
    client.println(F("  body { background-color: #0b1220; color: #fff; font-family: Arial, sans-serif; display: flex; flex-direction: column; align-items: center; margin: 0; padding: 20px; }"));
    client.println(F("  .chart-box { position: relative; width: 100%; max-width: 900px; height: 500px; background: #0f1b33; padding: 10px; border-radius: 10px; box-shadow: 0 0 20px rgba(0,0,0,0.5); }"));
    client.println(F("  canvas { width: 100%; height: 100%; }"));
    client.println(F("  .btn-back { background: #1e90ff; color: white; text-decoration: none; padding: 8px 15px; border-radius: 5px; font-size: 14px; margin-bottom: 20px; display: inline-block; }"));
    client.println(F("</style></head><body>"));
    
    client.println(F("<a href='/log' class='btn-back'>&larr; Kembali</a>"));
    client.println(F("<h2>Left Very High History</h2>"));
    
    client.println(F("<div class='chart-box'><canvas id='myChart'></canvas></div>"));

    // --- SCRIPT JAVASCRIPT ---
    client.println(F("<script>"));
    client.print(F("  const lbls = [")); client.print(labels); client.println(F("];"));
    client.print(F("  const vals = [")); client.print(values); client.println(F("];"));
    client.print(F("  const refVals = [")); client.print(limitValues); client.println(F("];"));
    
    client.println(F("  function drawChart() {"));
    client.println(F("    const cvs = document.getElementById('myChart');"));
    client.println(F("    const ctx = cvs.getContext('2d');"));
    client.println(F("    const rect = cvs.getBoundingClientRect();"));
    client.println(F("    cvs.width = rect.width; cvs.height = rect.height;"));
    client.println(F("    const w = cvs.width; const h = cvs.height;"));
    
    client.println(F("    const padLeft=40; const padRight=20; const padTop=40; const padBottom=100;"));
    
    // --- 1. SKALA GRAFIK (Perbaikan Logika Range) ---
    // Cari nilai Max dan Min dari (Ref + 2) dan (Ref - 2)
    client.println(F("    let maxRef = Math.max(...refVals) + 2;")); 
    client.println(F("    let minRef = Math.min(...refVals) - 2;"));
    
    client.println(F("    let maxData = vals.length ? Math.max(...vals) : 100;"));
    client.println(F("    let minData = vals.length ? Math.min(...vals) : 0;"));
    
    // Gabungkan range data dan range limit agar semua masuk frame
    client.println(F("    let max = Math.max(maxData, maxRef) + 3;")); 
    client.println(F("    let min = Math.min(minData, minRef) - 3;"));
    client.println(F("    const range = max - min || 10;"));

    client.println(F("    const getX = (i) => padLeft + (i * (w - padLeft - padRight) / (lbls.length - 1 || 1));"));
    client.println(F("    const getY = (v) => h - padBottom - ((v - min) / range * (h - padBottom - padTop));"));

    // Gambar Grid
    client.println(F("    ctx.fillStyle='#0f1b33'; ctx.fillRect(0,0,w,h);"));
    client.println(F("    ctx.lineWidth=1; ctx.font='11px Arial'; ctx.textAlign='right';"));
    // Grid lebih rapat (dibagi 8) supaya lebih enak dibaca range kecilnya
    client.println(F("    for(let i=0; i<=8; i++){"));
    client.println(F("      let v = min + (range*(i/8)); let y = getY(v);"));
    client.println(F("      ctx.strokeStyle='#333'; ctx.beginPath(); ctx.moveTo(padLeft,y); ctx.lineTo(w-padRight,y); ctx.stroke();"));
    client.println(F("      ctx.fillStyle='#ccc'; ctx.fillText(v.toFixed(1), padLeft-5, y+4);"));
    client.println(F("    }"));

    // --- 2. FUNGSI GARIS LIMIT DINAMIS (FIX LOGIKA) ---
    // offset positif untuk batas atas (+2), negatif untuk batas bawah (-2)
    client.println(F("    function drawDynamicLimit(offset, label) {"));
    client.println(F("      if(refVals.length === 0) return;"));
    client.println(F("      ctx.beginPath();"));
    client.println(F("      ctx.strokeStyle='#ff4444'; ctx.lineWidth=2; ctx.setLineDash([5,5]);"));
    client.println(F("      refVals.forEach((r, i) => {"));
    
    // --- PERBAIKAN DI SINI: DITAMBAH OFFSET, BUKAN DIKALI ---
    client.println(F("          let val = r + offset;")); 
    
    client.println(F("          if(i===0) ctx.moveTo(getX(i), getY(val));"));
    client.println(F("          else ctx.lineTo(getX(i), getY(val));"));
    client.println(F("      });"));
    client.println(F("      ctx.stroke();"));
    // Tulis label kecil di ujung kanan data terakhir
    client.println(F("      let lastVal = refVals[refVals.length-1] + offset;"));
    client.println(F("      ctx.fillStyle='#ff4444'; ctx.textAlign='right'; ctx.fillText(label, w-padRight, getY(lastVal)-5);"));
    client.println(F("    }"));

    // Gambar Limit Atas (Ref + 2) dan Bawah (Ref - 2)
    client.println(F("    drawDynamicLimit(2, '');")); 
    client.println(F("    drawDynamicLimit(-2, '');"));

    // --- 3. GAMBAR DATA (BIRU) ---
    client.println(F("    if(vals.length > 0) {"));
    client.println(F("      ctx.beginPath(); ctx.fillStyle='rgba(0, 210, 255, 0.15)';"));
    client.println(F("      ctx.moveTo(getX(0), h-padBottom);"));
    client.println(F("      vals.forEach((v,i)=>ctx.lineTo(getX(i), getY(v)));"));
    client.println(F("      ctx.lineTo(getX(vals.length-1), h-padBottom); ctx.fill();"));
    
    client.println(F("      ctx.beginPath(); ctx.strokeStyle='#00d2ff'; ctx.lineWidth=2; ctx.setLineDash([]);"));
    client.println(F("      vals.forEach((v,i)=>{ if(i==0) ctx.moveTo(getX(i),getY(v)); else ctx.lineTo(getX(i),getY(v)); }); ctx.stroke();"));
    client.println(F("    }"));

    // --- 4. TITIK & NILAI ---
    client.println(F("    ctx.setLineDash([]); ctx.font='11px Arial';"));
    client.println(F("    vals.forEach((v,i)=>{"));
    client.println(F("      let x=getX(i); let y=getY(v);"));
    client.println(F("      ctx.beginPath(); ctx.fillStyle='#fff'; ctx.arc(x,y,3,0,Math.PI*2); ctx.fill();"));
    
    // Tampilkan Nilai Angka
    client.println(F("      ctx.textAlign='center'; ctx.fillStyle='#fff';"));
    client.println(F("      ctx.fillText(v.toFixed(1), x, y - 12);"));
    
    // Label Waktu
    client.println(F("      ctx.save(); ctx.translate(x, h-padBottom+15); ctx.rotate(-Math.PI/4);"));
    client.println(F("      ctx.textAlign='right'; ctx.fillStyle='#aaa'; ctx.font='10px Arial'; ctx.fillText(lbls[i],0,0); ctx.restore();"));
    client.println(F("    });"));
    client.println(F("  }"));
    
    client.println(F("  window.onload=drawChart; window.onresize=drawChart;"));
    client.println(F("</script></body></html>"));
}


void halaman_grafik_centerlow(EthernetClient &client) {
     String labels = "";
    String values = "";
    String limitValues = ""; 
    float lastIndicator = 0.0;
    
    // --- QUERY DATA (LIMIT 30) ---
    if (dbAvailable && xSemaphoreTake(dbMutex, pdMS_TO_TICKS(2000))) {
        sqlite3_stmt *stmt = NULL;
        const char* sql = "SELECT CL FROM logdata ORDER BY rowid DESC LIMIT 30"; 
        
        if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) == SQLITE_OK) {
            bool first = true;
            bool isLatestData = true;

            while (sqlite3_step(stmt) == SQLITE_ROW) {
                const char* rawData = (const char*)sqlite3_column_text(stmt, 0);
                String tStr = "";
                float val = 0.0;
                float currentInd = 0.0;

                // --- LOGIKA PARSING ---
                if (rawData) {
                    String rawStr = String(rawData);
                    int p1 = rawStr.indexOf('|');
                    int p2 = rawStr.indexOf('|', p1 + 1);
                    
                    if (p1 != -1) {
                        tStr = rawStr.substring(0, p1);
                        if(tStr.length() >= 16) {
                           tStr = tStr.substring(8, 10) + "-" + tStr.substring(5, 7) + " " + tStr.substring(11, 16);
                        }

                        if (p2 != -1) {
                            val = rawStr.substring(p1 + 1, p2).toFloat();
                            currentInd = rawStr.substring(p2 + 1).toFloat();
                        } else {
                            val = rawStr.substring(p1 + 1).toFloat();
                        }
                    } else {
                        val = rawStr.toFloat();
                        tStr = "-";
                    }
                }

                if (isLatestData) {
                    lastIndicator = currentInd; 
                    isLatestData = false;
                }

                if (!first) {
                    labels = String("'") + tStr + "'," + labels;
                    values = String(val, 1) + "," + values;
                    limitValues = String(currentInd, 1) + "," + limitValues; 
                } else {
                    labels = String("'") + tStr + "'";
                    values = String(val, 1);
                    limitValues = String(currentInd, 1);
                    first = false;
                }
            }
        }
        sqlite3_finalize(stmt);
        xSemaphoreGive(dbMutex);
    }

    // --- HTML OUTPUT ---
    client.println(F("HTTP/1.1 200 OK"));
    client.println(F("Content-Type: text/html"));
    client.println(F("Connection: close"));
    client.println();
    
    client.println(F("<!DOCTYPE html><html><head>"));
    client.println(F("<meta charset='UTF-8'><meta name='viewport' content='width=device-width, initial-scale=1.0'>"));
    client.println(F("<title>Center Low History</title>"));
    client.println(F("<style>"));
    client.println(F("  body { background-color: #0b1220; color: #fff; font-family: Arial, sans-serif; display: flex; flex-direction: column; align-items: center; margin: 0; padding: 20px; }"));
    client.println(F("  .chart-box { position: relative; width: 100%; max-width: 900px; height: 500px; background: #0f1b33; padding: 10px; border-radius: 10px; box-shadow: 0 0 20px rgba(0,0,0,0.5); }"));
    client.println(F("  canvas { width: 100%; height: 100%; }"));
    client.println(F("  .btn-back { background: #1e90ff; color: white; text-decoration: none; padding: 8px 15px; border-radius: 5px; font-size: 14px; margin-bottom: 20px; display: inline-block; }"));
    client.println(F("</style></head><body>"));
    
    client.println(F("<a href='/log' class='btn-back'>&larr; Kembali</a>"));
    client.println(F("<h2>Center Low History</h2>"));
    
    client.println(F("<div class='chart-box'><canvas id='myChart'></canvas></div>"));

    // --- SCRIPT JAVASCRIPT ---
    client.println(F("<script>"));
    client.print(F("  const lbls = [")); client.print(labels); client.println(F("];"));
    client.print(F("  const vals = [")); client.print(values); client.println(F("];"));
    client.print(F("  const refVals = [")); client.print(limitValues); client.println(F("];"));
    
    client.println(F("  function drawChart() {"));
    client.println(F("    const cvs = document.getElementById('myChart');"));
    client.println(F("    const ctx = cvs.getContext('2d');"));
    client.println(F("    const rect = cvs.getBoundingClientRect();"));
    client.println(F("    cvs.width = rect.width; cvs.height = rect.height;"));
    client.println(F("    const w = cvs.width; const h = cvs.height;"));
    
    client.println(F("    const padLeft=40; const padRight=20; const padTop=40; const padBottom=100;"));
    
    // --- 1. SKALA GRAFIK (Perbaikan Logika Range) ---
    // Cari nilai Max dan Min dari (Ref + 2) dan (Ref - 2)
    client.println(F("    let maxRef = Math.max(...refVals) + 2;")); 
    client.println(F("    let minRef = Math.min(...refVals) - 2;"));
    
    client.println(F("    let maxData = vals.length ? Math.max(...vals) : 100;"));
    client.println(F("    let minData = vals.length ? Math.min(...vals) : 0;"));
    
    // Gabungkan range data dan range limit agar semua masuk frame
    client.println(F("    let max = Math.max(maxData, maxRef) + 3;")); 
    client.println(F("    let min = Math.min(minData, minRef) - 3;"));
    client.println(F("    const range = max - min || 10;"));

    client.println(F("    const getX = (i) => padLeft + (i * (w - padLeft - padRight) / (lbls.length - 1 || 1));"));
    client.println(F("    const getY = (v) => h - padBottom - ((v - min) / range * (h - padBottom - padTop));"));

    // Gambar Grid
    client.println(F("    ctx.fillStyle='#0f1b33'; ctx.fillRect(0,0,w,h);"));
    client.println(F("    ctx.lineWidth=1; ctx.font='11px Arial'; ctx.textAlign='right';"));
    // Grid lebih rapat (dibagi 8) supaya lebih enak dibaca range kecilnya
    client.println(F("    for(let i=0; i<=8; i++){"));
    client.println(F("      let v = min + (range*(i/8)); let y = getY(v);"));
    client.println(F("      ctx.strokeStyle='#333'; ctx.beginPath(); ctx.moveTo(padLeft,y); ctx.lineTo(w-padRight,y); ctx.stroke();"));
    client.println(F("      ctx.fillStyle='#ccc'; ctx.fillText(v.toFixed(1), padLeft-5, y+4);"));
    client.println(F("    }"));

    // --- 2. FUNGSI GARIS LIMIT DINAMIS (FIX LOGIKA) ---
    // offset positif untuk batas atas (+2), negatif untuk batas bawah (-2)
    client.println(F("    function drawDynamicLimit(offset, label) {"));
    client.println(F("      if(refVals.length === 0) return;"));
    client.println(F("      ctx.beginPath();"));
    client.println(F("      ctx.strokeStyle='#ff4444'; ctx.lineWidth=2; ctx.setLineDash([5,5]);"));
    client.println(F("      refVals.forEach((r, i) => {"));
    
    // --- PERBAIKAN DI SINI: DITAMBAH OFFSET, BUKAN DIKALI ---
    client.println(F("          let val = r + offset;")); 
    
    client.println(F("          if(i===0) ctx.moveTo(getX(i), getY(val));"));
    client.println(F("          else ctx.lineTo(getX(i), getY(val));"));
    client.println(F("      });"));
    client.println(F("      ctx.stroke();"));
    // Tulis label kecil di ujung kanan data terakhir
    client.println(F("      let lastVal = refVals[refVals.length-1] + offset;"));
    client.println(F("      ctx.fillStyle='#ff4444'; ctx.textAlign='right'; ctx.fillText(label, w-padRight, getY(lastVal)-5);"));
    client.println(F("    }"));

    // Gambar Limit Atas (Ref + 2) dan Bawah (Ref - 2)
    client.println(F("    drawDynamicLimit(2, '');")); 
    client.println(F("    drawDynamicLimit(-2, '');"));

    // --- 3. GAMBAR DATA (BIRU) ---
    client.println(F("    if(vals.length > 0) {"));
    client.println(F("      ctx.beginPath(); ctx.fillStyle='rgba(0, 210, 255, 0.15)';"));
    client.println(F("      ctx.moveTo(getX(0), h-padBottom);"));
    client.println(F("      vals.forEach((v,i)=>ctx.lineTo(getX(i), getY(v)));"));
    client.println(F("      ctx.lineTo(getX(vals.length-1), h-padBottom); ctx.fill();"));
    
    client.println(F("      ctx.beginPath(); ctx.strokeStyle='#00d2ff'; ctx.lineWidth=2; ctx.setLineDash([]);"));
    client.println(F("      vals.forEach((v,i)=>{ if(i==0) ctx.moveTo(getX(i),getY(v)); else ctx.lineTo(getX(i),getY(v)); }); ctx.stroke();"));
    client.println(F("    }"));

    // --- 4. TITIK & NILAI ---
    client.println(F("    ctx.setLineDash([]); ctx.font='11px Arial';"));
    client.println(F("    vals.forEach((v,i)=>{"));
    client.println(F("      let x=getX(i); let y=getY(v);"));
    client.println(F("      ctx.beginPath(); ctx.fillStyle='#fff'; ctx.arc(x,y,3,0,Math.PI*2); ctx.fill();"));
    
    // Tampilkan Nilai Angka
    client.println(F("      ctx.textAlign='center'; ctx.fillStyle='#fff';"));
    client.println(F("      ctx.fillText(v.toFixed(1), x, y - 12);"));
    
    // Label Waktu
    client.println(F("      ctx.save(); ctx.translate(x, h-padBottom+15); ctx.rotate(-Math.PI/4);"));
    client.println(F("      ctx.textAlign='right'; ctx.fillStyle='#aaa'; ctx.font='10px Arial'; ctx.fillText(lbls[i],0,0); ctx.restore();"));
    client.println(F("    });"));
    client.println(F("  }"));
    
    client.println(F("  window.onload=drawChart; window.onresize=drawChart;"));
    client.println(F("</script></body></html>"));
}

void halaman_grafik_centermid(EthernetClient &client) {
     String labels = "";
    String values = "";
    String limitValues = ""; 
    float lastIndicator = 0.0;
    
    // --- QUERY DATA (LIMIT 30) ---
    if (dbAvailable && xSemaphoreTake(dbMutex, pdMS_TO_TICKS(2000))) {
        sqlite3_stmt *stmt = NULL;
        const char* sql = "SELECT CM FROM logdata ORDER BY rowid DESC LIMIT 30"; 
        
        if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) == SQLITE_OK) {
            bool first = true;
            bool isLatestData = true;

            while (sqlite3_step(stmt) == SQLITE_ROW) {
                const char* rawData = (const char*)sqlite3_column_text(stmt, 0);
                String tStr = "";
                float val = 0.0;
                float currentInd = 0.0;

                // --- LOGIKA PARSING ---
                if (rawData) {
                    String rawStr = String(rawData);
                    int p1 = rawStr.indexOf('|');
                    int p2 = rawStr.indexOf('|', p1 + 1);
                    
                    if (p1 != -1) {
                        tStr = rawStr.substring(0, p1);
                        if(tStr.length() >= 16) {
                           tStr = tStr.substring(8, 10) + "-" + tStr.substring(5, 7) + " " + tStr.substring(11, 16);
                        }

                        if (p2 != -1) {
                            val = rawStr.substring(p1 + 1, p2).toFloat();
                            currentInd = rawStr.substring(p2 + 1).toFloat();
                        } else {
                            val = rawStr.substring(p1 + 1).toFloat();
                        }
                    } else {
                        val = rawStr.toFloat();
                        tStr = "-";
                    }
                }

                if (isLatestData) {
                    lastIndicator = currentInd; 
                    isLatestData = false;
                }

                if (!first) {
                    labels = String("'") + tStr + "'," + labels;
                    values = String(val, 1) + "," + values;
                    limitValues = String(currentInd, 1) + "," + limitValues; 
                } else {
                    labels = String("'") + tStr + "'";
                    values = String(val, 1);
                    limitValues = String(currentInd, 1);
                    first = false;
                }
            }
        }
        sqlite3_finalize(stmt);
        xSemaphoreGive(dbMutex);
    }

    // --- HTML OUTPUT ---
    client.println(F("HTTP/1.1 200 OK"));
    client.println(F("Content-Type: text/html"));
    client.println(F("Connection: close"));
    client.println();
    
    client.println(F("<!DOCTYPE html><html><head>"));
    client.println(F("<meta charset='UTF-8'><meta name='viewport' content='width=device-width, initial-scale=1.0'>"));
    client.println(F("<title>Center Med History</title>"));
    client.println(F("<style>"));
    client.println(F("  body { background-color: #0b1220; color: #fff; font-family: Arial, sans-serif; display: flex; flex-direction: column; align-items: center; margin: 0; padding: 20px; }"));
    client.println(F("  .chart-box { position: relative; width: 100%; max-width: 900px; height: 500px; background: #0f1b33; padding: 10px; border-radius: 10px; box-shadow: 0 0 20px rgba(0,0,0,0.5); }"));
    client.println(F("  canvas { width: 100%; height: 100%; }"));
    client.println(F("  .btn-back { background: #1e90ff; color: white; text-decoration: none; padding: 8px 15px; border-radius: 5px; font-size: 14px; margin-bottom: 20px; display: inline-block; }"));
    client.println(F("</style></head><body>"));
    
    client.println(F("<a href='/log' class='btn-back'>&larr; Kembali</a>"));
    client.println(F("<h2>Center Med History</h2>"));
    
    client.println(F("<div class='chart-box'><canvas id='myChart'></canvas></div>"));

    // --- SCRIPT JAVASCRIPT ---
    client.println(F("<script>"));
    client.print(F("  const lbls = [")); client.print(labels); client.println(F("];"));
    client.print(F("  const vals = [")); client.print(values); client.println(F("];"));
    client.print(F("  const refVals = [")); client.print(limitValues); client.println(F("];"));
    
    client.println(F("  function drawChart() {"));
    client.println(F("    const cvs = document.getElementById('myChart');"));
    client.println(F("    const ctx = cvs.getContext('2d');"));
    client.println(F("    const rect = cvs.getBoundingClientRect();"));
    client.println(F("    cvs.width = rect.width; cvs.height = rect.height;"));
    client.println(F("    const w = cvs.width; const h = cvs.height;"));
    
    client.println(F("    const padLeft=40; const padRight=20; const padTop=40; const padBottom=100;"));
    
    // --- 1. SKALA GRAFIK (Perbaikan Logika Range) ---
    // Cari nilai Max dan Min dari (Ref + 2) dan (Ref - 2)
    client.println(F("    let maxRef = Math.max(...refVals) + 2;")); 
    client.println(F("    let minRef = Math.min(...refVals) - 2;"));
    
    client.println(F("    let maxData = vals.length ? Math.max(...vals) : 100;"));
    client.println(F("    let minData = vals.length ? Math.min(...vals) : 0;"));
    
    // Gabungkan range data dan range limit agar semua masuk frame
    client.println(F("    let max = Math.max(maxData, maxRef) + 3;")); 
    client.println(F("    let min = Math.min(minData, minRef) - 3;"));
    client.println(F("    const range = max - min || 10;"));

    client.println(F("    const getX = (i) => padLeft + (i * (w - padLeft - padRight) / (lbls.length - 1 || 1));"));
    client.println(F("    const getY = (v) => h - padBottom - ((v - min) / range * (h - padBottom - padTop));"));

    // Gambar Grid
    client.println(F("    ctx.fillStyle='#0f1b33'; ctx.fillRect(0,0,w,h);"));
    client.println(F("    ctx.lineWidth=1; ctx.font='11px Arial'; ctx.textAlign='right';"));
    // Grid lebih rapat (dibagi 8) supaya lebih enak dibaca range kecilnya
    client.println(F("    for(let i=0; i<=8; i++){"));
    client.println(F("      let v = min + (range*(i/8)); let y = getY(v);"));
    client.println(F("      ctx.strokeStyle='#333'; ctx.beginPath(); ctx.moveTo(padLeft,y); ctx.lineTo(w-padRight,y); ctx.stroke();"));
    client.println(F("      ctx.fillStyle='#ccc'; ctx.fillText(v.toFixed(1), padLeft-5, y+4);"));
    client.println(F("    }"));

    // --- 2. FUNGSI GARIS LIMIT DINAMIS (FIX LOGIKA) ---
    // offset positif untuk batas atas (+2), negatif untuk batas bawah (-2)
    client.println(F("    function drawDynamicLimit(offset, label) {"));
    client.println(F("      if(refVals.length === 0) return;"));
    client.println(F("      ctx.beginPath();"));
    client.println(F("      ctx.strokeStyle='#ff4444'; ctx.lineWidth=2; ctx.setLineDash([5,5]);"));
    client.println(F("      refVals.forEach((r, i) => {"));
    
    // --- PERBAIKAN DI SINI: DITAMBAH OFFSET, BUKAN DIKALI ---
    client.println(F("          let val = r + offset;")); 
    
    client.println(F("          if(i===0) ctx.moveTo(getX(i), getY(val));"));
    client.println(F("          else ctx.lineTo(getX(i), getY(val));"));
    client.println(F("      });"));
    client.println(F("      ctx.stroke();"));
    // Tulis label kecil di ujung kanan data terakhir
    client.println(F("      let lastVal = refVals[refVals.length-1] + offset;"));
    client.println(F("      ctx.fillStyle='#ff4444'; ctx.textAlign='right'; ctx.fillText(label, w-padRight, getY(lastVal)-5);"));
    client.println(F("    }"));

    // Gambar Limit Atas (Ref + 2) dan Bawah (Ref - 2)
    client.println(F("    drawDynamicLimit(2, '');")); 
    client.println(F("    drawDynamicLimit(-2, '');"));

    // --- 3. GAMBAR DATA (BIRU) ---
    client.println(F("    if(vals.length > 0) {"));
    client.println(F("      ctx.beginPath(); ctx.fillStyle='rgba(0, 210, 255, 0.15)';"));
    client.println(F("      ctx.moveTo(getX(0), h-padBottom);"));
    client.println(F("      vals.forEach((v,i)=>ctx.lineTo(getX(i), getY(v)));"));
    client.println(F("      ctx.lineTo(getX(vals.length-1), h-padBottom); ctx.fill();"));
    
    client.println(F("      ctx.beginPath(); ctx.strokeStyle='#00d2ff'; ctx.lineWidth=2; ctx.setLineDash([]);"));
    client.println(F("      vals.forEach((v,i)=>{ if(i==0) ctx.moveTo(getX(i),getY(v)); else ctx.lineTo(getX(i),getY(v)); }); ctx.stroke();"));
    client.println(F("    }"));

    // --- 4. TITIK & NILAI ---
    client.println(F("    ctx.setLineDash([]); ctx.font='11px Arial';"));
    client.println(F("    vals.forEach((v,i)=>{"));
    client.println(F("      let x=getX(i); let y=getY(v);"));
    client.println(F("      ctx.beginPath(); ctx.fillStyle='#fff'; ctx.arc(x,y,3,0,Math.PI*2); ctx.fill();"));
    
    // Tampilkan Nilai Angka
    client.println(F("      ctx.textAlign='center'; ctx.fillStyle='#fff';"));
    client.println(F("      ctx.fillText(v.toFixed(1), x, y - 12);"));
    
    // Label Waktu
    client.println(F("      ctx.save(); ctx.translate(x, h-padBottom+15); ctx.rotate(-Math.PI/4);"));
    client.println(F("      ctx.textAlign='right'; ctx.fillStyle='#aaa'; ctx.font='10px Arial'; ctx.fillText(lbls[i],0,0); ctx.restore();"));
    client.println(F("    });"));
    client.println(F("  }"));
    
    client.println(F("  window.onload=drawChart; window.onresize=drawChart;"));
    client.println(F("</script></body></html>"));
}

void halaman_grafik_centerhigh(EthernetClient &client) {
     String labels = "";
    String values = "";
    String limitValues = ""; 
    float lastIndicator = 0.0;
    
    // --- QUERY DATA (LIMIT 30) ---
    if (dbAvailable && xSemaphoreTake(dbMutex, pdMS_TO_TICKS(2000))) {
        sqlite3_stmt *stmt = NULL;
        const char* sql = "SELECT CH FROM logdata ORDER BY rowid DESC LIMIT 30"; 
        
        if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) == SQLITE_OK) {
            bool first = true;
            bool isLatestData = true;

            while (sqlite3_step(stmt) == SQLITE_ROW) {
                const char* rawData = (const char*)sqlite3_column_text(stmt, 0);
                String tStr = "";
                float val = 0.0;
                float currentInd = 0.0;

                // --- LOGIKA PARSING ---
                if (rawData) {
                    String rawStr = String(rawData);
                    int p1 = rawStr.indexOf('|');
                    int p2 = rawStr.indexOf('|', p1 + 1);
                    
                    if (p1 != -1) {
                        tStr = rawStr.substring(0, p1);
                        if(tStr.length() >= 16) {
                           tStr = tStr.substring(8, 10) + "-" + tStr.substring(5, 7) + " " + tStr.substring(11, 16);
                        }

                        if (p2 != -1) {
                            val = rawStr.substring(p1 + 1, p2).toFloat();
                            currentInd = rawStr.substring(p2 + 1).toFloat();
                        } else {
                            val = rawStr.substring(p1 + 1).toFloat();
                        }
                    } else {
                        val = rawStr.toFloat();
                        tStr = "-";
                    }
                }

                if (isLatestData) {
                    lastIndicator = currentInd; 
                    isLatestData = false;
                }

                if (!first) {
                    labels = String("'") + tStr + "'," + labels;
                    values = String(val, 1) + "," + values;
                    limitValues = String(currentInd, 1) + "," + limitValues; 
                } else {
                    labels = String("'") + tStr + "'";
                    values = String(val, 1);
                    limitValues = String(currentInd, 1);
                    first = false;
                }
            }
        }
        sqlite3_finalize(stmt);
        xSemaphoreGive(dbMutex);
    }

    // --- HTML OUTPUT ---
    client.println(F("HTTP/1.1 200 OK"));
    client.println(F("Content-Type: text/html"));
    client.println(F("Connection: close"));
    client.println();
    
    client.println(F("<!DOCTYPE html><html><head>"));
    client.println(F("<meta charset='UTF-8'><meta name='viewport' content='width=device-width, initial-scale=1.0'>"));
    client.println(F("<title>Center High History</title>"));
    client.println(F("<style>"));
    client.println(F("  body { background-color: #0b1220; color: #fff; font-family: Arial, sans-serif; display: flex; flex-direction: column; align-items: center; margin: 0; padding: 20px; }"));
    client.println(F("  .chart-box { position: relative; width: 100%; max-width: 900px; height: 500px; background: #0f1b33; padding: 10px; border-radius: 10px; box-shadow: 0 0 20px rgba(0,0,0,0.5); }"));
    client.println(F("  canvas { width: 100%; height: 100%; }"));
    client.println(F("  .btn-back { background: #1e90ff; color: white; text-decoration: none; padding: 8px 15px; border-radius: 5px; font-size: 14px; margin-bottom: 20px; display: inline-block; }"));
    client.println(F("</style></head><body>"));
    
    client.println(F("<a href='/log' class='btn-back'>&larr; Kembali</a>"));
    client.println(F("<h2>Center High History</h2>"));
    
    client.println(F("<div class='chart-box'><canvas id='myChart'></canvas></div>"));

    // --- SCRIPT JAVASCRIPT ---
    client.println(F("<script>"));
    client.print(F("  const lbls = [")); client.print(labels); client.println(F("];"));
    client.print(F("  const vals = [")); client.print(values); client.println(F("];"));
    client.print(F("  const refVals = [")); client.print(limitValues); client.println(F("];"));
    
    client.println(F("  function drawChart() {"));
    client.println(F("    const cvs = document.getElementById('myChart');"));
    client.println(F("    const ctx = cvs.getContext('2d');"));
    client.println(F("    const rect = cvs.getBoundingClientRect();"));
    client.println(F("    cvs.width = rect.width; cvs.height = rect.height;"));
    client.println(F("    const w = cvs.width; const h = cvs.height;"));
    
    client.println(F("    const padLeft=40; const padRight=20; const padTop=40; const padBottom=100;"));
    
    // --- 1. SKALA GRAFIK (Perbaikan Logika Range) ---
    // Cari nilai Max dan Min dari (Ref + 2) dan (Ref - 2)
    client.println(F("    let maxRef = Math.max(...refVals) + 2;")); 
    client.println(F("    let minRef = Math.min(...refVals) - 2;"));
    
    client.println(F("    let maxData = vals.length ? Math.max(...vals) : 100;"));
    client.println(F("    let minData = vals.length ? Math.min(...vals) : 0;"));
    
    // Gabungkan range data dan range limit agar semua masuk frame
    client.println(F("    let max = Math.max(maxData, maxRef) + 3;")); 
    client.println(F("    let min = Math.min(minData, minRef) - 3;"));
    client.println(F("    const range = max - min || 10;"));

    client.println(F("    const getX = (i) => padLeft + (i * (w - padLeft - padRight) / (lbls.length - 1 || 1));"));
    client.println(F("    const getY = (v) => h - padBottom - ((v - min) / range * (h - padBottom - padTop));"));

    // Gambar Grid
    client.println(F("    ctx.fillStyle='#0f1b33'; ctx.fillRect(0,0,w,h);"));
    client.println(F("    ctx.lineWidth=1; ctx.font='11px Arial'; ctx.textAlign='right';"));
    // Grid lebih rapat (dibagi 8) supaya lebih enak dibaca range kecilnya
    client.println(F("    for(let i=0; i<=8; i++){"));
    client.println(F("      let v = min + (range*(i/8)); let y = getY(v);"));
    client.println(F("      ctx.strokeStyle='#333'; ctx.beginPath(); ctx.moveTo(padLeft,y); ctx.lineTo(w-padRight,y); ctx.stroke();"));
    client.println(F("      ctx.fillStyle='#ccc'; ctx.fillText(v.toFixed(1), padLeft-5, y+4);"));
    client.println(F("    }"));

    // --- 2. FUNGSI GARIS LIMIT DINAMIS (FIX LOGIKA) ---
    // offset positif untuk batas atas (+2), negatif untuk batas bawah (-2)
    client.println(F("    function drawDynamicLimit(offset, label) {"));
    client.println(F("      if(refVals.length === 0) return;"));
    client.println(F("      ctx.beginPath();"));
    client.println(F("      ctx.strokeStyle='#ff4444'; ctx.lineWidth=2; ctx.setLineDash([5,5]);"));
    client.println(F("      refVals.forEach((r, i) => {"));
    
    // --- PERBAIKAN DI SINI: DITAMBAH OFFSET, BUKAN DIKALI ---
    client.println(F("          let val = r + offset;")); 
    
    client.println(F("          if(i===0) ctx.moveTo(getX(i), getY(val));"));
    client.println(F("          else ctx.lineTo(getX(i), getY(val));"));
    client.println(F("      });"));
    client.println(F("      ctx.stroke();"));
    // Tulis label kecil di ujung kanan data terakhir
    client.println(F("      let lastVal = refVals[refVals.length-1] + offset;"));
    client.println(F("      ctx.fillStyle='#ff4444'; ctx.textAlign='right'; ctx.fillText(label, w-padRight, getY(lastVal)-5);"));
    client.println(F("    }"));

    // Gambar Limit Atas (Ref + 2) dan Bawah (Ref - 2)
    client.println(F("    drawDynamicLimit(2, '');")); 
    client.println(F("    drawDynamicLimit(-2, '');"));

    // --- 3. GAMBAR DATA (BIRU) ---
    client.println(F("    if(vals.length > 0) {"));
    client.println(F("      ctx.beginPath(); ctx.fillStyle='rgba(0, 210, 255, 0.15)';"));
    client.println(F("      ctx.moveTo(getX(0), h-padBottom);"));
    client.println(F("      vals.forEach((v,i)=>ctx.lineTo(getX(i), getY(v)));"));
    client.println(F("      ctx.lineTo(getX(vals.length-1), h-padBottom); ctx.fill();"));
    
    client.println(F("      ctx.beginPath(); ctx.strokeStyle='#00d2ff'; ctx.lineWidth=2; ctx.setLineDash([]);"));
    client.println(F("      vals.forEach((v,i)=>{ if(i==0) ctx.moveTo(getX(i),getY(v)); else ctx.lineTo(getX(i),getY(v)); }); ctx.stroke();"));
    client.println(F("    }"));

    // --- 4. TITIK & NILAI ---
    client.println(F("    ctx.setLineDash([]); ctx.font='11px Arial';"));
    client.println(F("    vals.forEach((v,i)=>{"));
    client.println(F("      let x=getX(i); let y=getY(v);"));
    client.println(F("      ctx.beginPath(); ctx.fillStyle='#fff'; ctx.arc(x,y,3,0,Math.PI*2); ctx.fill();"));
    
    // Tampilkan Nilai Angka
    client.println(F("      ctx.textAlign='center'; ctx.fillStyle='#fff';"));
    client.println(F("      ctx.fillText(v.toFixed(1), x, y - 12);"));
    
    // Label Waktu
    client.println(F("      ctx.save(); ctx.translate(x, h-padBottom+15); ctx.rotate(-Math.PI/4);"));
    client.println(F("      ctx.textAlign='right'; ctx.fillStyle='#aaa'; ctx.font='10px Arial'; ctx.fillText(lbls[i],0,0); ctx.restore();"));
    client.println(F("    });"));
    client.println(F("  }"));
    
    client.println(F("  window.onload=drawChart; window.onresize=drawChart;"));
    client.println(F("</script></body></html>"));
}

void halaman_grafik_centerveryhigh(EthernetClient &client) {
     String labels = "";
    String values = "";
    String limitValues = ""; 
    float lastIndicator = 0.0;
    
    // --- QUERY DATA (LIMIT 30) ---
    if (dbAvailable && xSemaphoreTake(dbMutex, pdMS_TO_TICKS(2000))) {
        sqlite3_stmt *stmt = NULL;
        const char* sql = "SELECT CVH FROM logdata ORDER BY rowid DESC LIMIT 30"; 
        
        if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) == SQLITE_OK) {
            bool first = true;
            bool isLatestData = true;

            while (sqlite3_step(stmt) == SQLITE_ROW) {
                const char* rawData = (const char*)sqlite3_column_text(stmt, 0);
                String tStr = "";
                float val = 0.0;
                float currentInd = 0.0;

                // --- LOGIKA PARSING ---
                if (rawData) {
                    String rawStr = String(rawData);
                    int p1 = rawStr.indexOf('|');
                    int p2 = rawStr.indexOf('|', p1 + 1);
                    
                    if (p1 != -1) {
                        tStr = rawStr.substring(0, p1);
                        if(tStr.length() >= 16) {
                           tStr = tStr.substring(8, 10) + "-" + tStr.substring(5, 7) + " " + tStr.substring(11, 16);
                        }

                        if (p2 != -1) {
                            val = rawStr.substring(p1 + 1, p2).toFloat();
                            currentInd = rawStr.substring(p2 + 1).toFloat();
                        } else {
                            val = rawStr.substring(p1 + 1).toFloat();
                        }
                    } else {
                        val = rawStr.toFloat();
                        tStr = "-";
                    }
                }

                if (isLatestData) {
                    lastIndicator = currentInd; 
                    isLatestData = false;
                }

                if (!first) {
                    labels = String("'") + tStr + "'," + labels;
                    values = String(val, 1) + "," + values;
                    limitValues = String(currentInd, 1) + "," + limitValues; 
                } else {
                    labels = String("'") + tStr + "'";
                    values = String(val, 1);
                    limitValues = String(currentInd, 1);
                    first = false;
                }
            }
        }
        sqlite3_finalize(stmt);
        xSemaphoreGive(dbMutex);
    }

    // --- HTML OUTPUT ---
    client.println(F("HTTP/1.1 200 OK"));
    client.println(F("Content-Type: text/html"));
    client.println(F("Connection: close"));
    client.println();
    
    client.println(F("<!DOCTYPE html><html><head>"));
    client.println(F("<meta charset='UTF-8'><meta name='viewport' content='width=device-width, initial-scale=1.0'>"));
    client.println(F("<title>Center Very High History</title>"));
    client.println(F("<style>"));
    client.println(F("  body { background-color: #0b1220; color: #fff; font-family: Arial, sans-serif; display: flex; flex-direction: column; align-items: center; margin: 0; padding: 20px; }"));
    client.println(F("  .chart-box { position: relative; width: 100%; max-width: 900px; height: 500px; background: #0f1b33; padding: 10px; border-radius: 10px; box-shadow: 0 0 20px rgba(0,0,0,0.5); }"));
    client.println(F("  canvas { width: 100%; height: 100%; }"));
    client.println(F("  .btn-back { background: #1e90ff; color: white; text-decoration: none; padding: 8px 15px; border-radius: 5px; font-size: 14px; margin-bottom: 20px; display: inline-block; }"));
    client.println(F("</style></head><body>"));
    
    client.println(F("<a href='/log' class='btn-back'>&larr; Kembali</a>"));
    client.println(F("<h2>Center Very High History</h2>"));
    
    client.println(F("<div class='chart-box'><canvas id='myChart'></canvas></div>"));

    // --- SCRIPT JAVASCRIPT ---
    client.println(F("<script>"));
    client.print(F("  const lbls = [")); client.print(labels); client.println(F("];"));
    client.print(F("  const vals = [")); client.print(values); client.println(F("];"));
    client.print(F("  const refVals = [")); client.print(limitValues); client.println(F("];"));
    
    client.println(F("  function drawChart() {"));
    client.println(F("    const cvs = document.getElementById('myChart');"));
    client.println(F("    const ctx = cvs.getContext('2d');"));
    client.println(F("    const rect = cvs.getBoundingClientRect();"));
    client.println(F("    cvs.width = rect.width; cvs.height = rect.height;"));
    client.println(F("    const w = cvs.width; const h = cvs.height;"));
    
    client.println(F("    const padLeft=40; const padRight=20; const padTop=40; const padBottom=100;"));
    
    // --- 1. SKALA GRAFIK (Perbaikan Logika Range) ---
    // Cari nilai Max dan Min dari (Ref + 2) dan (Ref - 2)
    client.println(F("    let maxRef = Math.max(...refVals) + 2;")); 
    client.println(F("    let minRef = Math.min(...refVals) - 2;"));
    
    client.println(F("    let maxData = vals.length ? Math.max(...vals) : 100;"));
    client.println(F("    let minData = vals.length ? Math.min(...vals) : 0;"));
    
    // Gabungkan range data dan range limit agar semua masuk frame
    client.println(F("    let max = Math.max(maxData, maxRef) + 3;")); 
    client.println(F("    let min = Math.min(minData, minRef) - 3;"));
    client.println(F("    const range = max - min || 10;"));

    client.println(F("    const getX = (i) => padLeft + (i * (w - padLeft - padRight) / (lbls.length - 1 || 1));"));
    client.println(F("    const getY = (v) => h - padBottom - ((v - min) / range * (h - padBottom - padTop));"));

    // Gambar Grid
    client.println(F("    ctx.fillStyle='#0f1b33'; ctx.fillRect(0,0,w,h);"));
    client.println(F("    ctx.lineWidth=1; ctx.font='11px Arial'; ctx.textAlign='right';"));
    // Grid lebih rapat (dibagi 8) supaya lebih enak dibaca range kecilnya
    client.println(F("    for(let i=0; i<=8; i++){"));
    client.println(F("      let v = min + (range*(i/8)); let y = getY(v);"));
    client.println(F("      ctx.strokeStyle='#333'; ctx.beginPath(); ctx.moveTo(padLeft,y); ctx.lineTo(w-padRight,y); ctx.stroke();"));
    client.println(F("      ctx.fillStyle='#ccc'; ctx.fillText(v.toFixed(1), padLeft-5, y+4);"));
    client.println(F("    }"));

    // --- 2. FUNGSI GARIS LIMIT DINAMIS (FIX LOGIKA) ---
    // offset positif untuk batas atas (+2), negatif untuk batas bawah (-2)
    client.println(F("    function drawDynamicLimit(offset, label) {"));
    client.println(F("      if(refVals.length === 0) return;"));
    client.println(F("      ctx.beginPath();"));
    client.println(F("      ctx.strokeStyle='#ff4444'; ctx.lineWidth=2; ctx.setLineDash([5,5]);"));
    client.println(F("      refVals.forEach((r, i) => {"));
    
    // --- PERBAIKAN DI SINI: DITAMBAH OFFSET, BUKAN DIKALI ---
    client.println(F("          let val = r + offset;")); 
    
    client.println(F("          if(i===0) ctx.moveTo(getX(i), getY(val));"));
    client.println(F("          else ctx.lineTo(getX(i), getY(val));"));
    client.println(F("      });"));
    client.println(F("      ctx.stroke();"));
    // Tulis label kecil di ujung kanan data terakhir
    client.println(F("      let lastVal = refVals[refVals.length-1] + offset;"));
    client.println(F("      ctx.fillStyle='#ff4444'; ctx.textAlign='right'; ctx.fillText(label, w-padRight, getY(lastVal)-5);"));
    client.println(F("    }"));

    // Gambar Limit Atas (Ref + 2) dan Bawah (Ref - 2)
    client.println(F("    drawDynamicLimit(2, '');")); 
    client.println(F("    drawDynamicLimit(-2, '');"));

    // --- 3. GAMBAR DATA (BIRU) ---
    client.println(F("    if(vals.length > 0) {"));
    client.println(F("      ctx.beginPath(); ctx.fillStyle='rgba(0, 210, 255, 0.15)';"));
    client.println(F("      ctx.moveTo(getX(0), h-padBottom);"));
    client.println(F("      vals.forEach((v,i)=>ctx.lineTo(getX(i), getY(v)));"));
    client.println(F("      ctx.lineTo(getX(vals.length-1), h-padBottom); ctx.fill();"));
    
    client.println(F("      ctx.beginPath(); ctx.strokeStyle='#00d2ff'; ctx.lineWidth=2; ctx.setLineDash([]);"));
    client.println(F("      vals.forEach((v,i)=>{ if(i==0) ctx.moveTo(getX(i),getY(v)); else ctx.lineTo(getX(i),getY(v)); }); ctx.stroke();"));
    client.println(F("    }"));

    // --- 4. TITIK & NILAI ---
    client.println(F("    ctx.setLineDash([]); ctx.font='11px Arial';"));
    client.println(F("    vals.forEach((v,i)=>{"));
    client.println(F("      let x=getX(i); let y=getY(v);"));
    client.println(F("      ctx.beginPath(); ctx.fillStyle='#fff'; ctx.arc(x,y,3,0,Math.PI*2); ctx.fill();"));
    
    // Tampilkan Nilai Angka
    client.println(F("      ctx.textAlign='center'; ctx.fillStyle='#fff';"));
    client.println(F("      ctx.fillText(v.toFixed(1), x, y - 12);"));
    
    // Label Waktu
    client.println(F("      ctx.save(); ctx.translate(x, h-padBottom+15); ctx.rotate(-Math.PI/4);"));
    client.println(F("      ctx.textAlign='right'; ctx.fillStyle='#aaa'; ctx.font='10px Arial'; ctx.fillText(lbls[i],0,0); ctx.restore();"));
    client.println(F("    });"));
    client.println(F("  }"));
    
    client.println(F("  window.onload=drawChart; window.onresize=drawChart;"));
    client.println(F("</script></body></html>"));
}

void halaman_grafik_rightlow(EthernetClient &client) {
     String labels = "";
    String values = "";
    String limitValues = ""; 
    float lastIndicator = 0.0;
    
    // --- QUERY DATA (LIMIT 30) ---
    if (dbAvailable && xSemaphoreTake(dbMutex, pdMS_TO_TICKS(2000))) {
        sqlite3_stmt *stmt = NULL;
        const char* sql = "SELECT RL FROM logdata ORDER BY rowid DESC LIMIT 30"; 
        
        if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) == SQLITE_OK) {
            bool first = true;
            bool isLatestData = true;

            while (sqlite3_step(stmt) == SQLITE_ROW) {
                const char* rawData = (const char*)sqlite3_column_text(stmt, 0);
                String tStr = "";
                float val = 0.0;
                float currentInd = 0.0;

                // --- LOGIKA PARSING ---
                if (rawData) {
                    String rawStr = String(rawData);
                    int p1 = rawStr.indexOf('|');
                    int p2 = rawStr.indexOf('|', p1 + 1);
                    
                    if (p1 != -1) {
                        tStr = rawStr.substring(0, p1);
                        if(tStr.length() >= 16) {
                           tStr = tStr.substring(8, 10) + "-" + tStr.substring(5, 7) + " " + tStr.substring(11, 16);
                        }

                        if (p2 != -1) {
                            val = rawStr.substring(p1 + 1, p2).toFloat();
                            currentInd = rawStr.substring(p2 + 1).toFloat();
                        } else {
                            val = rawStr.substring(p1 + 1).toFloat();
                        }
                    } else {
                        val = rawStr.toFloat();
                        tStr = "-";
                    }
                }

                if (isLatestData) {
                    lastIndicator = currentInd; 
                    isLatestData = false;
                }

                if (!first) {
                    labels = String("'") + tStr + "'," + labels;
                    values = String(val, 1) + "," + values;
                    limitValues = String(currentInd, 1) + "," + limitValues; 
                } else {
                    labels = String("'") + tStr + "'";
                    values = String(val, 1);
                    limitValues = String(currentInd, 1);
                    first = false;
                }
            }
        }
        sqlite3_finalize(stmt);
        xSemaphoreGive(dbMutex);
    }

    // --- HTML OUTPUT ---
    client.println(F("HTTP/1.1 200 OK"));
    client.println(F("Content-Type: text/html"));
    client.println(F("Connection: close"));
    client.println();
    
    client.println(F("<!DOCTYPE html><html><head>"));
    client.println(F("<meta charset='UTF-8'><meta name='viewport' content='width=device-width, initial-scale=1.0'>"));
    client.println(F("<title>Right Low History</title>"));
    client.println(F("<style>"));
    client.println(F("  body { background-color: #0b1220; color: #fff; font-family: Arial, sans-serif; display: flex; flex-direction: column; align-items: center; margin: 0; padding: 20px; }"));
    client.println(F("  .chart-box { position: relative; width: 100%; max-width: 900px; height: 500px; background: #0f1b33; padding: 10px; border-radius: 10px; box-shadow: 0 0 20px rgba(0,0,0,0.5); }"));
    client.println(F("  canvas { width: 100%; height: 100%; }"));
    client.println(F("  .btn-back { background: #1e90ff; color: white; text-decoration: none; padding: 8px 15px; border-radius: 5px; font-size: 14px; margin-bottom: 20px; display: inline-block; }"));
    client.println(F("</style></head><body>"));
    
    client.println(F("<a href='/log' class='btn-back'>&larr; Kembali</a>"));
    client.println(F("<h2>Right Low History</h2>"));
    
    client.println(F("<div class='chart-box'><canvas id='myChart'></canvas></div>"));

    // --- SCRIPT JAVASCRIPT ---
    client.println(F("<script>"));
    client.print(F("  const lbls = [")); client.print(labels); client.println(F("];"));
    client.print(F("  const vals = [")); client.print(values); client.println(F("];"));
    client.print(F("  const refVals = [")); client.print(limitValues); client.println(F("];"));
    
    client.println(F("  function drawChart() {"));
    client.println(F("    const cvs = document.getElementById('myChart');"));
    client.println(F("    const ctx = cvs.getContext('2d');"));
    client.println(F("    const rect = cvs.getBoundingClientRect();"));
    client.println(F("    cvs.width = rect.width; cvs.height = rect.height;"));
    client.println(F("    const w = cvs.width; const h = cvs.height;"));
    
    client.println(F("    const padLeft=40; const padRight=20; const padTop=40; const padBottom=100;"));
    
    // --- 1. SKALA GRAFIK (Perbaikan Logika Range) ---
    // Cari nilai Max dan Min dari (Ref + 2) dan (Ref - 2)
    client.println(F("    let maxRef = Math.max(...refVals) + 2;")); 
    client.println(F("    let minRef = Math.min(...refVals) - 2;"));
    
    client.println(F("    let maxData = vals.length ? Math.max(...vals) : 100;"));
    client.println(F("    let minData = vals.length ? Math.min(...vals) : 0;"));
    
    // Gabungkan range data dan range limit agar semua masuk frame
    client.println(F("    let max = Math.max(maxData, maxRef) + 3;")); 
    client.println(F("    let min = Math.min(minData, minRef) - 3;"));
    client.println(F("    const range = max - min || 10;"));

    client.println(F("    const getX = (i) => padLeft + (i * (w - padLeft - padRight) / (lbls.length - 1 || 1));"));
    client.println(F("    const getY = (v) => h - padBottom - ((v - min) / range * (h - padBottom - padTop));"));

    // Gambar Grid
    client.println(F("    ctx.fillStyle='#0f1b33'; ctx.fillRect(0,0,w,h);"));
    client.println(F("    ctx.lineWidth=1; ctx.font='11px Arial'; ctx.textAlign='right';"));
    // Grid lebih rapat (dibagi 8) supaya lebih enak dibaca range kecilnya
    client.println(F("    for(let i=0; i<=8; i++){"));
    client.println(F("      let v = min + (range*(i/8)); let y = getY(v);"));
    client.println(F("      ctx.strokeStyle='#333'; ctx.beginPath(); ctx.moveTo(padLeft,y); ctx.lineTo(w-padRight,y); ctx.stroke();"));
    client.println(F("      ctx.fillStyle='#ccc'; ctx.fillText(v.toFixed(1), padLeft-5, y+4);"));
    client.println(F("    }"));

    // --- 2. FUNGSI GARIS LIMIT DINAMIS (FIX LOGIKA) ---
    // offset positif untuk batas atas (+2), negatif untuk batas bawah (-2)
    client.println(F("    function drawDynamicLimit(offset, label) {"));
    client.println(F("      if(refVals.length === 0) return;"));
    client.println(F("      ctx.beginPath();"));
    client.println(F("      ctx.strokeStyle='#ff4444'; ctx.lineWidth=2; ctx.setLineDash([5,5]);"));
    client.println(F("      refVals.forEach((r, i) => {"));
    
    // --- PERBAIKAN DI SINI: DITAMBAH OFFSET, BUKAN DIKALI ---
    client.println(F("          let val = r + offset;")); 
    
    client.println(F("          if(i===0) ctx.moveTo(getX(i), getY(val));"));
    client.println(F("          else ctx.lineTo(getX(i), getY(val));"));
    client.println(F("      });"));
    client.println(F("      ctx.stroke();"));
    // Tulis label kecil di ujung kanan data terakhir
    client.println(F("      let lastVal = refVals[refVals.length-1] + offset;"));
    client.println(F("      ctx.fillStyle='#ff4444'; ctx.textAlign='right'; ctx.fillText(label, w-padRight, getY(lastVal)-5);"));
    client.println(F("    }"));

    // Gambar Limit Atas (Ref + 2) dan Bawah (Ref - 2)
    client.println(F("    drawDynamicLimit(2, '');")); 
    client.println(F("    drawDynamicLimit(-2, '');"));

    // --- 3. GAMBAR DATA (BIRU) ---
    client.println(F("    if(vals.length > 0) {"));
    client.println(F("      ctx.beginPath(); ctx.fillStyle='rgba(0, 210, 255, 0.15)';"));
    client.println(F("      ctx.moveTo(getX(0), h-padBottom);"));
    client.println(F("      vals.forEach((v,i)=>ctx.lineTo(getX(i), getY(v)));"));
    client.println(F("      ctx.lineTo(getX(vals.length-1), h-padBottom); ctx.fill();"));
    
    client.println(F("      ctx.beginPath(); ctx.strokeStyle='#00d2ff'; ctx.lineWidth=2; ctx.setLineDash([]);"));
    client.println(F("      vals.forEach((v,i)=>{ if(i==0) ctx.moveTo(getX(i),getY(v)); else ctx.lineTo(getX(i),getY(v)); }); ctx.stroke();"));
    client.println(F("    }"));

    // --- 4. TITIK & NILAI ---
    client.println(F("    ctx.setLineDash([]); ctx.font='11px Arial';"));
    client.println(F("    vals.forEach((v,i)=>{"));
    client.println(F("      let x=getX(i); let y=getY(v);"));
    client.println(F("      ctx.beginPath(); ctx.fillStyle='#fff'; ctx.arc(x,y,3,0,Math.PI*2); ctx.fill();"));
    
    // Tampilkan Nilai Angka
    client.println(F("      ctx.textAlign='center'; ctx.fillStyle='#fff';"));
    client.println(F("      ctx.fillText(v.toFixed(1), x, y - 12);"));
    
    // Label Waktu
    client.println(F("      ctx.save(); ctx.translate(x, h-padBottom+15); ctx.rotate(-Math.PI/4);"));
    client.println(F("      ctx.textAlign='right'; ctx.fillStyle='#aaa'; ctx.font='10px Arial'; ctx.fillText(lbls[i],0,0); ctx.restore();"));
    client.println(F("    });"));
    client.println(F("  }"));
    
    client.println(F("  window.onload=drawChart; window.onresize=drawChart;"));
    client.println(F("</script></body></html>"));
}

void halaman_grafik_rightmid(EthernetClient &client) {
     String labels = "";
    String values = "";
    String limitValues = ""; 
    float lastIndicator = 0.0;
    
    // --- QUERY DATA (LIMIT 30) ---
    if (dbAvailable && xSemaphoreTake(dbMutex, pdMS_TO_TICKS(2000))) {
        sqlite3_stmt *stmt = NULL;
        const char* sql = "SELECT RM FROM logdata ORDER BY rowid DESC LIMIT 30"; 
        
        if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) == SQLITE_OK) {
            bool first = true;
            bool isLatestData = true;

            while (sqlite3_step(stmt) == SQLITE_ROW) {
                const char* rawData = (const char*)sqlite3_column_text(stmt, 0);
                String tStr = "";
                float val = 0.0;
                float currentInd = 0.0;

                // --- LOGIKA PARSING ---
                if (rawData) {
                    String rawStr = String(rawData);
                    int p1 = rawStr.indexOf('|');
                    int p2 = rawStr.indexOf('|', p1 + 1);
                    
                    if (p1 != -1) {
                        tStr = rawStr.substring(0, p1);
                        if(tStr.length() >= 16) {
                           tStr = tStr.substring(8, 10) + "-" + tStr.substring(5, 7) + " " + tStr.substring(11, 16);
                        }

                        if (p2 != -1) {
                            val = rawStr.substring(p1 + 1, p2).toFloat();
                            currentInd = rawStr.substring(p2 + 1).toFloat();
                        } else {
                            val = rawStr.substring(p1 + 1).toFloat();
                        }
                    } else {
                        val = rawStr.toFloat();
                        tStr = "-";
                    }
                }

                if (isLatestData) {
                    lastIndicator = currentInd; 
                    isLatestData = false;
                }

                if (!first) {
                    labels = String("'") + tStr + "'," + labels;
                    values = String(val, 1) + "," + values;
                    limitValues = String(currentInd, 1) + "," + limitValues; 
                } else {
                    labels = String("'") + tStr + "'";
                    values = String(val, 1);
                    limitValues = String(currentInd, 1);
                    first = false;
                }
            }
        }
        sqlite3_finalize(stmt);
        xSemaphoreGive(dbMutex);
    }

    // --- HTML OUTPUT ---
    client.println(F("HTTP/1.1 200 OK"));
    client.println(F("Content-Type: text/html"));
    client.println(F("Connection: close"));
    client.println();
    
    client.println(F("<!DOCTYPE html><html><head>"));
    client.println(F("<meta charset='UTF-8'><meta name='viewport' content='width=device-width, initial-scale=1.0'>"));
    client.println(F("<title>Right Med History</title>"));
    client.println(F("<style>"));
    client.println(F("  body { background-color: #0b1220; color: #fff; font-family: Arial, sans-serif; display: flex; flex-direction: column; align-items: center; margin: 0; padding: 20px; }"));
    client.println(F("  .chart-box { position: relative; width: 100%; max-width: 900px; height: 500px; background: #0f1b33; padding: 10px; border-radius: 10px; box-shadow: 0 0 20px rgba(0,0,0,0.5); }"));
    client.println(F("  canvas { width: 100%; height: 100%; }"));
    client.println(F("  .btn-back { background: #1e90ff; color: white; text-decoration: none; padding: 8px 15px; border-radius: 5px; font-size: 14px; margin-bottom: 20px; display: inline-block; }"));
    client.println(F("</style></head><body>"));
    
    client.println(F("<a href='/log' class='btn-back'>&larr; Kembali</a>"));
    client.println(F("<h2>Right Med History</h2>"));
    
    client.println(F("<div class='chart-box'><canvas id='myChart'></canvas></div>"));

    // --- SCRIPT JAVASCRIPT ---
    client.println(F("<script>"));
    client.print(F("  const lbls = [")); client.print(labels); client.println(F("];"));
    client.print(F("  const vals = [")); client.print(values); client.println(F("];"));
    client.print(F("  const refVals = [")); client.print(limitValues); client.println(F("];"));
    
    client.println(F("  function drawChart() {"));
    client.println(F("    const cvs = document.getElementById('myChart');"));
    client.println(F("    const ctx = cvs.getContext('2d');"));
    client.println(F("    const rect = cvs.getBoundingClientRect();"));
    client.println(F("    cvs.width = rect.width; cvs.height = rect.height;"));
    client.println(F("    const w = cvs.width; const h = cvs.height;"));
    
    client.println(F("    const padLeft=40; const padRight=20; const padTop=40; const padBottom=100;"));
    
    // --- 1. SKALA GRAFIK (Perbaikan Logika Range) ---
    // Cari nilai Max dan Min dari (Ref + 2) dan (Ref - 2)
    client.println(F("    let maxRef = Math.max(...refVals) + 2;")); 
    client.println(F("    let minRef = Math.min(...refVals) - 2;"));
    
    client.println(F("    let maxData = vals.length ? Math.max(...vals) : 100;"));
    client.println(F("    let minData = vals.length ? Math.min(...vals) : 0;"));
    
    // Gabungkan range data dan range limit agar semua masuk frame
    client.println(F("    let max = Math.max(maxData, maxRef) + 3;")); 
    client.println(F("    let min = Math.min(minData, minRef) - 3;"));
    client.println(F("    const range = max - min || 10;"));

    client.println(F("    const getX = (i) => padLeft + (i * (w - padLeft - padRight) / (lbls.length - 1 || 1));"));
    client.println(F("    const getY = (v) => h - padBottom - ((v - min) / range * (h - padBottom - padTop));"));

    // Gambar Grid
    client.println(F("    ctx.fillStyle='#0f1b33'; ctx.fillRect(0,0,w,h);"));
    client.println(F("    ctx.lineWidth=1; ctx.font='11px Arial'; ctx.textAlign='right';"));
    // Grid lebih rapat (dibagi 8) supaya lebih enak dibaca range kecilnya
    client.println(F("    for(let i=0; i<=8; i++){"));
    client.println(F("      let v = min + (range*(i/8)); let y = getY(v);"));
    client.println(F("      ctx.strokeStyle='#333'; ctx.beginPath(); ctx.moveTo(padLeft,y); ctx.lineTo(w-padRight,y); ctx.stroke();"));
    client.println(F("      ctx.fillStyle='#ccc'; ctx.fillText(v.toFixed(1), padLeft-5, y+4);"));
    client.println(F("    }"));

    // --- 2. FUNGSI GARIS LIMIT DINAMIS (FIX LOGIKA) ---
    // offset positif untuk batas atas (+2), negatif untuk batas bawah (-2)
    client.println(F("    function drawDynamicLimit(offset, label) {"));
    client.println(F("      if(refVals.length === 0) return;"));
    client.println(F("      ctx.beginPath();"));
    client.println(F("      ctx.strokeStyle='#ff4444'; ctx.lineWidth=2; ctx.setLineDash([5,5]);"));
    client.println(F("      refVals.forEach((r, i) => {"));
    
    // --- PERBAIKAN DI SINI: DITAMBAH OFFSET, BUKAN DIKALI ---
    client.println(F("          let val = r + offset;")); 
    
    client.println(F("          if(i===0) ctx.moveTo(getX(i), getY(val));"));
    client.println(F("          else ctx.lineTo(getX(i), getY(val));"));
    client.println(F("      });"));
    client.println(F("      ctx.stroke();"));
    // Tulis label kecil di ujung kanan data terakhir
    client.println(F("      let lastVal = refVals[refVals.length-1] + offset;"));
    client.println(F("      ctx.fillStyle='#ff4444'; ctx.textAlign='right'; ctx.fillText(label, w-padRight, getY(lastVal)-5);"));
    client.println(F("    }"));

    // Gambar Limit Atas (Ref + 2) dan Bawah (Ref - 2)
    client.println(F("    drawDynamicLimit(2, '');")); 
    client.println(F("    drawDynamicLimit(-2, '');"));

    // --- 3. GAMBAR DATA (BIRU) ---
    client.println(F("    if(vals.length > 0) {"));
    client.println(F("      ctx.beginPath(); ctx.fillStyle='rgba(0, 210, 255, 0.15)';"));
    client.println(F("      ctx.moveTo(getX(0), h-padBottom);"));
    client.println(F("      vals.forEach((v,i)=>ctx.lineTo(getX(i), getY(v)));"));
    client.println(F("      ctx.lineTo(getX(vals.length-1), h-padBottom); ctx.fill();"));
    
    client.println(F("      ctx.beginPath(); ctx.strokeStyle='#00d2ff'; ctx.lineWidth=2; ctx.setLineDash([]);"));
    client.println(F("      vals.forEach((v,i)=>{ if(i==0) ctx.moveTo(getX(i),getY(v)); else ctx.lineTo(getX(i),getY(v)); }); ctx.stroke();"));
    client.println(F("    }"));

    // --- 4. TITIK & NILAI ---
    client.println(F("    ctx.setLineDash([]); ctx.font='11px Arial';"));
    client.println(F("    vals.forEach((v,i)=>{"));
    client.println(F("      let x=getX(i); let y=getY(v);"));
    client.println(F("      ctx.beginPath(); ctx.fillStyle='#fff'; ctx.arc(x,y,3,0,Math.PI*2); ctx.fill();"));
    
    // Tampilkan Nilai Angka
    client.println(F("      ctx.textAlign='center'; ctx.fillStyle='#fff';"));
    client.println(F("      ctx.fillText(v.toFixed(1), x, y - 12);"));
    
    // Label Waktu
    client.println(F("      ctx.save(); ctx.translate(x, h-padBottom+15); ctx.rotate(-Math.PI/4);"));
    client.println(F("      ctx.textAlign='right'; ctx.fillStyle='#aaa'; ctx.font='10px Arial'; ctx.fillText(lbls[i],0,0); ctx.restore();"));
    client.println(F("    });"));
    client.println(F("  }"));
    
    client.println(F("  window.onload=drawChart; window.onresize=drawChart;"));
    client.println(F("</script></body></html>"));
}

void halaman_grafik_righthigh(EthernetClient &client) {
     String labels = "";
    String values = "";
    String limitValues = ""; 
    float lastIndicator = 0.0;
    
    // --- QUERY DATA (LIMIT 30) ---
    if (dbAvailable && xSemaphoreTake(dbMutex, pdMS_TO_TICKS(2000))) {
        sqlite3_stmt *stmt = NULL;
        const char* sql = "SELECT RH FROM logdata ORDER BY rowid DESC LIMIT 30"; 
        
        if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) == SQLITE_OK) {
            bool first = true;
            bool isLatestData = true;

            while (sqlite3_step(stmt) == SQLITE_ROW) {
                const char* rawData = (const char*)sqlite3_column_text(stmt, 0);
                String tStr = "";
                float val = 0.0;
                float currentInd = 0.0;

                // --- LOGIKA PARSING ---
                if (rawData) {
                    String rawStr = String(rawData);
                    int p1 = rawStr.indexOf('|');
                    int p2 = rawStr.indexOf('|', p1 + 1);
                    
                    if (p1 != -1) {
                        tStr = rawStr.substring(0, p1);
                        if(tStr.length() >= 16) {
                           tStr = tStr.substring(8, 10) + "-" + tStr.substring(5, 7) + " " + tStr.substring(11, 16);
                        }

                        if (p2 != -1) {
                            val = rawStr.substring(p1 + 1, p2).toFloat();
                            currentInd = rawStr.substring(p2 + 1).toFloat();
                        } else {
                            val = rawStr.substring(p1 + 1).toFloat();
                        }
                    } else {
                        val = rawStr.toFloat();
                        tStr = "-";
                    }
                }

                if (isLatestData) {
                    lastIndicator = currentInd; 
                    isLatestData = false;
                }

                if (!first) {
                    labels = String("'") + tStr + "'," + labels;
                    values = String(val, 1) + "," + values;
                    limitValues = String(currentInd, 1) + "," + limitValues; 
                } else {
                    labels = String("'") + tStr + "'";
                    values = String(val, 1);
                    limitValues = String(currentInd, 1);
                    first = false;
                }
            }
        }
        sqlite3_finalize(stmt);
        xSemaphoreGive(dbMutex);
    }

    // --- HTML OUTPUT ---
    client.println(F("HTTP/1.1 200 OK"));
    client.println(F("Content-Type: text/html"));
    client.println(F("Connection: close"));
    client.println();
    
    client.println(F("<!DOCTYPE html><html><head>"));
    client.println(F("<meta charset='UTF-8'><meta name='viewport' content='width=device-width, initial-scale=1.0'>"));
    client.println(F("<title>Right High History</title>"));
    client.println(F("<style>"));
    client.println(F("  body { background-color: #0b1220; color: #fff; font-family: Arial, sans-serif; display: flex; flex-direction: column; align-items: center; margin: 0; padding: 20px; }"));
    client.println(F("  .chart-box { position: relative; width: 100%; max-width: 900px; height: 500px; background: #0f1b33; padding: 10px; border-radius: 10px; box-shadow: 0 0 20px rgba(0,0,0,0.5); }"));
    client.println(F("  canvas { width: 100%; height: 100%; }"));
    client.println(F("  .btn-back { background: #1e90ff; color: white; text-decoration: none; padding: 8px 15px; border-radius: 5px; font-size: 14px; margin-bottom: 20px; display: inline-block; }"));
    client.println(F("</style></head><body>"));
    
    client.println(F("<a href='/log' class='btn-back'>&larr; Kembali</a>"));
    client.println(F("<h2>Right High History</h2>"));
    
    client.println(F("<div class='chart-box'><canvas id='myChart'></canvas></div>"));

    // --- SCRIPT JAVASCRIPT ---
    client.println(F("<script>"));
    client.print(F("  const lbls = [")); client.print(labels); client.println(F("];"));
    client.print(F("  const vals = [")); client.print(values); client.println(F("];"));
    client.print(F("  const refVals = [")); client.print(limitValues); client.println(F("];"));
    
    client.println(F("  function drawChart() {"));
    client.println(F("    const cvs = document.getElementById('myChart');"));
    client.println(F("    const ctx = cvs.getContext('2d');"));
    client.println(F("    const rect = cvs.getBoundingClientRect();"));
    client.println(F("    cvs.width = rect.width; cvs.height = rect.height;"));
    client.println(F("    const w = cvs.width; const h = cvs.height;"));
    
    client.println(F("    const padLeft=40; const padRight=20; const padTop=40; const padBottom=100;"));
    
    // --- 1. SKALA GRAFIK (Perbaikan Logika Range) ---
    // Cari nilai Max dan Min dari (Ref + 2) dan (Ref - 2)
    client.println(F("    let maxRef = Math.max(...refVals) + 2;")); 
    client.println(F("    let minRef = Math.min(...refVals) - 2;"));
    
    client.println(F("    let maxData = vals.length ? Math.max(...vals) : 100;"));
    client.println(F("    let minData = vals.length ? Math.min(...vals) : 0;"));
    
    // Gabungkan range data dan range limit agar semua masuk frame
    client.println(F("    let max = Math.max(maxData, maxRef) + 3;")); 
    client.println(F("    let min = Math.min(minData, minRef) - 3;"));
    client.println(F("    const range = max - min || 10;"));

    client.println(F("    const getX = (i) => padLeft + (i * (w - padLeft - padRight) / (lbls.length - 1 || 1));"));
    client.println(F("    const getY = (v) => h - padBottom - ((v - min) / range * (h - padBottom - padTop));"));

    // Gambar Grid
    client.println(F("    ctx.fillStyle='#0f1b33'; ctx.fillRect(0,0,w,h);"));
    client.println(F("    ctx.lineWidth=1; ctx.font='11px Arial'; ctx.textAlign='right';"));
    // Grid lebih rapat (dibagi 8) supaya lebih enak dibaca range kecilnya
    client.println(F("    for(let i=0; i<=8; i++){"));
    client.println(F("      let v = min + (range*(i/8)); let y = getY(v);"));
    client.println(F("      ctx.strokeStyle='#333'; ctx.beginPath(); ctx.moveTo(padLeft,y); ctx.lineTo(w-padRight,y); ctx.stroke();"));
    client.println(F("      ctx.fillStyle='#ccc'; ctx.fillText(v.toFixed(1), padLeft-5, y+4);"));
    client.println(F("    }"));

    // --- 2. FUNGSI GARIS LIMIT DINAMIS (FIX LOGIKA) ---
    // offset positif untuk batas atas (+2), negatif untuk batas bawah (-2)
    client.println(F("    function drawDynamicLimit(offset, label) {"));
    client.println(F("      if(refVals.length === 0) return;"));
    client.println(F("      ctx.beginPath();"));
    client.println(F("      ctx.strokeStyle='#ff4444'; ctx.lineWidth=2; ctx.setLineDash([5,5]);"));
    client.println(F("      refVals.forEach((r, i) => {"));
    
    // --- PERBAIKAN DI SINI: DITAMBAH OFFSET, BUKAN DIKALI ---
    client.println(F("          let val = r + offset;")); 
    
    client.println(F("          if(i===0) ctx.moveTo(getX(i), getY(val));"));
    client.println(F("          else ctx.lineTo(getX(i), getY(val));"));
    client.println(F("      });"));
    client.println(F("      ctx.stroke();"));
    // Tulis label kecil di ujung kanan data terakhir
    client.println(F("      let lastVal = refVals[refVals.length-1] + offset;"));
    client.println(F("      ctx.fillStyle='#ff4444'; ctx.textAlign='right'; ctx.fillText(label, w-padRight, getY(lastVal)-5);"));
    client.println(F("    }"));

    // Gambar Limit Atas (Ref + 2) dan Bawah (Ref - 2)
    client.println(F("    drawDynamicLimit(2, '');")); 
    client.println(F("    drawDynamicLimit(-2, '');"));

    // --- 3. GAMBAR DATA (BIRU) ---
    client.println(F("    if(vals.length > 0) {"));
    client.println(F("      ctx.beginPath(); ctx.fillStyle='rgba(0, 210, 255, 0.15)';"));
    client.println(F("      ctx.moveTo(getX(0), h-padBottom);"));
    client.println(F("      vals.forEach((v,i)=>ctx.lineTo(getX(i), getY(v)));"));
    client.println(F("      ctx.lineTo(getX(vals.length-1), h-padBottom); ctx.fill();"));
    
    client.println(F("      ctx.beginPath(); ctx.strokeStyle='#00d2ff'; ctx.lineWidth=2; ctx.setLineDash([]);"));
    client.println(F("      vals.forEach((v,i)=>{ if(i==0) ctx.moveTo(getX(i),getY(v)); else ctx.lineTo(getX(i),getY(v)); }); ctx.stroke();"));
    client.println(F("    }"));

    // --- 4. TITIK & NILAI ---
    client.println(F("    ctx.setLineDash([]); ctx.font='11px Arial';"));
    client.println(F("    vals.forEach((v,i)=>{"));
    client.println(F("      let x=getX(i); let y=getY(v);"));
    client.println(F("      ctx.beginPath(); ctx.fillStyle='#fff'; ctx.arc(x,y,3,0,Math.PI*2); ctx.fill();"));
    
    // Tampilkan Nilai Angka
    client.println(F("      ctx.textAlign='center'; ctx.fillStyle='#fff';"));
    client.println(F("      ctx.fillText(v.toFixed(1), x, y - 12);"));
    
    // Label Waktu
    client.println(F("      ctx.save(); ctx.translate(x, h-padBottom+15); ctx.rotate(-Math.PI/4);"));
    client.println(F("      ctx.textAlign='right'; ctx.fillStyle='#aaa'; ctx.font='10px Arial'; ctx.fillText(lbls[i],0,0); ctx.restore();"));
    client.println(F("    });"));
    client.println(F("  }"));
    
    client.println(F("  window.onload=drawChart; window.onresize=drawChart;"));
    client.println(F("</script></body></html>"));
}


void halaman_grafik_rightveryhigh(EthernetClient &client) {
     String labels = "";
    String values = "";
    String limitValues = ""; 
    float lastIndicator = 0.0;
    
    // --- QUERY DATA (LIMIT 30) ---
    if (dbAvailable && xSemaphoreTake(dbMutex, pdMS_TO_TICKS(2000))) {
        sqlite3_stmt *stmt = NULL;
        const char* sql = "SELECT RVH FROM logdata ORDER BY rowid DESC LIMIT 30"; 
        
        if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) == SQLITE_OK) {
            bool first = true;
            bool isLatestData = true;

            while (sqlite3_step(stmt) == SQLITE_ROW) {
                const char* rawData = (const char*)sqlite3_column_text(stmt, 0);
                String tStr = "";
                float val = 0.0;
                float currentInd = 0.0;

                // --- LOGIKA PARSING ---
                if (rawData) {
                    String rawStr = String(rawData);
                    int p1 = rawStr.indexOf('|');
                    int p2 = rawStr.indexOf('|', p1 + 1);
                    
                    if (p1 != -1) {
                        tStr = rawStr.substring(0, p1);
                        if(tStr.length() >= 16) {
                           tStr = tStr.substring(8, 10) + "-" + tStr.substring(5, 7) + " " + tStr.substring(11, 16);
                        }

                        if (p2 != -1) {
                            val = rawStr.substring(p1 + 1, p2).toFloat();
                            currentInd = rawStr.substring(p2 + 1).toFloat();
                        } else {
                            val = rawStr.substring(p1 + 1).toFloat();
                        }
                    } else {
                        val = rawStr.toFloat();
                        tStr = "-";
                    }
                }

                if (isLatestData) {
                    lastIndicator = currentInd; 
                    isLatestData = false;
                }

                if (!first) {
                    labels = String("'") + tStr + "'," + labels;
                    values = String(val, 1) + "," + values;
                    limitValues = String(currentInd, 1) + "," + limitValues; 
                } else {
                    labels = String("'") + tStr + "'";
                    values = String(val, 1);
                    limitValues = String(currentInd, 1);
                    first = false;
                }
            }
        }
        sqlite3_finalize(stmt);
        xSemaphoreGive(dbMutex);
    }

    // --- HTML OUTPUT ---
    client.println(F("HTTP/1.1 200 OK"));
    client.println(F("Content-Type: text/html"));
    client.println(F("Connection: close"));
    client.println();
    
    client.println(F("<!DOCTYPE html><html><head>"));
    client.println(F("<meta charset='UTF-8'><meta name='viewport' content='width=device-width, initial-scale=1.0'>"));
    client.println(F("<title>Right Very High History</title>"));
    client.println(F("<style>"));
    client.println(F("  body { background-color: #0b1220; color: #fff; font-family: Arial, sans-serif; display: flex; flex-direction: column; align-items: center; margin: 0; padding: 20px; }"));
    client.println(F("  .chart-box { position: relative; width: 100%; max-width: 900px; height: 500px; background: #0f1b33; padding: 10px; border-radius: 10px; box-shadow: 0 0 20px rgba(0,0,0,0.5); }"));
    client.println(F("  canvas { width: 100%; height: 100%; }"));
    client.println(F("  .btn-back { background: #1e90ff; color: white; text-decoration: none; padding: 8px 15px; border-radius: 5px; font-size: 14px; margin-bottom: 20px; display: inline-block; }"));
    client.println(F("</style></head><body>"));
    
    client.println(F("<a href='/log' class='btn-back'>&larr; Kembali</a>"));
    client.println(F("<h2>Right Very High History</h2>"));
    
    client.println(F("<div class='chart-box'><canvas id='myChart'></canvas></div>"));

    // --- SCRIPT JAVASCRIPT ---
    client.println(F("<script>"));
    client.print(F("  const lbls = [")); client.print(labels); client.println(F("];"));
    client.print(F("  const vals = [")); client.print(values); client.println(F("];"));
    client.print(F("  const refVals = [")); client.print(limitValues); client.println(F("];"));
    
    client.println(F("  function drawChart() {"));
    client.println(F("    const cvs = document.getElementById('myChart');"));
    client.println(F("    const ctx = cvs.getContext('2d');"));
    client.println(F("    const rect = cvs.getBoundingClientRect();"));
    client.println(F("    cvs.width = rect.width; cvs.height = rect.height;"));
    client.println(F("    const w = cvs.width; const h = cvs.height;"));
    
    client.println(F("    const padLeft=40; const padRight=20; const padTop=40; const padBottom=100;"));
    
    // --- 1. SKALA GRAFIK (Perbaikan Logika Range) ---
    // Cari nilai Max dan Min dari (Ref + 2) dan (Ref - 2)
    client.println(F("    let maxRef = Math.max(...refVals) + 2;")); 
    client.println(F("    let minRef = Math.min(...refVals) - 2;"));
    
    client.println(F("    let maxData = vals.length ? Math.max(...vals) : 100;"));
    client.println(F("    let minData = vals.length ? Math.min(...vals) : 0;"));
    
    // Gabungkan range data dan range limit agar semua masuk frame
    client.println(F("    let max = Math.max(maxData, maxRef) + 3;")); 
    client.println(F("    let min = Math.min(minData, minRef) - 3;"));
    client.println(F("    const range = max - min || 10;"));

    client.println(F("    const getX = (i) => padLeft + (i * (w - padLeft - padRight) / (lbls.length - 1 || 1));"));
    client.println(F("    const getY = (v) => h - padBottom - ((v - min) / range * (h - padBottom - padTop));"));

    // Gambar Grid
    client.println(F("    ctx.fillStyle='#0f1b33'; ctx.fillRect(0,0,w,h);"));
    client.println(F("    ctx.lineWidth=1; ctx.font='11px Arial'; ctx.textAlign='right';"));
    // Grid lebih rapat (dibagi 8) supaya lebih enak dibaca range kecilnya
    client.println(F("    for(let i=0; i<=8; i++){"));
    client.println(F("      let v = min + (range*(i/8)); let y = getY(v);"));
    client.println(F("      ctx.strokeStyle='#333'; ctx.beginPath(); ctx.moveTo(padLeft,y); ctx.lineTo(w-padRight,y); ctx.stroke();"));
    client.println(F("      ctx.fillStyle='#ccc'; ctx.fillText(v.toFixed(1), padLeft-5, y+4);"));
    client.println(F("    }"));

    // --- 2. FUNGSI GARIS LIMIT DINAMIS (FIX LOGIKA) ---
    // offset positif untuk batas atas (+2), negatif untuk batas bawah (-2)
    client.println(F("    function drawDynamicLimit(offset, label) {"));
    client.println(F("      if(refVals.length === 0) return;"));
    client.println(F("      ctx.beginPath();"));
    client.println(F("      ctx.strokeStyle='#ff4444'; ctx.lineWidth=2; ctx.setLineDash([5,5]);"));
    client.println(F("      refVals.forEach((r, i) => {"));
    
    // --- PERBAIKAN DI SINI: DITAMBAH OFFSET, BUKAN DIKALI ---
    client.println(F("          let val = r + offset;")); 
    
    client.println(F("          if(i===0) ctx.moveTo(getX(i), getY(val));"));
    client.println(F("          else ctx.lineTo(getX(i), getY(val));"));
    client.println(F("      });"));
    client.println(F("      ctx.stroke();"));
    // Tulis label kecil di ujung kanan data terakhir
    client.println(F("      let lastVal = refVals[refVals.length-1] + offset;"));
    client.println(F("      ctx.fillStyle='#ff4444'; ctx.textAlign='right'; ctx.fillText(label, w-padRight, getY(lastVal)-5);"));
    client.println(F("    }"));

    // Gambar Limit Atas (Ref + 2) dan Bawah (Ref - 2)
    client.println(F("    drawDynamicLimit(2, '');")); 
    client.println(F("    drawDynamicLimit(-2, '');"));

    // --- 3. GAMBAR DATA (BIRU) ---
    client.println(F("    if(vals.length > 0) {"));
    client.println(F("      ctx.beginPath(); ctx.fillStyle='rgba(0, 210, 255, 0.15)';"));
    client.println(F("      ctx.moveTo(getX(0), h-padBottom);"));
    client.println(F("      vals.forEach((v,i)=>ctx.lineTo(getX(i), getY(v)));"));
    client.println(F("      ctx.lineTo(getX(vals.length-1), h-padBottom); ctx.fill();"));
    
    client.println(F("      ctx.beginPath(); ctx.strokeStyle='#00d2ff'; ctx.lineWidth=2; ctx.setLineDash([]);"));
    client.println(F("      vals.forEach((v,i)=>{ if(i==0) ctx.moveTo(getX(i),getY(v)); else ctx.lineTo(getX(i),getY(v)); }); ctx.stroke();"));
    client.println(F("    }"));

    // --- 4. TITIK & NILAI ---
    client.println(F("    ctx.setLineDash([]); ctx.font='11px Arial';"));
    client.println(F("    vals.forEach((v,i)=>{"));
    client.println(F("      let x=getX(i); let y=getY(v);"));
    client.println(F("      ctx.beginPath(); ctx.fillStyle='#fff'; ctx.arc(x,y,3,0,Math.PI*2); ctx.fill();"));
    
    // Tampilkan Nilai Angka
    client.println(F("      ctx.textAlign='center'; ctx.fillStyle='#fff';"));
    client.println(F("      ctx.fillText(v.toFixed(1), x, y - 12);"));
    
    // Label Waktu
    client.println(F("      ctx.save(); ctx.translate(x, h-padBottom+15); ctx.rotate(-Math.PI/4);"));
    client.println(F("      ctx.textAlign='right'; ctx.fillStyle='#aaa'; ctx.font='10px Arial'; ctx.fillText(lbls[i],0,0); ctx.restore();"));
    client.println(F("    });"));
    client.println(F("  }"));
    
    client.println(F("  window.onload=drawChart; window.onresize=drawChart;"));
    client.println(F("</script></body></html>"));
}

void halaman_grafik_sub(EthernetClient &client) {
     String labels = "";
    String values = "";
    String limitValues = ""; 
    float lastIndicator = 0.0;
    
    // --- QUERY DATA (LIMIT 30) ---
    if (dbAvailable && xSemaphoreTake(dbMutex, pdMS_TO_TICKS(2000))) {
        sqlite3_stmt *stmt = NULL;
        const char* sql = "SELECT SUB FROM logdata ORDER BY rowid DESC LIMIT 30"; 
        
        if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) == SQLITE_OK) {
            bool first = true;
            bool isLatestData = true;

            while (sqlite3_step(stmt) == SQLITE_ROW) {
                const char* rawData = (const char*)sqlite3_column_text(stmt, 0);
                String tStr = "";
                float val = 0.0;
                float currentInd = 0.0;

                // --- LOGIKA PARSING ---
                if (rawData) {
                    String rawStr = String(rawData);
                    int p1 = rawStr.indexOf('|');
                    int p2 = rawStr.indexOf('|', p1 + 1);
                    
                    if (p1 != -1) {
                        tStr = rawStr.substring(0, p1);
                        if(tStr.length() >= 16) {
                           tStr = tStr.substring(8, 10) + "-" + tStr.substring(5, 7) + " " + tStr.substring(11, 16);
                        }

                        if (p2 != -1) {
                            val = rawStr.substring(p1 + 1, p2).toFloat();
                            currentInd = rawStr.substring(p2 + 1).toFloat();
                        } else {
                            val = rawStr.substring(p1 + 1).toFloat();
                        }
                    } else {
                        val = rawStr.toFloat();
                        tStr = "-";
                    }
                }

                if (isLatestData) {
                    lastIndicator = currentInd; 
                    isLatestData = false;
                }

                if (!first) {
                    labels = String("'") + tStr + "'," + labels;
                    values = String(val, 1) + "," + values;
                    limitValues = String(currentInd, 1) + "," + limitValues; 
                } else {
                    labels = String("'") + tStr + "'";
                    values = String(val, 1);
                    limitValues = String(currentInd, 1);
                    first = false;
                }
            }
        }
        sqlite3_finalize(stmt);
        xSemaphoreGive(dbMutex);
    }

    // --- HTML OUTPUT ---
    client.println(F("HTTP/1.1 200 OK"));
    client.println(F("Content-Type: text/html"));
    client.println(F("Connection: close"));
    client.println();
    
    client.println(F("<!DOCTYPE html><html><head>"));
    client.println(F("<meta charset='UTF-8'><meta name='viewport' content='width=device-width, initial-scale=1.0'>"));
    client.println(F("<title>Subwoofer History</title>"));
    client.println(F("<style>"));
    client.println(F("  body { background-color: #0b1220; color: #fff; font-family: Arial, sans-serif; display: flex; flex-direction: column; align-items: center; margin: 0; padding: 20px; }"));
    client.println(F("  .chart-box { position: relative; width: 100%; max-width: 900px; height: 500px; background: #0f1b33; padding: 10px; border-radius: 10px; box-shadow: 0 0 20px rgba(0,0,0,0.5); }"));
    client.println(F("  canvas { width: 100%; height: 100%; }"));
    client.println(F("  .btn-back { background: #1e90ff; color: white; text-decoration: none; padding: 8px 15px; border-radius: 5px; font-size: 14px; margin-bottom: 20px; display: inline-block; }"));
    client.println(F("</style></head><body>"));
    
    client.println(F("<a href='/log' class='btn-back'>&larr; Kembali</a>"));
    client.println(F("<h2>Subwoofer History</h2>"));
    
    client.println(F("<div class='chart-box'><canvas id='myChart'></canvas></div>"));

    // --- SCRIPT JAVASCRIPT ---
    client.println(F("<script>"));
    client.print(F("  const lbls = [")); client.print(labels); client.println(F("];"));
    client.print(F("  const vals = [")); client.print(values); client.println(F("];"));
    client.print(F("  const refVals = [")); client.print(limitValues); client.println(F("];"));
    
    client.println(F("  function drawChart() {"));
    client.println(F("    const cvs = document.getElementById('myChart');"));
    client.println(F("    const ctx = cvs.getContext('2d');"));
    client.println(F("    const rect = cvs.getBoundingClientRect();"));
    client.println(F("    cvs.width = rect.width; cvs.height = rect.height;"));
    client.println(F("    const w = cvs.width; const h = cvs.height;"));
    
    client.println(F("    const padLeft=40; const padRight=20; const padTop=40; const padBottom=100;"));
    
    // --- 1. SKALA GRAFIK (Perbaikan Logika Range) ---
    // Cari nilai Max dan Min dari (Ref + 2) dan (Ref - 2)
    client.println(F("    let maxRef = Math.max(...refVals) + 2;")); 
    client.println(F("    let minRef = Math.min(...refVals) - 2;"));
    
    client.println(F("    let maxData = vals.length ? Math.max(...vals) : 100;"));
    client.println(F("    let minData = vals.length ? Math.min(...vals) : 0;"));
    
    // Gabungkan range data dan range limit agar semua masuk frame
    client.println(F("    let max = Math.max(maxData, maxRef) + 3;")); 
    client.println(F("    let min = Math.min(minData, minRef) - 3;"));
    client.println(F("    const range = max - min || 10;"));

    client.println(F("    const getX = (i) => padLeft + (i * (w - padLeft - padRight) / (lbls.length - 1 || 1));"));
    client.println(F("    const getY = (v) => h - padBottom - ((v - min) / range * (h - padBottom - padTop));"));

    // Gambar Grid
    client.println(F("    ctx.fillStyle='#0f1b33'; ctx.fillRect(0,0,w,h);"));
    client.println(F("    ctx.lineWidth=1; ctx.font='11px Arial'; ctx.textAlign='right';"));
    // Grid lebih rapat (dibagi 8) supaya lebih enak dibaca range kecilnya
    client.println(F("    for(let i=0; i<=8; i++){"));
    client.println(F("      let v = min + (range*(i/8)); let y = getY(v);"));
    client.println(F("      ctx.strokeStyle='#333'; ctx.beginPath(); ctx.moveTo(padLeft,y); ctx.lineTo(w-padRight,y); ctx.stroke();"));
    client.println(F("      ctx.fillStyle='#ccc'; ctx.fillText(v.toFixed(1), padLeft-5, y+4);"));
    client.println(F("    }"));

    // --- 2. FUNGSI GARIS LIMIT DINAMIS (FIX LOGIKA) ---
    // offset positif untuk batas atas (+2), negatif untuk batas bawah (-2)
    client.println(F("    function drawDynamicLimit(offset, label) {"));
    client.println(F("      if(refVals.length === 0) return;"));
    client.println(F("      ctx.beginPath();"));
    client.println(F("      ctx.strokeStyle='#ff4444'; ctx.lineWidth=2; ctx.setLineDash([5,5]);"));
    client.println(F("      refVals.forEach((r, i) => {"));
    
    // --- PERBAIKAN DI SINI: DITAMBAH OFFSET, BUKAN DIKALI ---
    client.println(F("          let val = r + offset;")); 
    
    client.println(F("          if(i===0) ctx.moveTo(getX(i), getY(val));"));
    client.println(F("          else ctx.lineTo(getX(i), getY(val));"));
    client.println(F("      });"));
    client.println(F("      ctx.stroke();"));
    // Tulis label kecil di ujung kanan data terakhir
    client.println(F("      let lastVal = refVals[refVals.length-1] + offset;"));
    client.println(F("      ctx.fillStyle='#ff4444'; ctx.textAlign='right'; ctx.fillText(label, w-padRight, getY(lastVal)-5);"));
    client.println(F("    }"));

    // Gambar Limit Atas (Ref + 2) dan Bawah (Ref - 2)
    client.println(F("    drawDynamicLimit(2, '');")); 
    client.println(F("    drawDynamicLimit(-2, '');"));

    // --- 3. GAMBAR DATA (BIRU) ---
    client.println(F("    if(vals.length > 0) {"));
    client.println(F("      ctx.beginPath(); ctx.fillStyle='rgba(0, 210, 255, 0.15)';"));
    client.println(F("      ctx.moveTo(getX(0), h-padBottom);"));
    client.println(F("      vals.forEach((v,i)=>ctx.lineTo(getX(i), getY(v)));"));
    client.println(F("      ctx.lineTo(getX(vals.length-1), h-padBottom); ctx.fill();"));
    
    client.println(F("      ctx.beginPath(); ctx.strokeStyle='#00d2ff'; ctx.lineWidth=2; ctx.setLineDash([]);"));
    client.println(F("      vals.forEach((v,i)=>{ if(i==0) ctx.moveTo(getX(i),getY(v)); else ctx.lineTo(getX(i),getY(v)); }); ctx.stroke();"));
    client.println(F("    }"));

    // --- 4. TITIK & NILAI ---
    client.println(F("    ctx.setLineDash([]); ctx.font='11px Arial';"));
    client.println(F("    vals.forEach((v,i)=>{"));
    client.println(F("      let x=getX(i); let y=getY(v);"));
    client.println(F("      ctx.beginPath(); ctx.fillStyle='#fff'; ctx.arc(x,y,3,0,Math.PI*2); ctx.fill();"));
    
    // Tampilkan Nilai Angka
    client.println(F("      ctx.textAlign='center'; ctx.fillStyle='#fff';"));
    client.println(F("      ctx.fillText(v.toFixed(1), x, y - 12);"));
    
    // Label Waktu
    client.println(F("      ctx.save(); ctx.translate(x, h-padBottom+15); ctx.rotate(-Math.PI/4);"));
    client.println(F("      ctx.textAlign='right'; ctx.fillStyle='#aaa'; ctx.font='10px Arial'; ctx.fillText(lbls[i],0,0); ctx.restore();"));
    client.println(F("    });"));
    client.println(F("  }"));
    
    client.println(F("  window.onload=drawChart; window.onresize=drawChart;"));
    client.println(F("</script></body></html>"));
}

void halaman_grafik_sl(EthernetClient &client) {
     String labels = "";
    String values = "";
    String limitValues = ""; 
    float lastIndicator = 0.0;
    
    // --- QUERY DATA (LIMIT 30) ---
    if (dbAvailable && xSemaphoreTake(dbMutex, pdMS_TO_TICKS(2000))) {
        sqlite3_stmt *stmt = NULL;
        const char* sql = "SELECT SL FROM logdata ORDER BY rowid DESC LIMIT 30"; 
        
        if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) == SQLITE_OK) {
            bool first = true;
            bool isLatestData = true;

            while (sqlite3_step(stmt) == SQLITE_ROW) {
                const char* rawData = (const char*)sqlite3_column_text(stmt, 0);
                String tStr = "";
                float val = 0.0;
                float currentInd = 0.0;

                // --- LOGIKA PARSING ---
                if (rawData) {
                    String rawStr = String(rawData);
                    int p1 = rawStr.indexOf('|');
                    int p2 = rawStr.indexOf('|', p1 + 1);
                    
                    if (p1 != -1) {
                        tStr = rawStr.substring(0, p1);
                        if(tStr.length() >= 16) {
                           tStr = tStr.substring(8, 10) + "-" + tStr.substring(5, 7) + " " + tStr.substring(11, 16);
                        }

                        if (p2 != -1) {
                            val = rawStr.substring(p1 + 1, p2).toFloat();
                            currentInd = rawStr.substring(p2 + 1).toFloat();
                        } else {
                            val = rawStr.substring(p1 + 1).toFloat();
                        }
                    } else {
                        val = rawStr.toFloat();
                        tStr = "-";
                    }
                }

                if (isLatestData) {
                    lastIndicator = currentInd; 
                    isLatestData = false;
                }

                if (!first) {
                    labels = String("'") + tStr + "'," + labels;
                    values = String(val, 1) + "," + values;
                    limitValues = String(currentInd, 1) + "," + limitValues; 
                } else {
                    labels = String("'") + tStr + "'";
                    values = String(val, 1);
                    limitValues = String(currentInd, 1);
                    first = false;
                }
            }
        }
        sqlite3_finalize(stmt);
        xSemaphoreGive(dbMutex);
    }

    // --- HTML OUTPUT ---
    client.println(F("HTTP/1.1 200 OK"));
    client.println(F("Content-Type: text/html"));
    client.println(F("Connection: close"));
    client.println();
    
    client.println(F("<!DOCTYPE html><html><head>"));
    client.println(F("<meta charset='UTF-8'><meta name='viewport' content='width=device-width, initial-scale=1.0'>"));
    client.println(F("<title>Surround Left History</title>"));
    client.println(F("<style>"));
    client.println(F("  body { background-color: #0b1220; color: #fff; font-family: Arial, sans-serif; display: flex; flex-direction: column; align-items: center; margin: 0; padding: 20px; }"));
    client.println(F("  .chart-box { position: relative; width: 100%; max-width: 900px; height: 500px; background: #0f1b33; padding: 10px; border-radius: 10px; box-shadow: 0 0 20px rgba(0,0,0,0.5); }"));
    client.println(F("  canvas { width: 100%; height: 100%; }"));
    client.println(F("  .btn-back { background: #1e90ff; color: white; text-decoration: none; padding: 8px 15px; border-radius: 5px; font-size: 14px; margin-bottom: 20px; display: inline-block; }"));
    client.println(F("</style></head><body>"));
    
    client.println(F("<a href='/log' class='btn-back'>&larr; Kembali</a>"));
    client.println(F("<h2>Surround Left History</h2>"));
    
    client.println(F("<div class='chart-box'><canvas id='myChart'></canvas></div>"));

    // --- SCRIPT JAVASCRIPT ---
    client.println(F("<script>"));
    client.print(F("  const lbls = [")); client.print(labels); client.println(F("];"));
    client.print(F("  const vals = [")); client.print(values); client.println(F("];"));
    client.print(F("  const refVals = [")); client.print(limitValues); client.println(F("];"));
    
    client.println(F("  function drawChart() {"));
    client.println(F("    const cvs = document.getElementById('myChart');"));
    client.println(F("    const ctx = cvs.getContext('2d');"));
    client.println(F("    const rect = cvs.getBoundingClientRect();"));
    client.println(F("    cvs.width = rect.width; cvs.height = rect.height;"));
    client.println(F("    const w = cvs.width; const h = cvs.height;"));
    
    client.println(F("    const padLeft=40; const padRight=20; const padTop=40; const padBottom=100;"));
    
    // --- 1. SKALA GRAFIK (Perbaikan Logika Range) ---
    // Cari nilai Max dan Min dari (Ref + 2) dan (Ref - 2)
    client.println(F("    let maxRef = Math.max(...refVals) + 2;")); 
    client.println(F("    let minRef = Math.min(...refVals) - 2;"));
    
    client.println(F("    let maxData = vals.length ? Math.max(...vals) : 100;"));
    client.println(F("    let minData = vals.length ? Math.min(...vals) : 0;"));
    
    // Gabungkan range data dan range limit agar semua masuk frame
    client.println(F("    let max = Math.max(maxData, maxRef) + 3;")); 
    client.println(F("    let min = Math.min(minData, minRef) - 3;"));
    client.println(F("    const range = max - min || 10;"));

    client.println(F("    const getX = (i) => padLeft + (i * (w - padLeft - padRight) / (lbls.length - 1 || 1));"));
    client.println(F("    const getY = (v) => h - padBottom - ((v - min) / range * (h - padBottom - padTop));"));

    // Gambar Grid
    client.println(F("    ctx.fillStyle='#0f1b33'; ctx.fillRect(0,0,w,h);"));
    client.println(F("    ctx.lineWidth=1; ctx.font='11px Arial'; ctx.textAlign='right';"));
    // Grid lebih rapat (dibagi 8) supaya lebih enak dibaca range kecilnya
    client.println(F("    for(let i=0; i<=8; i++){"));
    client.println(F("      let v = min + (range*(i/8)); let y = getY(v);"));
    client.println(F("      ctx.strokeStyle='#333'; ctx.beginPath(); ctx.moveTo(padLeft,y); ctx.lineTo(w-padRight,y); ctx.stroke();"));
    client.println(F("      ctx.fillStyle='#ccc'; ctx.fillText(v.toFixed(1), padLeft-5, y+4);"));
    client.println(F("    }"));

    // --- 2. FUNGSI GARIS LIMIT DINAMIS (FIX LOGIKA) ---
    // offset positif untuk batas atas (+2), negatif untuk batas bawah (-2)
    client.println(F("    function drawDynamicLimit(offset, label) {"));
    client.println(F("      if(refVals.length === 0) return;"));
    client.println(F("      ctx.beginPath();"));
    client.println(F("      ctx.strokeStyle='#ff4444'; ctx.lineWidth=2; ctx.setLineDash([5,5]);"));
    client.println(F("      refVals.forEach((r, i) => {"));
    
    // --- PERBAIKAN DI SINI: DITAMBAH OFFSET, BUKAN DIKALI ---
    client.println(F("          let val = r + offset;")); 
    
    client.println(F("          if(i===0) ctx.moveTo(getX(i), getY(val));"));
    client.println(F("          else ctx.lineTo(getX(i), getY(val));"));
    client.println(F("      });"));
    client.println(F("      ctx.stroke();"));
    // Tulis label kecil di ujung kanan data terakhir
    client.println(F("      let lastVal = refVals[refVals.length-1] + offset;"));
    client.println(F("      ctx.fillStyle='#ff4444'; ctx.textAlign='right'; ctx.fillText(label, w-padRight, getY(lastVal)-5);"));
    client.println(F("    }"));

    // Gambar Limit Atas (Ref + 2) dan Bawah (Ref - 2)
    client.println(F("    drawDynamicLimit(2, '');")); 
    client.println(F("    drawDynamicLimit(-2, '');"));

    // --- 3. GAMBAR DATA (BIRU) ---
    client.println(F("    if(vals.length > 0) {"));
    client.println(F("      ctx.beginPath(); ctx.fillStyle='rgba(0, 210, 255, 0.15)';"));
    client.println(F("      ctx.moveTo(getX(0), h-padBottom);"));
    client.println(F("      vals.forEach((v,i)=>ctx.lineTo(getX(i), getY(v)));"));
    client.println(F("      ctx.lineTo(getX(vals.length-1), h-padBottom); ctx.fill();"));
    
    client.println(F("      ctx.beginPath(); ctx.strokeStyle='#00d2ff'; ctx.lineWidth=2; ctx.setLineDash([]);"));
    client.println(F("      vals.forEach((v,i)=>{ if(i==0) ctx.moveTo(getX(i),getY(v)); else ctx.lineTo(getX(i),getY(v)); }); ctx.stroke();"));
    client.println(F("    }"));

    // --- 4. TITIK & NILAI ---
    client.println(F("    ctx.setLineDash([]); ctx.font='11px Arial';"));
    client.println(F("    vals.forEach((v,i)=>{"));
    client.println(F("      let x=getX(i); let y=getY(v);"));
    client.println(F("      ctx.beginPath(); ctx.fillStyle='#fff'; ctx.arc(x,y,3,0,Math.PI*2); ctx.fill();"));
    
    // Tampilkan Nilai Angka
    client.println(F("      ctx.textAlign='center'; ctx.fillStyle='#fff';"));
    client.println(F("      ctx.fillText(v.toFixed(1), x, y - 12);"));
    
    // Label Waktu
    client.println(F("      ctx.save(); ctx.translate(x, h-padBottom+15); ctx.rotate(-Math.PI/4);"));
    client.println(F("      ctx.textAlign='right'; ctx.fillStyle='#aaa'; ctx.font='10px Arial'; ctx.fillText(lbls[i],0,0); ctx.restore();"));
    client.println(F("    });"));
    client.println(F("  }"));
    
    client.println(F("  window.onload=drawChart; window.onresize=drawChart;"));
    client.println(F("</script></body></html>"));
}

void halaman_grafik_sr(EthernetClient &client) {
     String labels = "";
    String values = "";
    String limitValues = ""; 
    float lastIndicator = 0.0;
    
    // --- QUERY DATA (LIMIT 30) ---
    if (dbAvailable && xSemaphoreTake(dbMutex, pdMS_TO_TICKS(2000))) {
        sqlite3_stmt *stmt = NULL;
        const char* sql = "SELECT SR FROM logdata ORDER BY rowid DESC LIMIT 30"; 
        
        if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) == SQLITE_OK) {
            bool first = true;
            bool isLatestData = true;

            while (sqlite3_step(stmt) == SQLITE_ROW) {
                const char* rawData = (const char*)sqlite3_column_text(stmt, 0);
                String tStr = "";
                float val = 0.0;
                float currentInd = 0.0;

                // --- LOGIKA PARSING ---
                if (rawData) {
                    String rawStr = String(rawData);
                    int p1 = rawStr.indexOf('|');
                    int p2 = rawStr.indexOf('|', p1 + 1);
                    
                    if (p1 != -1) {
                        tStr = rawStr.substring(0, p1);
                        if(tStr.length() >= 16) {
                           tStr = tStr.substring(8, 10) + "-" + tStr.substring(5, 7) + " " + tStr.substring(11, 16);
                        }

                        if (p2 != -1) {
                            val = rawStr.substring(p1 + 1, p2).toFloat();
                            currentInd = rawStr.substring(p2 + 1).toFloat();
                        } else {
                            val = rawStr.substring(p1 + 1).toFloat();
                        }
                    } else {
                        val = rawStr.toFloat();
                        tStr = "-";
                    }
                }

                if (isLatestData) {
                    lastIndicator = currentInd; 
                    isLatestData = false;
                }

                if (!first) {
                    labels = String("'") + tStr + "'," + labels;
                    values = String(val, 1) + "," + values;
                    limitValues = String(currentInd, 1) + "," + limitValues; 
                } else {
                    labels = String("'") + tStr + "'";
                    values = String(val, 1);
                    limitValues = String(currentInd, 1);
                    first = false;
                }
            }
        }
        sqlite3_finalize(stmt);
        xSemaphoreGive(dbMutex);
    }

    // --- HTML OUTPUT ---
    client.println(F("HTTP/1.1 200 OK"));
    client.println(F("Content-Type: text/html"));
    client.println(F("Connection: close"));
    client.println();
    
    client.println(F("<!DOCTYPE html><html><head>"));
    client.println(F("<meta charset='UTF-8'><meta name='viewport' content='width=device-width, initial-scale=1.0'>"));
    client.println(F("<title>Surround Right History</title>"));
    client.println(F("<style>"));
    client.println(F("  body { background-color: #0b1220; color: #fff; font-family: Arial, sans-serif; display: flex; flex-direction: column; align-items: center; margin: 0; padding: 20px; }"));
    client.println(F("  .chart-box { position: relative; width: 100%; max-width: 900px; height: 500px; background: #0f1b33; padding: 10px; border-radius: 10px; box-shadow: 0 0 20px rgba(0,0,0,0.5); }"));
    client.println(F("  canvas { width: 100%; height: 100%; }"));
    client.println(F("  .btn-back { background: #1e90ff; color: white; text-decoration: none; padding: 8px 15px; border-radius: 5px; font-size: 14px; margin-bottom: 20px; display: inline-block; }"));
    client.println(F("</style></head><body>"));
    
    client.println(F("<a href='/log' class='btn-back'>&larr; Kembali</a>"));
    client.println(F("<h2>Surround Right History</h2>"));
    
    client.println(F("<div class='chart-box'><canvas id='myChart'></canvas></div>"));

    // --- SCRIPT JAVASCRIPT ---
    client.println(F("<script>"));
    client.print(F("  const lbls = [")); client.print(labels); client.println(F("];"));
    client.print(F("  const vals = [")); client.print(values); client.println(F("];"));
    client.print(F("  const refVals = [")); client.print(limitValues); client.println(F("];"));
    
    client.println(F("  function drawChart() {"));
    client.println(F("    const cvs = document.getElementById('myChart');"));
    client.println(F("    const ctx = cvs.getContext('2d');"));
    client.println(F("    const rect = cvs.getBoundingClientRect();"));
    client.println(F("    cvs.width = rect.width; cvs.height = rect.height;"));
    client.println(F("    const w = cvs.width; const h = cvs.height;"));
    
    client.println(F("    const padLeft=40; const padRight=20; const padTop=40; const padBottom=100;"));
    
    // --- 1. SKALA GRAFIK (Perbaikan Logika Range) ---
    // Cari nilai Max dan Min dari (Ref + 2) dan (Ref - 2)
    client.println(F("    let maxRef = Math.max(...refVals) + 2;")); 
    client.println(F("    let minRef = Math.min(...refVals) - 2;"));
    
    client.println(F("    let maxData = vals.length ? Math.max(...vals) : 100;"));
    client.println(F("    let minData = vals.length ? Math.min(...vals) : 0;"));
    
    // Gabungkan range data dan range limit agar semua masuk frame
    client.println(F("    let max = Math.max(maxData, maxRef) + 3;")); 
    client.println(F("    let min = Math.min(minData, minRef) - 3;"));
    client.println(F("    const range = max - min || 10;"));

    client.println(F("    const getX = (i) => padLeft + (i * (w - padLeft - padRight) / (lbls.length - 1 || 1));"));
    client.println(F("    const getY = (v) => h - padBottom - ((v - min) / range * (h - padBottom - padTop));"));

    // Gambar Grid
    client.println(F("    ctx.fillStyle='#0f1b33'; ctx.fillRect(0,0,w,h);"));
    client.println(F("    ctx.lineWidth=1; ctx.font='11px Arial'; ctx.textAlign='right';"));
    // Grid lebih rapat (dibagi 8) supaya lebih enak dibaca range kecilnya
    client.println(F("    for(let i=0; i<=8; i++){"));
    client.println(F("      let v = min + (range*(i/8)); let y = getY(v);"));
    client.println(F("      ctx.strokeStyle='#333'; ctx.beginPath(); ctx.moveTo(padLeft,y); ctx.lineTo(w-padRight,y); ctx.stroke();"));
    client.println(F("      ctx.fillStyle='#ccc'; ctx.fillText(v.toFixed(1), padLeft-5, y+4);"));
    client.println(F("    }"));

    // --- 2. FUNGSI GARIS LIMIT DINAMIS (FIX LOGIKA) ---
    // offset positif untuk batas atas (+2), negatif untuk batas bawah (-2)
    client.println(F("    function drawDynamicLimit(offset, label) {"));
    client.println(F("      if(refVals.length === 0) return;"));
    client.println(F("      ctx.beginPath();"));
    client.println(F("      ctx.strokeStyle='#ff4444'; ctx.lineWidth=2; ctx.setLineDash([5,5]);"));
    client.println(F("      refVals.forEach((r, i) => {"));
    
    // --- PERBAIKAN DI SINI: DITAMBAH OFFSET, BUKAN DIKALI ---
    client.println(F("          let val = r + offset;")); 
    
    client.println(F("          if(i===0) ctx.moveTo(getX(i), getY(val));"));
    client.println(F("          else ctx.lineTo(getX(i), getY(val));"));
    client.println(F("      });"));
    client.println(F("      ctx.stroke();"));
    // Tulis label kecil di ujung kanan data terakhir
    client.println(F("      let lastVal = refVals[refVals.length-1] + offset;"));
    client.println(F("      ctx.fillStyle='#ff4444'; ctx.textAlign='right'; ctx.fillText(label, w-padRight, getY(lastVal)-5);"));
    client.println(F("    }"));

    // Gambar Limit Atas (Ref + 2) dan Bawah (Ref - 2)
    client.println(F("    drawDynamicLimit(2, '');")); 
    client.println(F("    drawDynamicLimit(-2, '');"));

    // --- 3. GAMBAR DATA (BIRU) ---
    client.println(F("    if(vals.length > 0) {"));
    client.println(F("      ctx.beginPath(); ctx.fillStyle='rgba(0, 210, 255, 0.15)';"));
    client.println(F("      ctx.moveTo(getX(0), h-padBottom);"));
    client.println(F("      vals.forEach((v,i)=>ctx.lineTo(getX(i), getY(v)));"));
    client.println(F("      ctx.lineTo(getX(vals.length-1), h-padBottom); ctx.fill();"));
    
    client.println(F("      ctx.beginPath(); ctx.strokeStyle='#00d2ff'; ctx.lineWidth=2; ctx.setLineDash([]);"));
    client.println(F("      vals.forEach((v,i)=>{ if(i==0) ctx.moveTo(getX(i),getY(v)); else ctx.lineTo(getX(i),getY(v)); }); ctx.stroke();"));
    client.println(F("    }"));

    // --- 4. TITIK & NILAI ---
    client.println(F("    ctx.setLineDash([]); ctx.font='11px Arial';"));
    client.println(F("    vals.forEach((v,i)=>{"));
    client.println(F("      let x=getX(i); let y=getY(v);"));
    client.println(F("      ctx.beginPath(); ctx.fillStyle='#fff'; ctx.arc(x,y,3,0,Math.PI*2); ctx.fill();"));
    
    // Tampilkan Nilai Angka
    client.println(F("      ctx.textAlign='center'; ctx.fillStyle='#fff';"));
    client.println(F("      ctx.fillText(v.toFixed(1), x, y - 12);"));
    
    // Label Waktu
    client.println(F("      ctx.save(); ctx.translate(x, h-padBottom+15); ctx.rotate(-Math.PI/4);"));
    client.println(F("      ctx.textAlign='right'; ctx.fillStyle='#aaa'; ctx.font='10px Arial'; ctx.fillText(lbls[i],0,0); ctx.restore();"));
    client.println(F("    });"));
    client.println(F("  }"));
    
    client.println(F("  window.onload=drawChart; window.onresize=drawChart;"));
    client.println(F("</script></body></html>"));
}

void halaman_grafik_bsl(EthernetClient &client) {
     String labels = "";
    String values = "";
    String limitValues = ""; 
    float lastIndicator = 0.0;
    
    // --- QUERY DATA (LIMIT 30) ---
    if (dbAvailable && xSemaphoreTake(dbMutex, pdMS_TO_TICKS(2000))) {
        sqlite3_stmt *stmt = NULL;
        const char* sql = "SELECT BSR FROM logdata ORDER BY rowid DESC LIMIT 30"; 
        
        if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) == SQLITE_OK) {
            bool first = true;
            bool isLatestData = true;

            while (sqlite3_step(stmt) == SQLITE_ROW) {
                const char* rawData = (const char*)sqlite3_column_text(stmt, 0);
                String tStr = "";
                float val = 0.0;
                float currentInd = 0.0;

                // --- LOGIKA PARSING ---
                if (rawData) {
                    String rawStr = String(rawData);
                    int p1 = rawStr.indexOf('|');
                    int p2 = rawStr.indexOf('|', p1 + 1);
                    
                    if (p1 != -1) {
                        tStr = rawStr.substring(0, p1);
                        if(tStr.length() >= 16) {
                           tStr = tStr.substring(8, 10) + "-" + tStr.substring(5, 7) + " " + tStr.substring(11, 16);
                        }

                        if (p2 != -1) {
                            val = rawStr.substring(p1 + 1, p2).toFloat();
                            currentInd = rawStr.substring(p2 + 1).toFloat();
                        } else {
                            val = rawStr.substring(p1 + 1).toFloat();
                        }
                    } else {
                        val = rawStr.toFloat();
                        tStr = "-";
                    }
                }

                if (isLatestData) {
                    lastIndicator = currentInd; 
                    isLatestData = false;
                }

                if (!first) {
                    labels = String("'") + tStr + "'," + labels;
                    values = String(val, 1) + "," + values;
                    limitValues = String(currentInd, 1) + "," + limitValues; 
                } else {
                    labels = String("'") + tStr + "'";
                    values = String(val, 1);
                    limitValues = String(currentInd, 1);
                    first = false;
                }
            }
        }
        sqlite3_finalize(stmt);
        xSemaphoreGive(dbMutex);
    }

    // --- HTML OUTPUT ---
    client.println(F("HTTP/1.1 200 OK"));
    client.println(F("Content-Type: text/html"));
    client.println(F("Connection: close"));
    client.println();
    
    client.println(F("<!DOCTYPE html><html><head>"));
    client.println(F("<meta charset='UTF-8'><meta name='viewport' content='width=device-width, initial-scale=1.0'>"));
    client.println(F("<title>Back Surround Left History</title>"));
    client.println(F("<style>"));
    client.println(F("  body { background-color: #0b1220; color: #fff; font-family: Arial, sans-serif; display: flex; flex-direction: column; align-items: center; margin: 0; padding: 20px; }"));
    client.println(F("  .chart-box { position: relative; width: 100%; max-width: 900px; height: 500px; background: #0f1b33; padding: 10px; border-radius: 10px; box-shadow: 0 0 20px rgba(0,0,0,0.5); }"));
    client.println(F("  canvas { width: 100%; height: 100%; }"));
    client.println(F("  .btn-back { background: #1e90ff; color: white; text-decoration: none; padding: 8px 15px; border-radius: 5px; font-size: 14px; margin-bottom: 20px; display: inline-block; }"));
    client.println(F("</style></head><body>"));
    
    client.println(F("<a href='/log' class='btn-back'>&larr; Kembali</a>"));
    client.println(F("<h2>Back Surround Left History</h2>"));
    
    client.println(F("<div class='chart-box'><canvas id='myChart'></canvas></div>"));

    // --- SCRIPT JAVASCRIPT ---
    client.println(F("<script>"));
    client.print(F("  const lbls = [")); client.print(labels); client.println(F("];"));
    client.print(F("  const vals = [")); client.print(values); client.println(F("];"));
    client.print(F("  const refVals = [")); client.print(limitValues); client.println(F("];"));
    
    client.println(F("  function drawChart() {"));
    client.println(F("    const cvs = document.getElementById('myChart');"));
    client.println(F("    const ctx = cvs.getContext('2d');"));
    client.println(F("    const rect = cvs.getBoundingClientRect();"));
    client.println(F("    cvs.width = rect.width; cvs.height = rect.height;"));
    client.println(F("    const w = cvs.width; const h = cvs.height;"));
    
    client.println(F("    const padLeft=40; const padRight=20; const padTop=40; const padBottom=100;"));
    
    // --- 1. SKALA GRAFIK (Perbaikan Logika Range) ---
    // Cari nilai Max dan Min dari (Ref + 2) dan (Ref - 2)
    client.println(F("    let maxRef = Math.max(...refVals) + 2;")); 
    client.println(F("    let minRef = Math.min(...refVals) - 2;"));
    
    client.println(F("    let maxData = vals.length ? Math.max(...vals) : 100;"));
    client.println(F("    let minData = vals.length ? Math.min(...vals) : 0;"));
    
    // Gabungkan range data dan range limit agar semua masuk frame
    client.println(F("    let max = Math.max(maxData, maxRef) + 3;")); 
    client.println(F("    let min = Math.min(minData, minRef) - 3;"));
    client.println(F("    const range = max - min || 10;"));

    client.println(F("    const getX = (i) => padLeft + (i * (w - padLeft - padRight) / (lbls.length - 1 || 1));"));
    client.println(F("    const getY = (v) => h - padBottom - ((v - min) / range * (h - padBottom - padTop));"));

    // Gambar Grid
    client.println(F("    ctx.fillStyle='#0f1b33'; ctx.fillRect(0,0,w,h);"));
    client.println(F("    ctx.lineWidth=1; ctx.font='11px Arial'; ctx.textAlign='right';"));
    // Grid lebih rapat (dibagi 8) supaya lebih enak dibaca range kecilnya
    client.println(F("    for(let i=0; i<=8; i++){"));
    client.println(F("      let v = min + (range*(i/8)); let y = getY(v);"));
    client.println(F("      ctx.strokeStyle='#333'; ctx.beginPath(); ctx.moveTo(padLeft,y); ctx.lineTo(w-padRight,y); ctx.stroke();"));
    client.println(F("      ctx.fillStyle='#ccc'; ctx.fillText(v.toFixed(1), padLeft-5, y+4);"));
    client.println(F("    }"));

    // --- 2. FUNGSI GARIS LIMIT DINAMIS (FIX LOGIKA) ---
    // offset positif untuk batas atas (+2), negatif untuk batas bawah (-2)
    client.println(F("    function drawDynamicLimit(offset, label) {"));
    client.println(F("      if(refVals.length === 0) return;"));
    client.println(F("      ctx.beginPath();"));
    client.println(F("      ctx.strokeStyle='#ff4444'; ctx.lineWidth=2; ctx.setLineDash([5,5]);"));
    client.println(F("      refVals.forEach((r, i) => {"));
    
    // --- PERBAIKAN DI SINI: DITAMBAH OFFSET, BUKAN DIKALI ---
    client.println(F("          let val = r + offset;")); 
    
    client.println(F("          if(i===0) ctx.moveTo(getX(i), getY(val));"));
    client.println(F("          else ctx.lineTo(getX(i), getY(val));"));
    client.println(F("      });"));
    client.println(F("      ctx.stroke();"));
    // Tulis label kecil di ujung kanan data terakhir
    client.println(F("      let lastVal = refVals[refVals.length-1] + offset;"));
    client.println(F("      ctx.fillStyle='#ff4444'; ctx.textAlign='right'; ctx.fillText(label, w-padRight, getY(lastVal)-5);"));
    client.println(F("    }"));

    // Gambar Limit Atas (Ref + 2) dan Bawah (Ref - 2)
    client.println(F("    drawDynamicLimit(2, '');")); 
    client.println(F("    drawDynamicLimit(-2, '');"));

    // --- 3. GAMBAR DATA (BIRU) ---
    client.println(F("    if(vals.length > 0) {"));
    client.println(F("      ctx.beginPath(); ctx.fillStyle='rgba(0, 210, 255, 0.15)';"));
    client.println(F("      ctx.moveTo(getX(0), h-padBottom);"));
    client.println(F("      vals.forEach((v,i)=>ctx.lineTo(getX(i), getY(v)));"));
    client.println(F("      ctx.lineTo(getX(vals.length-1), h-padBottom); ctx.fill();"));
    
    client.println(F("      ctx.beginPath(); ctx.strokeStyle='#00d2ff'; ctx.lineWidth=2; ctx.setLineDash([]);"));
    client.println(F("      vals.forEach((v,i)=>{ if(i==0) ctx.moveTo(getX(i),getY(v)); else ctx.lineTo(getX(i),getY(v)); }); ctx.stroke();"));
    client.println(F("    }"));

    // --- 4. TITIK & NILAI ---
    client.println(F("    ctx.setLineDash([]); ctx.font='11px Arial';"));
    client.println(F("    vals.forEach((v,i)=>{"));
    client.println(F("      let x=getX(i); let y=getY(v);"));
    client.println(F("      ctx.beginPath(); ctx.fillStyle='#fff'; ctx.arc(x,y,3,0,Math.PI*2); ctx.fill();"));
    
    // Tampilkan Nilai Angka
    client.println(F("      ctx.textAlign='center'; ctx.fillStyle='#fff';"));
    client.println(F("      ctx.fillText(v.toFixed(1), x, y - 12);"));
    
    // Label Waktu
    client.println(F("      ctx.save(); ctx.translate(x, h-padBottom+15); ctx.rotate(-Math.PI/4);"));
    client.println(F("      ctx.textAlign='right'; ctx.fillStyle='#aaa'; ctx.font='10px Arial'; ctx.fillText(lbls[i],0,0); ctx.restore();"));
    client.println(F("    });"));
    client.println(F("  }"));
    
    client.println(F("  window.onload=drawChart; window.onresize=drawChart;"));
    client.println(F("</script></body></html>"));
}

void halaman_grafik_bsr(EthernetClient &client) {
     String labels = "";
    String values = "";
    String limitValues = ""; 
    float lastIndicator = 0.0;
    
    // --- QUERY DATA (LIMIT 30) ---
    if (dbAvailable && xSemaphoreTake(dbMutex, pdMS_TO_TICKS(2000))) {
        sqlite3_stmt *stmt = NULL;
        const char* sql = "SELECT BSL FROM logdata ORDER BY rowid DESC LIMIT 30"; 
        
        if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) == SQLITE_OK) {
            bool first = true;
            bool isLatestData = true;

            while (sqlite3_step(stmt) == SQLITE_ROW) {
                const char* rawData = (const char*)sqlite3_column_text(stmt, 0);
                String tStr = "";
                float val = 0.0;
                float currentInd = 0.0;

                // --- LOGIKA PARSING ---
                if (rawData) {
                    String rawStr = String(rawData);
                    int p1 = rawStr.indexOf('|');
                    int p2 = rawStr.indexOf('|', p1 + 1);
                    
                    if (p1 != -1) {
                        tStr = rawStr.substring(0, p1);
                        if(tStr.length() >= 16) {
                           tStr = tStr.substring(8, 10) + "-" + tStr.substring(5, 7) + " " + tStr.substring(11, 16);
                        }

                        if (p2 != -1) {
                            val = rawStr.substring(p1 + 1, p2).toFloat();
                            currentInd = rawStr.substring(p2 + 1).toFloat();
                        } else {
                            val = rawStr.substring(p1 + 1).toFloat();
                        }
                    } else {
                        val = rawStr.toFloat();
                        tStr = "-";
                    }
                }

                if (isLatestData) {
                    lastIndicator = currentInd; 
                    isLatestData = false;
                }

                if (!first) {
                    labels = String("'") + tStr + "'," + labels;
                    values = String(val, 1) + "," + values;
                    limitValues = String(currentInd, 1) + "," + limitValues; 
                } else {
                    labels = String("'") + tStr + "'";
                    values = String(val, 1);
                    limitValues = String(currentInd, 1);
                    first = false;
                }
            }
        }
        sqlite3_finalize(stmt);
        xSemaphoreGive(dbMutex);
    }

    // --- HTML OUTPUT ---
    client.println(F("HTTP/1.1 200 OK"));
    client.println(F("Content-Type: text/html"));
    client.println(F("Connection: close"));
    client.println();
    
    client.println(F("<!DOCTYPE html><html><head>"));
    client.println(F("<meta charset='UTF-8'><meta name='viewport' content='width=device-width, initial-scale=1.0'>"));
    client.println(F("<title>Back Surround Right History</title>"));
    client.println(F("<style>"));
    client.println(F("  body { background-color: #0b1220; color: #fff; font-family: Arial, sans-serif; display: flex; flex-direction: column; align-items: center; margin: 0; padding: 20px; }"));
    client.println(F("  .chart-box { position: relative; width: 100%; max-width: 900px; height: 500px; background: #0f1b33; padding: 10px; border-radius: 10px; box-shadow: 0 0 20px rgba(0,0,0,0.5); }"));
    client.println(F("  canvas { width: 100%; height: 100%; }"));
    client.println(F("  .btn-back { background: #1e90ff; color: white; text-decoration: none; padding: 8px 15px; border-radius: 5px; font-size: 14px; margin-bottom: 20px; display: inline-block; }"));
    client.println(F("</style></head><body>"));
    
    client.println(F("<a href='/log' class='btn-back'>&larr; Kembali</a>"));
    client.println(F("<h2>Back Surround Right History</h2>"));
    
    client.println(F("<div class='chart-box'><canvas id='myChart'></canvas></div>"));

    // --- SCRIPT JAVASCRIPT ---
    client.println(F("<script>"));
    client.print(F("  const lbls = [")); client.print(labels); client.println(F("];"));
    client.print(F("  const vals = [")); client.print(values); client.println(F("];"));
    client.print(F("  const refVals = [")); client.print(limitValues); client.println(F("];"));
    
    client.println(F("  function drawChart() {"));
    client.println(F("    const cvs = document.getElementById('myChart');"));
    client.println(F("    const ctx = cvs.getContext('2d');"));
    client.println(F("    const rect = cvs.getBoundingClientRect();"));
    client.println(F("    cvs.width = rect.width; cvs.height = rect.height;"));
    client.println(F("    const w = cvs.width; const h = cvs.height;"));
    
    client.println(F("    const padLeft=40; const padRight=20; const padTop=40; const padBottom=100;"));
    
    // --- 1. SKALA GRAFIK (Perbaikan Logika Range) ---
    // Cari nilai Max dan Min dari (Ref + 2) dan (Ref - 2)
    client.println(F("    let maxRef = Math.max(...refVals) + 2;")); 
    client.println(F("    let minRef = Math.min(...refVals) - 2;"));
    
    client.println(F("    let maxData = vals.length ? Math.max(...vals) : 100;"));
    client.println(F("    let minData = vals.length ? Math.min(...vals) : 0;"));
    
    // Gabungkan range data dan range limit agar semua masuk frame
    client.println(F("    let max = Math.max(maxData, maxRef) + 3;")); 
    client.println(F("    let min = Math.min(minData, minRef) - 3;"));
    client.println(F("    const range = max - min || 10;"));

    client.println(F("    const getX = (i) => padLeft + (i * (w - padLeft - padRight) / (lbls.length - 1 || 1));"));
    client.println(F("    const getY = (v) => h - padBottom - ((v - min) / range * (h - padBottom - padTop));"));

    // Gambar Grid
    client.println(F("    ctx.fillStyle='#0f1b33'; ctx.fillRect(0,0,w,h);"));
    client.println(F("    ctx.lineWidth=1; ctx.font='11px Arial'; ctx.textAlign='right';"));
    // Grid lebih rapat (dibagi 8) supaya lebih enak dibaca range kecilnya
    client.println(F("    for(let i=0; i<=8; i++){"));
    client.println(F("      let v = min + (range*(i/8)); let y = getY(v);"));
    client.println(F("      ctx.strokeStyle='#333'; ctx.beginPath(); ctx.moveTo(padLeft,y); ctx.lineTo(w-padRight,y); ctx.stroke();"));
    client.println(F("      ctx.fillStyle='#ccc'; ctx.fillText(v.toFixed(1), padLeft-5, y+4);"));
    client.println(F("    }"));

    // --- 2. FUNGSI GARIS LIMIT DINAMIS (FIX LOGIKA) ---
    // offset positif untuk batas atas (+2), negatif untuk batas bawah (-2)
    client.println(F("    function drawDynamicLimit(offset, label) {"));
    client.println(F("      if(refVals.length === 0) return;"));
    client.println(F("      ctx.beginPath();"));
    client.println(F("      ctx.strokeStyle='#ff4444'; ctx.lineWidth=2; ctx.setLineDash([5,5]);"));
    client.println(F("      refVals.forEach((r, i) => {"));
    
    // --- PERBAIKAN DI SINI: DITAMBAH OFFSET, BUKAN DIKALI ---
    client.println(F("          let val = r + offset;")); 
    
    client.println(F("          if(i===0) ctx.moveTo(getX(i), getY(val));"));
    client.println(F("          else ctx.lineTo(getX(i), getY(val));"));
    client.println(F("      });"));
    client.println(F("      ctx.stroke();"));
    // Tulis label kecil di ujung kanan data terakhir
    client.println(F("      let lastVal = refVals[refVals.length-1] + offset;"));
    client.println(F("      ctx.fillStyle='#ff4444'; ctx.textAlign='right'; ctx.fillText(label, w-padRight, getY(lastVal)-5);"));
    client.println(F("    }"));

    // Gambar Limit Atas (Ref + 2) dan Bawah (Ref - 2)
    client.println(F("    drawDynamicLimit(2, '');")); 
    client.println(F("    drawDynamicLimit(-2, '');"));

    // --- 3. GAMBAR DATA (BIRU) ---
    client.println(F("    if(vals.length > 0) {"));
    client.println(F("      ctx.beginPath(); ctx.fillStyle='rgba(0, 210, 255, 0.15)';"));
    client.println(F("      ctx.moveTo(getX(0), h-padBottom);"));
    client.println(F("      vals.forEach((v,i)=>ctx.lineTo(getX(i), getY(v)));"));
    client.println(F("      ctx.lineTo(getX(vals.length-1), h-padBottom); ctx.fill();"));
    
    client.println(F("      ctx.beginPath(); ctx.strokeStyle='#00d2ff'; ctx.lineWidth=2; ctx.setLineDash([]);"));
    client.println(F("      vals.forEach((v,i)=>{ if(i==0) ctx.moveTo(getX(i),getY(v)); else ctx.lineTo(getX(i),getY(v)); }); ctx.stroke();"));
    client.println(F("    }"));

    // --- 4. TITIK & NILAI ---
    client.println(F("    ctx.setLineDash([]); ctx.font='11px Arial';"));
    client.println(F("    vals.forEach((v,i)=>{"));
    client.println(F("      let x=getX(i); let y=getY(v);"));
    client.println(F("      ctx.beginPath(); ctx.fillStyle='#fff'; ctx.arc(x,y,3,0,Math.PI*2); ctx.fill();"));
    
    // Tampilkan Nilai Angka
    client.println(F("      ctx.textAlign='center'; ctx.fillStyle='#fff';"));
    client.println(F("      ctx.fillText(v.toFixed(1), x, y - 12);"));
    
    // Label Waktu
    client.println(F("      ctx.save(); ctx.translate(x, h-padBottom+15); ctx.rotate(-Math.PI/4);"));
    client.println(F("      ctx.textAlign='right'; ctx.fillStyle='#aaa'; ctx.font='10px Arial'; ctx.fillText(lbls[i],0,0); ctx.restore();"));
    client.println(F("    });"));
    client.println(F("  }"));
    
    client.println(F("  window.onload=drawChart; window.onresize=drawChart;"));
    client.println(F("</script></body></html>"));
}


void halaman_grafik_visual(EthernetClient &client) {
     String labels = "";
    String values = "";
    String limitValues = ""; 
    float lastIndicator = 0.0;
    
    // --- QUERY DATA (LIMIT 30) ---
    if (dbAvailable && xSemaphoreTake(dbMutex, pdMS_TO_TICKS(2000))) {
        sqlite3_stmt *stmt = NULL;
        const char* sql = "SELECT FL FROM logdata ORDER BY rowid DESC LIMIT 30"; 
        
        if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) == SQLITE_OK) {
            bool first = true;
            bool isLatestData = true;

            while (sqlite3_step(stmt) == SQLITE_ROW) {
                const char* rawData = (const char*)sqlite3_column_text(stmt, 0);
                String tStr = "";
                float val = 0.0;
                float currentInd = 0.0;

                // --- LOGIKA PARSING ---
                if (rawData) {
                    String rawStr = String(rawData);
                    int p1 = rawStr.indexOf('|');
                    int p2 = rawStr.indexOf('|', p1 + 1);
                    
                    if (p1 != -1) {
                        tStr = rawStr.substring(0, p1);
                        if(tStr.length() >= 16) {
                           tStr = tStr.substring(8, 10) + "-" + tStr.substring(5, 7) + " " + tStr.substring(11, 16);
                        }

                        if (p2 != -1) {
                            val = rawStr.substring(p1 + 1, p2).toFloat();
                            currentInd = rawStr.substring(p2 + 1).toFloat();
                        } else {
                            val = rawStr.substring(p1 + 1).toFloat();
                        }
                    } else {
                        val = rawStr.toFloat();
                        tStr = "-";
                    }
                }

                if (isLatestData) {
                    lastIndicator = currentInd; 
                    isLatestData = false;
                }

                if (!first) {
                    labels = String("'") + tStr + "'," + labels;
                    values = String(val, 1) + "," + values;
                    limitValues = String(currentInd, 1) + "," + limitValues; 
                } else {
                    labels = String("'") + tStr + "'";
                    values = String(val, 1);
                    limitValues = String(currentInd, 1);
                    first = false;
                }
            }
        }
        sqlite3_finalize(stmt);
        xSemaphoreGive(dbMutex);
    }

    // --- HTML OUTPUT ---
    client.println(F("HTTP/1.1 200 OK"));
    client.println(F("Content-Type: text/html"));
    client.println(F("Connection: close"));
    client.println();
    
    client.println(F("<!DOCTYPE html><html><head>"));
    client.println(F("<meta charset='UTF-8'><meta name='viewport' content='width=device-width, initial-scale=1.0'>"));
    client.println(F("<title>Visual History</title>"));
    client.println(F("<style>"));
    client.println(F("  body { background-color: #0b1220; color: #fff; font-family: Arial, sans-serif; display: flex; flex-direction: column; align-items: center; margin: 0; padding: 20px; }"));
    client.println(F("  .chart-box { position: relative; width: 100%; max-width: 900px; height: 500px; background: #0f1b33; padding: 10px; border-radius: 10px; box-shadow: 0 0 20px rgba(0,0,0,0.5); }"));
    client.println(F("  canvas { width: 100%; height: 100%; }"));
    client.println(F("  .btn-back { background: #1e90ff; color: white; text-decoration: none; padding: 8px 15px; border-radius: 5px; font-size: 14px; margin-bottom: 20px; display: inline-block; }"));
    client.println(F("</style></head><body>"));
    
    client.println(F("<a href='/log' class='btn-back'>&larr; Kembali</a>"));
    client.println(F("<h2>Visual History</h2>"));
    
    client.println(F("<div class='chart-box'><canvas id='myChart'></canvas></div>"));

    // --- SCRIPT JAVASCRIPT ---
    client.println(F("<script>"));
    client.print(F("  const lbls = [")); client.print(labels); client.println(F("];"));
    client.print(F("  const vals = [")); client.print(values); client.println(F("];"));
    client.print(F("  const refVals = [")); client.print(limitValues); client.println(F("];"));
    
    client.println(F("  function drawChart() {"));
    client.println(F("    const cvs = document.getElementById('myChart');"));
    client.println(F("    const ctx = cvs.getContext('2d');"));
    client.println(F("    const rect = cvs.getBoundingClientRect();"));
    client.println(F("    cvs.width = rect.width; cvs.height = rect.height;"));
    client.println(F("    const w = cvs.width; const h = cvs.height;"));
    
    client.println(F("    const padLeft=40; const padRight=20; const padTop=40; const padBottom=100;"));
    
    // --- 1. SKALA GRAFIK (Perbaikan Logika Range) ---
    // Cari nilai Max dan Min dari (Ref + 2) dan (Ref - 2)
    client.println(F("    let maxRef = Math.max(...refVals) + 2;")); 
    client.println(F("    let minRef = Math.min(...refVals) - 2;"));
    
    client.println(F("    let maxData = vals.length ? Math.max(...vals) : 100;"));
    client.println(F("    let minData = vals.length ? Math.min(...vals) : 0;"));
    
    // Gabungkan range data dan range limit agar semua masuk frame
    client.println(F("    let max = Math.max(maxData, maxRef) + 3;")); 
    client.println(F("    let min = Math.min(minData, minRef) - 3;"));
    client.println(F("    const range = max - min || 10;"));

    client.println(F("    const getX = (i) => padLeft + (i * (w - padLeft - padRight) / (lbls.length - 1 || 1));"));
    client.println(F("    const getY = (v) => h - padBottom - ((v - min) / range * (h - padBottom - padTop));"));

    // Gambar Grid
    client.println(F("    ctx.fillStyle='#0f1b33'; ctx.fillRect(0,0,w,h);"));
    client.println(F("    ctx.lineWidth=1; ctx.font='11px Arial'; ctx.textAlign='right';"));
    // Grid lebih rapat (dibagi 8) supaya lebih enak dibaca range kecilnya
    client.println(F("    for(let i=0; i<=8; i++){"));
    client.println(F("      let v = min + (range*(i/8)); let y = getY(v);"));
    client.println(F("      ctx.strokeStyle='#333'; ctx.beginPath(); ctx.moveTo(padLeft,y); ctx.lineTo(w-padRight,y); ctx.stroke();"));
    client.println(F("      ctx.fillStyle='#ccc'; ctx.fillText(v.toFixed(1), padLeft-5, y+4);"));
    client.println(F("    }"));

    // --- 2. FUNGSI GARIS LIMIT DINAMIS (FIX LOGIKA) ---
    // offset positif untuk batas atas (+2), negatif untuk batas bawah (-2)
    client.println(F("    function drawDynamicLimit(offset, label) {"));
    client.println(F("      if(refVals.length === 0) return;"));
    client.println(F("      ctx.beginPath();"));
    client.println(F("      ctx.strokeStyle='#ff4444'; ctx.lineWidth=2; ctx.setLineDash([5,5]);"));
    client.println(F("      refVals.forEach((r, i) => {"));
    
    // --- PERBAIKAN DI SINI: DITAMBAH OFFSET, BUKAN DIKALI ---
    client.println(F("          let val = r + offset;")); 
    
    client.println(F("          if(i===0) ctx.moveTo(getX(i), getY(val));"));
    client.println(F("          else ctx.lineTo(getX(i), getY(val));"));
    client.println(F("      });"));
    client.println(F("      ctx.stroke();"));
    // Tulis label kecil di ujung kanan data terakhir
    client.println(F("      let lastVal = refVals[refVals.length-1] + offset;"));
    client.println(F("      ctx.fillStyle='#ff4444'; ctx.textAlign='right'; ctx.fillText(label, w-padRight, getY(lastVal)-5);"));
    client.println(F("    }"));

    // Gambar Limit Atas (Ref + 2) dan Bawah (Ref - 2)
    client.println(F("    drawDynamicLimit(2, '');")); 
    client.println(F("    drawDynamicLimit(-2, '');"));

    // --- 3. GAMBAR DATA (BIRU) ---
    client.println(F("    if(vals.length > 0) {"));
    client.println(F("      ctx.beginPath(); ctx.fillStyle='rgba(0, 210, 255, 0.15)';"));
    client.println(F("      ctx.moveTo(getX(0), h-padBottom);"));
    client.println(F("      vals.forEach((v,i)=>ctx.lineTo(getX(i), getY(v)));"));
    client.println(F("      ctx.lineTo(getX(vals.length-1), h-padBottom); ctx.fill();"));
    
    client.println(F("      ctx.beginPath(); ctx.strokeStyle='#00d2ff'; ctx.lineWidth=2; ctx.setLineDash([]);"));
    client.println(F("      vals.forEach((v,i)=>{ if(i==0) ctx.moveTo(getX(i),getY(v)); else ctx.lineTo(getX(i),getY(v)); }); ctx.stroke();"));
    client.println(F("    }"));

    // --- 4. TITIK & NILAI ---
    client.println(F("    ctx.setLineDash([]); ctx.font='11px Arial';"));
    client.println(F("    vals.forEach((v,i)=>{"));
    client.println(F("      let x=getX(i); let y=getY(v);"));
    client.println(F("      ctx.beginPath(); ctx.fillStyle='#fff'; ctx.arc(x,y,3,0,Math.PI*2); ctx.fill();"));
    
    // Tampilkan Nilai Angka
    client.println(F("      ctx.textAlign='center'; ctx.fillStyle='#fff';"));
    client.println(F("      ctx.fillText(v.toFixed(1), x, y - 12);"));
    
    // Label Waktu
    client.println(F("      ctx.save(); ctx.translate(x, h-padBottom+15); ctx.rotate(-Math.PI/4);"));
    client.println(F("      ctx.textAlign='right'; ctx.fillStyle='#aaa'; ctx.font='10px Arial'; ctx.fillText(lbls[i],0,0); ctx.restore();"));
    client.println(F("    });"));
    client.println(F("  }"));
    
    client.println(F("  window.onload=drawChart; window.onresize=drawChart;"));
    client.println(F("</script></body></html>"));
}
