// Updates through the remote (1.1.0, owner): the remote fetches both firmwares from GitHub over the home Wi-Fi, updates
// itself and carries the main unit's firmware to the car, where it pushes it into the main unit's own access point.
//
//   HOME WIFI     the remote opens its own access point "WranglerRemote" (password on its screen); the phone opens
//                 192.168.4.1, picks the home network and types its password once (NVS "rota": ssid, pass)
//   CHECK UPDATE  home Wi-Fi, then https://github.com/<GH_REPO>/releases/latest/download/manifest.txt:
//                   version=1.1.0
//                   wrangler_air.bin <bytes> <sha256 hex>
//                   wrangler_remote.bin <bytes> <sha256 hex>
//                 One version for all three (docs/links.md), so "version" is newer or not for both. The main firmware
//                 goes to the partition "mainimg" (partitions_remote.csv) when it is newer than the one already there,
//                 the remote's own through Update into the other app slot, then a restart. A file whose size or
//                 SHA-256 differs from the manifest is dropped. TLS checked against the pinned roots (ghcerts.h).
//   push          the main unit offers (CONNECT > UPDATE FROM REMOTE, STATE 58 bit 64), the remote reads the one-time
//                 password (OTAKEY, encrypted link only), answers 14 when it carries a newer version (else 13), drops
//                 Bluetooth, joins the main unit's access point and POSTs the image to /update like the browser form.
// All of it blocks the loop: a progress callback draws the screen, a cancel callback reads the knob.
#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Update.h>
#include <Preferences.h>
#include <esp_partition.h>
#include <mbedtls/sha256.h>
#include "rconfig.h"
#include "ghcerts.h"

namespace rota {

// 1.2.0: each remote takes its own file of the release: the DinMeter remote wrangler_remote.bin, remote 2 (the round
// knob board) wrangler_knob.bin
#if defined(BOARD_KNOB18)
constexpr const char* SELF_FILE = "wrangler_knob.bin"; constexpr const char* BOARD_NAME = "knob18";
#else
constexpr const char* SELF_FILE = "wrangler_remote.bin"; constexpr const char* BOARD_NAME = "dinmeter";
#endif

// ---------- versions: "1.2.3", compared part by part ----------
inline long vnum(const String& v) { int a = 0, b = 0, c = 0; sscanf(v.c_str(), "%d.%d.%d", &a, &b, &c); return a * 1000000L + b * 1000L + c; }
inline bool newer(const String& a, const String& b) { return a.length() && vnum(a) > vnum(b); }

// ---------- what the remote keeps ----------
inline String homeSsid, homePass, imgVer;     // the home Wi-Fi; the version of the main firmware in "mainimg"
inline uint32_t imgLen = 0; inline uint8_t imgSha[32] = {0};
inline String lastMsg;                        // the result of the last check / push, for the menu card
inline void load() {
  Preferences p; p.begin("rota", true);
  homeSsid = p.getString("ssid", ""); homePass = p.getString("pass", "");
  imgVer = p.getString("iver", ""); imgLen = p.getUInt("ilen", 0); p.getBytes("isha", imgSha, 32);
  p.end();
}
inline void saveHome(const String& s, const String& pw) {
  Preferences p; p.begin("rota", false); p.putString("ssid", s); p.putString("pass", pw); p.end();
  homeSsid = s; homePass = pw;
}
inline void saveImg(const String& v, uint32_t len, const uint8_t* sha) {
  Preferences p; p.begin("rota", false); p.putString("iver", v); p.putUInt("ilen", len); p.putBytes("isha", sha, 32); p.end();
  imgVer = v; imgLen = len; memcpy(imgSha, sha, 32);
}
inline const esp_partition_t* part() { return esp_partition_find_first(ESP_PARTITION_TYPE_DATA, (esp_partition_subtype_t)0x40, "mainimg"); }
inline bool haveImage() { return part() && imgLen && imgVer.length(); }

// ---------- screen and knob, set by the .ino ----------
// progress(title, line, fraction 0..1 or < 0 for none); cancel() true = the knob asks to stop
inline void (*progress)(const char*, const String&, float) = nullptr;
inline bool (*cancel)() = nullptr;
inline void show(const char* t, const String& l, float f = -1) { if (progress) progress(t, l, f); }

inline String hex(const uint8_t* d, int n) { String s; char b[3]; for (int i = 0; i < n; i++) { snprintf(b, 3, "%02x", d[i]); s += b; } return s; }

inline void wifiOff() { WiFi.disconnect(true); WiFi.mode(WIFI_OFF); }
inline bool join(const String& ssid, const String& pass, uint32_t ms, const char* title) {
  WiFi.mode(WIFI_STA); WiFi.begin(ssid.c_str(), pass.c_str());
  const uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED) {
    if (millis() - t0 > ms || (cancel && cancel())) return false;
    show(title, String("WI-FI ") + ssid, -1); delay(200);
  }
  return true;
}

