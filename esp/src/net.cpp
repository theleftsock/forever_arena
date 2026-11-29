#include "net.h"
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266mDNS.h>
#include <DNSServer.h>
#include <Updater.h>
#include <LittleFS.h>
#include "app.h"
#include "config.h"
#include "display.h"
#include "game.h"
#include "images.h"

static ESP8266WebServer server(80);
static DNSServer dns;
static bool apMode = false;
static char apName[32];
static char address[64];
static uint32_t lastConnectedMs = 0;
static bool updateOk = false;
static String updateError;
static File uploadFile;
static String uploadError;

// ---------------------------------------------------------------- pages
static const char PAGE_HEAD[] PROGMEM = R"HTML(<!doctype html><html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>Forever Arena</title><style>
body{margin:0;padding:16px;font:14px/1.4 system-ui,sans-serif;color:#111;background:#fff}
a{color:#1f6fe0}nav a{margin-right:12px}h1{font-size:20px;margin:0 0 8px}h2{font-size:15px;margin:12px 0 4px}
button,input[type=submit]{padding:4px 10px;margin:0 4px 4px 0;cursor:pointer}button.on{background:#111;color:#fff}
.grid{display:grid;gap:16px;grid-template-columns:repeat(auto-fit,minmax(260px,1fr));align-items:start}
.unit{border-left:4px solid;padding:2px 8px;margin-bottom:6px}.sub{color:#555;font-size:11px}
.stats{font:11px monospace}ol{margin:0;padding-left:22px}li{margin-bottom:4px}.champ{color:#b8860b;font-weight:bold}
#log{font:12px monospace;border:1px solid #ddd;padding:6px;max-height:200px;overflow-y:auto}
canvas{border:1px solid #ddd;width:100%;max-width:360px;aspect-ratio:1}
label{display:block;margin:8px 0 2px}input[type=text],input[type=password],select{width:100%;max-width:320px;padding:4px}
</style></head><body><nav><a href="/">Arena</a><a href="/images">Images</a><a href="/wifi">Wi-Fi</a><a href="/update">Firmware update</a></nav>
)HTML";

static const char PAGE_INDEX[] PROGMEM = R"HTML(
<h1>Forever Arena</h1>
<div class="grid">
<div><canvas id="c" width="240" height="240"></canvas>
<div><button id="pause">Pause</button><button data-s="1" class="sp">1x</button><button data-s="2" class="sp">2x</button>
<button data-s="4" class="sp">4x</button><button data-s="8" class="sp on">8x</button><button id="new">New Teams</button></div>
<div class="sub" id="ver"></div></div>
<div><div id="teams"></div><div id="log"></div></div>
<div><h2>Leaderboard</h2><ol id="leaders"></ol><button id="clear">Clear Boards</button></div>
<div><h2>Loser Board</h2><ol id="losers"></ol></div>
</div>
<script>
const SIDE=['#2a9d4b','#c0392b'],G='WTAMHDNGS',LBL=['Warrior','Tank','Archer','Mage','Healer','Dragon','Minotaur','Golem','Slime'];
const $=id=>document.getElementById(id),esc=s=>String(s).replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));
const cmd=q=>fetch('/api/cmd?'+q).then(poll);
$('pause').onclick=()=>cmd('c=pause');$('new').onclick=()=>cmd('c=new');
$('clear').onclick=()=>confirm('Clear both boards?')&&cmd('c=clear');
document.querySelectorAll('.sp').forEach(b=>b.onclick=()=>cmd('c=speed&v='+b.dataset.s));
function draw(s){const c=$('c').getContext('2d'),k=110/296;c.fillStyle='#fff';c.fillRect(0,0,240,240);
c.beginPath();c.arc(120,120,110,0,7);c.lineWidth=2;c.stroke();c.textAlign='center';c.textBaseline='middle';
for(const u of s.units){const x=120+(u.x-320)*k,y=120+(u.y-320)*k;
if(u.hp<=0){c.fillStyle='#999';c.font='12px sans-serif';c.fillText('x',x,y);continue}
const r=u.cls>4?13:7,w=r*2+2;c.fillStyle=SIDE[u.side];c.beginPath();c.arc(x,y,r,0,7);c.fill();c.fillStyle='#fff';c.font='bold '+(u.cls>4?14:9)+'px sans-serif';c.fillText(G[u.cls],x,y+1);
c.fillStyle='#ddd';c.fillRect(x-w/2,y-r-5,w,2);c.fillStyle='#2ecc71';c.fillRect(x-w/2,y-r-5,w*u.hp/u.max,2)}
c.fillStyle='#111';c.font='11px sans-serif';c.textAlign='left';c.fillText('R'+s.round+' '+s.t.toFixed(0)+'s',4,10);
if(s.winner>=0){c.textAlign='center';c.font='bold 16px sans-serif';c.fillStyle=SIDE[s.winner];c.fillText(s.teams[s.winner].name+' win!',120,120)}}
function poll(){return fetch('/api/state').then(r=>r.json()).then(s=>{draw(s);
$('ver').innerHTML='Firmware '+s.v+(s.ap?' — hotspot mode (<a href="/wifi">join a Wi-Fi network</a> is optional)':'')+(s.safe?' — SAFE MODE (game stopped after repeated resets)':'')+
(s.showing?` — screen is showing <b>${esc(s.showing)}</b>, arena paused <button onclick="fetch('/api/show?f=').then(poll)">Show arena</button>`:'');
$('pause').textContent=s.paused?'Resume':'Pause';document.querySelectorAll('.sp').forEach(b=>b.classList.toggle('on',+b.dataset.s===s.speed));
$('teams').innerHTML=s.teams.map((t,i)=>`<h2 style="color:${SIDE[i]}">${i?'Challenger':'Champion'}: ${esc(t.name)} — ${t.wins}W</h2>`+
t.m.map(m=>`<div class="unit" style="border-color:${SIDE[i]}"><b>${esc(m.name)}</b> — ${LBL[m.cls]}<div class="sub">${m.items.map(esc).join(' · ')||'monster: no items'}<br>points: SPD ${m.a[0]} PHY ${m.a[1]} MAG ${m.a[2]} ACC ${m.a[3]}</div>
<div class="stats">HP ${m.s.hp} ARM ${m.s.armor} RES ${m.s.res} SPD ${m.s.speed}<br>PHY ${m.s.phys} MAG ${m.s.mag} HIT ${m.s.hit}% RNG ${m.s.range} CD ${m.s.cd}s</div></div>`).join('')).join('');
$('leaders').innerHTML=s.leaders.map(e=>`<li class="${e.champ?'champ':''}">${esc(e.name)} — ${e.wins}W${e.champ?' ★':''}<div class="sub">${esc(e.roster)}</div></li>`).join('')||'<li class="sub">No winners yet</li>';
$('losers').innerHTML=s.losers.map(e=>`<li>${esc(e.name)} — ${e.wins}W, lost to ${esc(e.by)} (R${e.round})<div class="sub">${esc(e.roster)}</div></li>`).join('')||'<li class="sub">No losers yet</li>';
$('log').innerHTML=s.log.map(l=>`<div>${esc(l)}</div>`).join('')}).catch(()=>{})}
poll();setInterval(poll,500);
</script></body></html>)HTML";

static const char PAGE_UPDATE[] PROGMEM = R"HTML(
<h1>Firmware update</h1>
<p>Upload a Forever Arena <code>firmware.bin</code> built from <code>esp/</code> (<code>pio run</code>).
The device reboots into the new version when the upload finishes.</p>
<p class="sub" id="info"></p>
<form id="f"><input type="file" id="file" accept=".bin" required> <input type="submit" value="Upload"></form>
<progress id="p" max="100" value="0" style="width:100%;max-width:320px"></progress><div id="msg"></div>
<script>
fetch('/api/info').then(r=>r.json()).then(i=>document.getElementById('info').textContent=
 `Running ${i.v}. Free space for a new image: ${Math.floor(i.free/1024)} KB.`);
document.getElementById('f').onsubmit=e=>{e.preventDefault();const f=document.getElementById('file').files[0];if(!f)return;
const fd=new FormData();fd.append('firmware',f,f.name);const x=new XMLHttpRequest(),m=document.getElementById('msg');
x.upload.onprogress=ev=>document.getElementById('p').value=ev.loaded*100/ev.total;
x.onload=()=>{m.textContent=x.responseText;if(x.status==200)setTimeout(()=>location.href='/',15000)};
x.onerror=()=>m.textContent='Upload failed (connection lost).';x.open('POST','/update');x.send(fd);m.textContent='Uploading…'};
</script></body></html>)HTML";

static const char PAGE_IMAGES[] PROGMEM = R"HTML(
<h1>Images</h1>
<p>Upload <code>.gif</code> or <code>.jpg</code> files and show them on the device screen. Best at 240×240 px:
larger JPGs are scaled down by 2, 4 or 8; larger GIFs are cropped. Progressive JPGs are not supported.
The arena pauses while an image is shown.</p>
<form id="f"><input type="file" id="file" accept=".gif,.jpg,.jpeg" multiple required> <input type="submit" value="Upload"></form>
<progress id="p" max="100" value="0" style="width:100%;max-width:320px"></progress><div id="msg"></div>
<p id="space" class="sub"></p><p><button id="arena">Show arena</button> <span id="showing" class="sub"></span></p>
<div id="list" class="grid"></div>
<script>
const $=id=>document.getElementById(id),esc=s=>String(s).replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));
const q=encodeURIComponent;
function load(){fetch('/api/files').then(r=>r.json()).then(d=>{
$('space').textContent=`Storage: ${Math.round(d.used/1024)} KB used of ${Math.round(d.total/1024)} KB (${Math.round((d.total-d.used)/1024)} KB free)`;
$('showing').textContent=d.showing?'Showing '+d.showing:'Showing arena';
$('list').innerHTML=d.files.map(f=>`<div class="unit" style="border-color:${f.path==d.showing?'#b8860b':'#ddd'}">
<img src="${esc(f.path)}" style="max-width:120px;max-height:120px;display:block" loading="lazy">
<b>${esc(f.path)}</b> <span class="sub">${Math.round(f.size/1024)} KB</span><br>
<button onclick="show('${esc(f.path)}')">Show on device</button><button onclick="del('${esc(f.path)}')">Delete</button></div>`).join('')||'<p class="sub">No images yet.</p>'})}
function show(p){fetch('/api/show?f='+q(p)).then(r=>r.text()).then(t=>{$('msg').textContent=t;load()})}
function del(p){if(confirm('Delete '+p+'?'))fetch('/api/delete?f='+q(p)).then(r=>r.text()).then(t=>{$('msg').textContent=t;load()})}
$('arena').onclick=()=>show('');
$('f').onsubmit=async e=>{e.preventDefault();const files=[...$('file').files];
for(const f of files){$('msg').textContent='Uploading '+f.name+'…';
 const ok=await new Promise(res=>{const fd=new FormData();fd.append('file',f,f.name);const x=new XMLHttpRequest();
 x.upload.onprogress=ev=>$('p').value=ev.loaded*100/ev.total;x.onload=()=>{$('msg').textContent=x.responseText;res(x.status==200)};
 x.onerror=()=>{$('msg').textContent='Upload failed (connection lost).';res(false)};x.open('POST','/upload');x.send(fd)});
 if(!ok)break}
$('file').value='';load()};
load();
</script></body></html>)HTML";

