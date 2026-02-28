void udpkontrol() {
    // 1. Cek apakah ada paket masuk tanpa memblokir CPU
    int packetSize = Udp.parsePacket();
    
    if (packetSize > 0) {
        // 2. Bersihkan buffer sebelum membaca data baru
        memset(packetBufferudp, 0, UDP_TX_PACKET_MAX_SIZE);
        
        // 3. Baca paket ke dalam buffer
        Udp.read(packetBufferudp, UDP_TX_PACKET_MAX_SIZE);
        
        // 4. Konversi ke String secara aman
        String triger = String(packetBufferudp);
        triger.trim(); 

        Serial.print("UDP In: ");
        Serial.println(triger);

        // --- Contoh Logika Kontrol ---
        if (triger == "START_SSV") {
            triggerLoggingManual(true);
        } 
        else if (triger == "STOP_MEASURE") {
            triggerLoggingManual(false);
        }

        // 5. HAPUS delay(10). UDP.parsePacket sudah cukup efisien.
    }
}


void triggerLoggingManual(bool turnOn) {
    // Kita siapkan objek client kosong karena handleApiSendLog butuh EthernetClient
    // (Ini aman dilakukan selama EthernetClient tidak digunakan untuk menulis data jika client tidak terhubung)
    EthernetClient dummyClient; 
    
    // Kita buat string query palsu sesuai format yang diminta handleApiSendLog
    String fakeQuery = turnOn ? "state=on" : "state=off";
    
    Serial.println(turnOn ? "--- Triggering LOG ON via Manual ---" : "--- Triggering LOG OFF via Manual ---");
    
    // Panggil fungsi asli tanpa merubah isinya
    handleApiSendLog(dummyClient, fakeQuery);
}


void handleApiSaveAV(EthernetClient &client, String postData) {
    
        StaticJsonDocument<2048> doc;
        DeserializationError error = deserializeJson(doc, client);
        String sysSound = doc["system_sound"];
        String modeStr = doc["mode"];
        
        // Update variabel global
        
        isAtmos = false;
        
        if (modeStr == "2way") modeNum = 1;
        else if (modeStr == "3way") modeNum = 2;
        else if (modeStr == "4way") modeNum = 3;
        else modeNum = 3; // Default
        EEPROM.write(EEPROM_ADDR_MODE,modeNum);
        EEPROM.commit();
        Serial.printf("✅ AV Config Saved: System=%s, Mode=%s (ID: %d)\n", sysSound.c_str(), modeStr.c_str(), modeNum);
    serveString(client, "application/json", "{\"status\":\"success\"}");
}

void handleApiSendLog(EthernetClient &client, String query) {
    Serial.println("handleApiSendLog called");
    state = getQueryParam(query,"state");
    
    if (state == "on") {
        // Reset state dan mulai baru
        currentMeasurementStep = 0;
        loggingCompleted = false;
        loggingActive = true;
        measurementStartTime = millis();
        
        // Reset data collection
        for (int i = 0; i < 21; i++) {
            dataCollected[i] = false;
            measurementData[i] = "0";
            measurementTime[i] = "";
        }
        
        // if DB not opened yet, try open
        if (!dbAvailable) {
            if (!openDB("/sdcard/LSSCINEMA.db")) {
                Serial.println("❌ Failed to open DB for logging");
                serveString(client, "application/json", "{\"logging\":false,\"error\":\"Database not available\"}");
                return;
            }
        }
        
        Serial.println("✅ Logging STARTED - New session");
        serveString(client, "application/json", "{\"logging\":true}"); // PERBAIKAN: format JSON yang benar
        
    } else if (state == "off") {
        loggingActive = false;
        currentMeasurementStep = 0;
        loggingCompleted = false;
        measurementStartTime = 0;
        Serial.println("✅ Logging STOPPED manually");
        serveString(client, "application/json", "{\"logging\":false}"); // PERBAIKAN: format JSON yang benar
    } else {
        serveString(client, "application/json", "{\"logging\":false,\"error\":\"Invalid state\"}");
    }
}

void handleApiLog(EthernetClient &client, String query) {
    String lims = getQueryParam(query, "limit");
    String offsetParam = getQueryParam(query, "offset");  // Parameter baru
    
    int limit = (lims.length() ? lims.toInt() : 1);
    int offset = (offsetParam.length() ? offsetParam.toInt() : 0);
    
    if (limit < 1) limit = 1; 
    if (limit > 20) limit = 20;
    if (offset < 0) offset = 0;
    
    String out = fetchLogWithOffset(limit, offset);  // Fungsi baru
    serveString(client, "application/json", out.c_str());
}

