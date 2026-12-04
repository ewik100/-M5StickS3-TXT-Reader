#include "web.h"
#include "config.h"
#include "storage.h"
#include "reader.h"
#include "ui.h"
#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>

static WebServer server(AppConfig::WEB_PORT);
static File uploadFile;
static String uploadPath;
static String uploadTempPath;
static size_t uploadBytes = 0;
static bool uploadFailed = false;
static bool uploadRequestFailed = false;
static bool uploadRequestActive = false;
static String pendingBookPath;

static const char INDEX_HTML[] PROGMEM = R"HTML(
<!doctype html><html lang="ru"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover"><meta name="theme-color" content="#091321"><title>M5 TXT Reader</title><style>
:root{color-scheme:dark;--bg:#081321;--panel:#111f32;--panel2:#172941;--line:#29415d;--text:#f2f6ff;--muted:#91a5bd;--mint:#68e0c2;--blue:#77a9ff;--amber:#ffc978;--red:#ff7f8e}*{box-sizing:border-box}body{margin:0;background:radial-gradient(1000px 550px at 90% -10%,#24436a 0%,transparent 55%),var(--bg);color:var(--text);font:15px/1.45 system-ui,-apple-system,Segoe UI,Roboto,sans-serif;min-height:100vh}.wrap{max-width:760px;margin:auto;padding:20px 16px 40px}.top{display:flex;align-items:center;justify-content:space-between;gap:12px;margin:6px 0 20px}.brand{display:flex;align-items:center;gap:12px}.logo{width:42px;height:42px;border-radius:14px;background:linear-gradient(145deg,#6ae2c1,#6fa3ff);display:grid;place-items:center;color:#071321;font-weight:900;font-size:19px;box-shadow:0 10px 32px #4bdcbb22}.brand h1{font-size:19px;margin:0;letter-spacing:.2px}.sub{color:var(--muted);font-size:12px}.status{border:1px solid var(--line);border-radius:999px;padding:7px 10px;color:var(--mint);font-size:12px;white-space:nowrap}.card{background:linear-gradient(160deg,#14253a,#101c2d);border:1px solid var(--line);border-radius:20px;padding:18px;margin:14px 0;box-shadow:0 14px 35px #0002}.card h2{font-size:16px;margin:0 0 6px}.muted{color:var(--muted)}.drop{border:1.5px dashed #46617f;border-radius:16px;padding:22px 14px;text-align:center;background:#0b1727;margin-top:14px}.drop strong{display:block;font-size:14px}.drop p{margin:5px 0 13px;color:var(--muted);font-size:12px}.btn{border:0;border-radius:12px;background:linear-gradient(120deg,#65dec0,#79aaff);padding:11px 15px;color:#071321;font-weight:750;font-size:13px;cursor:pointer}.btn:disabled{opacity:.55;cursor:default}.btn.secondary{background:#203550;color:var(--text);border:1px solid #36506e}.btn.danger{background:#3a2330;color:#ffabb4;border:1px solid #70404b}.row{display:flex;align-items:center;gap:9px;flex-wrap:wrap}.bar{height:7px;background:#23364e;border-radius:99px;overflow:hidden;margin-top:12px}.bar>i{display:block;height:100%;width:0;background:linear-gradient(90deg,var(--mint),var(--blue));transition:width .2s}.book{display:flex;align-items:center;gap:12px;padding:12px 0;border-bottom:1px solid #263a52}.book:last-child{border:0}.cover{width:40px;height:48px;flex:none;border-radius:9px;background:linear-gradient(145deg,#274d6a,#23324d);display:grid;place-items:center;color:var(--mint);font-size:19px}.info{min-width:0;flex:1}.title{font-weight:650;overflow-wrap:anywhere}.size{font-size:12px;color:var(--muted);margin-top:3px}.actions{display:flex;gap:6px}.actions button{padding:8px 10px;font-size:12px}.empty{text-align:center;padding:24px 8px;color:var(--muted)}.footer{margin-top:18px;color:#71859f;font-size:12px;text-align:center}.hint{font-size:12px;color:var(--muted);margin-top:11px}.toast{position:fixed;left:50%;bottom:18px;transform:translate(-50%,20px);opacity:0;transition:.25s;background:#203550;border:1px solid #426080;border-radius:12px;padding:10px 14px;max-width:90vw;box-shadow:0 10px 30px #0005;font-size:13px}.toast.show{opacity:1;transform:translate(-50%,0)}input[type=file]{display:none}@media(max-width:480px){.wrap{padding:15px 12px 30px}.card{padding:15px}.book{gap:9px}.actions button{padding:7px 8px}}
</style></head><body><main class="wrap"><header class="top"><div class="brand"><div class="logo">TXT</div><div><h1>M5 TXT Reader</h1><div class="sub">Библиотека устройства StickS3</div></div></div><div class="status" id="status">● Подключено</div></header>
<section class="card"><div class="row" style="justify-content:space-between"><div><h2>Добавить книги</h2><div class="muted" style="font-size:12px">Текстовые файлы UTF-8 · .txt</div></div><span class="muted" id="storage">Flash</span></div><div class="row" style="margin-top:12px"><label class="muted" for="target">Сохранять в:</label><select id="target" style="background:#0b1727;color:var(--text);border:1px solid var(--line);border-radius:10px;padding:8px"><option value="flash">Внутренняя память</option><option value="sd" disabled>microSD</option></select></div><div class="drop"><strong>Перетащите TXT сюда</strong><p>или выберите один или несколько файлов на телефоне</p><label class="btn" for="files">Выбрать файлы</label><input id="files" type="file" accept=".txt,text/plain" multiple></div><div class="bar" id="progress"><i id="progressFill"></i></div><div class="hint" id="uploadText">TXT до 1 МБ на файл · место сохранения выбирается выше.</div></section>
<section class="card"><div class="row" style="justify-content:space-between;margin-bottom:8px"><div><h2>Моя библиотека</h2><div class="muted" style="font-size:12px" id="count">Загрузка списка…</div></div><button class="btn secondary" id="refresh">Обновить</button></div><div id="books"></div></section>
<div class="footer">M5StickS3 TXT Reader v1.3.0 · Откройте книгу кнопкой на устройстве</div></main><div class="toast" id="toast"></div>
<script>
const $=s=>document.querySelector(s);let toastTimer;function toast(t){const e=$('#toast');e.textContent=t;e.classList.add('show');clearTimeout(toastTimer);toastTimer=setTimeout(()=>e.classList.remove('show'),2600)}function esc(s){return String(s).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]))}function fmt(n){if(n<1024)return n+' Б';if(n<1048576)return (n/1024).toFixed(1)+' КБ';return (n/1048576).toFixed(2)+' МБ'}
async function refresh(){try{const r=await fetch('/api/books');if(!r.ok)throw 0;const data=await r.json();$('#count').textContent=data.books.length+' книг';$('#storage').textContent=data.storage;const root=$('#books');root.innerHTML='';if(!data.books.length){root.innerHTML='<div class="empty">Пока нет книг.<br>Добавьте TXT-файл выше.</div>';return}for(const b of data.books){const row=document.createElement('div');row.className='book';row.innerHTML='<div class="cover">▤</div><div class="info"><div class="title"></div><div class="size"></div></div><div class="actions"><button class="btn secondary open">Открыть</button><button class="btn danger delete">×</button></div>';row.querySelector('.title').textContent=b.title;row.querySelector('.size').textContent=fmt(b.size)+' · '+(b.source||'Flash');row.querySelector('.open').onclick=()=>openBook(b.path);row.querySelector('.delete').onclick=()=>deleteBook(b.path,b.title);root.appendChild(row)}}catch(e){$('#count').textContent='Нет связи с устройством';toast('Не удалось получить список книг')}}
async function openBook(path){try{const r=await fetch('/api/open?path='+encodeURIComponent(path),{method:'POST'});const d=await r.json();toast(d.ok?'Книга выбрана на устройстве':'Не удалось открыть книгу')}catch(e){toast('Ошибка связи')}}
async function deleteBook(path,title){if(!confirm('Удалить «'+title+'» с устройства?'))return;try{const r=await fetch('/api/delete?path='+encodeURIComponent(path),{method:'POST'});const d=await r.json();toast(d.ok?'Книга удалена':'Не удалось удалить книгу');refresh()}catch(e){toast('Ошибка связи')}}
function upload(files){
  const selected=Array.from(files||[]);
  const accepted=selected.filter(f=>/\.txt$/i.test(f.name)&&f.size<=1048576);
  const rejected=selected.length-accepted.length;
  if(!accepted.length){toast(rejected?'Нужны TXT-файлы до 1 МБ':'Выберите TXT-файл');return}
  const fd=new FormData();
  accepted.forEach(f=>fd.append('files',f,f.name));
  const xhr=new XMLHttpRequest();
  xhr.open('POST','/api/upload?target='+encodeURIComponent($('#target').value));
  xhr.upload.onprogress=e=>{
    if(e.lengthComputable){
      const p=Math.round(e.loaded/e.total*100);
      $('#progressFill').style.width=p+'%';
      $('#uploadText').textContent='Загрузка: '+p+'%';
    }
  };
  xhr.onload=()=>{
    try{
      const d=JSON.parse(xhr.responseText);
      const message=d.ok?'Загружено файлов: '+accepted.length:(d.error||'Ошибка загрузки');
      toast(rejected?message+' · пропущено: '+rejected:message);
    }catch(e){toast('Устройство вернуло непонятный ответ')}
    $('#progressFill').style.width='0%';
    $('#uploadText').textContent='TXT до 1 МБ на файл · сохраняются во внутреннюю память устройства.';
    $('#files').value='';
    refresh();
  };
  xhr.onerror=()=>{
    toast('Ошибка связи при загрузке');
    $('#progressFill').style.width='0%';
    $('#uploadText').textContent='Проверьте подключение к Wi-Fi StickS3-Reader.';
  };
  xhr.send(fd);
}
$('#files').addEventListener('change',e=>upload(e.target.files));$('#refresh').onclick=refresh;$('#target').addEventListener('change',()=>{$('#uploadText').textContent='TXT до 1 МБ на файл · выбранное хранилище: '+($('#target').value==='sd'?'microSD':'внутренняя память')+'.'});const drop=$('.drop');drop.addEventListener('dragover',e=>{e.preventDefault();drop.style.borderColor='var(--mint)'});drop.addEventListener('dragleave',()=>drop.style.borderColor='');drop.addEventListener('drop',e=>{e.preventDefault();drop.style.borderColor='';upload(e.dataTransfer.files)});async function status(){try{const d=await(await fetch('/api/status')).json();$('#status').textContent='● '+d.clients+' подключ.';$('#storage').textContent=d.storage;$('#target').querySelector('option[value=sd]').disabled=!d.sd}catch(e){$('#status').textContent='● Нет связи'}}refresh();status();setInterval(status,5000);
</script></body></html>
)HTML";