// ---------------------------------------------------------------- helpers
static String htmlEsc(const String& s) {
  String o; o.reserve(s.length() + 8);
  for (char c : s) {
    if (c == '&') o += F("&amp;"); else if (c == '<') o += F("&lt;");
    else if (c == '>') o += F("&gt;"); else if (c == '"') o += F("&quot;"); else o += c;
  }
  return o;
}

static void sendPage(const char* body) {
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/html", "");
  server.sendContent_P(PAGE_HEAD);
  server.sendContent_P(body);
  server.sendContent("");
}

static void jsonStr(String& o, const char* s) {   // names come from fixed tables; quote-escape anyway
  o += '"';
  for (; *s; s++) { if (*s == '"' || *s == '\\') o += '\\'; o += *s; }
  o += '"';
}

// ---------------------------------------------------------------- handlers
static void handleState() {
  // Streamed in ~700-byte chunks to keep peak heap low (GIF playback needs ~24 KB).
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "application/json", "");
  String o; o.reserve(800);
  auto flush = [&o](bool force) { if (force || o.length() > 700) { server.sendContent(o); o = ""; } };
  char buf[64];
  o += F("{\"v\":\"" FW_VERSION "\",\"safe\":"); o += appSafeMode ? 1 : 0;
  o += F(",\"round\":"); o += roundNo;
  o += F(",\"t\":"); o += String(elapsed, 1);
  o += F(",\"paused\":"); o += appPaused ? 1 : 0;
  o += F(",\"ap\":"); o += apMode ? 1 : 0;
  o += F(",\"speed\":"); o += appSpeed;
  o += F(",\"winner\":"); o += (int)winner;
  o += F(",\"showing\":"); jsonStr(o, imageCurrent().c_str());
  o += F(",\"teams\":[");
  for (int t = 0; t < 2; t++) {
    if (t) o += ',';
    o += F("{\"name\":"); jsonStr(o, teams[t].name);
    o += F(",\"wins\":"); o += teams[t].wins;
    o += F(",\"m\":[");
    for (int i = 0; i < teams[t].n; i++) {
      const Member& m = teams[t].m[i];
      float st[ST_COUNT]; buildStats(m, st);
      if (i) o += ',';
      o += F("{\"name\":"); jsonStr(o, m.name);
      o += F(",\"cls\":"); o += m.cls;
      snprintf(buf, sizeof buf, ",\"a\":[%u,%u,%u,%u]", m.attrs[0], m.attrs[1], m.attrs[2], m.attrs[3]); o += buf;
      o += F(",\"items\":[");
      for (int s = 0, k = 0; s < SLOT_COUNT; s++) {
        if (m.items[s] == NO_ITEM) continue;   // monsters have no items
        if (k++) o += ',';
        snprintf(buf, sizeof buf, "%s: %s", SLOT_NAME[s], ITEMS[m.items[s]].name);
        jsonStr(o, buf);
      }
      snprintf(buf, sizeof buf, "],\"s\":{\"hp\":%.0f,\"armor\":%.0f,\"res\":%.0f,\"speed\":%.0f,",
               st[ST_MAXHP], st[ST_ARMOR], st[ST_RES], st[ST_SPEED]); o += buf;
      snprintf(buf, sizeof buf, "\"phys\":%.1f,\"mag\":%.1f,\"hit\":%.0f,\"range\":%.0f,\"cd\":%.2f}}",
               st[ST_PHYS], st[ST_MAG], st[ST_HIT] * 100, st[ST_RANGE], st[ST_ATTACKCD]); o += buf;
    }
    o += F("]}");
    flush(false);
  }
  o += F("],\"units\":[");
  for (int i = 0; i < nUnits; i++) {
    const Unit& u = units[i];
    snprintf(buf, sizeof buf, "%s{\"x\":%.0f,\"y\":%.0f,\"hp\":%.0f,\"max\":%.0f,\"side\":%u,\"cls\":%u}",
             i ? "," : "", u.x, u.y, u.hp, u.st[ST_MAXHP], u.side, u.cls);
    o += buf;
  }
  flush(false);
  o += F("],\"leaders\":[");
  uint32_t champId = teams[0].wins > 0 ? teams[0].id : 0;
  for (int i = 0; i < nLeaders; i++) {
    if (i) o += ',';
    o += F("{\"name\":"); jsonStr(o, leaders[i].name);
    o += F(",\"wins\":"); o += leaders[i].wins;
    o += F(",\"champ\":"); o += leaders[i].id == champId ? F("true") : F("false");
    o += F(",\"roster\":"); jsonStr(o, leaders[i].roster); o += '}';
    flush(false);
  }
  o += F("],\"losers\":[");
  for (int i = 0; i < nLosers; i++) {
    if (i) o += ',';
    o += F("{\"name\":"); jsonStr(o, losers[i].name);
    o += F(",\"wins\":"); o += losers[i].wins;
    o += F(",\"by\":"); jsonStr(o, losers[i].beatenBy);
    o += F(",\"round\":"); o += losers[i].round;
    o += F(",\"roster\":"); jsonStr(o, losers[i].roster); o += '}';
    flush(false);
  }
  o += F("],\"log\":[");
  bool first = true;
  for (int k = 1; k <= LOG_LINES; k++) {             // newest first
    const char* l = logLines[(logHead - k + LOG_LINES) % LOG_LINES];
    if (!*l) continue;
    if (!first) o += ',';
    jsonStr(o, l); first = false;
  }
  o += F("]}");
  flush(true);
  server.sendContent("");
}

