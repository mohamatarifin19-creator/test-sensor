/*
  ESP32 Cinema Logger - Cleaned & Fixed
  - ESP32 Dev Module
  - W5500 (Ethernet2) CS = 5
  - SD Card CS = configurable (default 17) -> sesuaikan wiringmu
  - SQLite DB: /sd/LSSCINEMA.db (tabel logdata dengan 84 kolom)
  - Settings stored in EEPROM
  - Web UI dark theme (home / setting / log)

  Catatan: pastikan ada library sqlite3 untuk ESP32 yang menyediakan sqlite3.h
*/

#include <Arduino.h>
#include <SPI.h>
#include "FS.h"
#include "SD_MMC.h"
#include <Ethernet2.h>
#include <EthernetUdp2.h>
#include <EEPROM.h>
#include "RTClib.h"
#include <Wire.h>
//#include <Adafruit_AHT10.h>
#include <SHT3x.h>
#include <Adafruit_TCS34725.h>
#include "driver/i2s.h"
#include <math.h>
#include <ArduinoJson.h> // Pastikan library ini terinstall



// Pin Ethernet
#define PIN_SCK  12
#define PIN_MISO 13
#define PIN_MOSI 11
#define PIN_CS   10
#define ETHrst 14

// Pin Micro SD (SD_MMC)
#define SD_MMC_CMD 38
#define SD_MMC_CLK 39
#define SD_MMC_D0  40

// Pin I2C untuk DS3231
#define I2C_SDA 8
#define I2C_SCL 9


// ================== PIN I2S ==================
#define I2S_WS   5
#define I2S_SCK  4
#define I2S_SD   6

extern "C" {
  #include "sqlite3.h"
}


RTC_DS3231 rtc;

// EEPROM addresses
#define EEPROM_SIZE 5024
#define EEPROM_ADDR_SYSTEM 50 // 0 => 7.1, 1 => Atmos
#define EEPROM_ADDR_MODE   51 // 1=>2way,2=>3way,3=>4way
#define EEPROM_ADDR_INTERVAL 52 // seconds
#define EEPROM_ADDR_TOLOG 53 // MAX 2 KARAKTER TOLERANSI LOG
#define EEPROM_ADDR_DATBIOS 200 // MAX 30 KARAKTER
#define EEPROM_ADDR_NTPSER 235 // MAX 30 KARAKTER
#define EEPROM_ADDR_DATACAL 330 // MAX 2 KARAKTER + 21

const int ADDR_SOUND_OFFSET = 400; // Menggunakan byte 0,1,2,3
const int ADDR_FL_CAL       = 410; // Menggunakan byte 4,5,6,7


// Tambahkan di bagian deklarasi variabel global
volatile bool loggingCompleted = false;
int currentMeasurementStep = 0;

// Tambahkan di deklarasi global
const int MAX_LOG_NUMBER = 9999; // Batas maksimal nomor log

// Networking
byte mac[] = { 0xDE,0xAD,0xBE,0xEF,0xFE,0x01 };
byte ip[]     = {192, 168, 10, 117};
byte subnet[] = {255, 255, 255, 0};
byte gateway[]= {192, 168, 10, 1};


String nambi="SUDIO ROBOT MEDIA";

EthernetUDP Udp;
EthernetServer server(80);
unsigned int localPort = 8888;
EthernetServer tcpport(8888); // Port koneksi server (gunakan port 8888)
const int NTP_PACKET_SIZE = 48;
char packetBuffer[UDP_TX_PACKET_MAX_SIZE];
byte packetNtpBuffer[NTP_PACKET_SIZE];
String jsonWaktu = "--";

// DB handle and mutexes
sqlite3 *db = NULL;
SemaphoreHandle_t dbMutex = NULL;
SemaphoreHandle_t sdMutex = NULL;
bool dbAvailable = false;


// Logging control
volatile bool loggingActive = false;
TaskHandle_t loggingTaskHandle = NULL;
int intervalSec = 15; // default
int toleransidata=2;


// Tambahkan di deklarasi global
unsigned long previousLogTime = 0;
bool measurementInProgress = false;

// system/mode
bool isAtmos = false;
int modeNum = 1; // 1=2way,2=3way,3=4way