static bool isTxtName(String name) {
    name.toLowerCase();
    return name.endsWith(".txt");
}

static String jsonEscape(const String& input) {
    String out;
    out.reserve(input.length() + 8);
    for (size_t i = 0; i < input.length(); ++i) {
        char c = input[i];
        if (c == '"' || c == '\\') { out += '\\'; out += c; }
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else if (static_cast<uint8_t>(c) < 0x20) out += ' ';
        else out += c;
    }
    return out;
}

static String pathFromRequest() {
    String path = server.arg("path");
    if ((path.startsWith(String(AppConfig::BOOKS_DIR) + "/") ||
         path.startsWith("/sd/")) &&
        path.indexOf("..") < 0 && path.indexOf('\\') < 0 &&
        isTxtName(path)) return path;
    String name = server.arg("name");
    if (name.isEmpty()) return "";
    return Storage.safeBookPath(name);
}

static void sendJson(bool ok, const String& error = "") {
    String body = String("{\"ok\":") + (ok ? "true" : "false");
    if (!error.isEmpty()) body += ",\"error\":\"" + jsonEscape(error) + "\"";
    body += "}";
    server.send(ok ? 200 : 400, "application/json; charset=utf-8", body);
}

static void handleUploadStream() {
    HTTPUpload& upload = server.upload();
    if (upload.status == UPLOAD_FILE_START) {
        if (!uploadRequestActive) {
            uploadRequestFailed = false;
            uploadRequestActive = true;
        }
        uploadBytes = 0;
        uploadFailed = false;
        if (!isTxtName(upload.filename)) {
            uploadFailed = true;
            uploadRequestFailed = true;
            uploadPath = "";
            uploadTempPath = "";
            return;
        }
        uploadPath = Storage.safeBookPath(upload.filename, server.arg("target") == "sd");
        if (uploadPath.isEmpty()) { uploadFailed = true; uploadRequestFailed = true; return; }
        uploadTempPath = uploadPath + ".upload";
        fs::FS* targetFs = Storage.fsForPath(uploadTempPath);
        if (!targetFs) { uploadFailed = true; uploadRequestFailed = true; return; }
        if (Storage.exists(uploadTempPath)) targetFs->remove(Storage.physicalPath(uploadTempPath));
        uploadFile = targetFs->open(Storage.physicalPath(uploadTempPath), FILE_WRITE);
        if (!uploadFile) {
            uploadFailed = true;
            uploadRequestFailed = true;
        }
    } else if (upload.status == UPLOAD_FILE_WRITE) {
        uploadBytes += upload.currentSize;
        if (uploadBytes > AppConfig::MAX_BOOK_BYTES) {
            uploadFailed = true;
            uploadRequestFailed = true;
            if (uploadFile) uploadFile.close();
            if (!uploadTempPath.isEmpty() && Storage.exists(uploadTempPath)) { fs::FS* fs = Storage.fsForPath(uploadTempPath); if (fs) fs->remove(Storage.physicalPath(uploadTempPath)); }
            return;
        }
        if (!uploadFailed && uploadFile) {
            size_t written = uploadFile.write(upload.buf, upload.currentSize);
            if (written != upload.currentSize) {
                uploadFailed = true;
                uploadRequestFailed = true;
            }
        }
    } else if (upload.status == UPLOAD_FILE_END) {
        if (uploadFile) uploadFile.close();
        if (uploadFailed || uploadPath.isEmpty() || uploadTempPath.isEmpty()) {
            if (!uploadTempPath.isEmpty() && Storage.exists(uploadTempPath)) { fs::FS* fs = Storage.fsForPath(uploadTempPath); if (fs) fs->remove(Storage.physicalPath(uploadTempPath)); }
        } else {
            // Keep the old book intact until the incoming file has been fully written.
            String backupPath = uploadPath + ".bak";
            fs::FS* targetFs = Storage.fsForPath(uploadPath);
            const String finalPhysical = Storage.physicalPath(uploadPath);
            const String tempPhysical = Storage.physicalPath(uploadTempPath);
            const String backupPhysical = Storage.physicalPath(backupPath);
            const bool hadOriginal = Storage.exists(uploadPath);
            if (Storage.exists(backupPath)) targetFs->remove(backupPhysical);
            bool backedUp = !hadOriginal || targetFs->rename(finalPhysical, backupPhysical);
            bool installed = backedUp && targetFs->rename(tempPhysical, finalPhysical);
            if (!installed) {
                if (Storage.exists(uploadTempPath)) targetFs->remove(tempPhysical);
                if (backedUp && hadOriginal && Storage.exists(backupPath))
                    targetFs->rename(backupPhysical, finalPhysical);
                uploadFailed = true;
                uploadRequestFailed = true;
            } else if (hadOriginal && Storage.exists(backupPath)) {
                targetFs->remove(backupPhysical);
            }
        }
        uploadPath = "";
        uploadTempPath = "";
    } else if (upload.status == UPLOAD_FILE_ABORTED) {
        if (uploadFile) uploadFile.close();
        if (!uploadTempPath.isEmpty() && Storage.exists(uploadTempPath)) { fs::FS* fs = Storage.fsForPath(uploadTempPath); if (fs) fs->remove(Storage.physicalPath(uploadTempPath)); }
        uploadPath = "";
        uploadTempPath = "";
        uploadFailed = true;
        uploadRequestFailed = true;
    }
}

