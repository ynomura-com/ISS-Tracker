// 本体ディスプレイ: 現在の方位・仰角と可視パス(main.cppから一度だけinclude)
#pragma once

M5Canvas passSpr(&M5Cardputer.Display);
passinfo passes[3];
int passCount = 0;
unsigned long passTle = 0;   // 計算に使ったTLEの取得時刻
time_t passCalcAt = 0;

time_t jdToUnix(double jd) { return (time_t)((jd - 2440587.5) * 86400.0); }

const char* azName(double az) {
  static const char* n[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
  return n[(int)((az + 22.5) / 45.0) % 8];
}

void jst(time_t t, const char* fmt, char* out, size_t len) {
  t += 9 * 3600;
  struct tm tmv;
  gmtime_r(&t, &tmv);
  strftime(out, len, fmt, &tmv);
}

void calcPasses(time_t now) {
  passCount = 0;
  sat.initpredpoint((unsigned long)(now - 900), 0.0);  // 進行中のパスも拾う
  for (int i = 0; i < 6 && passCount < 3; i++) {
    passinfo p;
    if (!sat.nextpass(&p, 100, false, MIN_PASS_EL)) break;
    if (jdToUnix(p.jdstop) > now) passes[passCount++] = p;
  }
  passTle = fetchedAt;
  passCalcAt = now;
}

// バッテリー残量(電圧からの推定値)。10秒ごとに読み直す
void drawBattery(M5Canvas& g, int y) {
  static int level = -1;
  static uint32_t readAt = 0;
  if (readAt == 0 || millis() - readAt > 10000) {
    level = M5Cardputer.Power.getBatteryLevel();
    readAt = millis();
  }
  if (level < 0) return;
  char s[8];
  snprintf(s, sizeof(s), "%d%%", level);
  g.setTextColor(level > 50 ? TFT_GREEN : level > 20 ? TFT_YELLOW : TFT_RED);
  g.drawString(s, g.width() - g.textWidth(s), y);
}

void drawPassScreen() {
  time_t now = time(nullptr);
  bool old = passCount ? jdToUnix(passes[0].jdstop) < now : now - passCalcAt > 3600;
  if (passCalcAt == 0 || passTle != fetchedAt || old) calcPasses(now);
  sat.findsat((double)now / 86400.0 + 2440587.5);  // 現在値に戻す

  auto& g = passSpr;
  g.fillScreen(TFT_BLACK);
  g.setCursor(0, 0);
  g.setTextColor(sat.satEl > 0 ? TFT_GREEN : TFT_WHITE);
  g.printf("Az %3.0f %-2s El %+3.0f\n", sat.satAz, azName(sat.satAz), sat.satEl);
  g.printf("Range %5.0f km\n\n", sat.satDist);

  char a[20], b[12];
  if (passCount == 0) {
    g.println("No pass found");
  } else {
    passinfo& p = passes[0];
    time_t start = jdToUnix(p.jdstart), stop = jdToUnix(p.jdstop);
    g.setTextColor(TFT_YELLOW);
    long left = start - now;
    if (left > 0) g.printf("NEXT  T-%ld:%02ld:%02ld\n", left / 3600, left / 60 % 60, left % 60);
    else g.println("PASS NOW!");
    jst(start, "%m/%d %H:%M", a, sizeof(a));
    jst(stop, "%H:%M", b, sizeof(b));
    g.printf("%s - %s\n", a, b);
    g.printf("Max El %2.0f (%s)\n", p.maxelevation, azName(p.azmax));
    g.printf("Dir %s > %s\n\n", azName(p.azstart), azName(p.azstop));

    g.setTextColor(TFT_LIGHTGREY);
    for (int i = 1; i < passCount; i++) {
      jst(jdToUnix(passes[i].jdstart), "%m/%d %H:%M", a, sizeof(a));
      g.printf("%s  El %2.0f\n", a, passes[i].maxelevation);
    }
  }
  drawBattery(g, g.fontHeight());  // 2行目の右端
  g.pushSprite(0, 0);
}

void setupPassScreen() {
  auto& d = M5Cardputer.Display;
  int w = min((int)d.width(), 240), h = min((int)d.height(), 135);
  passSpr.setColorDepth(8);
  passSpr.createSprite(w, h);
  passSpr.setTextSize(w >= 240 ? 1.5 : 1);
  sat.site(OBS_LAT, OBS_LON, OBS_ALT);
}