// Tambahkan di deklarasi global
// Ubah dari 14 menjadi 15 measurements untuk menambahkan Color x
const int TOTAL_MEASUREMENT_STEPS = 21; // SPL Silence sampai Color y
String measurementData[21]; // Untuk menyimpan 15 measurements sementara
String measurementTime[21]; // Untuk menyimpan timestamp masing-masing measurement
bool dataCollected[21] = {false};
unsigned long measurementStartTime = 0;
String dataUkur[17];
int dataCal[21];

String state="off";



// ================== LOOP NON BLOCKING ==================
unsigned long lastSensorTime = 0;
const unsigned long sensorInterval = 500; // baca tiap 1 detik
 unsigned long tunggu_dulu=0;
 int st_tunggu_dulu=0;

///============
//                  NTP CONFIG
//======================================================

unsigned long lastPrintTime = 0;  // penyimpan waktu cetak terakhir
int timeZone = 7;
const unsigned long seventyYears = 2208988800UL;
bool synced = false;
long gmtOffset_sec = timeZone  * 3600;  // WIB
IPAddress ntpServerIP;

const byte ID = 30;

String ntp = "192.168.10.1";
String ntpsementara;
const char* ntpServerString = "192.168.10.10";
int currentHour;
int currentMinute;
int currentSecond;
String currentTime = "NULL";
String currentDate = "NULL";
bool timeSyncInProgress = false;

static unsigned long startntp = 0;
static bool waitingNTP = false;
static bool jedawaktu = false;
char packetBufferudp[UDP_TX_PACKET_MAX_SIZE];
char ReplyBuffer[] = "acknowledged";



// ================== OBJEK SENSOR ==================
//Adafruit_AHT10 aht;
SHT3x  aht;

Adafruit_TCS34725 tcs = Adafruit_TCS34725(
  TCS34725_INTEGRATIONTIME_154MS,
  TCS34725_GAIN_16X
);

// ================== VARIABEL GLOBAL ==================
String footLambert = "";
String suhu = "";
String humidityStr = "";
String dbMeter = "";
String sensorXStr = "";
String sensorYStr = "";


// ===== VARIABEL GLOBAL HASIL AKHIR =====
float tcs_final_lux = 0, tcs_final_fl = 0;
float tcs_final_x = 0, tcs_final_y = 0;
uint16_t tcs_final_cct = 0;

// ===== VARIABEL ADJUSTMENT (SIMPAN KE EEPROM NANTI) =====
float tcs_adj_lux_factor = 9.1; 
float tcs_adj_x_offset   = 0.0; // Selisih x
float tcs_adj_y_offset   = 0.0; // Selisih y

// ===== DEKLARASI MILLIS & ACCUMULATOR =====
unsigned long _tcs_core_timer_prev = 0;
int _tcs_sample_count = 0;
float _acc_lux = 0, _acc_fl = 0;
uint32_t _acc_r = 0, _acc_g = 0, _acc_b = 0, _acc_c = 0;


// Nilai numerik untuk perhitungan
float sensorX = 0.0;
float sensorY = 0.0;

// ================== VARIABEL KALIBRASI ==================
float dbOffset = 30.4;
float lux = 0.0; // Sekarang lux bisa dibaca oleh sensorprog DAN handleSetcal

// ================== SMOOTHING dB FAST-RISE, SLOW-FALL ==================
float smoothDb = -60.0;
float smoothSpeed = 0.25;   // makin tinggi = makin responsif

// ================== SMOOTHING X/Y SINAR ==================
float smoothX = 0.0;
float smoothY = 0.0;
float smoothSpeedXY = 0.2;  // makin tinggi = makin responsif


// ================== INISIALISASI I2S ==================
void i2sInit() {
  const i2s_config_t i2s_config = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
    .sample_rate = 16000,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT,
    .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
    .communication_format = I2S_COMM_FORMAT_I2S,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 4,
    .dma_buf_len = 256,
    .use_apll = false
  };

  const i2s_pin_config_t pin_config = {
    .bck_io_num = I2S_SCK,
    .ws_io_num  = I2S_WS,
    .data_out_num = I2S_PIN_NO_CHANGE,
    .data_in_num  = I2S_SD
  };

  i2s_driver_install(I2S_NUM_0, &i2s_config, 0, NULL);
  i2s_set_pin(I2S_NUM_0, &pin_config);
  i2s_start(I2S_NUM_0);
}