void startWiFiAndWeb() {
    WiFi.mode(WIFI_AP);
    WiFi.setSleep(false);
    IPAddress ip(192, 168, 4, 1);
    IPAddress gateway(192, 168, 4, 1);
    IPAddress subnet(255, 255, 255, 0);
    WiFi.softAPConfig(ip, gateway, subnet);
    WiFi.softAP(AppConfig::WIFI_SSID, AppConfig::WIFI_PASSWORD,
                AppConfig::WIFI_CHANNEL, false, AppConfig::WIFI_MAX_CLIENTS);

    server.on("/", HTTP_GET, []() {
        server.send_P(200, "text/html; charset=utf-8", INDEX_HTML);
    });
    server.on("/api/status", HTTP_GET, []() {
        String body = String(R"({"storage":")") + jsonEscape(Storage.storageName()) +
                      R"(","sd":)" + String(Storage.externalMounted() ? "true" : "false") +
                      R"(,"clients":)" + String(WiFi.softAPgetStationNum()) + "}";
        server.send(200, "application/json; charset=utf-8", body);
    });
    server.on("/api/books", HTTP_GET, []() {
        std::vector<BookInfo> books = Storage.listBooks();
        String body = String(R"({"storage":")") + jsonEscape(Storage.storageName()) + R"(","books":[)";
        for (size_t i = 0; i < books.size(); ++i) {
            if (i) body += ',';
            body += String(R"({"path":")") + jsonEscape(books[i].path) +
                    R"(","title":")" + jsonEscape(books[i].title) +
                    R"(","source":")" + String(books[i].path.startsWith("/sd/") ? "microSD" : "Flash") +
                    R"(","size":)" + String(static_cast<uint32_t>(books[i].size)) + "}";
        }
        body += "]}";
        server.send(200, "application/json; charset=utf-8", body);
    });
    server.on("/api/open", HTTP_POST, []() {
        String path = pathFromRequest();
        if (path.isEmpty() || !Storage.exists(path)) { sendJson(false, "Файл не найден"); return; }
        pendingBookPath = path;
        sendJson(true);
    });
    server.on("/api/delete", HTTP_POST, []() {
        String path = pathFromRequest();
        if (path.isEmpty()) { sendJson(false, "Некорректный путь"); return; }
        const bool wasOpen = path == Reader.currentPath();
        const bool ok = Storage.removeBook(path);
        if (ok) { refreshBookList(); if (!isReaderScreen()) drawLibraryScreen(); }
        if (ok && wasOpen) {
            Reader.close();
            Storage.saveLastBook("", 0);
            returnToLibrary();
        }
        sendJson(ok, ok ? "" : "Не удалось удалить файл");
    });
    server.on("/api/upload", HTTP_POST, []() {
        const bool failed = uploadRequestFailed;
        if (!failed) { refreshBookList(); if (!isReaderScreen()) drawLibraryScreen(); }
        uploadRequestActive = false;
        uploadRequestFailed = false;
        uploadFailed = false;
        sendJson(!failed, failed ? "Один или несколько файлов не загружены: проверьте формат, размер и свободную память" : "");
    }, handleUploadStream);
    server.onNotFound([]() {
        server.send(404, "text/plain; charset=utf-8", "Not found. Open http://192.168.4.1/");
    });
    server.begin();
    Serial.printf("Reader AP: %s / %s\n", AppConfig::WIFI_SSID, AppConfig::WIFI_PASSWORD);
    Serial.println("Web interface: http://192.168.4.1/");
}

void handleWebServer() { server.handleClient(); }

bool takePendingBook(String& path) {
    if (pendingBookPath.isEmpty()) return false;
    path = pendingBookPath;
    pendingBookPath = "";
    return true;
}

uint8_t connectedClients() { return static_cast<uint8_t>(WiFi.softAPgetStationNum()); }
