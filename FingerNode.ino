#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <Adafruit_Fingerprint.h>

// ---------- WiFi ----------
const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// وب‌سرور
ESP8266WebServer server(80);

// سنسور روی UART سخت‌افزاری (Serial)
Adafruit_Fingerprint finger(&Serial);

// محدودهٔ ID برای پیمایش
const uint16_t MIN_ID = 1;
const uint16_t MAX_ID = 200;  // بسته به ظرفیت سنسورت تغییر بده

// وضعیت‌های سراسری برای UI
struct {
  bool wifiReady = false;
  bool apMode    = false;
  String ip      = "";
  bool sensorOK  = false;
  uint16_t templates = 0;
  uint16_t currentID = 0;  // برای مرجع‌ نگه‌داشتن انتخاب فعلی (سمت سرور)
} state;

// نگاشت خطا به پیام فارسی
String fpErrorToFarsi(uint8_t code) {
  switch (code) {
    case FINGERPRINT_OK:               return "عملیات موفق";
    case FINGERPRINT_NOFINGER:         return "انگشتی روی سنسور نیست";
    case FINGERPRINT_PACKETRECIEVEERR: return "خطای دریافت بسته (اتصال سریال/نویز)";
    case FINGERPRINT_IMAGEFAIL:        return "خواندن تصویر ناموفق";
    case FINGERPRINT_IMAGEMESS:        return "تصویر انگشت واضح نیست (کثیف/لرزش)";
    case FINGERPRINT_FEATUREFAIL:      return "استخراج ویژگی‌ها ناموفق";
    case FINGERPRINT_INVALIDIMAGE:     return "کیفیت تصویر کافی نیست";
    case FINGERPRINT_ENROLLMISMATCH:   return "دو اسکن با هم همخوانی ندارند";
    case FINGERPRINT_BADLOCATION:      return "محل ذخیره‌سازی نامعتبر";
    case FINGERPRINT_FLASHERR:         return "خطای حافظه داخلی سنسور";
    case FINGERPRINT_NOTFOUND:         return "هیچ تطابقی یافت نشد";
    default:                           return String("خطای ناشناخته کد ")+code;
  }
}

