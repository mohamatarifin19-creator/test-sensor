void halaman_log(EthernetClient &client){
  
    client.println(F("<!DOCTYPE html>"));
    client.println(F("<html>"));
    client.println(F("<head>"));
    client.println(F("<meta charset='utf-8'>"));
    client.println(F("<title>System Sensor Sound & Visual</title>"));
    client.println(F("<style>"));
    client.println(F(":root {"));
    client.println(F("    --bg:#0f1720;"));
    client.println(F("    --card:#0b1220;"));
    client.println(F("    --muted:#9aa7b2;"));
    client.println(F("    --accent:#1e90ff;"));
    client.println(F("    --log:#FAFAFA;"));
    client.println(F("    --danger:#ff4444;")); // Warna merah untuk alert
    client.println(F("}"));
    client.println(F("body {"));
    client.println(F("    margin:0;"));
    client.println(F("    font-family:Inter,Arial,Helvetica,sans-serif;"));
    client.println(F("    background:var(--bg);"));
    client.println(F("    color:#e6eef6;"));
    client.println(F("}"));
    client.println(F(".container {"));
    client.println(F("    max-width:980px;"));
    client.println(F("    margin:24px auto;"));
    client.println(F("    padding:20px;"));
    client.println(F("    background:linear-gradient(180deg, rgba(255,255,255,0.02), rgba(255,255,255,0.01));"));
    client.println(F("    border-radius:12px;"));
    client.println(F("    box-shadow:0 6px 24px rgba(2,6,23,0.6);"));
    client.println(F("}"));
    client.println(F("h1 {margin:0 0 12px 0}"));
    client.println(F(".controls {margin-top:12px}"));
    client.println(F("button {"));
    client.println(F("    background:var(--accent);"));
    client.println(F("    border:none;"));
    client.println(F("    padding:10px 14px;"));
    client.println(F("    border-radius:8px;"));
    client.println(F("    color:#fff;"));
    client.println(F("    cursor:pointer;"));
    client.println(F("    margin-right:8px;"));
    client.println(F("}"));
    client.println(F(".btn-muted {"));
    client.println(F("    background:transparent;"));
    client.println(F("    border:1px solid rgba(255,255,255,0.06);"));
    client.println(F("    color:var(--muted);"));
    client.println(F("}"));

    client.println(F(".ml {"));
    client.println(F("    color: var(--log);"));
    client.println(F("    text-decoration: none;"));
    client.println(F("}"));
    client.println(F(".ml:hover {"));
    client.println(F("    text-decoration: underline;"));
    client.println(F("}"));
        
    client.println(F("table {"));
    client.println(F("    width: 100%;"));
    client.println(F("    border-collapse: collapse;"));
    client.println(F("    margin-top: 12px;"));
    client.println(F("    font-size: 13px;"));
    client.println(F("}"));
    client.println(F("th {"));
    client.println(F("    background: rgba(255,255,255,0.05);"));
    client.println(F("    padding: 8px 6px;"));
    client.println(F("    text-align: left;"));
    client.println(F("    border-bottom: 2px solid rgba(255,255,255,0.1);"));
    client.println(F("    font-weight: 600;"));
    client.println(F("}"));
    client.println(F("td {"));
    client.println(F("    padding: 6px;"));
    client.println(F("    border-bottom: 1px solid rgba(255,255,255,0.05);"));
    client.println(F("}"));
    client.println(F("tr:hover {"));
    client.println(F("    background: rgba(255,255,255,0.02);"));
    client.println(F("}"));

    client.println(F(".info {color:var(--muted);margin-top:6px}"));
    client.println(F(".nav {margin-top:12px}"));
    client.println(F("a.navlink {"));
    client.println(F("    color:var(--log);"));
    client.println(F("    text-decoration:none;"));
    client.println(F("    margin-right:12px;"));
    client.println(F("}"));
    client.println(F(".card {"));
    client.println(F("    background:var(--card);"));
    client.println(F("    padding:12px;"));
    client.println(F("    border-radius:10px;"));
    client.println(F("    margin-top:12px;"));
    client.println(F("}"));
    client.println(F("thead th {color:var(--muted);font-weight:600}"));
    client.println(F("small {color:var(--muted)}"));
    client.println(F(".nav-controls {"));
    client.println(F("    margin-bottom: 15px;"));
    client.println(F("    display: flex;"));
    client.println(F("    align-items: center;"));
    client.println(F("    gap: 10px;"));
    client.println(F("}"));
    client.println(F("button:disabled {"));
    client.println(F("    opacity: 0.5;"));
    client.println(F("    cursor: not-allowed;"));
    client.println(F("}"));
    client.println(F("input[type='number'] {"));
    client.println(F("    width: 60px;"));
    client.println(F("    background: var(--card);"));
    client.println(F("    color: white;"));
    client.println(F("    border: 1px solid rgba(255,255,255,0.1);"));
    client.println(F("    padding: 5px;"));
    client.println(F("    border-radius: 4px;"));
    client.println(F("}"));
    client.println(F("</style>"));
    client.println(F("</head>"));
    client.println(F("<body>"));
    client.println(F("<div class='container'>"));
    client.println(F("    <h1>SYSTEM SENSOR SOUND & VISUAL</h1>"));
    client.println(F("    <div id='status' class='info'>Memuat status...</div>"));
    client.println(F("    <div class='controls'>"));
    client.println(F("        <button id='start'>Start Send Log</button>"));
    client.println(F("        <button id='stop' class='btn-muted'>Stop Send Log</button>"));
    client.println(F("        <button id='clearlog' class='btn-muted'>Hapus Log</button>"));
    client.println(F("        <a class='navlink' href='/'>Home</a>"));
    client.println(F("        <a class='navlink' href='/setting'>Setting</a>"));
    client.println(F("    </div>"));
    client.println(F("    <div class='card'>"));
    client.println(F("        <h3>Ringkasan Terakhir</h3>"));
    client.println(F("        <div class='nav-controls'>"));
    client.println(F("            <button id='firstLog' class='btn-muted'>First</button>"));
    client.println(F("            <button id='prevLog' class='btn-muted'>Prev</button>"));
    client.println(F("            <button id='nextLog' class='btn-muted'>Next</button>"));
    client.println(F("            <button id='lastLog' class='btn-muted'>Last</button>"));
    client.println(F("            <span style='color: var(--muted);'>"));
    client.println(F("                Log: <input type='number' id='jumpToLog' min='1' value='1'>"));
    client.println(F("                of <span id='totalLogs'>0</span>"));
    client.println(F("            </span>"));
    client.println(F("            <button id='jumpBtn' class='btn-muted'>Jump</button>"));
    client.println(F("        </div>"));
    client.println(F("        <div id='summary'>Memuat data...</div>"));
    client.println(F("    </div>"));
    client.println(F("</div>"));
    
    client.println(F("<script>"));
    client.println(F("let currentOffset = 0;"));
    client.println(F("let totalLogCount = 100;"));
    client.println(F("let isManualNavigation = false;"));
    client.println(F("let currentMode = '2way';"));

    // --- FUNGSI FORMAT VALUE DENGAN TOLERANSI WARNA ---
    client.println(F("function fmt(val, ind, unit) {"));
    client.println(F("    let v = parseFloat(val);"));
    client.println(F("    let i = parseFloat(ind);"));
    // Cek jika val atau ind bukan angka (misal N/A), kembalikan polos
    client.println(F("    if (isNaN(v) || isNaN(i)) return val + unit;"));
    // Logika Toleransi +/- 2
    //client.println(F("    if (v > (i + 2) || v < (i - 2)) {"));
    client.println(F("    if (v > (i + "));client.println(toleransidata);client.println(F("    ) || v < (i - "));client.println(toleransidata);client.println(F("    )) {"));
    client.println(F("        return `<span style='color:var(--danger);font-weight:bold'>${val}${unit}</span>`;"));
    client.println(F("    }"));
    client.println(F("    return val + unit;"));
    client.println(F("}"));
    // --------------------------------------------------

    client.println(F("function displayLog(row) {"));
    client.println(F("    const recordNum = row.record_number;"));
    client.println(F("    let html = '<table><thead><tr><th>Record Number</th><th>Time</th><th>Description</th><th>Measured Value</th></tr></thead><tbody>';"));
    client.println(F("    "));

    // Menggunakan fungsi fmt() untuk membandingkan value dengan indikator
    client.println(F("    const measurements = ["));
    client.println(F("        { desc: 'SPL Silence', value: fmt(row.spl_silence, row.indSLICE, 'dBc'), time: row.timeSLICE, type: 'all' },"));
    
    // Left
    client.println(F("        { desc: `<a href=\'/grafig/leftlow\' class='ml'>Left Low</a>`, value: fmt(row.left_low, row.indLL, 'dBc'), time: row.timeLL, type: 'all' },"));
    client.println(F("        { desc: `<a href=\'/grafig/leftmid\' class='ml'>Left Mid</a>`, value: fmt(row.left_mid, row.indLM, 'dBc'), time: row.timeLM, type: 'mid' },"));
    client.println(F("        { desc: `<a href=\'/grafig/lefthigh\' class='ml'>Left High</a>`, value: fmt(row.left_high, row.indLH, 'dBc'), time: row.timeLH, type: 'all' },"));
    client.println(F("        { desc: `<a href=\'/grafig/leftveryhigh\' class='ml'>Left Very High</a>`, value: fmt(row.left_vhigh, row.indLVH, 'dBc'), time: row.timeLVH, type: 'vhigh' },"));

    // Right
    client.println(F("        { desc: `<a href=\'/grafig/rightlow\' class='ml'>Right Low</a>`, value: fmt(row.right_low, row.indRL, 'dBc'), time: row.timeRL, type: 'all' },"));
    client.println(F("        { desc: `<a href=\'/grafig/rightmid\' class='ml'>Right Mid</a>`, value: fmt(row.right_mid, row.indRM, 'dBc'), time: row.timeRM, type: 'mid' },"));
    client.println(F("        { desc: `<a href=\'/grafig/righthigh\' class='ml'>Right High</a>`, value: fmt(row.right_high, row.indRH, 'dBc'), time: row.timeRH, type: 'all' },"));
    client.println(F("        { desc: `<a href=\'/grafig/rightveryhigh\' class='ml'>Right Very High</a>`, value: fmt(row.right_vhigh, row.indRVH, 'dBc'), time: row.timeRVH, type: 'vhigh' },"));

    // Center
    client.println(F("        { desc: `<a href=\'/grafig/centerlow\' class='ml'>Center Low</a>`, value: fmt(row.center_low, row.indCL, 'dBc'), time: row.timeCL, type: 'all' },"));
    client.println(F("        { desc: `<a href=\'/grafig/centermid\' class='ml'>Center Mid</a>`, value: fmt(row.center_mid, row.indCM, 'dBc'), time: row.timeCM, type: 'mid' },"));
    client.println(F("        { desc: `<a href=\'/grafig/centerhigh\' class='ml'>Center High</a>`, value: fmt(row.center_high, row.indCH, 'dBc'), time: row.timeCH, type: 'all' },"));
    client.println(F("        { desc: `<a href=\'/grafig/centerveryhigh\' class='ml'>Center Very High</a>`, value: fmt(row.center_vhigh, row.indCVH, 'dBc'), time: row.timeCVH, type: 'vhigh' },"));

    // Sub & Surrounds
    client.println(F("        { desc: `<a href=\'/grafig/sub\' class='ml'>Subwoofer</a>`, value: fmt(row.lfe, row.indSUB, 'dBc'), time: row.timeSUB, type: 'all' },"));
    client.println(F("        { desc: `<a href=\'/grafig/sl\' class='ml'>Surround Left</a>`, value: fmt(row.ls, row.indSL, 'dBc'), time: row.timeSL, type: 'all' },"));
    client.println(F("        { desc: `<a href=\'/grafig/sr\' class='ml'>Surround Righ</a>`, value: fmt(row.rs, row.indSR, 'dBc'), time: row.timeSR, type: 'all' },"));
    client.println(F("        { desc: `<a href=\'/grafig/bsl\' class='ml'>Back Surround Left</a>`, value: fmt(row.lrs, row.indBSL, 'dBc'), time: row.timeBSL, type: 'all' },"));
    client.println(F("        { desc: `<a href=\'/grafig/bsl\' class='ml'>Back Surround Righ</a>`, value: fmt(row.rrs, row.indBSR, 'dBc'), time: row.timeBSR, type: 'all' },"));
    
    // Visual
    client.println(F("        { desc: `<a href=\'/grafig/visual\' class='ml'>Footlambert</a>`, value: fmt(row.luminance, row.indFL, 'fL'), time: row.timeFL, type: 'all' },"));
    client.println(F("        { desc: 'Color x', value: fmt(row.color_x, row.indX, 'x'), time: row.timeX, type: 'all' },"));
    client.println(F("        { desc: 'Color y', value: fmt(row.color_y, row.indY, 'y'), time: row.timeY, type: 'all' },"));
    
    client.println(F("        { desc: '# Script Ended', value: '0', time: row.timeSLICE, type: 'all' }"));
    client.println(F("    ];"));
    client.println(F("    "));

    client.println(F("    measurements.forEach(measurement => {"));
    client.println(F("        let show = true;"));
    client.println(F("        if (currentMode === '2way' && (measurement.type === 'mid' || measurement.type === 'vhigh')) show = false;"));
    client.println(F("        if (currentMode === '3way' && measurement.type === 'vhigh') show = false;"));
    client.println(F("        "));
    client.println(F("        if (show) {"));
    client.println(F("            const displayTime = measurement.time && measurement.time !== 'N/A' ? measurement.time : '---';"));
    client.println(F("            html += `<tr><td>${recordNum}</td><td>${displayTime}</td><td>${measurement.desc}</td><td>${measurement.value}</td></tr>`;"));
    client.println(F("        }"));
    client.println(F("    });"));
    client.println(F("    "));
    client.println(F("    html += '</tbody></table>';"));
    client.println(F("    document.getElementById('summary').innerHTML = html;"));
    client.println(F("}"));
    
    client.println(F("async function loadLog(offset) {"));
    client.println(F("    if (offset < 0) offset = 0;"));
    client.println(F("    try {"));
    client.println(F("        const r = await fetch('/api/log?limit=1&offset=' + offset);"));
    client.println(F("        const arr = await r.json();"));
    client.println(F("        if (arr.length > 0) {"));
    client.println(F("            displayLog(arr[0]);"));
    client.println(F("            currentOffset = offset;"));
    client.println(F("            document.getElementById('jumpToLog').value = offset + 1;"));
    client.println(F("            isManualNavigation = true;"));
    client.println(F("            updateNavButtons();"));
    client.println(F("        }"));
    client.println(F("    } catch (e) { console.error(e); }"));
    client.println(F("}"));
    
    client.println(F("function updateNavButtons() {"));
    client.println(F("    document.getElementById('firstLog').disabled = (currentOffset === 0);"));
    client.println(F("    document.getElementById('prevLog').disabled = (currentOffset === 0);"));
    client.println(F("    document.getElementById('nextLog').disabled = (currentOffset >= totalLogCount - 1);"));
    client.println(F("    document.getElementById('lastLog').disabled = (currentOffset >= 700 - 1);"));
    client.println(F("}"));
    
    client.println(F("async function refreshLogData() {"));
    client.println(F("    try {"));
    client.println(F("        if (!isManualNavigation) {"));
    client.println(F("            const r = await fetch('/api/log?limit=1&offset=' + currentOffset);"));
    client.println(F("            const arr = await r.json();"));
    client.println(F("            if (arr.length > 0) displayLog(arr[0]);"));
    client.println(F("        }"));
    client.println(F("        isManualNavigation = false;"));
    client.println(F("    } catch (e) { console.error(e); }"));
    client.println(F("}"));
    
    client.println(F("async function status() {"));
    client.println(F("    try {"));
    client.println(F("        const r = await fetch('/api/status');"));
    client.println(F("        const j = await r.json();"));
    client.println(F("        document.getElementById('status').innerText ="));
    client.println(F("            'System: ' + j.system +"));
    client.println(F("            ' | Mode: ' + j.mode +"));
    client.println(F("            ' | Logging: ' + (j.logging ? 'ON' : 'OFF') +"));
    client.println(F("            ' | IP: ' + j.ip;"));
    client.println(F("        currentMode = j.mode;"));
    client.println(F("    } catch (e) {"));
    client.println(F("        document.getElementById('status').innerText = 'Gagal memuat status';"));
    client.println(F("    }"));
    client.println(F("}"));
    
    client.println(F("async function sendLog(state) {"));
    client.println(F("    try {"));
    client.println(F("        const r = await fetch('/api/sendlog?state=' + state);"));
    client.println(F("        status();"));
    client.println(F("    } catch (e) { alert('Gagal mengirim perintah.'); }"));
    client.println(F("}"));
    
    client.println(F("async function clearLog() {"));
    client.println(F("    if (confirm('Yakin ingin menghapus semua data log?')) {"));
    client.println(F("        try {"));
    client.println(F("            const r = await fetch('/api/clearlog');"));
    client.println(F("            const result = await r.json();"));
    client.println(F("            alert(result.message);"));
    client.println(F("            status();"));
    client.println(F("            loadLog(0);"));
    client.println(F("        } catch (e) { alert('Gagal mengosongkan log'); }"));
    client.println(F("    }"));
    client.println(F("}"));
    
    client.println(F("// Event listeners"));
    client.println(F("document.getElementById('start').addEventListener('click', () => sendLog('on'));"));
    client.println(F("document.getElementById('stop').addEventListener('click', () => sendLog('off'));"));
    client.println(F("document.getElementById('clearlog').addEventListener('click', clearLog);"));
    client.println(F("document.getElementById('firstLog').addEventListener('click', () => loadLog(0));"));
    client.println(F("document.getElementById('prevLog').addEventListener('click', () => { if (currentOffset > 0) loadLog(currentOffset - 1); });"));
    client.println(F("document.getElementById('nextLog').addEventListener('click', () => { if (currentOffset < totalLogCount - 1) loadLog(currentOffset + 1); });"));
    client.println(F("document.getElementById('lastLog').addEventListener('click', () => loadLog(totalLogCount));"));
    client.println(F("document.getElementById('jumpBtn').addEventListener('click', () => {"));
    client.println(F("    const logNum = parseInt(document.getElementById('jumpToLog').value);"));
    client.println(F("    if (logNum >= 1 && logNum <= totalLogCount) loadLog(logNum - 1);"));
    client.println(F("    else alert('Nomor log tidak valid');"));
    client.println(F("});"));
    
    client.println(F("// Load awal"));
    client.println(F("status();"));
    client.println(F("loadLog(0);"));
    client.println(F("setInterval(status, 5000);"));
    client.println(F("setInterval(refreshLogData, 3000);"));
    client.println(F("</script>"));
    client.println(F("</body>"));
    client.println(F("</html>"));
}