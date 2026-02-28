
// ---------------- DB: OPEN / CLOSE ----------------
bool openDB(const char *path) {
    if (!dbMutex) return false;
    if (!xSemaphoreTake(dbMutex, pdMS_TO_TICKS(2000))) return false;
    if (db) {
        xSemaphoreGive(dbMutex);
        return dbAvailable;
    }
    int rc = sqlite3_open(path, &db);
    if (rc != SQLITE_OK) {
        Serial.printf("sqlite open error: %s\n", sqlite3_errmsg(db));
        if (db) { sqlite3_close(db); db = NULL; }
        dbAvailable = false;
        xSemaphoreGive(dbMutex);
        return false;
    }
    dbAvailable = true;
    xSemaphoreGive(dbMutex);
    return true;
}

void closeDB() {
    if (!dbMutex) return;
    if (!xSemaphoreTake(dbMutex, pdMS_TO_TICKS(2000))) return;
    if (db) {
        sqlite3_close(db);
        db = NULL;
    }
    dbAvailable = false;
    xSemaphoreGive(dbMutex);
}

// ---------------- CREATE TABLE (84 kolom) ----------------
void ensureLogTable() {
    static bool tableChecked = false;
    if (tableChecked || !dbAvailable || !dbMutex) return;
    
    if (!xSemaphoreTake(dbMutex, pdMS_TO_TICKS(2000))) return;

    // TABLE YANG NORMALIZED - HANYA 6 KOLOM!
    const char *sql = R"SQL(
        CREATE TABLE IF NOT EXISTS measurements (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            timestamp TEXT NOT NULL,
            channel_type TEXT NOT NULL,
            channel_name TEXT NOT NULL,
            value INTEGER,
            mode TEXT NOT NULL
        );
        
        CREATE INDEX IF NOT EXISTS idx_measurements_timestamp ON measurements(timestamp);
        CREATE INDEX IF NOT EXISTS idx_measurements_channel ON measurements(channel_type, channel_name);
    )SQL";

    char *err = NULL;
    int rc = sqlite3_exec(db, sql, NULL, NULL, &err);
    if (rc != SQLITE_OK) {
        Serial.printf("Create table error: %s\n", err ? err : "unknown");
        if (err) sqlite3_free(err);
    } else {
        tableChecked = true;  // SET FLAG SUDAH DICEK
    }
    
    xSemaphoreGive(dbMutex);
}