bool clearLogData() {
    if (!dbAvailable) {
        Serial.println("clearLogData: DB not available");
        return false;
    }
    if (!dbMutex) return false;
    if (!xSemaphoreTake(dbMutex, pdMS_TO_TICKS(5000))) return false;

    Serial.println("Kosongkan LOG");
    
    char *errMsg = NULL;
    int rc;
    
    // Hapus semua data dari tabel logdata
    rc = sqlite3_exec(db, "DELETE FROM logdata;", NULL, NULL, &errMsg);
    if (rc != SQLITE_OK) {
        Serial.printf("DELETE error: %s\n", errMsg);
        if (errMsg) sqlite3_free(errMsg);
        xSemaphoreGive(dbMutex);
        return false;
    }
    
    // Reset sequence untuk rowid (optional, tapi recommended)
    rc = sqlite3_exec(db, "DELETE FROM sqlite_sequence WHERE name='logdata';", NULL, NULL, &errMsg);
    if (rc != SQLITE_OK && rc != SQLITE_DONE) {
        Serial.printf("Reset sequence error: %s\n", errMsg);
        if (errMsg) sqlite3_free(errMsg);
        // Continue anyway
    }
    
    // VACUUM untuk reclaim space (optional, bisa lambat untuk database besar)
    rc = sqlite3_exec(db, "VACUUM;", NULL, NULL, &errMsg);
    if (rc != SQLITE_OK) {
        Serial.printf("VACUUM error: %s\n", errMsg);
        if (errMsg) sqlite3_free(errMsg);
        xSemaphoreGive(dbMutex);
        return false;
    }
    
    xSemaphoreGive(dbMutex);
    Serial.println("LOG berhasil dikosongkan");
    return true;
}

void handleApiClearLog(EthernetClient &client, String query) {
    Serial.println("handleApiClearLog called");
    
    bool success = clearLogData();
    
    if (success) {
        serveString(client, "application/json", "{\"status\":\"success\",\"message\":\"Log berhasil dikosongkan\"}");
    } else {
        serveString(client, "application/json", "{\"status\":\"error\",\"message\":\"Gagal mengosongkan log\"}");
    }
}


void handleApiSetIp(EthernetClient &client, String query) {
    // --- 1. Alokasikan JSON document ---
    StaticJsonDocument<256> doc;
    DeserializationError error = deserializeJson(doc, client);

    if (error) {
        Serial.print(F("deserializeJson() failed: "));
        Serial.println(error.f_str());
        serveString(client, "application/json", "{\"status\":\"error\",\"msg\":\"Invalid JSON\"}");
        return;
    }

    // --- 2. Validasi command ---
    const char* command = doc["command"];
    if (strcmp(command, "save_ip") != 0) {
        serveString(client, "application/json", "{\"status\":\"error\",\"msg\":\"Unknown command\"}");
        return;
    }

    const char* bioskopName = doc["bioskop_name"];
    const char* ipStr = doc["ip"];
    const char* maskStr = doc["mask"];
    const char* gatewayStr = doc["gateway"];
    
    nambi = String(bioskopName);
    WriteE(EEPROM_ADDR_DATBIOS,nambi);
    Serial.print("Received IP Config for: ");
    Serial.println(nambi);
    Serial.print("IP: "); Serial.println(ipStr);
    Serial.print("Mask: "); Serial.println(maskStr);
    Serial.print("Gateway: "); Serial.println(gatewayStr);

    // --- 3. Parsing IP / mask / gateway ---
    int ipArr[4], maskArr[4], gwArr[4];
    sscanf(ipStr, "%d.%d.%d.%d", &ipArr[0], &ipArr[1], &ipArr[2], &ipArr[3]);
    sscanf(maskStr, "%d.%d.%d.%d", &maskArr[0], &maskArr[1], &maskArr[2], &maskArr[3]);
    sscanf(gatewayStr, "%d.%d.%d.%d", &gwArr[0], &gwArr[1], &gwArr[2], &gwArr[3]);

    // --- 4. Simpan ke EEPROM ---
    EEPROM.write(0, ID); // ID perangkat
    for (int i = 0; i < 6; i++) EEPROM.write(i + 1, mac[i]); // Simpan MAC tetap
    for (int i = 0; i < 4; i++) EEPROM.write(i + 7, ipArr[i]);   // IP
    for (int i = 0; i < 4; i++) EEPROM.write(i + 11, maskArr[i]); // Mask
    for (int i = 0; i < 4; i++) EEPROM.write(i + 15, gwArr[i]);  // Gateway
    EEPROM.write(0,ID);
    EEPROM.commit(); // Penting jika menggunakan ESP, pada AVR bisa dihilangkan




    // --- 5. Terapkan ke Ethernet ---
    for (int i = 0; i < 4; i++) {
        ip[i] = ipArr[i];
        subnet[i] = maskArr[i];
        gateway[i] = gwArr[i];
    }
    
    // --- 6. Kirim respon sukses ---
    serveString(client, "application/json", "{\"status\":\"success\",\"msg\":\"IP settings saved\"}");
    


    Serial.println("IP settings updated and applied.");

    
}

