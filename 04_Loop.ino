

// ---------------- LOOP (WEB SERVER HANDLER) ----------------
void loop() {
    // Update waktu RTC setiap detik
    updateSensorTCS();
    sensorprog();
    printTimeEverySecond();
    EthernetClient client = server.available();
    if (client) {
        handleClient(client);
        delay(1);
        client.stop();
    }
    
    udpkontrol();
    // Check NTP response
}