bool collectMeasurementData() {
    unsigned long currentMillis = millis();
    
    // Flag untuk menentukan apakah kita boleh mengambil data sekarang
    bool readyToMeasure = false;

    // LOGIKA BARU: Jika case 0, langsung 'ready'. Jika bukan 0, cek interval.
    if (currentMeasurementStep == 0 && !dataCollected[0]) {
        readyToMeasure = true; 
    } 
    else if (currentMillis - measurementStartTime >= (intervalSec * 1000)) {
        readyToMeasure = true;
        measurementStartTime = currentMillis; // Reset timer hanya untuk case > 0
    }

    if (readyToMeasure) {
        // --- Bagian Pengambilan Waktu ---
        struct tm t; 
        safeGetLocalTime(&t);
        char currentTime[20];
        snprintf(currentTime, sizeof(currentTime), "%04d-%02d-%02d %02d:%02d:%02d",
                 t.tm_year + 1900, t.tm_mon + 1, t.tm_mday,
                 t.tm_hour, t.tm_min, t.tm_sec);
        
        // --- Switch Case (Tetap Sama) ---
        switch(currentMeasurementStep) {
            case 0: // SPL Silence (Langsung jalan)
                measurementData[0] = String(currentTime) + "|" + String(dbMeter.toFloat()) + "|" + String(dataCal[0]);
                measurementTime[0] = String(currentTime)+"|OK";
                dataCollected[0] = true;
                Serial.println("📊 Measurement 1/20: Silence = "+ measurementData[0]);
                // Khusus case 0, kita reset startTime di sini agar case 1 mulai menghitung jeda dari sekarang
                measurementStartTime = millis(); 
                break;
            case 1: // Left Low
                measurementData[1] = String(currentTime) + "|" + String(dbMeter.toFloat()) + "|" + String(dataCal[1]);
                dataCollected[1] = true;
                Serial.println("📊 Measurement 2/20: Left Low = "+ measurementData[1]);
                break;
            case 2: // Left mid
                measurementData[2] = String(currentTime) + "|" + String(dbMeter.toFloat()) + "|" + String(dataCal[2]);
                dataCollected[2] = true;
                Serial.println("📊 Measurement 3/20: Left mid = "+ measurementData[2]);
                break;
            case 3: // Left High
                measurementData[3] = String(currentTime) + "|" + String(dbMeter.toFloat()) + "|" + String(dataCal[3]);
                dataCollected[3] = true;
                Serial.println("📊 Measurement 4/20: Left High = "+ measurementData[3]);
                break;
            case 4: // Left Very High
                measurementData[4] = String(currentTime) + "|" + String(dbMeter.toFloat()) + "|" + String(dataCal[4]);
                dataCollected[4] = true;
                Serial.println("📊 Measurement 5/20: Left High = "+ measurementData[4]);
                break;
            case 5: // Right Low
                measurementData[5] = String(currentTime) + "|" + String(dbMeter.toFloat()) + "|" + String(dataCal[5]);
                dataCollected[5] = true;
                Serial.println("📊 Measurement 6/20: Right Low = "+ measurementData[5]);
                break;
            case 6: // Right mid
                measurementData[6] = String(currentTime) + "|" + String(dbMeter.toFloat()) + "|" + String(dataCal[6]);
                dataCollected[6] = true;
                Serial.println("📊 Measurement 7/20: Right mid = "+ measurementData[6]);
                break;
            case 7: // Right High
                measurementData[7] = String(currentTime) + "|" + String(dbMeter.toFloat()) + "|" + String(dataCal[7]);
                dataCollected[7] = true;
                Serial.println("📊 Measurement 8/20: Right High = "+ measurementData[7]);
                break;
            case 8: // Right Very High
                measurementData[8] = String(currentTime) + "|" + String(dbMeter.toFloat()) + "|" + String(dataCal[8]);
                dataCollected[8] = true;
                Serial.println("📊 Measurement 9/20: Right Very High =  "+ measurementData[8]);
                break;
            case 9: // Center Low
                measurementData[9] = String(currentTime) + "|" + String(dbMeter.toFloat()) + "|" + String(dataCal[9]);
                dataCollected[9] = true;
                Serial.println("📊 Measurement 10/20: Center Low =  "+ measurementData[9]);
                break;
            case 10: // Center mid
                measurementData[10] = String(currentTime) + "|" + String(dbMeter.toFloat()) + "|" + String(dataCal[10]);
                dataCollected[10] = true;
                Serial.println("📊 Measurement 11/20: Center mid = "+ measurementData[10]);
                break;
            case 11: // Center High
                measurementData[11] = String(currentTime) + "|" + String(dbMeter.toFloat()) + "|" + String(dataCal[11]);
                dataCollected[11] = true;
                Serial.println("📊 Measurement 12/20: Center High = "+ measurementData[11]);
                break;
            case 12: // Center Very High
                measurementData[12] = String(currentTime) + "|" + String(dbMeter.toFloat()) + "|" + String(dataCal[12]);
                dataCollected[12] = true;
                Serial.println("📊 Measurement 12/20: Center Very High = "+ measurementData[12]);
                break;
            case 13: // Sub
                measurementData[13] = String(currentTime) + "|" + String(dbMeter.toFloat()) + "|" + String(dataCal[13]);
                dataCollected[13] = true;
                Serial.println("📊 Measurement 13/20: Sub = "+ measurementData[13]);
                break;
            case 14: // SL
                measurementData[14] = String(currentTime) + "|" + String(dbMeter.toFloat()) + "|" + String(dataCal[14]);
                dataCollected[14] = true;
                Serial.println("📊 Measurement 14/20: SL = "+ measurementData[14]);
                break;
            case 15: // SR
                measurementData[15] = String(currentTime) + "|" + String(dbMeter.toFloat()) + "|" + String(dataCal[15]);
                dataCollected[15] = true;
                Serial.println("📊 Measurement 15/20: SR = "+ measurementData[15]);
                break;
            case 16: // BSL
                measurementData[16] = String(currentTime) + "|" + String(dbMeter.toFloat()) + "|" + String(dataCal[16]);
                dataCollected[16] = true;
                Serial.println("📊 Measurement 16/20: BSL = "+ measurementData[16]);
                break;
            case 17: // BSR
                measurementData[17] = String(currentTime) + "|" + String(dbMeter.toFloat()) + "|" + String(dataCal[17]);
                dataCollected[17] = true;
                Serial.println("📊 Measurement 17/20: BSR = "+ measurementData[17]);

                // Luminance
                measurementData[18] = String(currentTime) + "|" + footLambert.toFloat() + "|" + String(dataCal[18]);
                dataCollected[18] = true;
                Serial.println("📊 Measurement 18/20: Luminance = "+ measurementData[18]);

                // Color x
                measurementData[19] = String(currentTime) + "|" + String(sensorXStr.toFloat(), 4) + "|" + String(dataCal[19]); // Nilai contoh untuk Color x
                dataCollected[19] = true;
                Serial.println("📊 Measurement 19/20: Color x = "+ measurementData[19]);

                // Color y
                measurementData[20] = String(currentTime) + "|" + String(sensorYStr.toFloat(), 4) + "|" + String(dataCal[20]); 
                dataCollected[20] = true;
                Serial.println("📊 Measurement 20/20: Color y = "+ measurementData[20]);
                return saveAllDataToDatabase();

            case 18: 
            case 19: 
            case 20: 
            return false;
        }
        
        // --- LOGIKA SKIPPING MODE (Tetap Sama) ---
        currentMeasurementStep++;

        if (modeNum == 1) {
            while (currentMeasurementStep >= 2 && currentMeasurementStep <= 12 && currentMeasurementStep % 2 == 0) {
                currentMeasurementStep++;
            }
        } 
        else if (modeNum == 2) {
            while (currentMeasurementStep == 4 || currentMeasurementStep == 8 || currentMeasurementStep == 12) {
                currentMeasurementStep++;
            }
        }
    }
    
    return false;
}