// ================== PEMROSESAN SUARA ==================
float computeRMS(int32_t *buf, int count) {
  double sumSq = 0.0;
  for (int i = 0; i < count; ++i) {
    double v = (double)buf[i];
    sumSq += v * v;
  }
  return sqrt(sumSq / count);
}

float readINMP441dB() {
  const int BUF_SAMPLES = 256;
  static int32_t samples[BUF_SAMPLES];
  size_t bytes_read = 0;

  i2s_read(I2S_NUM_0, (void*)samples, sizeof(samples), &bytes_read, portMAX_DELAY);

  int count = bytes_read / sizeof(int32_t);
  if (count <= 0) return smoothDb;

  float rms = computeRMS(samples, count);
  double ratio = rms / 2147483647.0;
  if (ratio < 1e-12) ratio = 1e-12;

  double dbfs = 20.0 * log10(ratio);
  double dbspl = dbfs + 94.0 + dbOffset;

  // ===== FAST → fast naik & fast turun =====
  smoothDb += (dbspl - smoothDb) * smoothSpeed;

  return smoothDb;
}


void kalibrasiFL(float targetFL) {
  if (tcs_final_fl > 0.01) {
    tcs_adj_lux_factor = tcs_adj_lux_factor * (targetFL / tcs_final_fl);
    
    // Reset agar data lama tidak mencemari hasil kalibrasi baru
    _acc_lux = 0; _acc_fl = 0;
    _acc_r = 0; _acc_g = 0; _acc_b = 0; _acc_c = 0;
    _tcs_sample_count = 0;

    Serial.print(">>> Kalibrasi FL OK. Faktor Baru: "); Serial.println(tcs_adj_lux_factor, 6);
  }
}

// ===== FUNGSI KALIBRASI x dan y (METODE OFFSET) =====
void kalibrasiXY(float targetX, float targetY) {
  // Hitung selisih antara nilai target dan nilai yang terbaca saat ini
  tcs_adj_x_offset = targetX - tcs_final_x;
  tcs_adj_y_offset = targetY - tcs_final_y;

  // Reset agar data lama tidak mencemari hasil kalibrasi baru
  _acc_lux = 0; _acc_fl = 0;
  _acc_r = 0; _acc_g = 0; _acc_b = 0; _acc_c = 0;
  _tcs_sample_count = 0;

  Serial.print(">>> Kalibrasi XY OK. Offset X: "); Serial.print(tcs_adj_x_offset, 6);
  Serial.print(" | Offset Y: "); Serial.println(tcs_adj_y_offset, 6);
}

// ======================================================
//                  FUNGSI RTC & TIME
// ======================================================

// Fungsi untuk mendapatkan string waktu dari RTC
String getTimeString(DateTime now) {
    char timeStr[9];
    snprintf(timeStr, sizeof(timeStr), "%02d:%02d:%02d", 
             now.hour(), now.minute(), now.second());
    return String(timeStr);
}

// Fungsi untuk mendapatkan string tanggal dari RTC
String getDateString(DateTime now) {
    char dateStr[11];
    snprintf(dateStr, sizeof(dateStr), "%04d-%02d-%02d", 
             now.year(), now.month(), now.day());
    return String(dateStr);
}

// Fungsi untuk mendapatkan waktu lokal yang aman
bool safeGetLocalTime(struct tm * info) {
    DateTime now = rtc.now();
    
    info->tm_year = now.year() - 1900;
    info->tm_mon = now.month() - 1;
    info->tm_mday = now.day();
    info->tm_hour = now.hour();
    info->tm_min = now.minute();
    info->tm_sec = now.second();
    info->tm_wday = now.dayOfTheWeek();
    info->tm_isdst = -1; // Tidak tahu DST
    
    return true;
}

// Fungsi untuk set waktu ESP32 (jika diperlukan)
void setESP32Time(unsigned long epoch) {
    // Untuk RTC DS3231, kita set langsung ke RTC
    rtc.adjust(DateTime(epoch));
    Serial.printf("RTC set to epoch: %lu\n", epoch);
}

