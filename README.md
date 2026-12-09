# CAPTIVE-PORTAL-BIS
ESP32-powered Wi-Fi captive portal with a local web server and media upload dashboard.



**specifications**:
  
 
Board: ESP32 DevKit V1
 
Storage: LittleFS
 
Public portal: http://192.168.4.1/
 
Admin panel:http://192.168.4.1/admin
 
IMPORTANT:

    - Use an ESP32 board, NOT ArduinoUNO.

    - Change ADMIN_PASSWORD before uploading.

    - LittleFS capacity depends on your flash size/partition.

    - This is an HTTP demo for a consent-based local Wi-Fi portal.

**How to Use the Code**

1. Download the ".ino" source file from this repository.
2. Open it in Arduino IDE or ArduinoDroid.
3. Install the required ESP32 board package and libraries.
4. Select your ESP32 board and the correct COM/USB port.
5. Configure the Wi-Fi name, password, and admin credentials.
6. Compile and upload the code to the ESP32.
7. Connect to the ESP32 Wi-Fi network and open "192.168.4.1".
8. Visit "192.168.4.1/admin" to access the upload dashboard.


**Safety**:

   - Change default credentials before use.
   - Use only with authorized users.
   - Do not publish passwords or private information.
   - HTTP does not encrypt login credentials.
   - Use uploaded media only with permission.

**libraries**:

•WiFi.h – Creates and manages the ESP32

•Wi-Fi access point.

•WebServer.h – Hosts the local web server and handles HTTP requests.

•DNSServer.h – Redirects DNS requests to the captive portal.

•LittleFS.h – Stores uploaded images and videos in ESP32 flash memory.

**To check up the exact limit for the video and image**

1.Open Serial Monitor

2.Select baud rate 115200

3.Press the ESP32 EN/RESET button

4.Watch the startup output

which goes

---LittleFS.totalBytes() – total storage.

---LittleFS.usedBytes() – used storage.