// ---------- صفحات ----------
String htmlPage = R"====(
<!doctype html>
<html lang="fa" dir="rtl">
<head>
<meta charset="utf-8">
<title>AS608 — رابط بدون تصویر</title>
<meta name="viewport" content="width=device-width,initial-scale=1">
<style>
  body{font-family:Tahoma,Arial;padding:18px;max-width:860px;margin:auto;background:#fafafa;color:#222}
  h3{margin:0 0 8px}
  .card{background:#fff;border:1px solid #eee;border-radius:14px;padding:14px;margin:10px 0;box-shadow:0 1px 4px rgba(0,0,0,.04)}
  label{display:inline-block;margin:.2rem 0}
  input[type=number]{width:110px;padding:8px;border-radius:8px;border:1px solid #ddd;margin-inline-start:6px}
  button{padding:10px 16px;border-radius:10px;border:1px solid #ddd;background:#f7f7f7;cursor:pointer}
  button:disabled{opacity:.5;cursor:not-allowed}
  #log{max-height:280px;overflow:auto;font-family:ui-monospace,Consolas,monospace;background:#0b1020;color:#e6e6e6;border-radius:10px;padding:10px}
  .logline{padding:2px 0;border-bottom:1px dashed rgba(255,255,255,.06)}
  .ok{color:#9ae6b4}.warn{color:#f6e05e}.err{color:#feb2b2}.muted{color:#a0aec0}
  .row{display:flex;gap:10px;align-items:center;flex-wrap:wrap}
  .pill{display:inline-block;background:#edf2f7;color:#2d3748;border-radius:999px;padding:2px 10px;margin-inline-start:6px}
  .chips{display:flex;flex-wrap:wrap;gap:6px;margin-top:8px}
  .chip{background:#eef;border:1px solid #dde;border-radius:999px;padding:2px 10px;font-size:12px}
  .arrow{font-size:18px;padding:8px 12px}
</style>
</head>
<body>
  <h3>ماژول اثرانگشت AS608 — حذف و مرور رکوردها</h3>

  <div class="card" id="statusCard">
    <div><strong>وضعیت شبکه:</strong>
      <span id="wifiStatus" class="pill">در حال اتصال…</span>
      <span id="ip" class="pill muted"></span>
      <span id="mode" class="pill muted"></span>
    </div>
    <div style="margin-top:6px;"><strong>وضعیت سنسور:</strong>
      <span id="sensor" class="pill">در حال بررسی…</span>
      <span id="tpl" class="pill muted"></span>
    </div>
  </div>

  <div class="card">
    <div class="row">
      <label>آیدی جدید:
        <input id="enrollId" type="number" min="1" max="1000" value="1">
      </label>
      <button id="btnEnroll" onclick="enroll()" disabled>ثبت اثر انگشت</button>
      <button id="btnIdentify" onclick="identify()" disabled>شناسایی</button>
    </div>
    <div class="chips" id="idChips"></div>
  </div>

  <div class="card" id="galleryCard">
    <div class="row">
      <strong>مرور رکوردها:</strong>
      <button class="arrow" onclick="prevID()">▶ قبلی</button>
      <span class="pill" id="currentID">ID: —</span>
      <button class="arrow" onclick="nextID()">بعدی ◀</button>
      <button id="btnDelete" onclick="deleteCurrent()" disabled>حذف این ID</button>
      <button onclick="refreshList()">به‌روزرسانی لیست</button>
    </div>
    <div class="muted" style="margin-top:8px">
      نکته: سنسور تصویر ذخیره نمی‌کند؛ این بخش فقط مرور/حذف IDهای ثبت‌شده است.
    </div>
  </div>

  <div class="card">
    <div style="display:flex;align-items:center;gap:8px;margin-bottom:8px;">
      <strong>لاگ:</strong>
      <button onclick="clearLog()">پاک کردن</button>
    </div>
    <div id="log"></div>
  </div>

<script>
const logEl = document.getElementById('log');
let ids = [];    // لیست ID های موجود
let cur = -1;    // اندیس انتخاب فعلی در آرایه ids

function addLine(text, cls=""){
  const div = document.createElement('div');
  div.className = 'logline '+cls;
  const t = new Date().toLocaleTimeString();
  div.innerText = t + ' — ' + text;
  logEl.prepend(div);
}
function clearLog(){ logEl.innerHTML = ""; }
function setPill(id, text, cls){
  const el = document.getElementById(id);
  el.textContent = text;
  el.className = "pill " + (cls||"");
}

async function refreshStatus(){
  try{
    const r = await fetch('/status');
    const s = await r.json();
    setPill('wifiStatus', s.wifiReady ? 'متصل' : 'نامتصل', s.wifiReady ? 'ok':'err');
    setPill('ip', s.ip || '', 'muted');
    setPill('mode', s.apMode ? 'AP: 192.168.4.1' : 'STA', 'muted');
    setPill('sensor', s.sensorOK ? 'سنسور آماده' : 'عدم شناسایی سنسور', s.sensorOK ? 'ok':'err');
    setPill('tpl', 'تعداد الگوها: ' + s.templates, 'muted');

    const ready = s.wifiReady && s.sensorOK;
    document.getElementById('btnEnroll').disabled   = !ready;
    document.getElementById('btnIdentify').disabled = !ready;
    return ready;
  } catch(e){
    addLine('خطا در دریافت وضعیت: '+e, 'err');
    return false;
  }
}

async function waitUntilReady(){
  for(let i=0;i<20;i++){
    const ok = await refreshStatus();
    if (ok) return;
    await new Promise(r=>setTimeout(r,800));
  }
  addLine('آماده نشد. اتصالات را بررسی کنید.', 'err');
}

async function enroll(){
  const id = document.getElementById('enrollId').value;
  addLine(`شروع ثبت برای ID=${id} ... لطفاً دوبار انگشت را روی سنسور قرار دهید.`, 'muted');
  const resp = await fetch('/enroll?id=' + encodeURIComponent(id));
  const j = await resp.json();
  if (j.success){ addLine(`ثبت موفق برای ID=${id}`, 'ok'); }
  else { addLine(`خطا در ثبت: ${j.message}`, 'err'); }
  await refreshStatus();
  await refreshList();
}

async function identify(){
  addLine('شروع شناسایی... لطفاً انگشت را روی سنسور قرار دهید.', 'muted');
  const resp = await fetch('/identify');
  const j = await resp.json();
  if (j.success){
    addLine(`تطابق: ID=${j.id} | اطمینان=${j.confidence}`, 'ok');
    const idx = ids.indexOf(j.id);
    if (idx >= 0){ cur = idx; updateCurrent(); }
  } else { addLine(`شناسایی ناموفق: ${j.message}`, 'warn'); }
}

function renderChips(){
  const wrap = document.getElementById('idChips');
  wrap.innerHTML = '';
  ids.forEach((id,i)=>{
    const d = document.createElement('div');
    d.className='chip';
    d.textContent='ID '+id;
    d.onclick=()=>{ cur=i; updateCurrent(); };
    wrap.appendChild(d);
  });
}

function updateCurrent(){
  const el = document.getElementById('currentID');
  if (cur<0 || cur>=ids.length){ el.textContent='ID: —'; document.getElementById('btnDelete').disabled=true; return; }
  el.textContent = 'ID: '+ids[cur];
  document.getElementById('btnDelete').disabled=false;
}

async function refreshList(){
  try{
    const r = await fetch('/tpl/list');
    const j = await r.json();
    ids = j.ids || [];
    renderChips();
    if (ids.length>0 && (cur<0 || cur>=ids.length)) { cur=0; }
    updateCurrent();
    addLine('لیست رکوردها به‌روزرسانی شد ('+ids.length+' عدد).','muted');
  }catch(e){ addLine('خطا در دریافت لیست: '+e,'err'); }
}

function prevID(){ if (ids.length===0) return; cur = (cur-1+ids.length)%ids.length; updateCurrent(); }
function nextID(){ if (ids.length===0) return; cur = (cur+1)%ids.length; updateCurrent(); }

async function deleteCurrent(){
  if (cur<0 || cur>=ids.length) return;
  const id = ids[cur];
  if (!confirm('حذف ID '+id+'؟')) return;
  const r = await fetch('/tpl/delete?id='+id);
  const j = await r.json();
  if (j.success){
    addLine('حذف شد: ID='+id,'ok');
    await refreshStatus();
    await refreshList();
  } else {
    addLine('خطا در حذف: '+j.message,'err');
  }
}

waitUntilReady();
refreshList();
</script>
</body>
</html>
)====";

// ---------- پاسخ JSON کوتاه ----------
void sendJSON(const String &s){
  server.sendHeader("Cache-Control","no-cache, no-store, must-revalidate");
  server.sendHeader("Pragma","no-cache");
  server.sendHeader("Expires","-1");
  server.send(200,"application/json",s);
}

// ---------- راه‌اندازی سنسور ----------
void setupFingerprint() {
  Serial.begin(57600);        // اگر جواب نداد 19200 را تست کنید
  Serial.setTimeout(2000);
  Serial1.begin(115200);      // دیباگ

  Serial1.println("\n[BOOT] Init fingerprint (HW UART)");
  finger.begin(57600);
  delay(500);

  if (finger.verifyPassword()) {
    state.sensorOK = true;
    Serial1.println("[FP] Verified.");
  } else {
    state.sensorOK = false;
    Serial1.println("[FP] Not detected / wrong password.");
  }

  finger.getTemplateCount();
  state.templates = finger.templateCount;
  Serial1.printf("[FP] Templates: %u\n", state.templates);
}

// ---------- Enroll ----------
bool enrollFingerprint(uint16_t id, String &message) {
  if (id == 0) { message = "شناسه باید بزرگتر از صفر باشد"; return false; }

  uint8_t p;
  // تصویر اول
  while (true) {
    p = finger.getImage();
    if (p == FINGERPRINT_OK) break;
    if (p == FINGERPRINT_NOFINGER) { delay(150); continue; }
    message = "خواندن تصویر اول: " + fpErrorToFarsi(p); return false;
  }
  p = finger.image2Tz(1);
  if (p != FINGERPRINT_OK) { message = "استخراج ویژگی از تصویر اول: " + fpErrorToFarsi(p); return false; }

  // تصویر دوم
  delay(700);
  while (finger.getImage() == FINGERPRINT_OK) { delay(100); } // برداشتن انگشت
  while (true) {
    p = finger.getImage();
    if (p == FINGERPRINT_OK) break;
    if (p == FINGERPRINT_NOFINGER) { delay(150); continue; }
    message = "خواندن تصویر دوم: " + fpErrorToFarsi(p); return false;
  }
  p = finger.image2Tz(2);
  if (p != FINGERPRINT_OK) { message = "استخراج ویژگی از تصویر دوم: " + fpErrorToFarsi(p); return false; }

  p = finger.createModel();
  if (p != FINGERPRINT_OK) { message = "همخوانی دو اسکن: " + fpErrorToFarsi(p); return false; }

  p = finger.storeModel(id);
  if (p != FINGERPRINT_OK) { message = "ذخیره‌سازی الگو: " + fpErrorToFarsi(p); return false; }

  finger.getTemplateCount();
  state.templates = finger.templateCount;

  message = "ثبت با موفقیت انجام شد";
  return true;
}

// ---------- Identify ----------
bool identifyFingerprint(uint16_t &foundID, uint16_t &confidence, String &message) {
  foundID = 0; confidence = 0;
  uint8_t p;

  while (true) {
    p = finger.getImage();
    if (p == FINGERPRINT_OK) break;
    if (p == FINGERPRINT_NOFINGER) { delay(150); continue; }
    message = "گرفتن تصویر: " + fpErrorToFarsi(p); return false;
  }
  p = finger.image2Tz();
  if (p != FINGERPRINT_OK) { message = "استخراج ویژگی: " + fpErrorToFarsi(p); return false; }

  p = finger.fingerFastSearch();
  if (p == FINGERPRINT_OK) {
    foundID   = finger.fingerID;
    confidence = finger.confidence;
    message   = "تطابق یافت شد";
    return true;
  }
  if (p == FINGERPRINT_NOTFOUND) { message = "هیچ تطابقی یافت نشد"; return false; }
  message = "جستجو: " + fpErrorToFarsi(p);
  return false;
}

// ---------- Utility: لیست گرفتن ----------
void handleTplList(){
  String out = "[";
  bool first = true;
  for (uint16_t id=MIN_ID; id<=MAX_ID; ++id){
    if (finger.loadModel(id) == FINGERPRINT_OK){
      if (!first) out += ",";
      out += String(id);
      first = false;
    }
  }
  out += "]";
  String j = String("{\"ids\":") + out + "}";
  sendJSON(j);
}

void handleTplDelete(){
  if (!server.hasArg("id")) { sendJSON("{\"success\":false,\"message\":\"id ارسال نشده\"}"); return; }
  uint16_t id = server.arg("id").toInt();
  uint8_t p = finger.deleteModel(id);
  if (p == FINGERPRINT_OK){
    finger.getTemplateCount(); state.templates = finger.templateCount;
    if (state.currentID == id) state.currentID = 0;
    String j = String("{\"success\":true,\"message\":\"حذف شد\",\"id\":")+id+"}";
    sendJSON(j);
  } else {
    String j = String("{\"success\":false,\"message\":\"حذف ناموفق: ")+fpErrorToFarsi(p)+"\"}";
    sendJSON(j);
  }
}

// ---------- APIهای اصلی ----------
void handleRoot(){ server.send(200,"text/html",htmlPage); }

void handleStatus(){
  String j = String("{") +
    "\"wifiReady\":" + String(state.wifiReady ? "true":"false") + "," +
    "\"apMode\":"    + String(state.apMode    ? "true":"false") + "," +
    "\"ip\":\""      + state.ip + "\"," +
    "\"sensorOK\":"  + String(state.sensorOK ? "true":"false") + "," +
    "\"templates\":" + state.templates +
  "}";
  sendJSON(j);
}

void handleEnroll(){
  if (!server.hasArg("id")) { sendJSON("{\"success\":false,\"message\":\"شناسه (id) ارسال نشده\"}"); return; }
  uint16_t id = server.arg("id").toInt();
  String msg; bool ok = enrollFingerprint(id, msg);
  String json = String("{\"success\":") + (ok?"true":"false") + ",\"message\":\"" + msg + "\"}";
  sendJSON(json);
}

void handleIdentify(){
  uint16_t id, conf; String msg; bool ok = identifyFingerprint(id, conf, msg);
  if (ok){
    state.currentID = id;
    String json = String("{\"success\":true,\"id\":") + id + ",\"confidence\":" + conf + ",\"message\":\"" + msg + "\"}";
    sendJSON(json);
  } else {
    String json = String("{\"success\":false,\"message\":\"") + msg + "\"}";
    sendJSON(json);
  }
}

void handleNotFound(){ server.send(404,"text/plain","Not found"); }

// ---------- WiFi Helper ----------
void setupWiFi(){
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  Serial1.print("[WiFi] Connecting");
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 20000) {
    delay(500);
    Serial1.print(".");
  }
  if (WiFi.status() == WL_CONNECTED) {
    state.wifiReady = true;
    state.apMode    = false;
    state.ip        = WiFi.localIP().toString();
    Serial1.print("\n[WiFi] Connected: "); Serial1.println(state.ip);
  } else {
    Serial1.println("\n[WiFi] STA failed. Starting AP...");
    WiFi.mode(WIFI_AP);
    WiFi.softAP("FP-NodeMCU", "ChangeMe_1234");
    state.wifiReady = true;     // از دید وب‌سرور، آماده‌ایم
    state.apMode    = true;
    state.ip        = "192.168.4.1";
    Serial1.println("[WiFi] AP SSID: FP-NodeMCU | IP: 192.168.4.1");
  }
}

// ---------- setup / loop ----------
void setup(){
  // 1) سنسور
  setupFingerprint();

  // 2) WiFi
  setupWiFi();

  // 3) وب‌سرور
  server.on("/",           HTTP_GET, handleRoot);
  server.on("/status",     HTTP_GET, handleStatus);
  server.on("/enroll",     HTTP_GET, handleEnroll);
  server.on("/identify",   HTTP_GET, handleIdentify);

  // فقط مدیریت الگوها (بدون تصویر)
  server.on("/tpl/list",   HTTP_GET, handleTplList);
  server.on("/tpl/delete", HTTP_GET, handleTplDelete);

  server.onNotFound(handleNotFound);
  server.begin();
  Serial1.println("[HTTP] Server started");
}

void loop(){ server.handleClient(); }