// ---------- HOME WIFI: own access point and a page ----------
inline bool setupHome() {
  char pw[9]; for (int i = 0; i < 8; i++) pw[i] = '0' + esp_random() % 10; pw[8] = 0;
  WiFi.mode(WIFI_AP_STA); WiFi.softAP("WranglerRemote", pw);
  const int n = WiFi.scanNetworks();
  String opts;
  for (int i = 0; i < n && i < 20; i++) { const String s = WiFi.SSID(i); if (s.length() && opts.indexOf(">" + s + "<") < 0) opts += "<option>" + s + "</option>"; }
  WebServer srv(80); DNSServer dns; dns.start(53, "*", IPAddress(192, 168, 4, 1));
  bool saved = false;
  auto page = [&]() {
    srv.send(200, "text/html", "<meta name=viewport content='width=device-width'><h3>Wrangler Air remote: home Wi-Fi</h3>"
      "<form method=POST action=/save><p>Network<br><select name=s>" + opts + "</select><br>or type it: <input name=t></p>"
      "<p>Password<br><input name=p type=password></p><input type=submit value=Save></form>"
      "<p style=color:#666>The remote uses it only to fetch updates from GitHub.</p>");
  };
  srv.on("/", HTTP_GET, page); srv.onNotFound(page);
  srv.on("/save", HTTP_POST, [&]() {
    const String s = srv.arg("t").length() ? srv.arg("t") : srv.arg("s");
    if (!s.length()) { srv.send(400, "text/plain", "no network"); return; }
    saveHome(s, srv.arg("p")); saved = true;
    srv.send(200, "text/html", "<meta name=viewport content='width=device-width'><h3>Saved: " + s + "</h3><p>You can close this page.</p>");
  });
  srv.begin();
  const uint32_t t0 = millis();
  while (!saved && millis() - t0 < 300000UL && !(cancel && cancel())) {
    dns.processNextRequest(); srv.handleClient();
    show("HOME WIFI", String("WranglerRemote  ") + pw, -1);
    delay(5);
  }
  delay(800); srv.stop(); dns.stop(); wifiOff();
  lastMsg = saved ? "SAVED " + homeSsid : "NOT SAVED";
  return saved;
}

// ---------- CHECK UPDATE: manifest, then the files that are newer ----------
struct Asset { String name; uint32_t len = 0; String sha; };
inline bool parseManifest(const String& m, String& ver, Asset& mainA, Asset& remA) {
  int i = 0;
  while (i < (int)m.length()) {
    int e = m.indexOf('\n', i); if (e < 0) e = m.length();
    String l = m.substring(i, e); l.trim(); i = e + 1;
    if (l.startsWith("version=")) { ver = l.substring(8); continue; }
    const int a = l.indexOf(' '), b = l.indexOf(' ', a + 1);
    if (a < 0 || b < 0) continue;
    Asset x; x.name = l.substring(0, a); x.len = l.substring(a + 1, b).toInt(); x.sha = l.substring(b + 1); x.sha.toLowerCase();
    if (x.name == "wrangler_air.bin") mainA = x; else if (x.name == SELF_FILE) remA = x;
  }
  return ver.length() && mainA.len && remA.len && mainA.sha.length() == 64 && remA.sha.length() == 64;
}
inline String url(const char* file) { return String("https://github.com/") + GH_REPO + "/releases/latest/download/" + file; }

