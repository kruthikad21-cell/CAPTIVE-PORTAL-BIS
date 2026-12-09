/*
  ESP32 Rickroll Portal v2.0
  Board: ESP32 DevKit V1
  Storage: LittleFS
  Public portal: http://192.168.4.1/
  Admin panel:    
http://192.168.4.1/admin
  IMPORTANT:
  - Use an ESP32 board, NOT Arduino UNO.
  - Change ADMIN_PASSWORD before uploading.
  - LittleFS capacity depends on your flash size/partition.
  - This is an HTTP demo for a consent-based local Wi-Fi portal.
*/

#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <LittleFS.h>

// ---------- Wi-Fi and admin credentials ----------
const char* WIFI_SSID     = "FREE_WIFI";
const char* WIFI_PASSWORD = "rickroll1123";

const char* ADMIN_USER     = "uh";
const char* ADMIN_PASSWORD = "hu"; // CHANGE THIS!

// ---------- Server objects ----------
DNSServer dnsServer;
WebServer server(80);

const byte DNS_PORT = 53;

// Keep individual uploads modest. Actual limit is also restricted
// by currently available LittleFS space.
const size_t MAX_IMAGE_BYTES = 1024UL * 1024UL; // 1 MB
const size_t MAX_VIDEO_BYTES = 8UL * 1024UL * 1024UL; // 8 MB

// ---------- Upload state ----------
File uploadFile;
String uploadTempPath;
String uploadFinalPath;
String uploadExpectedExtension;
size_t uploadBytes = 0;
size_t uploadLimit = 0;
bool uploadFailed = false;
bool uploadAuthorized = false;
String uploadError;