// ======================================================
//                  FUNGSI NTP
// ======================================================
void loopNTPCheck() {
    // Kalau sedang menunggu, cek apakah ada balasan
    int packetSize = Udp.parsePacket();
    if (packetSize >= 48) {
        byte resp[48];
        memset(resp, 0, sizeof(resp));
        int len = Udp.read(resp, sizeof(resp));
        Serial.print("📦 Paket diterima, panjang: ");
        Serial.println(len);

        if (len >= 44) {
            unsigned long highWord = word(resp[40], resp[41]);
            unsigned long lowWord  = word(resp[42], resp[43]);
            unsigned long secsSince1900 = (highWord << 16) | lowWord;
            unsigned long epoch = secsSince1900 - seventyYears;

            epoch += (long)timeZone  * 3600L;
            rtc.adjust(DateTime(epoch));

            synced = true;
            waitingNTP = false;
            jedawaktu = true;
            Serial.println("✅ Waktu berhasil di-sync (UTC)");
        } else {
            Serial.println("❌ Paket terlalu pendek, abaikan!");
            waitingNTP = false;
        }
        return;
    }

    // Timeout: jika sudah lewat 3 detik tanpa respons
    if (waitingNTP && millis() - startntp > 3000) {
        Serial.println("⏱️ Timeout NTP, tidak ada balasan!");
        waitingNTP = false;
        synced = false;
        jedawaktu=true;
    }
}

void requestNTP() {
    if (ntpServerIP == IPAddress(0,0,0,0)) {
        Serial.println("❌ Error: ntpServerIP belum valid, batalkan requestNTP().");
        return;
    }

    memset(packetBuffer, 0, NTP_PACKET_SIZE);
    packetBuffer[0] = 0b11100011;

    if (!Udp.beginPacket(ntpServerIP, 123)) {
        Serial.println("❌ Gagal memulai UDP packet ke server NTP!");
        return;
    }

    Udp.write(packetBuffer, NTP_PACKET_SIZE);
    Udp.endPacket();
    Serial.println("✅ Request NTP terkirim...");
}

void printTimeEverySecond() {
    if (millis() - lastPrintTime >= 1000) {
        lastPrintTime = millis();
        DateTime now = rtc.now();

        // Array nama hari dan bulan
        const char* namaHari[] = {"Ming", "Sen", "Sel", "Rab", "Kam", "Jum", "Sab"};
        const char* namaBulan[] = {"Jan", "Feb", "Mar", "Apr", "Mei", "Jun", "Jul", "Ags", "Sep", "Okt", "Nov", "Des"};

        // Siapkan buffer (wadah) untuk menampung teks
        // Ukuran 40 cukup untuk menampung "Sen, 22 Nov 2025 10:30:00" + null terminator
        char timeBuffer[40]; 

        // FORMATTING DENGAN SNPRINTF (Pengganti String + String)
        // %s = string (teks)
        // %02d = angka bulat minimal 2 digit (pakai 0 di depan jika satuan)
        // %d = angka bulat biasa
        
        snprintf(timeBuffer, sizeof(timeBuffer), "%s, %02d %s %d %02d:%02d:%02d",
                 namaHari[now.dayOfTheWeek()], // %s pertama
                 now.day(),                    // %02d tanggal
                 namaBulan[now.month() - 1],   // %s bulan
                 now.year(),                   // %d tahun
                 now.hour(),                   // %02d jam
                 now.minute(),                 // %02d menit
                 now.second()                  // %02d detik
        );

        // Masukkan hasil buffer ke variabel global String
        jsonWaktu = String(timeBuffer);
        
        // Debug lihat hasilnya di Serial Monitor
        // Serial.println(jsonWaktu);
    }
}