// one file: GET (redirects followed), size and SHA-256 checked; sink(buf, n) false = write failed
template <class Sink>
bool fetch(const Asset& a, const char* title, Sink sink, uint8_t* shaOut) {
  NetworkClientSecure c; c.setCACert(GH_ROOT_CA);
  HTTPClient h; h.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS); h.setTimeout(15000);
  if (!h.begin(c, url(a.name.c_str()))) { lastMsg = "NO CONNECTION"; return false; }
  const int code = h.GET();
  if (code != 200) { lastMsg = "GITHUB " + String(code); h.end(); return false; }
  const int len = h.getSize();
  if (len != (int)a.len) { lastMsg = "SIZE DIFFERS"; h.end(); return false; }
  NetworkClient* s = h.getStreamPtr();
  mbedtls_sha256_context ctx; mbedtls_sha256_init(&ctx); mbedtls_sha256_starts(&ctx, 0);
  static uint8_t buf[4096]; uint32_t got = 0, idle = millis();
  bool ok = true;
  while (got < a.len) {
    if (cancel && cancel()) { lastMsg = "CANCELLED"; ok = false; break; }
    const int av = s->available();
    if (!av) { if (millis() - idle > 15000 || !h.connected()) { lastMsg = "DOWNLOAD STOPPED"; ok = false; break; } delay(2); continue; }
    const int n = s->readBytes(buf, min((uint32_t)sizeof buf, min((uint32_t)av, a.len - got)));
    if (n <= 0) continue;
    idle = millis();
    mbedtls_sha256_update(&ctx, buf, n);
    if (!sink(buf, n, got)) { lastMsg = "WRITE FAILED"; ok = false; break; }
    got += n;
    show(title, a.name == "wrangler_air.bin" ? "MAIN UNIT FILE" : "REMOTE FILE", (float)got / a.len);
  }
  uint8_t sha[32]; mbedtls_sha256_finish(&ctx, sha); mbedtls_sha256_free(&ctx);
  h.end();
  if (!ok) return false;
  if (hex(sha, 32) != a.sha) { lastMsg = "CHECKSUM WRONG"; return false; }
  memcpy(shaOut, sha, 32);
  return true;
}

// step 1 (CHECK UPDATE): home Wi-Fi on, the manifest of the latest release; the Wi-Fi stays on for step 2
inline String latest; inline Asset latestMain, latestRem;
inline bool needMain() { return newer(latest, imgVer); }
inline bool needSelf() { return newer(latest, RFW_VERSION); }
inline bool check() {
  lastMsg = ""; latest = "";
  if (!homeSsid.length()) { lastMsg = "SET HOME WIFI FIRST"; return false; }
  if (!join(homeSsid, homePass, 20000, "CHECK UPDATE")) { wifiOff(); lastMsg = "NO HOME WIFI"; return false; }
  show("CHECK UPDATE", "GITHUB", -1);
  String man;
  {
    NetworkClientSecure c; c.setCACert(GH_ROOT_CA);
    HTTPClient h; h.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS); h.setTimeout(15000);
    if (h.begin(c, url("manifest.txt")) && h.GET() == 200) man = h.getString();
    h.end();
  }
  String ver; Asset ma, ra;
  if (!parseManifest(man, ver, ma, ra)) { wifiOff(); lastMsg = man.length() ? "MANIFEST BROKEN" : "NO RELEASE INFO"; return false; }
  latest = ver; latestMain = ma; latestRem = ra;
  return true;
}
// step 2 (DOWNLOAD): what is newer; true = the remote updated itself (the caller restarts). Wi-Fi off at the end
inline bool fetchAll() {
  const String ver = latest; const Asset ma = latestMain, ra = latestRem;
  bool self = false;
  if (needMain()) {   // the main unit's firmware: into "mainimg"
    const esp_partition_t* p = part();
    if (!p || ma.len > p->size) { wifiOff(); lastMsg = "NO ROOM FOR MAIN FILE"; return false; }
    show("DOWNLOADING", "ERASING", -1);
    if (esp_partition_erase_range(p, 0, (ma.len + 4095) & ~4095u) != ESP_OK) { wifiOff(); lastMsg = "ERASE FAILED"; return false; }
    saveImg("", 0, imgSha);                                  // nothing valid in it until the download is checked
    uint8_t sha[32];
    if (!fetch(ma, "DOWNLOADING", [&](const uint8_t* b, int n, uint32_t at) { return esp_partition_write(p, at, b, n) == ESP_OK; }, sha)) { wifiOff(); return false; }
    saveImg(ver, ma.len, sha);
  }
  if (needSelf()) {   // the remote's own firmware: Update into the other app slot
    if (!Update.begin(ra.len)) { wifiOff(); lastMsg = "NO ROOM FOR REMOTE FILE"; return false; }
    uint8_t sha[32];
    if (!fetch(ra, "DOWNLOADING", [&](const uint8_t* b, int n, uint32_t) { return Update.write((uint8_t*)b, n) == (size_t)n; }, sha)) { Update.abort(); wifiOff(); return false; }
    if (!Update.end(true)) { wifiOff(); lastMsg = "REMOTE FILE REFUSED"; return false; }
    self = true;
  }
  wifiOff();
  lastMsg = self ? "REMOTE " + ver + " INSTALLED" : "MAIN FILE " + imgVer + " READY";
  return self;
}