// ---------- Public portal HTML ----------
const char PUBLIC_HTML[] PROGMEM = R"HTML(
<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="theme-color" content="#000000">
<title>Free WiFi</title>
<style>
:root{color-scheme:dark}
*{box-sizing:border-box}
body{margin:0;background:#050505;color:#f5f5f5;font-family:Arial,Helvetica,sans-serif}
main{width:min(720px,100%);margin:auto;padding:34px 20px 26px;text-align:center}
.wifi{font-size:58px;line-height:1;margin-bottom:10px;color:#eee}
h1{font-size:clamp(36px,8vw,58px);letter-spacing:2px;margin:8px 0 10px}
.rule{height:1px;background:#383838;margin:12px 0}
.subtitle{color:#aaa;font-size:17px;margin:12px 0 18px}
.media-image{display:block;width:100%;max-height:360px;object-fit:cover;border:1px solid #383838;border-radius:15px;background:#111}
.image-empty{border:1px solid #383838;background:#111;border-radius:15px;padding:42px 15px;color:#888}
h2{font-size:22px;margin:22px 0 8px}
.hint{color:#999;margin:0 0 16px}
button{width:min(420px,100%);padding:15px 20px;border:1px solid #444;border-radius:12px;background:#202020;color:#fff;font-size:19px;font-weight:700;cursor:pointer}
button:active{background:#303030}
video{width:100%;margin-top:18px;border:1px solid #333;border-radius:12px;background:#000}
.hidden{display:none}
footer{display:flex;align-items:center;gap:16px;color:#888;margin-top:34px;font-size:14px}
footer:before,footer:after{content:"";height:1px;background:#333;flex:1}
@media(max-width:420px){main{padding:25px 14px}.subtitle{font-size:15px}}
</style>
</head>
<body>
<main>
  <div class="wifi" aria-hidden="true">⌁</div>
  <h1>FREE WIFI</h1>
  <div class="rule"></div>
  <p class="subtitle">Enjoy your connection!</p>

  <img id="portalImage" class="media-image hidden" src="/image.jpg" alt="Portal image">
  <div id="imageEmpty" class="image-empty">Image will appear here</div>

  <h2>Ready for the surprise?</h2>
  <p class="hint">Tap the button below to play the video.</p>
  <button id="playButton" type="button">▶ &nbsp; PLAY</button>

  <video id="portalVideo" class="hidden" controls playsinline preload="metadata">
    <source src="/rickroll.mp4" type="video/mp4">
    Your browser does not support MP4 video.
  </video>

  <footer>Powered by ESP32</footer>
</main>
<script>
const img = document.getElementById('portalImage');
const empty = document.getElementById('imageEmpty');
img.onload = () => { img.classList.remove('hidden'); empty.classList.add('hidden'); };
img.onerror = () => { img.classList.add('hidden'); empty.classList.remove('hidden'); };

const playButton = document.getElementById('playButton');
const video = document.getElementById('portalVideo');
playButton.addEventListener('click', async () => {
  video.classList.remove('hidden');
  video.scrollIntoView({behavior:'smooth', block:'center'});
  try { await video.play(); } catch(e) {
    // Some browsers require a second tap on the native video play control.
  }
});
</script>
</body>
</html>
)HTML";

// ---------- Admin dashboard HTML ----------
const char ADMIN_HTML[] PROGMEM = R"HTML(
<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="theme-color" content="#000000">
<title>ESP32 Control Panel</title>
<style>
:root{color-scheme:dark}
*{box-sizing:border-box}
body{margin:0;background:#050505;color:#f5f5f5;font-family:Arial,Helvetica,sans-serif}
header{max-width:1000px;margin:auto;padding:22px 20px;display:flex;align-items:center;justify-content:space-between;border-bottom:1px solid #292929}
.brand{font-size:20px;font-weight:700}
.login{font-size:13px;color:#bbb;border:1px solid #444;border-radius:30px;padding:9px 13px}
main{width:min(900px,100%);margin:auto;padding:28px 18px}
h1{text-align:center;font-size:clamp(27px,5vw,42px);margin:8px 0}
.lead{text-align:center;color:#999;margin:8px 0 25px}
.card{border:1px solid #303030;background:#101010;border-radius:16px;padding:20px;margin:16px 0;display:grid;grid-template-columns:1fr 170px;gap:18px;align-items:center}
.card h2{font-size:18px;margin:0 0 7px}
.muted{color:#999;font-size:14px;margin:0 0 16px}
.controls{display:flex;gap:10px;flex-wrap:wrap}
input[type=file]{display:block;width:100%;max-width:230px;color:#aaa;font-size:13px}
button,.link{border:1px solid #444;border-radius:10px;background:#202020;color:#fff;padding:11px 16px;font-size:14px;cursor:pointer;text-decoration:none}
button:hover,.link:hover{background:#303030}
.preview{height:125px;width:100%;border:1px solid #383838;border-radius:12px;background:#080808;display:flex;align-items:center;justify-content:center;overflow:hidden;color:#777}
.preview img,.preview video{width:100%;height:100%;object-fit:contain}
.status{border:1px solid #333;background:#141414;border-radius:12px;padding:14px;color:#bbb;font-size:14px;margin-top:16px;white-space:pre-wrap}
.progress{height:7px;background:#292929;border-radius:10px;overflow:hidden;margin-top:12px;display:none}
.bar{height:100%;width:0;background:#ddd}
footer{text-align:center;color:#777;border-top:1px solid #292929;padding:22px;font-size:13px;margin-top:28px}
@media(max-width:620px){header{padding:17px 14px}.card{grid-template-columns:1fr}.preview{height:150px}.controls{flex-direction:column}.controls input,.controls button{width:100%;max-width:none}}
</style>
</head>
<body>
<header>
  <div class="brand">⚙ &nbsp; ESP32 Control Panel</div>
  <div class="login">🔒 &nbsp; Logged In</div>
</header>
<main>
  <h1>RICKROLL PORTAL</h1>
  <p class="lead">Media Management Dashboard</p>

  <section class="card">
    <div>
      <h2>▧ &nbsp; Upload Background Image</h2>
      <p class="muted">JPG / JPEG · Limited by free storage</p>
      <div class="controls">
        <input id="imageFile" type="file" accept=".jpg,.jpeg,image/jpeg">
        <button type="button" onclick="uploadFile('image')">↑ &nbsp; Upload</button>
      </div>
    </div>
    <div class="preview" id="imagePreview">Image preview</div>
  </section>

  <section class="card">
    <div>
      <h2>▶ &nbsp; Upload Video</h2>
      <p class="muted">MP4 · Limited by free storage</p>
      <div class="controls">
        <input id="videoFile" type="file" accept=".mp4,video/mp4">
        <button type="button" onclick="uploadFile('video')">↑ &nbsp; Upload</button>
      </div>
    </div>
    <div class="preview" id="videoPreview">Video preview</div>
  </section>

  <div class="status" id="status">Choose a file to preview it, then press Upload.</div>
  <div class="progress" id="progress"><div class="bar" id="bar"></div></div>

  <p style="text-align:center;margin-top:22px">
    <a class="link" href="/" target="_blank">Open public portal ↗</a>
  </p>
</main>
<footer>ESP32 Rickroll Portal v2.0</footer>

<script>
const statusBox=document.getElementById('status');
const progress=document.getElementById('progress');
const bar=document.getElementById('bar');
let imageObjectUrl=null, videoObjectUrl=null;

function previewFile(inputId, boxId, type){
  const file=document.getElementById(inputId).files[0];
  const box=document.getElementById(boxId);
  if(!file){box.textContent='No file selected';return;}
  const url=URL.createObjectURL(file);
  if(type==='image'){
    if(imageObjectUrl) URL.revokeObjectURL(imageObjectUrl);
    imageObjectUrl=url;
    const img=document.createElement('img'); img.src=url;
    box.replaceChildren(img);
  }else{
    if(videoObjectUrl) URL.revokeObjectURL(videoObjectUrl);
    videoObjectUrl=url;
    const video=document.createElement('video');
    video.src=url; video.controls=true; video.muted=true;
    box.replaceChildren(video);
  }
  statusBox.textContent=file.name+' · '+(file.size/1024/1024).toFixed(2)+' MB';
}
document.getElementById('imageFile').addEventListener('change',()=>previewFile('imageFile','imagePreview','image'));
document.getElementById('videoFile').addEventListener('change',()=>previewFile('videoFile','videoPreview','video'));

function uploadFile(type){
  const input=document.getElementById(type==='image'?'imageFile':'videoFile');
  const file=input.files[0];
  if(!file){statusBox.textContent='Choose a '+type+' first.';return;}
  const endpoint=type==='image'?'/upload/image':'/upload/video';
  const data=new FormData(); data.append('file',file,file.name);
  const xhr=new XMLHttpRequest();
  xhr.open('POST',endpoint,true);
  progress.style.display='block';bar.style.width='0%';
  statusBox.textContent='Uploading '+file.name+'...';
  xhr.upload.onprogress=(e)=>{
    if(e.lengthComputable){
      const p=Math.round(e.loaded/e.total*100);
      bar.style.width=p+'%';
      statusBox.textContent='Uploading '+file.name+' · '+p+'%';
    }
  };
  xhr.onload=()=>{
    statusBox.textContent=xhr.responseText||('HTTP '+xhr.status);
    if(xhr.status>=200&&xhr.status<300){
      bar.style.width='100%';
      statusBox.textContent='Upload complete. The public portal will now use the new file.';
    }
  };
  xhr.onerror=()=>{statusBox.textContent='Upload failed. Check the Wi-Fi connection and available storage.';};
  xhr.send(data);
}
</script>
</body>
</html>
)HTML";

// ---------- Helpers ----------
bool adminAuthenticated() {
  if (server.authenticate(ADMIN_USER, ADMIN_PASSWORD)) return true;
  server.requestAuthentication(BASIC_AUTH, "ESP32 Admin", "Login required");
  return false;
}

void sendPortal() {
  server.sendHeader("Cache-Control", "no-store");
  server.send_P(200, "text/html", PUBLIC_HTML);
}

void sendAdmin() {
  if (!adminAuthenticated()) return;
  server.sendHeader("Cache-Control", "no-store");
  server.send_P(200, "text/html", ADMIN_HTML);
}

void sendStoredFile(const char* path, const char* contentType) {
  if (!LittleFS.exists(path)) {
    server.send(404, "text/plain", "File has not been uploaded yet.");
    return;
  }
  File f = LittleFS.open(path, "r");
  if (!f) {
    server.send(500, "text/plain", "Could not open stored file.");
    return;
  }
  server.sendHeader("Cache-Control", "no-store");
  server.streamFile(f, contentType);
  f.close();
}

bool validExtension(const String& filename, const String& expected) {
  String name = filename;
  name.toLowerCase();
  if (expected == "image") {
    return name.endsWith(".jpg") || name.endsWith(".jpeg");
  }
  return name.endsWith(".mp4");
}

void beginUpload(const char* finalPath, const char* tempPath,
                 const char* expected, size_t configuredLimit) {
  HTTPUpload& upload = server.upload();

  if (upload.status == UPLOAD_FILE_START) {
    uploadFailed = false;
    uploadAuthorized = adminAuthenticated();
    uploadBytes = 0;
    uploadLimit = configuredLimit;
    uploadError = "";
    uploadFile = File();

    uploadFinalPath = finalPath;
    uploadTempPath = tempPath;
    uploadExpectedExtension = expected;

    if (!uploadAuthorized) {
      uploadFailed = true;
      uploadError = "Authentication required.";
      return;
    }

    if (!validExtension(upload.filename, uploadExpectedExtension)) {
      uploadFailed = true;
      uploadError = "Unsupported file extension.";
      return;
    }

    size_t total = LittleFS.totalBytes();
    size_t used = LittleFS.usedBytes();
    size_t freeBytes = (total > used) ? total - used : 0;

    // Keep 8 KB free for filesystem overhead and other files.
    const size_t reserve = 8192;
    if (freeBytes <= reserve) {
      uploadFailed = true;
      uploadError = "Not enough free LittleFS storage.";
      return;
    }

    size_t availableForUpload = freeBytes - reserve;
    if (uploadLimit > availableForUpload) uploadLimit = availableForUpload;

    if (uploadLimit < 1024) {
      uploadFailed = true;
      uploadError = "Available storage is too small.";
      return;
    }

    if (LittleFS.exists(tempPath)) LittleFS.remove(tempPath);
    uploadFile = LittleFS.open(tempPath, "w");
    if (!uploadFile) {
      uploadFailed = true;
      uploadError = "Could not create temporary file.";
      return;
    }
  }
  else if (upload.status == UPLOAD_FILE_WRITE) {
    if (uploadFailed || !uploadFile) return;

    if (uploadBytes + upload.currentSize > uploadLimit) {
      uploadFailed = true;
      uploadError = "File exceeds the available upload limit.";
      uploadFile.close();
      LittleFS.remove(uploadTempPath);
      return;
    }

    size_t written = uploadFile.write(upload.buf, upload.currentSize);
    if (written != upload.currentSize) {
      uploadFailed = true;
      uploadError = "Storage write failed. File may be too large.";
      uploadFile.close();
      LittleFS.remove(uploadTempPath);
      return;
    }
    uploadBytes += written;
  }
  else if (upload.status == UPLOAD_FILE_END) {
    if (uploadFile) uploadFile.close();
    if (uploadFailed) {
      if (LittleFS.exists(uploadTempPath)) LittleFS.remove(uploadTempPath);
    }
  }
  else if (upload.status == UPLOAD_FILE_ABORTED) {
    uploadFailed = true;
    uploadError = "Upload was cancelled.";
    if (uploadFile) uploadFile.close();
    if (LittleFS.exists(uploadTempPath)) LittleFS.remove(uploadTempPath);
  }
}

bool commitUpload() {
  if (uploadFailed || !uploadAuthorized || uploadBytes == 0) return false;

  String backupPath = uploadFinalPath + ".bak";
  if (LittleFS.exists(backupPath)) LittleFS.remove(backupPath);

  bool hadOldFile = LittleFS.exists(uploadFinalPath);
  if (hadOldFile && !LittleFS.rename(uploadFinalPath, backupPath)) {
    uploadError = "Could not preserve the previous file.";
    LittleFS.remove(uploadTempPath);
    return false;
  }

  if (!LittleFS.rename(uploadTempPath, uploadFinalPath)) {
    uploadError = "Could not install the new file.";
    if (hadOldFile) LittleFS.rename(backupPath, uploadFinalPath);
    LittleFS.remove(uploadTempPath);
    return false;
  }

  if (hadOldFile && LittleFS.exists(backupPath)) LittleFS.remove(backupPath);
  return true;
}

void finishImageUpload() {
  if (!adminAuthenticated()) return;
  if (commitUpload()) {
    server.send(200, "text/plain", "Image uploaded successfully.");
  } else {
    String msg = uploadError.length() ? uploadError : "Image upload failed.";
    server.send(400, "text/plain", msg);
  }
}

void finishVideoUpload() {
  if (!adminAuthenticated()) return;
  if (commitUpload()) {
    server.send(200, "text/plain", "Video uploaded successfully.");
  } else {
    String msg = uploadError.length() ? uploadError : "Video upload failed.";
    server.send(400, "text/plain", msg);
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);

  if (!LittleFS.begin(true)) {
    Serial.println("LittleFS mount failed.");
    return;
  }

  Serial.printf("LittleFS total: %u bytes\n", (unsigned)LittleFS.totalBytes());
  Serial.printf("LittleFS used:  %u bytes\n", (unsigned)LittleFS.usedBytes());

  WiFi.mode(WIFI_AP);
  bool apStarted = WiFi.softAP(WIFI_SSID, WIFI_PASSWORD);
  if (!apStarted) {
    Serial.println("Could not start Wi-Fi access point.");
    return;
  }

  IPAddress apIP = WiFi.softAPIP();
  dnsServer.start(DNS_PORT, "*", apIP);

  Serial.println();
  Serial.println("ESP32 Rickroll Portal v2.0");
  Serial.print("Wi-Fi: "); Serial.println(WIFI_SSID);
  Serial.print("Portal: http://"); Serial.println(apIP);
  Serial.print("Admin: http://"); Serial.print(apIP); Serial.println("/admin");

  server.on("/", HTTP_GET, sendPortal);
  server.on("/admin", HTTP_GET, sendAdmin);

  server.on("/image.jpg", HTTP_GET, []() {
    sendStoredFile("/image.jpg", "image/jpeg");
  });
  server.on("/rickroll.mp4", HTTP_GET, []() {
    sendStoredFile("/rickroll.mp4", "video/mp4");
  });

  server.on("/upload/image", HTTP_POST,
    finishImageUpload,
    []() { beginUpload("/image.jpg", "/image.tmp", "image", MAX_IMAGE_BYTES); }
  );

  server.on("/upload/video", HTTP_POST,
    finishVideoUpload,
    []() { beginUpload("/rickroll.mp4", "/video.tmp", "video", MAX_VIDEO_BYTES); }
  );

  // Common captive-network checks. They show the portal page rather than
  // collecting credentials or pretending to provide internet access.
  server.on("/generate_204", HTTP_GET, sendPortal);
  server.on("/hotspot-detect.html", HTTP_GET, sendPortal);
  server.on("/connecttest.txt", HTTP_GET, sendPortal);
  server.on("/ncsi.txt", HTTP_GET, sendPortal);

  server.onNotFound(sendPortal);
  server.begin();

  Serial.println("Web server ready.");
}

void loop() {
  dnsServer.processNextRequest();
  server.handleClient();
}
