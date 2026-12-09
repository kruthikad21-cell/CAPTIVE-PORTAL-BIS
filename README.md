# CAPTIVE-PORTAL-BIS
ESP32-powered Wi-Fi captive portal with a local web server and media upload dashboard.


*specifications*:
  
  Board: ESP32 DevKit V1
  Storage: LittleFS
  Public portal: http://192.168.4.1/
  Admin panel:http://192.168.4.1/admin
  IMPORTANT:
    - Use an ESP32 board, NOT ArduinoUNO.
    - Change ADMIN_PASSWORD before uploading.
  - LittleFS capacity depends on your flash size/partition.
  - This is an HTTP demo for a consent-based local Wi-Fi portal.