bool saveAllDataToDatabase() {
    if (!dbAvailable) return false;
    if (!dbMutex) return false;
    if (!xSemaphoreTake(dbMutex, pdMS_TO_TICKS(2000))) return false;

    Serial.println("💾 Menyimpan SEMUA data ke database dengan timestamp individual...");
    
    // SQL insert - HITUNG EXACT JUMLAH KOLOM
    String sql = "INSERT INTO logdata (";
    
    // LIST ALL COLUMNS EXACTLY AS IN YOUR TABLE
    sql += "SLICE, ";                    // 1
    sql += "FL, ";                          // 2  
    sql += "sinarX, ";                       // 3
    sql += "sinarY, ";                       // 4
    sql += "SEND, ";                      // 5
    sql += "LL, ";                          // 6
    sql += "LM, ";                          // 7
    sql += "LH, ";                          // 8
    sql += "LVH, ";                        // 9
    sql += "CL, ";                          // 10
    sql += "CM, ";                          // 11
    sql += "CH, ";                          // 12
    sql += "CVH, ";                        // 13
    sql += "RL, ";                          // 14
    sql += "RM, ";                          // 15
    sql += "RH, ";                          // 16
    sql += "RVH, ";                        // 17
    sql += "SUB, ";                        // 18
    sql += "SL, ";                          // 19
    sql += "SR, ";                          // 20
    sql += "BSL, ";                        // 21
    sql += "BSR ";                         // 22
    
    sql += ") VALUES (";
    
    // Values placeholders - 168 placeholders untuk 168 columns
    for (int i = 0; i < 22; i++) {
        sql += (i == 0) ? "?" : ",?";
    }
    sql += ");";

    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        Serial.printf("prepare error: %s\n", sqlite3_errmsg(db));
        if (stmt) sqlite3_finalize(stmt);
        xSemaphoreGive(dbMutex);
        return false;
    }

    // Bind semua values - 168 values
 int bindIndex = 1;
    
    //////////////////////////////////////////////////////////////////////////////////////////////////////// 2WAY ///////////////////////////////////////////////////////

    // 1. SPL Silence (Measurement 0)
    sqlite3_bind_text(stmt, 1, measurementData[0].c_str(), -1, SQLITE_TRANSIENT);
    
    // 2. Luminance (Measurement 12)
    sqlite3_bind_text(stmt, 2, measurementData[18].c_str(), -1, SQLITE_TRANSIENT);
    
    // 3. Color x (Measurement 13)
    sqlite3_bind_text(stmt, 3, measurementData[19] .c_str(), -1, SQLITE_TRANSIENT);
    
    // 4. Color y (Measurement 14)
    sqlite3_bind_text(stmt, 4, measurementData[20].c_str(), -1, SQLITE_TRANSIENT);
    
    // 3. Status SEND
    sqlite3_bind_text(stmt, 5, measurementTime[0].c_str(), -1, SQLITE_TRANSIENT); // Use first timestamp
    
    // 4. Left Low & High 
    sqlite3_bind_text(stmt, 6, measurementData[1].c_str(), -1, SQLITE_TRANSIENT);

    if(modeNum==2||modeNum==3){
    sqlite3_bind_text(stmt, 7, measurementData[2].c_str(), -1, SQLITE_TRANSIENT);
    }
    
    sqlite3_bind_text(stmt, 8, measurementData[3].c_str(), -1, SQLITE_TRANSIENT);

    if(modeNum==3){
    sqlite3_bind_text(stmt, 9, measurementData[4].c_str(), -1, SQLITE_TRANSIENT);
    }
    
    // 5. Center Low & High
    sqlite3_bind_text(stmt, 10, measurementData[9].c_str(), -1, SQLITE_TRANSIENT);

    if(modeNum==2||modeNum==3){
    sqlite3_bind_text(stmt, 11, measurementData[10].c_str(), -1, SQLITE_TRANSIENT);
    }
    
    sqlite3_bind_text(stmt, 12, measurementData[11].c_str(), -1, SQLITE_TRANSIENT);

    if(modeNum==3){
    sqlite3_bind_text(stmt, 13, measurementData[13].c_str(), -1, SQLITE_TRANSIENT);
    }
    
    // 6. Right Low & High
    sqlite3_bind_text(stmt, 14, measurementData[5].c_str(), -1, SQLITE_TRANSIENT);

    if(modeNum==2||modeNum==3){
    sqlite3_bind_text(stmt, 15, measurementData[6].c_str(), -1, SQLITE_TRANSIENT);
    }
    
    sqlite3_bind_text(stmt, 16, measurementData[7].c_str(), -1, SQLITE_TRANSIENT);

    if(modeNum==3){
    sqlite3_bind_text(stmt, 17, measurementData[4].c_str(), -1, SQLITE_TRANSIENT);
    }
    
    // 7. Sub
    sqlite3_bind_text(stmt, 18, measurementData[13].c_str(), -1, SQLITE_TRANSIENT);

    // 8. Surround Left & Righ
    sqlite3_bind_text(stmt, 19, measurementData[14].c_str(), -1, SQLITE_TRANSIENT);
    
    sqlite3_bind_text(stmt, 20, measurementData[15].c_str(), -1, SQLITE_TRANSIENT);
    
    // 9. Back Surround Left & Righ
    sqlite3_bind_text(stmt, 21, measurementData[16].c_str(), -1, SQLITE_TRANSIENT);
    
    sqlite3_bind_text(stmt, 22, measurementData[17].c_str(), -1, SQLITE_TRANSIENT);
    
    