static void handleCmd() {
  String c = server.arg("c");
  if (c == "pause") appPaused = !appPaused;
  else if (c == "speed") { int v = server.arg("v").toInt(); if (v == 1 || v == 2 || v == 4 || v == 8) appSpeed = v; }
  else if (c == "new" && !appSafeMode) gameNewTeams();
  else if (c == "clear") gameClearBoards();
  else if (c == "reboot") { server.send(200, "text/plain", "rebooting"); delay(300); ESP.restart(); }
  server.send(200, "text/plain", "ok");
}

static void handleInfo() {
  String o = F("{\"v\":\"" FW_VERSION "\",\"free\":");
  o += ESP.getFreeSketchSpace();
  o += F(",\"sketch\":"); o += ESP.getSketchSize();
  o += F(",\"heap\":"); o += ESP.getFreeHeap();
  o += F(",\"maxBlock\":"); o += ESP.getMaxFreeBlockSize();
  o += F(",\"frag\":"); o += ESP.getHeapFragmentation();
  o += F(",\"uptime\":"); o += millis() / 1000;
  o += '}';
  server.send(200, "application/json", o);
}

static void handleWifiPage() {
  int n = WiFi.scanNetworks();
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/html", "");
  server.sendContent_P(PAGE_HEAD);
  String b = F("<h1>Wi-Fi settings</h1><p>Status: ");
  if (WiFi.status() == WL_CONNECTED) { b += F("connected to <b>"); b += htmlEsc(WiFi.SSID()); b += F("</b> as "); b += WiFi.localIP().toString(); }
  else b += F("not connected");
  if (apMode) { b += F("<br>Setup hotspot: <b>"); b += apName; b += F("</b> ("  AP_IP_STR ")"); }
  b += F("</p><form method='post' action='/wifisave'><label>Network</label><select name='ssid' onchange='document.getElementById(\"s\").value=this.value'><option value=''>— choose —</option>");
  for (int i = 0; i < n; i++) {
    String s = htmlEsc(WiFi.SSID(i));
    b += F("<option value=\""); b += s; b += F("\">"); b += s; b += F(" ("); b += WiFi.RSSI(i); b += F(" dBm)</option>");
  }
  b += F("</select><label>SSID</label><input type='text' id='s' name='ssid2' maxlength='32'>"
         "<label>Password</label><input type='password' name='pass' maxlength='64'>"
         "<p><input type='submit' value='Save and reboot'></p></form>"
         "<p class='sub'>If the device cannot join the network it opens the setup hotspot <b>");
  b += apName;
  b += F("</b> again; connect to it and browse to http://" AP_IP_STR "</p></body></html>");
  server.sendContent(b);
  server.sendContent("");
  WiFi.scanDelete();
}