// ---------- PHONE UPDATE: the phone (app: Versions > update the remote) uploads both files into our access point ----
// The access point "WranglerRemote" with an 8-digit code on the screen; the app asks for the code, joins and POSTs
// multipart uploads like the main unit's /update form:
//   /main?ver=1.1.0&len=<bytes>&sha=<hex>  the main unit's firmware into "mainimg" (checked, then carried to the car)
//   /remote                               the remote's own firmware into the other app slot (restart afterwards)
// Returns true when the remote's own firmware was installed (the caller restarts).
inline bool phoneUpload() {
  char code[9]; for (int i = 0; i < 8; i++) code[i] = '0' + esp_random() % 10; code[8] = 0;
  WiFi.mode(WIFI_AP); WiFi.softAP("WranglerRemote", code);
  WebServer srv(80);
  bool selfDone = false, mainDone = false, busy = false; uint32_t got = 0, total = 0;
  const esp_partition_t* p = part();
  mbedtls_sha256_context ctx; String wantVer, wantSha; uint32_t wantLen = 0; bool mainOk = false;
  srv.on("/", HTTP_GET, [&]() { srv.send(200, "text/plain", String("Wrangler Air remote " RFW_VERSION " board=") + BOARD_NAME + " file=" + SELF_FILE + ", main file " + (imgVer.length() ? imgVer : String("none"))); });
  srv.on("/main", HTTP_POST, [&]() {
    srv.send(mainOk ? 200 : 400, "text/plain", mainOk ? "OK main " + imgVer : "main FAILED " + lastMsg); busy = false;
  }, [&]() {
    HTTPUpload& u = srv.upload();
    if (u.status == UPLOAD_FILE_START) {
      mainOk = false; busy = true; got = 0;
      wantVer = srv.arg("ver"); wantLen = srv.arg("len").toInt(); wantSha = srv.arg("sha"); wantSha.toLowerCase(); total = wantLen;
      if (!p || !wantLen || wantLen > p->size || wantSha.length() != 64 || !wantVer.length()) { lastMsg = "BAD MAIN FILE INFO"; wantLen = 0; return; }
      saveImg("", 0, imgSha);
      esp_partition_erase_range(p, 0, (wantLen + 4095) & ~4095u);
      mbedtls_sha256_init(&ctx); mbedtls_sha256_starts(&ctx, 0);
    } else if (u.status == UPLOAD_FILE_WRITE && wantLen) {
      if (got + u.currentSize > wantLen || esp_partition_write(p, got, u.buf, u.currentSize) != ESP_OK) { wantLen = 0; lastMsg = "MAIN WRITE FAILED"; return; }
      mbedtls_sha256_update(&ctx, u.buf, u.currentSize); got += u.currentSize;
    } else if (u.status == UPLOAD_FILE_END && wantLen) {
      uint8_t sha[32]; mbedtls_sha256_finish(&ctx, sha); mbedtls_sha256_free(&ctx);
      if (got == wantLen && hex(sha, 32) == wantSha) { saveImg(wantVer, wantLen, sha); mainOk = mainDone = true; lastMsg = "MAIN FILE " + wantVer + " READY"; }
      else lastMsg = "MAIN CHECKSUM WRONG";
    }
  });
  srv.on("/remote", HTTP_POST, [&]() {
    const bool ok = !Update.hasError() && Update.isFinished();
    srv.send(ok ? 200 : 400, "text/plain", ok ? "OK remote, restarting" : "remote FAILED");
    if (ok) { selfDone = true; lastMsg = "REMOTE INSTALLED"; } busy = false;
  }, [&]() {
    HTTPUpload& u = srv.upload();
    if (u.status == UPLOAD_FILE_START) { busy = true; got = 0; total = srv.arg("len").toInt(); if (Update.isRunning()) Update.abort(); Update.begin(UPDATE_SIZE_UNKNOWN); }
    else if (u.status == UPLOAD_FILE_WRITE) { if (Update.isRunning()) { Update.write(u.buf, u.currentSize); got += u.currentSize; } }
    else if (u.status == UPLOAD_FILE_END) { if (Update.isRunning()) Update.end(true); }
    else if (u.status == UPLOAD_FILE_ABORTED) Update.abort();
  });
  srv.begin();
  const uint32_t t0 = millis(); uint32_t last = millis();
  while (!selfDone && millis() - t0 < 600000UL && !(cancel && cancel())) {
    srv.handleClient();
    if (millis() - last > 150) {
      last = millis();
      show("PHONE UPDATE", busy ? String(got / 1024) + " kB" : mainDone ? "MAIN FILE " + imgVer + ", NOW THE REMOTE" : String("CODE ") + code,
           busy && total ? (float)got / total : -1);
    }
    delay(2);
  }
  delay(500); srv.stop(); wifiOff();
  if (!selfDone && !mainDone && !lastMsg.length()) lastMsg = "NOTHING RECEIVED";
  return selfDone;
}