void updateSensorTCS() {
  if (millis() - _tcs_core_timer_prev >= 100) {
    _tcs_core_timer_prev = millis();

    uint16_t r, g, b, c;
    tcs.getRawData(&r, &g, &b, &c);

    // Hitung Lux & FL mentah
    float Y_lum = 0.2126 * r + 0.7152 * g + 0.0722 * b;
    float current_lux = Y_lum * tcs_adj_lux_factor;
    float current_fl  = current_lux * 0.092903;

    // Akumulasi data
    _acc_lux += current_lux;
    _acc_fl  += current_fl;
    _acc_r += r; _acc_g += g; _acc_b += b; _acc_c += c;
    _tcs_sample_count++;

    if (_tcs_sample_count >= 4) {
      // Hitung Rata-rata
      uint32_t avgR = _acc_r / 4;
      uint32_t avgG = _acc_g / 4;
      uint32_t avgB = _acc_b / 4;
      uint32_t avgC = _acc_c / 4;

      tcs_final_lux = _acc_lux / 4.0;
      tcs_final_fl  = _acc_fl / 4.0;
      tcs_final_cct = tcs.calculateColorTemperature_dn40(avgR, avgG, avgB, avgC);

      // --- Perhitungan Koordinat x, y ---
      // Transformasi RGB ke XYZ
      float X = (-0.14282 * avgR) + (1.54924 * avgG) + (-0.95641 * avgB);
      float Y = (-0.32466 * avgR) + (1.57837 * avgG) + (-0.73191 * avgB);
      float Z = (-0.68202 * avgR) + (0.77073 * avgG) + (0.56332 * avgB);
      float sumXYZ = X + Y + Z;

      if (sumXYZ != 0) {
        // Terapkan Offset Kalibrasi (Nilai Sensor + Offset)
        tcs_final_x = (X / sumXYZ) + tcs_adj_x_offset;
        tcs_final_y = (Y / sumXYZ) + tcs_adj_y_offset;
      }

      
      lux = tcs_final_lux;

      // Reset penampung
      _acc_lux = 0; _acc_fl = 0;
      _acc_r = 0; _acc_g = 0; _acc_b = 0; _acc_c = 0;
      _tcs_sample_count = 0;
    }
  }
}

void sensorprog() {
  
  unsigned long now = millis();
  if (now - lastSensorTime >= sensorInterval) {
    lastSensorTime = now;

    aht.UpdateData();

    suhu = String(aht.GetTemperature(),0);
    humidityStr = String(aht.GetRelHumidity(),0);

    sensorXStr = String(tcs_final_x, 4);
    sensorYStr = String(tcs_final_y, 4);

    // --- Baca INMP441 (SMOOTH) ---
    float db_spl = readINMP441dB();
    dbMeter = String(db_spl, 1);

    // --- Baca BH1750 ---
//Serial.print("Data Mentah LUX: "); Serial.println(lux); // Tambahkan ini
//Serial.print("Faktor Pengali: "); Serial.println(flCalFactor, 6); // Tambahkan ini

footLambert = String(tcs_final_fl, 1);

/*
      // Serial Print (Format Lengkap)
      Serial.print("Lux: "); Serial.print(tcs_final_lux, 2);
      Serial.print(" | FL mentah flaot: "); Serial.print(tcs_final_fl, 4);
      Serial.print(" | FL ke string: "); Serial.print(footLambert);
      Serial.print(" | x: "); Serial.print(tcs_final_x, 4);
      Serial.print(" | y: "); Serial.print(tcs_final_y, 4);
      Serial.print(" | CCT: "); Serial.println(tcs_final_cct);

*/

  }
}