static void handleWifiSave() {
  String ssid = server.arg("ssid2");
  if (!ssid.length()) ssid = server.arg("ssid");
  String pass = server.arg("pass");
  if (!ssid.length()) { server.send(400, "text/plain", "SSID required"); return; }
  server.send(200, "text/html", F("<meta http-equiv='refresh' content='20;url=/'>Saved. Rebooting and joining the network…<br>"
                                  "Reconnect your computer to that network, then open http://" HOSTNAME ".local or the IP shown on the device screen."));
  delay(500);
  WiFi.persistent(true);
  WiFi.begin(ssid.c_str(), pass.c_str());   // stores credentials in the SDK config sector
  delay(500);
  ESP.restart();
}

// Firmware upload: POST /update (multipart). Same mechanism as the stock firmware's update page.
static void handleUpdateDone() {
  server.sendHeader("Connection", "close");
  if (updateOk) server.send(200, "text/plain", "Update OK. Rebooting into the new firmware…");
  else server.send(500, "text/plain", "Update failed: " + updateError);
  delay(500);
  if (updateOk) ESP.restart();
  appUpdating = false;
}

static void handleUpdateUpload() {
  HTTPUpload& up = server.upload();
  if (up.status == UPLOAD_FILE_START) {
    imageStop();   // free decoder memory, restore the strip buffer
    appUpdating = true; updateOk = false; updateError = "";
    displayProgress("Updating", 0);
    WiFiUDP::stopAll();
    uint32_t maxSize = (ESP.getFreeSketchSpace() - 0x1000) & 0xFFFFF000;
    if (!Update.begin(maxSize, U_FLASH)) { updateError = Update.getErrorString(); }
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (!updateError.length() && Update.write(up.buf, up.currentSize) != up.currentSize) updateError = Update.getErrorString();
    if (up.contentLength) displayProgress("Updating", (int)(100ULL * up.totalSize / up.contentLength));
  } else if (up.status == UPLOAD_FILE_END) {
    if (!updateError.length()) {
      if (Update.end(true)) { updateOk = true; displayProgress("Updating", 100); displayMessage("Updated", "Rebooting..."); }
      else updateError = Update.getErrorString();
    }
  } else if (up.status == UPLOAD_FILE_ABORTED) {
    Update.end();
    updateError = "upload aborted";
  }
  yield();
}