void handleSetTime(EthernetClient &client, String query) {
    // 1. Alokasikan buffer untuk JSON (Sesuaikan ukuran jika perlu, 512 byte biasanya cukup untuk payload kecil)
    StaticJsonDocument<512> doc;

    // 2. Baca stream langsung dari client (EthernetClient)
    // Fungsi ini akan otomatis membaca body request JSON
    DeserializationError error = deserializeJson(doc, client);

    // Cek jika JSON error/corrupt
    if (error) {
        Serial.print(F("deserializeJson() failed: "));
        Serial.println(error.f_str());
        serveString(client, "application/json", "{\"status\":\"error\",\"msg\":\"Invalid JSON\"}");
        return;
    }
    

    // 3. Ambil data dari JSON
    // Struktur: { "command": "set_time", "data": { "date": "...", "time": "..." } }
    const char* command = doc["command"];
    
    // Validasi command
    if (strcmp(command, "set_time") == 0) {
        const char* dateStr = doc["data"]["date"]; // "01/12/2025"
        const char* timeStr = doc["data"]["time"]; // "22:08:18"

        // Debug ke Serial Monitor
        Serial.print("Received Date: "); Serial.println(dateStr);
        Serial.print("Received Time: "); Serial.println(timeStr);

        // 4. Parsing string tanggal & waktu menjadi integer (opsional, jika ingin set ke RTC)
        int day, month, year, hour, minute, second;
        
        // Parsing format "DD/MM/YYYY" dan "HH:MM:SS" menggunakan sscanf
        sscanf(dateStr, "%d/%d/%d", &day, &month, &year);
        sscanf(timeStr, "%d:%d:%d", &hour, &minute, &second);

        // --- DISINI LOGIKA SET WAKTU ANDA (misal ke RTC DS3231 atau TimeLib) ---
        // contoh: setTime(hour, minute, second, day, month, year); 
        
        rtc.adjust(DateTime(year, month, day, hour, minute, second));
        // Kirim respon sukses
        serveString(client, "application/json", "{\"status\":\"success\",\"msg\":\"Time updated\"}");
    } else {
        // Jika command salah
        serveString(client, "application/json", "{\"status\":\"error\",\"msg\":\"Unknown command\"}");
    }
}

void handleSetcal(EthernetClient &client, String query) {
    StaticJsonDocument<512> doc;
    DeserializationError error = deserializeJson(doc, client);

    if (error) {
        serveString(client, "application/json", "{\"status\":\"error\",\"msg\":\"Invalid JSON\"}");
        return;
    }

    const char* command = doc["command"];
    const char* type = doc["type"];
    float targetValue = doc["value"].as<float>(); 

    if (command && strcmp(command, "set_calibration") == 0) {
        
        // ================== KALIBRASI SOUND (Offset) ==================
        if (strcmp(type, "sound") == 0) {
            // Menggunakan nilai dari db_spl atau smoothDb (hasil bacaan INMP441 saat ini)
            float currentDb = smoothDb; 
            float selisih = targetValue - currentDb;
            
            dbOffset += selisih; 

            EEPROM.put(ADDR_SOUND_OFFSET, dbOffset);
            EEPROM.commit(); 
            
            Serial.printf("Sound Calibrated. Target: %.1f, New Offset: %.2f\n", targetValue, dbOffset);
        }
        
else if (strcmp(type, "visual") == 0) {
    // 1. Ambil input dan bersihkan (koma jadi titik)
    String rawInput = String(targetValue); 
    rawInput.replace(",", "."); 
    float caltargetFL = rawInput.toFloat();

    // 2. Pengaman: Cek validasi angka
    if (caltargetFL <= 0.01) {
        Serial.println("DITOLAK: Input harus angka desimal.");
    } 
    // 3. Pengaman: Cek kondisi cahaya sensor
    else if (tcs_final_fl > 0.05) { 
        
        // Jalankan kalkulasi faktor baru (tetap presisi tinggi di RAM)
        kalibrasiFL(caltargetFL); 

        // 4. SIMPAN KE EEPROM (Hanya 1 angka di belakang titik sesuai permintaan)
        // Kita simpan tcs_adj_lux_factor dengan format 1 desimal
        WriteE(ADDR_FL_CAL, String(tcs_adj_lux_factor, 1)); 
        EEPROM.commit(); 

        // 5. Verifikasi: Baca ulang untuk memastikan
        String savedData = ReadE(ADDR_FL_CAL);
        
        Serial.println("------------------------------------");
        Serial.printf("LOG KALIBRASI (SAVE 1 DESIMAL):\n");
        Serial.printf(" - Target: %.2f\n", caltargetFL);
        Serial.printf(" - Faktor Asli: %.1f\n", tcs_adj_lux_factor);
        Serial.printf(" - Tersimpan di EEPROM: %s\n", savedData.c_str());
        Serial.println("------------------------------------");

    } else {
        Serial.println("GAGAL: Sensor terlalu gelap.");
    }
}

        serveString(client, "application/json", "{\"status\":\"success\",\"msg\":\"Calibration updated and saved\"}");
    } else {
        serveString(client, "application/json", "{\"status\":\"error\",\"msg\":\"Unknown command\"}");
    }
}

