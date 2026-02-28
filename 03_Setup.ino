
// ---------------- SETUP & LOOP ----------------
void setup() {
    // EEPROM
    EEPROM.begin(EEPROM_SIZE);
    Serial.begin(115200);
    delay(200);
    Serial.println();
    pinMode(ETHrst,OUTPUT);
    SPI.begin(PIN_SCK, PIN_MISO, PIN_MOSI, PIN_CS);
    
  Wire.begin(I2C_SDA, I2C_SCL); // Pasang pin SDA 8 dan SCL 9
  delay(1000);
  
  Ethernet.init(PIN_CS); 
  digitalWrite(ETHrst,LOW);

  Serial.println("\n[ESP32 Multi Sensor + FAST-RISE SLOW-FALL dB]");
  Serial.println("========================================");

  aht.Begin();

  if (!tcs.begin()) Serial.println("RGB tidak terdeteksi!");
  else Serial.println("RGB OK");


  i2sInit();
  Serial.println("SOUND OK");
  Serial.println("========================================");
    
    // Initialize RTC
    if (!rtc.begin()) {
        Serial.println("Couldn't find RTC!");
        while (1);
    }
    
    if (rtc.lostPower()) {
        Serial.println("RTC lost power, setting default time!");
        rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
    }
    
    
    // create mutexes first
    dbMutex = xSemaphoreCreateMutex();
    sdMutex = xSemaphoreCreateMutex();
    if (!dbMutex || !sdMutex) {
        Serial.println("Failed create mutexes!");
    }
    

    
    
    
    for (int i = 0; i < 21; i++) {
        dataCal[i]=EEPROM.read(EEPROM_ADDR_DATACAL+i);
        delay(10);
        if(dataCal[i]<=1 || dataCal[i]>=150){
        dataCal[i]=61;
        }
        Serial.print("DATA CALIBRASI");
        Serial.print(i);
        Serial.print(" : ");
        Serial.println(dataCal[i]);
        delay(10);
    }


    uint8_t sb = EEPROM.read(EEPROM_ADDR_SYSTEM);
    uint8_t mb = EEPROM.read(EEPROM_ADDR_MODE);
    uint8_t ib = EEPROM.read(EEPROM_ADDR_INTERVAL);
    uint8_t tl = EEPROM.read(EEPROM_ADDR_TOLOG);

    
    
    isAtmos = (sb==1);
    if (mb>=1 && mb<=3) modeNum = mb; else modeNum = 1;
    if (ib>=1 && ib<=60) intervalSec = ib; else intervalSec = 15;
    if (ib>=1 && ib<=15) toleransidata = tl; else toleransidata = 2;
    Serial.printf("EEPROM: system=%s, mode=%d, interval=%d, toleransi=%d\n", isAtmos?"Atmos":"7.1", modeNum, intervalSec*1000,toleransidata);
    delay(300);
    // SPI + SD init (non-fatal)
    
  // --- 2. Init Micro SD ---
  SD_MMC.setPins(SD_MMC_CLK, SD_MMC_CMD, SD_MMC_D0);

    if (!SD_MMC.begin("/sdcard", true)) {
        Serial.println("SD init failed — continuing without DB. Check SD_CS_PIN wiring!");
        dbAvailable = false;
    } else {
        Serial.println("SD OK");
        // try open DB
        if (!openDB("/sd/LSSCINEMA.db")) {
            Serial.println("Cannot open DB file — continuing but DB disabled");
            dbAvailable = false;
        } else {
            Serial.println("DB opened");
            ensureLogTable();
            // keep DB open; don't close here to allow faster operations
        }
    }

    // Ethernet init
    Ethernet.init(PIN_CS);
    delay(100);
    // Use static IP
    ShieldSetup();
    delay(100);
    Serial.print("IP: "); Serial.println(Ethernet.localIP());
    server.begin();
    
     tcpport.begin();
    // Initialize Ethernet UDP for NTP
    Udp.begin(localPort);
    ntpServerIP.fromString(ntpServerString);


    
   // --- Ambil Data Sound ---
float savedDbOffset;
EEPROM.get(ADDR_SOUND_OFFSET, savedDbOffset);

// Perketat batas: Jika lebih dari 200 atau kurang dari -200, anggap korup/salah
if (isnan(savedDbOffset) || savedDbOffset > 200.0 || savedDbOffset < -200.0) {
    dbOffset = 50.0; // Paksa ke nilai default Anda
    EEPROM.put(ADDR_SOUND_OFFSET, dbOffset);
    EEPROM.commit();
    Serial.println("Sound Offset tidak masuk akal. Di-reset ke: 50.0");
} else {
    dbOffset = savedDbOffset;
}

// Gunakan di kode utama Anda
String bacanambi = ReadE(EEPROM_ADDR_DATBIOS);

if (!isAlphaNumeric(bacanambi) || bacanambi == "0") {
    Serial.println("Data EEPROM Sampah/Kosong. Menggunakan Default.");
} else {
    nambi = bacanambi;
    Serial.print("Berhasil Load nama bioskop: ");
    Serial.println(nambi);
}
// 2. BACA EEPROM UNTUK LUX FACTOR
  String savedFactor = ReadE(ADDR_FL_CAL);
  
  // Cek apakah data kosong atau tidak valid
  // (Jika EEPROM baru biasanya kosong atau panjangnya 0)
  if (!isAlphaNumeric(savedFactor) || savedFactor == "0") {
    // Jika Kosong -> Pakai Default
    tcs_adj_lux_factor = 9.1; 
    Serial.println("EEPROM Kosong. Menggunakan Lux Factor Default: 9.1");
  } else {
    // Jika Ada Isinya -> Pakai data EEPROM
    tcs_adj_lux_factor = savedFactor.toFloat();
    Serial.print("Berhasil Load Lux Factor dari EEPROM: ");
    Serial.println(tcs_adj_lux_factor, 1);
  }

  // 3. BACA EEPROM UNTUK OFFSET X & Y (Opsional jika Anda sudah buat ADDR-nya)
  /*
  String savedX = ReadE(ADDR_X_OFFSET);
  if (savedX != "") tcs_adj_x_offset = savedX.toFloat();

  String savedY = ReadE(ADDR_Y_OFFSET);
  if (savedY != "") tcs_adj_y_offset = savedY.toFloat();
  */

  Serial.println("TCS34725 SIAP.");



    delay(100);

    // logging task
    xTaskCreatePinnedToCore(loggingTask, "logTask", 8192, NULL, 1, &loggingTaskHandle, 1);
    loggingActive = false;

    Serial.println("Ready.");
}