// ---------- images ----------
static String contentType(const String& path) {
  String l = path; l.toLowerCase();
  return l.endsWith(".gif") ? "image/gif" : "image/jpeg";
}

// Only letters, digits, '.', '-', '_' kept; whole path kept under LittleFS's 31-char name limit.
static String safeUploadPath(const String& filename) {
  String base;
  int slash = filename.lastIndexOf('/');
  for (unsigned i = slash + 1; i < filename.length(); i++) {
    char c = filename[i];
    if (isalnum((unsigned char)c) || c == '.' || c == '-' || c == '_') base += c;
  }
  int dot = base.lastIndexOf('.');
  String ext = dot >= 0 ? base.substring(dot) : "";
  String stem = dot >= 0 ? base.substring(0, dot) : base;
  int maxStem = 31 - (int)strlen(IMG_DIR "/") - (int)ext.length();
  if ((int)stem.length() > maxStem) stem = stem.substring(0, maxStem);
  if (!stem.length()) stem = "image";
  return String(IMG_DIR "/") + stem + ext;
}

static void listDir(const String& dir, String& o, bool& first, int depth) {
  Dir d = LittleFS.openDir(dir);
  while (d.next()) {
    String path = dir + (dir.endsWith("/") ? "" : "/") + d.fileName();
    if (d.isDirectory()) { if (depth < 2) listDir(path, o, first, depth + 1); continue; }
    if (!imageAllowedName(path)) continue;
    if (!first) o += ',';
    first = false;
    o += F("{\"path\":"); jsonStr(o, path.c_str());
    o += F(",\"size\":"); o += d.fileSize(); o += '}';
  }
}