// ---------------- Logging task ----------------
void loggingTask(void *pv) {
    (void) pv;
    
    while (true) {
        if (loggingActive && !loggingCompleted) {
            // Kumpulkan data bertahap dengan jeda
            bool finished = collectMeasurementData();
            
            if (finished) {
                // Reset state setelah selesai
                loggingActive = false;
                loggingCompleted = true;
                currentMeasurementStep = 0;
                measurementStartTime = 0;
                
                // Reset data collection
                for (int i = 0; i < 21; i++) {
                    dataCollected[i] = false;
                    measurementData[i] = "";
                }
                Serial.println("✅ Logging session completed!");
            }
        }
        
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}


// ---------------- Serve simple pages ----------------
void serveString(EthernetClient &client, const char *ctype, const char *body) {
    client.println("HTTP/1.1 200 OK");
    client.print("Content-Type: ");
    client.println(ctype);
    client.println("Connection: close");
    client.println();
    client.print(body);
}

// ---------------- Query parsing utilities ----------------
String readRequestLine(EthernetClient &client) {
    // read first line of request (should end with \n)
    String s = client.readStringUntil('\n');
    s.trim();
    return s;
}

String extractPath(const String &req) {
    int s = req.indexOf(' ');
    if (s<0) return "/";
    int e = req.indexOf(' ', s+1);
    if (e<0) return "/";
    return req.substring(s+1,e);
}

String getQueryParam(String query, const char* key) {
    if (query.length()==0) return "";
    String k = String(key) + "=";
    int p = query.indexOf(k);
    if (p<0) return "";
    int start = p + k.length();
    int amp = query.indexOf('&', start);
    if (amp<0) amp = query.length();
    return query.substring(start, amp);
}


/////////////////////////////////////////////////////baca tulis string/////////////////////////////////

// Fungsi untuk cek apakah string hanya berisi karakter yang bisa diprint
bool isAlphaNumeric(String str) {
  if (str.length() == 0) return false;
  for (int i = 0; i < str.length(); i++) {
    // Jika ada karakter aneh (non-printable) atau karakter sampah EEPROM
    if ((uint8_t)str[i] < 32 || (uint8_t)str[i] > 126) {
      return false;
    }
  }
  return true;
}
  
void WriteE(int addrOffset, const String &strToWrite)
{
byte len = strToWrite.length();

int i;
EEPROM.write(addrOffset, len);
for (i = 0; i < len; i++)
{
EEPROM.write(addrOffset + 1 + i, strToWrite[i]);
}
delay(1);
EEPROM.commit();

}

String ReadE(int addrOffset)
{
int newStrLen = EEPROM.read(addrOffset);
char data[newStrLen + 1];
for (int i = 0; i < newStrLen; i++)
{
data[i] = EEPROM.read(addrOffset + 1 + i);
}
data[newStrLen] = '\0';
return String(data);
}

/////////////////////////////////////baca tulis string //////////////////////////////////////////




void ShieldSetup()
{
  int idcheck = EEPROM.read(0);
  delay(10);

   Serial.println(); 
      Serial.print("Mac: ");
  if (idcheck == ID || idcheck==25){
      for (int i = 0; i < 6; i++){
      mac[i] = EEPROM.read(i+1);
      Serial.print(mac[i],HEX);
      Serial.print (" ");
    }
  }
  
   Serial.println(); 

  if (idcheck == ID){

      Serial.print("Ip Adrass: ");
    for (int i = 0; i < 4; i++){
      ip[i] = EEPROM.read(i+7);
      Serial.print (ip[i]);
      Serial.print (" ");
    }
   Serial.println(); 
      Serial.print ("Subnet: ");
    for (int i = 0; i < 4; i++){
      subnet[i] = EEPROM.read(i+11);
      Serial.print (subnet[i]);
      Serial.print (" ");
    }
   Serial.println(); 
      Serial.print("Gateway: ");
    for (int i = 0; i < 4; i++){
      gateway[i] = EEPROM.read(i+15);
      Serial.print (gateway[i]);
      Serial.print (" ");
    }
   Serial.println(); 
  }else{}
  digitalWrite(ETHrst,HIGH);
  delay(100);
  Ethernet.begin(mac, ip, gateway, gateway, subnet);

}

// ---------------- Request dispatcher ----------------
void handleClient(EthernetClient &client) {
    String req = readRequestLine(client);
    if (req.length()==0) return;

    // read rest of headers (skip)
    unsigned long start = millis();
    while (client.connected()) {
        if (client.available()) {
            String h = client.readStringUntil('\n');
            h.trim();
            if (h.length()==0) break; // empty line -> end headers
        } else {
            if (millis() - start > 2000) break;
            delay(1);
        }
    }



    String path = extractPath(req);
    String query = "";
    int qpos = path.indexOf('?');
    if (qpos>=0) { query = path.substring(qpos+1); path = path.substring(0,qpos); }

    Serial.printf("HTTP %s ?%s\n", path.c_str(), query.c_str());
    
    if(modeNum==2||modeNum==3){
    if (path=="/grafig/leftmid")halaman_grafik_leftmid(client);
    else if (path=="/grafig/centermid")halaman_grafik_centermid(client);
    else if (path=="/grafig/rightmid")halaman_grafik_rightmid(client);
    }
    if(modeNum==3){
    if (path=="/grafig/leftveryhigh")halaman_grafik_leftveryhigh(client);
    else if (path=="/grafig/centerverihigh")halaman_grafik_centerveryhigh(client);
    else if (path=="/grafig/rightveryhigh")halaman_grafik_rightveryhigh(client);
    }

    if (path == "/") HOME_PAGE(client);
    else if (path=="/setting") settingan(client);
    else if (path=="/log") halaman_log(client);
    else if (path=="/save") SetSave(client);
    else if (path=="/grafig/leftlow")halaman_grafik_leftlow(client);
    else if (path=="/grafig/lefthigh")halaman_grafik_lefthigh(client);
    else if (path=="/grafig/centerlow")halaman_grafik_centerlow(client);
    else if (path=="/grafig/centerhigh")halaman_grafik_centerhigh(client);
    else if (path=="/grafig/rightlow")halaman_grafik_rightlow(client);
    else if (path=="/grafig/righthigh")halaman_grafik_righthigh(client);
    else if (path=="/grafig/sub")halaman_grafik_sub(client);
    else if (path=="/grafig/sl")halaman_grafik_sl(client);
    else if (path=="/grafig/sr")halaman_grafik_sr(client);
    else if (path=="/grafig/bsl")halaman_grafik_bsl(client);
    else if (path=="/grafig/bsr")halaman_grafik_bsr(client);
    else if (path=="/grafig/visual")halaman_grafik_visual(client);
    else if (path=="/api/status") handleApiStatus(client);
    else if (path=="/api/sensor") handleApiSensor(client);
    else if (path=="/api/save_av") handleApiSaveAV(client, query);
    else if (path=="/api/sendlog") handleApiSendLog(client, query);
    else if (path=="/api/log") handleApiLog(client, query);
    else if (path=="/api/clearlog") handleApiClearLog(client, query);
    else if (path=="/api/set_time") handleSetTime(client, query);
    else if (path=="/api/set_cal") handleSetcal(client, query);
    else if (path=="/api/save_limits") handleSetdatacal(client, query);
    else if (path=="/api/save_ip") handleApiSetIp(client, query);
    else if (path=="/api/sensor") handleApiSensor(client);
    else serveString(client,"text/html","<html><body><h2>404 Not Found</h2><p><a href='/'>Home</a></p></body></html>");
}

void SoftReset() {
  
 ESP.restart();
}



//██████████████████████████████████ HALAMAN RESTART  
void SetSave(EthernetClient client){
  if(st_tunggu_dulu==0){
   st_tunggu_dulu=1; 
  tunggu_dulu = millis();
  Serial.print(millis());
  Serial.print("  ||  ");
  Serial.print(tunggu_dulu);
  Serial.print("  ||  ");
  // Kirim loading page dengan auto-refresh
client.println("HTTP/1.1 200 OK");
client.println("Content-Type: text/html");
client.println("Connection: close");
client.println();
client.println("<html><head>");
client.println("<meta http-equiv='refresh' content='1'>"); // Refresh setiap 1 detik
client.println("<style>");
client.println("body { font-family: Arial; text-align: center; padding-top: 50px; }");
client.println(".loading { font-size: 24px; color: #333; }");
client.println(".countdown { font-size: 18px; color: #666; margin-top: 20px; }");
client.println("</style>");
client.println("</head>");
client.println("<body>");
client.println("<div class='loading'>Menyimpan konfigurasi IP...</div>");
client.println("<div class='countdown'></div>");
client.println("</body></html>");
client.stop();
return;
  }
  Serial.println(millis() - tunggu_dulu);
  if (millis() - tunggu_dulu > 50) {
  
  String IP;
  IP=String(ip[0])+"."+String(ip[1])+"."+String(ip[2])+"."+String(ip[3]);
  
    // --- 5. Terapkan ke Ethernet ---
    for (int i = 0; i < 4; i++) {
        Serial.print(ip[i]);
    }
  client.println(F("<html lang='en'> <head><meta name='viewport' content='width=device-width, initial-scale=1'>"));
  client.println("<meta http-equiv='refresh' content='15; URL=http://"+IP+":80'>");
  client.println(F("<style>"));
  client.println(F(".F4 {  font-family: Arial, Helvetica, sans-serif; padding:10;   font-size: 3em; text-decoration: none;  } "));
  client.println(F("</style>"));
  client.println(F("</head><body><CENTER><BR><BR><BR>"));
  client.print(F("<div class=F4>IP TELAH DISIMPAN.<BR>Proses Restart perangkat membutuhkan waktu sekitar 15 detik.<BR>JIKA DALAM 15 DETIK ANDA BELUM DIALIHKAN KE IP YANG BARU, silahkan klik manual IP : <a href=http://"));
  client.println(IP+">"+IP+"</a></div>");
  client.println(F("</body></html>"));
  client.stop();
  
   st_tunggu_dulu=0; 
 //   Ethernet.begin(mac, ip, gateway, gateway, subnet);
  SoftReset();   
  }       
}


