String macToString(byte macc[6]) {
    char macStr[18];
    snprintf(macStr, sizeof(macStr), "%02X:%02X:%02X:%02X:%02X:%02X", 
             macc[0], macc[1], macc[2], macc[3], macc[4], macc[5]);
    return String(macStr);
}
// ---------------- API handlers ----------------
void handleApiStatus(EthernetClient &client) {
    
    String macAddr = macToString(mac);
    String ipku = Ethernet.localIP().toString();
    String gatewayku = Ethernet.gatewayIP().toString();
    String masku = Ethernet.subnetMask().toString();
    String systemStr = isAtmos ? "Atmos" : "7.1";
    String modeStr = (modeNum==1)?"2way":(modeNum==2?"3way":"4way");
    
    String progress = "Not running";
    if (loggingActive && !loggingCompleted) {
        progress = "Step " + String(currentMeasurementStep + 1) + "/" + String(TOTAL_MEASUREMENT_STEPS);
    } else if (loggingCompleted) {
        progress = "Completed";
    }
    
    // Membuat string array untuk dataCal
    String dataCalStr = "[";
    for (int i = 0; i < 21; i++) {
        dataCalStr += "\"" + String(dataCal[i]) + "\"";
        if (i < 20) {
            dataCalStr += ",";
        }
    }
    dataCalStr += "]";
    String json = "{";
json += "\"system\":\"" + systemStr + "\",";
json += "\"mode\":\"" + modeStr + "\",";
json += "\"logging\":" + String(loggingActive ? "true" : "false") + ",";
json += "\"nambi\":\"" + nambi + "\",";
json += "\"mac\":\"" + macAddr + "\",";
json += "\"ip\":\"" + ipku + "\",";
json += "\"mask\":\"" + masku + "\",";
json += "\"gateway\":\"" + gatewayku + "\",";
json += "\"ntpserver\":\"" + ntp + "\",";
json += "\"interval\":" + String(intervalSec) + ",";
json += "\"toleransi\":" + String(toleransidata) + ",";
json += "\"progress\":\"" + progress + "\",";
json += "\"dataCal\":" + dataCalStr;
json += "}";

serveString(client, "application/json", json.c_str());

}

void handleApiSensor(EthernetClient &client) {
  String json = "{";
  json += "\"audio\":"  + String(dbMeter)      + ",";
  json += "\"visual\":" + String(footLambert)  + ",";
  json += "\"sx\":"     + String(sensorXStr)   + ",";
  json += "\"sy\":"     + String(sensorYStr)   + ",";
  json += "\"strs\":\"" + String(loggingActive ? "ON" : "OFF") + "\",";
  json += "\"hum\":"    + String(humidityStr)  + ",";
  json += "\"temp\":"   + String(suhu)         + ","; // Jangan lupa koma di sini
  
  // Ambil dari variabel global yang diupdate di printTimeEverySecond
  json += "\"waktu\":\"" + jsonWaktu           + "\""; 
  
  json += "}";

  serveString(client, "application/json", json.c_str());
}