static void handleFiles() {
  FSInfo info; LittleFS.info(info);
  String o = F("{\"total\":"); o += info.totalBytes;
  o += F(",\"used\":"); o += info.usedBytes;
  o += F(",\"showing\":"); jsonStr(o, imageCurrent().c_str());
  o += F(",\"files\":[");
  bool first = true;
  listDir("/", o, first, 0);   // includes images left by the stock firmware
  o += F("]}");
  server.send(200, "application/json", o);
}

static void handleShow() {
  String f = server.arg("f");
  if (!f.length()) { imageStop(); server.send(200, "text/plain", "Showing the arena."); return; }
  String err;
  if (imageShow(f, err)) server.send(200, "text/plain", "Showing " + f + " on the device.");
  else server.send(400, "text/plain", "Can't show " + f + ": " + err);
}

static void handleDelete() {
  String f = server.arg("f");
  if (!imageAllowedName(f) || !LittleFS.exists(f)) { server.send(400, "text/plain", "No such image."); return; }
  if (imageCurrent() == f) imageStop();
  LittleFS.remove(f);
  server.send(200, "text/plain", "Deleted " + f + ".");
}

static void handleUploadDone() {
  if (uploadError.length()) server.send(400, "text/plain", "Upload failed: " + uploadError);
  else server.send(200, "text/plain", "Uploaded " + server.upload().filename + ".");
}

static void handleUploadData() {
  HTTPUpload& up = server.upload();
  if (up.status == UPLOAD_FILE_START) {
    uploadError = "";
    String path = safeUploadPath(up.filename);
    if (!imageAllowedName(path)) { uploadError = "only .gif, .jpg and .jpeg files"; return; }
    FSInfo info; LittleFS.info(info);
    if (up.contentLength && info.usedBytes + up.contentLength + 65536 > info.totalBytes) { uploadError = "not enough storage space"; return; }
    if (imageCurrent() == path) imageStop();
    if (!LittleFS.exists(IMG_DIR)) LittleFS.mkdir(IMG_DIR);
    uploadFile = LittleFS.open(path, "w");
    if (!uploadFile) uploadError = "can't create " + path;
    up.filename = path;
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (uploadFile && uploadFile.write(up.buf, up.currentSize) != up.currentSize) {
      uploadError = "storage full";
      String path = uploadFile.fullName(); uploadFile.close(); LittleFS.remove(path);
    }
  } else if (up.status == UPLOAD_FILE_END || up.status == UPLOAD_FILE_ABORTED) {
    if (uploadFile) uploadFile.close();
    if (up.status == UPLOAD_FILE_ABORTED) { uploadError = "upload aborted"; LittleFS.remove(up.filename); }
  }
  yield();
}

