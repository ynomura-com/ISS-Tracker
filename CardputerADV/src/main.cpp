#include <M5Cardputer.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <Sgp4.h>
#include <time.h>
#include "secrets.h"
#include "config.h"
#include "ext_lcd.h"
#include "landmask.h"

static const char* TLE_URL = "https://celestrak.org/NORAD/elements/gp.php?CATNR=25544&FORMAT=TLE";
static const int MAP_W = 320, MAP_H = 160;

ExtLCD lcd;
M5Canvas canvas(&lcd);
Sgp4 sat;
Preferences prefs;
bool hasTle = false, inverted = false;
uint32_t lastTry = 0;
time_t fetchedAt = 0;

int mx(double lon) { return (int)((lon + 180.0) * MAP_W / 360.0); }
int my(double lat) { return (int)((90.0 - lat) * MAP_H / 180.0); }

void status(const char* s) {
  auto& d = M5Cardputer.Display;
  d.fillScreen(TFT_BLACK);
  d.setCursor(0, 0);
  d.println(s);
}

bool applyTle(const String& text) {
  int a = text.indexOf("1 25544"), b = text.indexOf("2 25544");
  if (a < 0 || b < 0) return false;
  String s1 = text.substring(a, a + 69), s2 = text.substring(b, b + 69);
  char l1[130] = {0}, l2[130] = {0};
  s1.toCharArray(l1, sizeof(l1));
  s2.toCharArray(l2, sizeof(l2));
  sat.init("ISS", l1, l2);
  return hasTle = true;
}

// CelesTrakは頻繁なアクセスを制限するため、取得間隔は必ず空ける
void fetchTle() {
  lastTry = millis();
  if (WiFi.status() != WL_CONNECTED) return;
  status("Fetching TLE...");
  WiFiClientSecure client;
  client.setInsecure();   // 証明書検証を省略(公開データの読み取りのみ)
  HTTPClient http;
  if (!http.begin(client, TLE_URL)) return;
  if (http.GET() == HTTP_CODE_OK) {
    String body = http.getString();
    if (applyTle(body)) {
      fetchedAt = time(nullptr);
      prefs.putString("tle", body);
      prefs.putULong("at", fetchedAt);
    }
  }
  http.end();
}

#include "pass_view.h"

void drawMap(time_t now) {
  canvas.fillRect(0, 0, MAP_W, MAP_H, canvas.color565(0, 0, 80));
  for (int v = -150; v <= 150; v += 30) canvas.drawFastVLine(mx(v), 0, MAP_H, TFT_NAVY);
  for (int v = -60; v <= 60; v += 30) canvas.drawFastHLine(0, my(v), MAP_W, TFT_NAVY);

  uint16_t land = canvas.color565(0, 146, 0);
  for (int y = 0; y < MAP_H; y++)
    for (int x = 0; x < MAP_W; x++) {
      int i = y * MAP_W + x;
      if (LAND[i >> 3] & (1 << (i & 7))) canvas.drawPixel(x, y, land);
    }

  // 軌道: 過去45分=灰、これから93分=黄の点線
  int px = 0, py = 0;
  for (int t = -2700; t <= 5580; t += 60) {
    sat.findsat((unsigned long)(now + t));
    int x = mx(sat.satLon), y = my(sat.satLat);
    if (t > -2700 && abs(x - px) < MAP_W / 2 && (t <= 0 || (t / 60) % 2))
      canvas.drawLine(px, py, x, y, t <= 0 ? TFT_DARKGREY : TFT_YELLOW);
    px = x; py = y;
  }
  sat.findsat((unsigned long)now);

  // 可視範囲(この円内からISSが地平線上に見える)
  double lat = sat.satLat * DEG_TO_RAD, r = acos(6371.0 / (6371.0 + sat.satAlt));
  for (int az = 0; az < 360; az += 4) {
    double c = az * DEG_TO_RAD;
    double p = asin(sin(lat) * cos(r) + cos(lat) * sin(r) * cos(c));
    double dl = atan2(sin(c) * sin(r) * cos(lat), cos(r) - sin(lat) * sin(p));
    double lon = fmod(sat.satLon + dl * RAD_TO_DEG + 540.0, 360.0) - 180.0;
    canvas.drawPixel(mx(lon), my(p * RAD_TO_DEG), TFT_ORANGE);
  }

  canvas.fillCircle(mx(OBS_LON), my(OBS_LAT), 2, TFT_CYAN);
  int x = mx(sat.satLon), y = my(sat.satLat);
  canvas.drawFastHLine(x - 8, y, 17, TFT_WHITE);
  canvas.fillRect(x - 9, y - 3, 3, 7, TFT_WHITE);
  canvas.fillRect(x + 7, y - 3, 3, 7, TFT_WHITE);
  canvas.fillRect(x - 4, y - 4, 9, 9, TFT_RED);
}