//////////////////////////////////////////////////////////////////////////////////////////////////////// END 2WAY ///////////////////////////////////////

     rc = sqlite3_step(stmt);
    if (rc != SQLITE_DONE) {
        Serial.printf("Insert error: %s\n", sqlite3_errmsg(db));
        sqlite3_finalize(stmt);
        xSemaphoreGive(dbMutex);
        return false;
    }
    
    int64_t lastRowId = sqlite3_last_insert_rowid(db);
    sqlite3_finalize(stmt);
    xSemaphoreGive(dbMutex);
    
    Serial.printf("✅ Data tersimpan dengan timestamp individual! Record #%lld\n", lastRowId);
    
    // Debug: print semua timestamp yang digunakan
    Serial.println("📅 Timestamps used:");
    for (int i = 0; i < 21; i++) {
        Serial.print("Measurement ");
        Serial.print(i);
        Serial.print(": ");
        Serial.println(measurementData[i]);
    }
    
    return true;
}

String fetchLogWithOffset(int limit, int offset) {
    if (!dbAvailable || !dbMutex) return "[]";
    if (!xSemaphoreTake(dbMutex, pdMS_TO_TICKS(2000))) return "[]";

    sqlite3_stmt *stmt = NULL;
    
    // Query mengambil semua kolom yang diperlukan
    String sql = "SELECT rowid, SLICE, FL, sinarX, sinarY, ";
    sql += "LL, LM, LH, LVH, CL, CM, CH, CVH, ";
    sql += "RL, RM, RH, RVH, ";
    sql += "SUB, SL, SR, BSL, BSR ";
    sql += "FROM logdata ORDER BY rowid DESC LIMIT ? OFFSET ?";
    
    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, NULL) != SQLITE_OK) {
        Serial.printf("SQL error: %s\n", sqlite3_errmsg(db));
        sqlite3_finalize(stmt);
        xSemaphoreGive(dbMutex);
        return "[]";
    }
    
    sqlite3_bind_int(stmt, 1, limit);
    sqlite3_bind_int(stmt, 2, offset);
    
    String out = "[";
    bool first = true;
    
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        if (!first) out += ",";
        first = false;
        
        int recordNumber = sqlite3_column_int(stmt, 0); // rowid

        // --- HELPER BARU: MEMECAH 3 BAGIAN (WAKTU | NILAI | INDIKATOR) ---
        // Output: Mengisi variabel timeOut, valOut (float), dan indOut (string)
        auto parseColumn = [&](int colIdx, String &timeOut, float &valOut, String &indOut) {
            const char* rawText = (const char*)sqlite3_column_text(stmt, colIdx);
            
            // Default values jika kosong
            timeOut = "N/A";
            valOut = 0.0;
            indOut = "0";

            if (rawText != NULL) {
                String rawStr = String(rawText); // Format: "2025-12-02 22:13:13|49.30|60"
                
                int firstPipe = rawStr.indexOf('|');
                int secondPipe = rawStr.indexOf('|', firstPipe + 1);

                if (firstPipe != -1) {
                    // 1. Ambil Waktu (Kiri sebelum pipe pertama)
                    timeOut = rawStr.substring(0, firstPipe);
                    
                    if (secondPipe != -1) {
                        // KASUS LENGKAP: Ada Waktu, Nilai, dan Indikator
                        // 2. Ambil Nilai (Tengah)
                        valOut = rawStr.substring(firstPipe + 1, secondPipe).toFloat();
                        
                        // 3. Ambil Indikator (Kanan setelah pipe kedua)
                        indOut = rawStr.substring(secondPipe + 1);
                    } else {
                        // KASUS TIDAK LENGKAP: Cuma Waktu|Nilai (tanpa indikator)
                        valOut = rawStr.substring(firstPipe + 1).toFloat();
                        indOut = "0"; // Default
                    }
                }
            }
        };

        // --- VARIABEL PENAMPUNG (3 Jenis per Sensor) ---
        String tSLICE, tFL, tX, tY, tLL, tLM, tLH, tLVH, tCL, tCM, tCH, tCVH;
        String tRL, tRM, tRH, tRVH, tSUB, tSL, tSR, tBSL, tBSR;
        
        float vSLICE, vFL, vX, vY, vLL, vLM, vLH, vLVH, vCL, vCM, vCH, vCVH;
        float vRL, vRM, vRH, vRVH, vSUB, vSL, vSR, vBSL, vBSR;
        
        String iSLICE, iFL, iX, iY, iLL, iLM, iLH, iLVH, iCL, iCM, iCH, iCVH;
        String iRL, iRM, iRH, iRVH, iSUB, iSL, iSR, iBSL, iBSR;

        // --- EKSEKUSI PARSING (Sesuai urutan SELECT) ---
        parseColumn(1, tSLICE, vSLICE, iSLICE); // SLICE
        parseColumn(2, tFL, vFL, iFL);          // FL
        parseColumn(3, tX, vX, iX);             // sinarX
        parseColumn(4, tY, vY, iY);             // sinarY
        
        parseColumn(5, tLL, vLL, iLL);          // LL
        parseColumn(6, tLM, vLM, iLM);          // LM
        parseColumn(7, tLH, vLH, iLH);          // LH
        parseColumn(8, tLVH, vLVH, iLVH);       // LVH
        
        parseColumn(9, tCL, vCL, iCL);          // CL
        parseColumn(10, tCM, vCM, iCM);         // CM
        parseColumn(11, tCH, vCH, iCH);         // CH
        parseColumn(12, tCVH, vCVH, iCVH);      // CVH
        
        parseColumn(13, tRL, vRL, iRL);         // RL
        parseColumn(14, tRM, vRM, iRM);         // RM
        parseColumn(15, tRH, vRH, iRH);         // RH
        parseColumn(16, tRVH, vRVH, iRVH);      // RVH
        
        parseColumn(17, tSUB, vSUB, iSUB);      // SUB
        parseColumn(18, tSL, vSL, iSL);         // SL
        parseColumn(19, tSR, vSR, iSR);         // SR
        parseColumn(20, tBSL, vBSL, iBSL);      // BSL
        parseColumn(21, tBSR, vBSR, iBSR);      // BSR

        // --- MENYUSUN JSON ---
        // Format: timeXXX (waktu), nama_deskriptif (nilai), indXXX (pagar/indikator)
        out += "{";
        out += "\"record_number\":" + String(recordNumber) + ",";
        
        // 1. SLICE (SPL Silence)
        out += "\"timeSLICE\":\"" + tSLICE + "\",";
        out += "\"spl_silence\":" + String(vSLICE, 1) + ",";
        out += "\"indSLICE\":\"" + iSLICE + "\",";  // <--- Indikator Baru
        
        // 2. FL (Luminance)
        out += "\"timeFL\":\"" + tFL + "\",";
        out += "\"luminance\":" + String(vFL, 1) + ",";
        out += "\"indFL\":\"" + iFL + "\",";
        
        // 3. X & Y (Color)
        out += "\"timeX\":\"" + tX + "\",";
        out += "\"color_x\":" + String(vX, 3) + ",";
        out += "\"indX\":\"" + iX + "\",";

        out += "\"timeY\":\"" + tY + "\",";
        out += "\"color_y\":" + String(vY, 3) + ",";
        out += "\"indY\":\"" + iY + "\",";
        
        // 4. LEFT
        out += "\"timeLL\":\"" + tLL + "\",";
        out += "\"left_low\":" + String(vLL, 1) + ",";
        out += "\"indLL\":\"" + iLL + "\",";
        
        out += "\"timeLM\":\"" + tLM + "\",";
        out += "\"left_mid\":" + String(vLM, 1) + ",";
        out += "\"indLM\":\"" + iLM + "\",";

        out += "\"timeLH\":\"" + tLH + "\",";
        out += "\"left_high\":" + String(vLH, 1) + ",";
        out += "\"indLH\":\"" + iLH + "\",";

        out += "\"timeLVH\":\"" + tLVH + "\",";
        out += "\"left_vhigh\":" + String(vLVH, 1) + ",";
        out += "\"indLVH\":\"" + iLVH + "\",";
        
        // 5. CENTER
        out += "\"timeCL\":\"" + tCL + "\",";
        out += "\"center_low\":" + String(vCL, 1) + ",";
        out += "\"indCL\":\"" + iCL + "\",";
        
        out += "\"timeCM\":\"" + tCM + "\",";
        out += "\"center_mid\":" + String(vCM, 1) + ",";
        out += "\"indCM\":\"" + iCM + "\",";
        
        out += "\"timeCH\":\"" + tCH + "\",";
        out += "\"center_high\":" + String(vCH, 1) + ",";
        out += "\"indCH\":\"" + iCH + "\",";
        
        out += "\"timeCVH\":\"" + tCVH + "\",";
        out += "\"center_vhigh\":" + String(vCVH, 1) + ",";
        out += "\"indCVH\":\"" + iCVH + "\",";

        // 6. RIGHT
        out += "\"timeRL\":\"" + tRL + "\",";
        out += "\"right_low\":" + String(vRL, 1) + ",";
        out += "\"indRL\":\"" + iRL + "\",";
        
        out += "\"timeRM\":\"" + tRM + "\",";
        out += "\"right_mid\":" + String(vRM, 1) + ",";
        out += "\"indRM\":\"" + iRM + "\",";
        
        out += "\"timeRH\":\"" + tRH + "\",";
        out += "\"right_high\":" + String(vRH, 1) + ",";
        out += "\"indRH\":\"" + iRH + "\",";
        
        out += "\"timeRVH\":\"" + tRVH + "\",";
        out += "\"right_vhigh\":" + String(vRVH, 1) + ",";
        out += "\"indRVH\":\"" + iRVH + "\",";
        
        // 7. SURROUND & SUB
        out += "\"timeSUB\":\"" + tSUB + "\",";
        out += "\"lfe\":" + String(vSUB, 1) + ",";
        out += "\"indSUB\":\"" + iSUB + "\",";

        out += "\"timeSL\":\"" + tSL + "\",";
        out += "\"ls\":" + String(vSL, 1) + ",";
        out += "\"indSL\":\"" + iSL + "\",";

        out += "\"timeSR\":\"" + tSR + "\",";
        out += "\"rs\":" + String(vSR, 1) + ",";
        out += "\"indSR\":\"" + iSR + "\",";

        out += "\"timeBSL\":\"" + tBSL + "\",";
        out += "\"lrs\":" + String(vBSL, 1) + ",";
        out += "\"indBSL\":\"" + iBSL + "\",";

        out += "\"timeBSR\":\"" + tBSR + "\",";
        out += "\"rrs\":" + String(vBSR, 1) + ",";
        out += "\"indBSR\":\"" + iBSR + "\""; // Tanpa koma di akhir
        
        out += "}";
    }
    
    sqlite3_finalize(stmt);
    xSemaphoreGive(dbMutex);
    
    out += "]";
    return out;
}

String fetchLastNJson(int limit) {
    // Panggil fungsi baru dengan offset 0
    return fetchLogWithOffset(limit, 0);
}