static bool handleServeFile() {
  String path = server.uri();
  if (!imageAllowedName(path) || !LittleFS.exists(path)) return false;
  File f = LittleFS.open(path, "r");
  server.streamFile(f, contentType(path));
  f.close();
  return true;
}

static void redirectToPortal() {
  server.sendHeader("Location", String("http://") + AP_IP_STR + "/wifi", true);
  server.send(302, "text/plain", "");
}

// ---------------------------------------------------------------- wifi
static void startAP() {
  if (apMode) return;
  WiFi.mode(WIFI_AP_STA);   // keep retrying the saved network in the background
  WiFi.softAP(apName);
  dns.start(53, "*", WiFi.softAPIP());
  apMode = true;
  snprintf(address, sizeof address, "WiFi %s  " AP_IP_STR, apName);
}

static void stopAP() {
  if (!apMode) return;
  dns.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  apMode = false;
}

const char* netAddress() { return address; }

void netBegin() {
  snprintf(apName, sizeof apName, AP_SSID_PREFIX "%04X", (unsigned)(ESP.getChipId() & 0xFFFF));
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.hostname(HOSTNAME);
  WiFi.begin();   // network saved in the SDK config sector (by this firmware's Wi-Fi page)

  char line[40];
  snprintf(line, sizeof line, "Joining %s", WiFi.SSID().length() ? WiFi.SSID().c_str() : "(no saved network)");
  displayMessage("Forever Arena", "v" FW_VERSION, line);
  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && WiFi.SSID().length() && millis() - start < WIFI_CONNECT_TIMEOUT_S * 1000UL) delay(100);

  if (WiFi.status() == WL_CONNECTED) {
    lastConnectedMs = millis();
    snprintf(address, sizeof address, "http://%s", WiFi.localIP().toString().c_str());
    displayMessage("Forever Arena", "Connected. Web UI:", address, "or http://" HOSTNAME ".local");
  } else {
    startAP();
    displayMessage("Wi-Fi setup", "Join hotspot:", apName, "then open", "http://" AP_IP_STR);
  }

  server.on("/", HTTP_GET, [] { sendPage(PAGE_INDEX); });   // arena page, also in hotspot mode
  server.on("/arena", HTTP_GET, [] { sendPage(PAGE_INDEX); });
  server.on("/api/state", HTTP_GET, handleState);
  server.on("/api/cmd", HTTP_GET, handleCmd);
  server.on("/api/info", HTTP_GET, handleInfo);
  server.on("/wifi", HTTP_GET, handleWifiPage);
  server.on("/wifisave", HTTP_POST, handleWifiSave);
  server.on("/update", HTTP_GET, [] { sendPage(PAGE_UPDATE); });
  server.on("/update", HTTP_POST, handleUpdateDone, handleUpdateUpload);
  server.on("/images", HTTP_GET, [] { sendPage(PAGE_IMAGES); });
  server.on("/api/files", HTTP_GET, handleFiles);
  server.on("/api/show", HTTP_GET, handleShow);
  server.on("/api/delete", HTTP_GET, handleDelete);
  server.on("/upload", HTTP_POST, handleUploadDone, handleUploadData);
  server.onNotFound([] {
    if (handleServeFile()) return;    // uploaded images, e.g. /img/cat.gif
    if (apMode) redirectToPortal();   // captive portal: phones/laptops open the Wi-Fi page automatically
    else server.send(404, "text/plain", "Not found");
  });
  server.begin();
  MDNS.begin(HOSTNAME);
  MDNS.addService("http", "tcp", 80);
}

void netLoop() {
  if (apMode) dns.processNextRequest();
  server.handleClient();
  MDNS.update();

  bool connected = WiFi.status() == WL_CONNECTED;
  if (connected) {
    lastConnectedMs = millis();
    if (apMode) {   // saved network came back
      stopAP();
      snprintf(address, sizeof address, "http://%s", WiFi.localIP().toString().c_str());
    }
  } else if (!apMode && millis() - lastConnectedMs > WIFI_LOST_AP_S * 1000UL) {
    startAP();
  }
}