void draw(time_t now) {
  drawPassScreen();   // パスの計算と本体ディスプレイの描画
  canvas.fillScreen(TFT_BLACK);
  drawMap(now);
  struct tm tmv;
  localtime_r(&now, &tmv);
  char buf[32];
  strftime(buf, sizeof(buf), "%m/%d %H:%M:%S JST", &tmv);

  canvas.setTextColor(TFT_WHITE);
  canvas.setCursor(4, 166);
  canvas.printf("ISS  %s", buf);
  canvas.setCursor(4, 182);
  canvas.printf("Lat %+6.2f   Lon %+7.2f", sat.satLat, sat.satLon);
  canvas.setCursor(4, 196);
  canvas.printf("Alt %4.0f km  Vel %.2f km/s", sat.satAlt, sqrt(398600.4 / (6371.0 + sat.satAlt)));
  canvas.setTextColor(sat.satEl > 0 ? TFT_GREEN : TFT_LIGHTGREY);
  canvas.setCursor(4, 210);
  canvas.printf("Az %3.0f  El %+3.0f  Range %5.0f km", sat.satAz, sat.satEl, sat.satDist);

  canvas.setTextColor(TFT_YELLOW);
  canvas.setCursor(4, 226);
  if (passCount) {
    passinfo& pass = passes[0];
    time_t s = jdToUnix(pass.jdstart);
    localtime_r(&s, &tmv);
    strftime(buf, sizeof(buf), "%m/%d %H:%M", &tmv);
    long left = s - now;
    if (left > 0) canvas.printf("Next %s max%2.0f  T-%ld:%02ld", buf, pass.maxelevation, left / 3600, left / 60 % 60);
    else canvas.printf("PASS NOW!  max El %2.0f", pass.maxelevation);
  } else canvas.print("No pass found");
  canvas.pushSprite(0, 0);

}

void setup() {
  auto cfg = M5.config();
  M5Cardputer.begin(cfg, true);
  M5Cardputer.Display.setRotation(0);  // 本体LCDの向き(0〜3)
  M5Cardputer.Display.setTextSize(1.5);

  lcd.init();
  lcd.setRotation(1);   // 逆さまなら 3
  lcd.setBrightness(180);
  canvas.setColorDepth(8);   // PSRAMなしのため8bit
  if (!canvas.createSprite(320, 240)) { status("Sprite alloc failed"); while (true) delay(1000); }

  status("Connecting WiFi...");
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  configTzTime("JST-9", "ntp.nict.jp", "pool.ntp.org");
  status("Waiting for time (NTP)...");
  while (time(nullptr) < 1700000000) delay(500);

  setupPassScreen();
  prefs.begin("iss", false);
  fetchedAt = prefs.getULong("at", 0);
  String cached = prefs.getString("tle", "");
  if (cached.length()) applyTle(cached);
  if (!hasTle || time(nullptr) - fetchedAt > 2 * 3600) fetchTle();
  M5Cardputer.Display.fillScreen(TFT_BLACK);
}

void loop() {
  M5Cardputer.update();
  time_t now = time(nullptr);

  if (M5Cardputer.Keyboard.isChange() && M5Cardputer.Keyboard.isPressed()) {
    if (M5Cardputer.Keyboard.isKeyPressed('i')) lcd.invertDisplay(inverted = !inverted);
    if (M5Cardputer.Keyboard.isKeyPressed('t') && now - fetchedAt > 2 * 3600) {
      fetchTle();
      M5Cardputer.Display.fillScreen(TFT_BLACK);
    }
  }

  bool stale = !hasTle || now - fetchedAt > 6 * 3600;
  if (stale && millis() - lastTry > 30UL * 60 * 1000) {
    fetchTle();
    M5Cardputer.Display.fillScreen(TFT_BLACK);
  }

  static time_t lastDraw = 0;
  if (hasTle && now != lastDraw) {
    lastDraw = now;
    draw(now);
  }
  delay(20);
}