void handleSetdatacal(EthernetClient &client, String query) {

    Serial.println("handleSetdatacal masuk");

    StaticJsonDocument<1024> doc;
    DeserializationError error = deserializeJson(doc, client);

    if (error) {
        Serial.print(F("deserializeJson() failed: "));
        Serial.println(error.f_str());
        serveString(client, "application/json",
            "{\"status\":\"error\",\"msg\":\"Invalid JSON\"}");
        return;
    }

    const char* command = doc["command"];
if (strcmp(command, "save_limits") != 0) {
    serveString(client, "application/json",
        "{\"status\":\"error\",\"msg\":\"Unknown command\"}");
    return;
}

// ambil general
int duration  = doc["general"]["duration"].as<int>();
int tolerance = doc["general"]["tolerance"].as<int>();

Serial.println("GENERAL SETTING:");
Serial.print("Duration  = ");
Serial.println(duration);
Serial.print("Tolerance = ");
Serial.println(tolerance);


intervalSec = duration; // default
toleransidata=tolerance;

EEPROM.write(EEPROM_ADDR_INTERVAL,duration);
EEPROM.write(EEPROM_ADDR_TOLOG,tolerance);

// ambil limits
dataCal[0]  = doc["limits"]["slice"].as<int>();
dataCal[1]  = doc["limits"]["left_low"].as<int>();
dataCal[2]  = doc["limits"]["left_mid"].as<int>();
dataCal[3]  = doc["limits"]["left_high"].as<int>();
dataCal[4]  = doc["limits"]["left_vhigh"].as<int>();

dataCal[5]  = doc["limits"]["right_low"].as<int>();
dataCal[6]  = doc["limits"]["right_mid"].as<int>();
dataCal[7]  = doc["limits"]["right_high"].as<int>();
dataCal[8]  = doc["limits"]["right_vhigh"].as<int>();

dataCal[9]  = doc["limits"]["center_low"].as<int>();
dataCal[10] = doc["limits"]["center_mid"].as<int>();
dataCal[11] = doc["limits"]["center_high"].as<int>();
dataCal[12] = doc["limits"]["center_vhigh"].as<int>();

dataCal[13] = doc["limits"]["subwoofer"].as<int>();

dataCal[14] = doc["limits"]["surround_left"].as<int>();
dataCal[15] = doc["limits"]["surround_right"].as<int>();
dataCal[16] = doc["limits"]["bsurround_left"].as<int>();
dataCal[17] = doc["limits"]["bsurround_right"].as<int>();

for (int i = 18; i < 21; i++) {
    dataCal[i] = 13;
}


    Serial.println("DATA CALIBRATION BERHASIL DISIMPAN");
    for (int i = 0; i < 21; i++) {
        Serial.print("dataCal[");
        Serial.print(i);
        Serial.print("] = ");
        Serial.println(dataCal[i]);
        EEPROM.write(EEPROM_ADDR_DATACAL+i,dataCal[i]);
    }

    EEPROM.commit();

    serveString(client, "application/json",
        "{\"status\":\"success\",\"msg\":\"Calibration saved\"}");
}