// ---------- push into the main unit's access point ----------
inline bool imageOk() {   // the carried file still matches its checksum (flash wear, a broken earlier write)
  const esp_partition_t* p = part();
  if (!haveImage() || imgLen > p->size) return false;
  mbedtls_sha256_context ctx; mbedtls_sha256_init(&ctx); mbedtls_sha256_starts(&ctx, 0);
  static uint8_t buf[4096];
  for (uint32_t at = 0; at < imgLen; at += sizeof buf) {
    const uint32_t n = min((uint32_t)sizeof buf, imgLen - at);
    if (esp_partition_read(p, at, buf, n) != ESP_OK) { mbedtls_sha256_free(&ctx); return false; }
    mbedtls_sha256_update(&ctx, buf, n);
  }
  uint8_t sha[32]; mbedtls_sha256_finish(&ctx, sha); mbedtls_sha256_free(&ctx);
  return memcmp(sha, imgSha, 32) == 0;
}
inline bool push(const String& ssid, const String& pass) {
  lastMsg = "";
  if (!imageOk()) { lastMsg = "MAIN FILE DAMAGED"; return false; }
  delay(1500);                                               // the main unit switches Bluetooth off and its access point on
  if (!join(ssid, pass, 25000, "UPDATING MAIN")) { wifiOff(); lastMsg = "MAIN WI-FI NOT FOUND"; return false; }
  NetworkClient t;
  if (!t.connect(IPAddress(192, 168, 4, 1), 80, 5000)) { wifiOff(); lastMsg = "MAIN DOES NOT ANSWER"; return false; }
  const String bnd = "----wa1remote", head = "--" + bnd + "\r\nContent-Disposition: form-data; name=\"fw\"; filename=\"wrangler_air.bin\"\r\n"
                     "Content-Type: application/octet-stream\r\n\r\n", tail = "\r\n--" + bnd + "--\r\n";
  t.print("POST /update HTTP/1.1\r\nHost: 192.168.4.1\r\nContent-Type: multipart/form-data; boundary=" + bnd +
          "\r\nContent-Length: " + String(head.length() + imgLen + tail.length()) + "\r\nConnection: close\r\n\r\n");
  t.print(head);
  const esp_partition_t* p = part();
  static uint8_t buf[2048];
  for (uint32_t at = 0; at < imgLen; ) {
    const uint32_t n = min((uint32_t)sizeof buf, imgLen - at);
    if (esp_partition_read(p, at, buf, n) != ESP_OK) { t.stop(); wifiOff(); lastMsg = "READ FAILED"; return false; }
    uint32_t w = 0; const uint32_t t0 = millis();
    while (w < n) {
      const size_t k = t.write(buf + w, n - w);
      if (k) w += k; else { if (!t.connected() || millis() - t0 > 10000) { t.stop(); wifiOff(); lastMsg = "UPLOAD STOPPED"; return false; } delay(5); }
    }
    at += n;
    show("UPDATING MAIN", String(at / 1024) + " / " + String(imgLen / 1024) + " kB", (float)at / imgLen);
  }
  t.print(tail);
  String resp; const uint32_t t0 = millis();
  while (millis() - t0 < 20000 && (t.connected() || t.available())) { while (t.available()) resp += (char)t.read(); if (resp.indexOf("rebooting") >= 0 || resp.indexOf("FAILED") >= 0) break; delay(10); }
  t.stop(); wifiOff();
  const bool ok = resp.indexOf("OK, rebooting") >= 0;
  lastMsg = ok ? "MAIN UPDATED TO " + imgVer : "MAIN REFUSED THE FILE";
  return ok;
}

}  // namespace rota
