#include <Wire.h>
#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <Adafruit_FT6206.h>

#include "image.h"

#define TFT_CS D1
#define TFT_DC D2
#define TFT_RST D3
#define TFT_SCK D8
#define TFT_MISO D9
#define TFT_MOSI D10
#define I2C_SDA D4
#define I2C_SCL D5

// Soil moisture sensor (potentiometer in Wokwi, capacitive sensor AOUT on real hardware)
// D0 = GPIO1 = ADC1 channel 0 (ADC1 is safe to use with WiFi)
#define SOIL_PIN D0

// ================= SETTINGS ===================

#define SECOND_PER_MINUTE 60
#define DEFAULT_MINUTES 30
#define MIN_MINUTES 5
#define MAX_MINUTES 60

#define AUTO_RESTART 0
#define SHOW_HINTS 0
#define DEBUG_TOUCH 1

// Touch calibration
#define TOUCH_SWAP_XY 0
#define TOUCH_FLIP_X 1
#define TOUCH_FLIP_Y 1

#define TFT_W 240
#define TFT_H 320

static_assert(sizeof(bg)/sizeof(bg[0]) >= (size_t)TFT_W*TFT_H,
  "image.h must be 240x320 RGB565");

// ----------- LOOK --------------
#define TFT_SPI_HZ 40000000
#define TEXT_SHADOW 1
static const uint16_t TXT_COL = 0xFFFF; // White 
static const uint16_t SHADOW_COL = 0x2843; // Shadow

// ---------- Soil / WATER ME settings ----------
// Raw ADC readings (0-4095). Capacitive sensors read HIGH when dry, LOW when wet.
// Potentiometer: slider toward VCC = dry, toward GND = wet.
// Calibrate these two on real hardware (reading in air = dry, reading in water = wet).
#define SOIL_DRY_RAW 3100
#define SOIL_WET_RAW 1300

// Hysteresis so the screen doesn't flicker around the threshold
#define SOIL_DRY_BELOW 30      // moisture % below this  -> soil is DRY  (show WATER ME)
#define SOIL_MOIST_ABOVE 40    // moisture % above this  -> soil is MOIST (leave WATER ME)

#define SOIL_SAMPLE_MS 250     // how often the sensor is read
#define SOIL_CONFIRM_MS 2000   // a change must hold this long before it counts (debounce)

// 1 = if the exercise alarm was interrupted, show it again once the soil is moist
// 0 = discard the interrupted alarm and go back to the main screen with a fresh timer
#define RESUME_ALARM_AFTER_WATER 1

#define DEBUG_SOIL 1

// =============== OBJECTS / STATE ==================

Adafruit_ILI9341 tft(&SPI, TFT_DC, TFT_CS, TFT_RST);
Adafruit_FT6206 ts;

#define CANVAS_W 240
#define CANVAS_H 80
GFXcanvas16 canvas(CANVAS_W, CANVAS_H);

enum Screen { SCR_MAIN, SCR_EDIT, SCR_ALARM, SCR_WATER };
Screen screen = SCR_MAIN;

int exerciseMinutes = DEFAULT_MINUTES;
int editMinutes = DEFAULT_MINUTES;
int32_t remainingSec = DEFAULT_MINUTES * SECOND_PER_MINUTE;
bool running = false;
uint32_t lastTickMs = 0;

// Touch Tracking
bool touchDown = false;
uint32_t touchDownAt = 0, touchLastSeen = 0, lastRepeat = 0;

// Soil / Water state
bool soilDry = false;                // confirmed (debounced) state
int soilPct = 100;                   // latest moisture 0-100
bool soilChanging = false;           // a different state is being confirmed
uint32_t soilChangeAt = 0;
uint32_t lastSoilSample = 0;
uint32_t lastSoilPrint = 0;
bool exerciseAlarmPending = false;   // exercise alarm was interrupted by WATER ME

// ==================== LAYOUT CONSTANTS ================

// MAIN

#define TIME_Y 129
#define START_X 58
#define RESET_X 179
#define ROW1_Y 234
#define ROW2_Y 277

#define TIME_RX 20
#define TIME_RY 96
#define TIME_RW 200
#define TIME_RH 66

// EDIT
#define NUM_X  77
#define NUM_Y 168
#define PLUS_X 91
#define MINUS_X 142
#define PM_Y 249

#define NUM_RX 0
#define NUM_RY 130
#define NUM_RW 133
#define NUM_RH 80

// WATER (5 stacked lines)
const int WATER_ROWS_Y[5] = { 52, 108, 165, 222, 279 };


// ======================= HELPERS =========================

int32_t durationSec() { return (int32_t)exerciseMinutes * SECOND_PER_MINUTE; };

bool inBox(int x, int y, int cx, int cy, int w, int h){
  return (x >= cx - w / 2 && x <= cx + w / 2 && y >= cy - h / 2 && y <= cy + h / 2);
}


// ==================== BACKGROUND n TEXT RENDERING ===============

void drawBgRect(int x, int y, int w, int h){
  if(x < 0) { w += x; x = 0;}
  if(y < 0) { h += y; y = 0;}
  if(x + w > TFT_W) w = TFT_W - x;
  if(y + h > TFT_H) h = TFT_H - y;
  if(w <= 0 || h <= 0) return;

  tft.startWrite();
  tft.setAddrWindow(x, y, w, h);
  for(int r = 0; r < h; r++){
    tft.writePixels(const_cast<uint16_t*>(&bg[(y + r) * TFT_W + x]), w);
  }
  tft.endWrite();
}

void drawBackground() {
  drawBgRect(0, 0, TFT_W, TFT_H);  
}

void drawTextTo(Adafruit_GFX &g, int ox, int oy, const char *txt,
                int cx, int cy, uint8_t size, bool bold){
  int16_t x1, y1;
  uint16_t w, h;

  g.setTextSize(size);
  g.getTextBounds(txt, 0, 0, &x1, &y1, &w, &h);

  int x = cx - ox - (int)w / 2 - x1;
  int y = cy - oy - (int)h / 2 - y1;

  int off = size / 3;
  if(off < 1) off = 1;

  auto pass = [&](int px, int py, uint16_t col){
    g.setTextColor(col);
    g.setCursor(px, py);
    g.print(txt);
    if(bold){
      g.setCursor(px + off, py);
      g.print(txt);
    }
  };

  #if TEXT_SHADOW
    int sh = (size >= 3) ? 2 : 1;
    pass(x + sh, y + sh, SHADOW_COL);
  #endif
  pass(x, y, TXT_COL);
}

void drawText(const char *txt, int cx, int cy, uint8_t size, bool bold = true){
  drawTextTo(tft, 0, 0, txt, cx, cy, size, bold);
}

void drawTextRegion(int rx, int ry, int rw, int rh, const char *txt,
                    int cx, int cy, uint8_t size, bool bold = true){
  uint16_t *buf = canvas.getBuffer();

  if(buf && rw <= CANVAS_W && rh <= CANVAS_H){
    for(int r = 0; r < rh; r++){
      memcpy(buf + r * CANVAS_W, &bg[(ry + r) * TFT_W + rx], rw * sizeof(uint16_t));
    }
    drawTextTo(canvas, rx, ry, txt, cx, cy, size, bold);

    tft.startWrite();
    tft.setAddrWindow(rx, ry, rw, rh);
    for(int r = 0; r < rh; r++){
      tft.writePixels(buf + r * CANVAS_W, rw);
    }
    tft.endWrite();
  }else{
    drawBgRect(rx, ry, rw, rh);
    drawText(txt, cx, cy, size, bold);
  }
}

// ====================== SCREENS ==============

// ---------------------- MAIN SCREEN --------------------

void drawTime() {
  char buf[8];
  int m = remainingSec / 60;
  int s = remainingSec % 60;

  snprintf(buf, sizeof(buf), "%02d:%02d", m, s);
  drawTextRegion(TIME_RX, TIME_RY, TIME_RW, TIME_RH, buf, TFT_W / 2, TIME_Y, 6);
}

// Underline current state
void drawMarks() {
  drawBgRect(START_X - 32, ROW1_Y + 11, 64, 6);
  drawBgRect(START_X - 32, ROW2_Y + 11, 64, 6);

  bool paused = !running && remainingSec > 0 && remainingSec < durationSec();

  int y = -1;
  if(running) y = ROW1_Y + 11;
  else if(paused) y = ROW2_Y + 11;
  if(y < 0) return;

  #if TEXT_SHADOW
    tft.fillRect(START_X - 30 + 1, y + 1, 60, 3, SHADOW_COL);
  #endif
    tft.fillRect(START_X - 30, y, 60, 3, TXT_COL);
}

void drawMain(){
  drawBackground();
  
  drawText("PLANTERY", TFT_W / 2, 35, 3);
  drawText("TIMER", TFT_W / 2, 62, 3);

  drawTime();
  drawText("Before Exercise", TFT_W / 2, 173, 1);

  drawText("Start", START_X, ROW1_Y, 2);
  drawText("Reset", RESET_X, ROW1_Y, 2);
  drawText("Pause", START_X, ROW2_Y, 2);
  drawText("Edit", RESET_X, ROW2_Y, 2);

  drawMarks();
}


// --------------------------------- EDIT SCREEN -----------------------

void drawEditNumber() {
  char buf[4];
  snprintf(buf, sizeof(buf), "%d", editMinutes);
  drawTextRegion(NUM_RX, NUM_RY, NUM_RW, NUM_RH, buf, NUM_X, NUM_Y, 9);
}

void drawEdit(){
  drawBackground();

  drawText("EXERCISE", TFT_W / 2, 40, 3);
  drawText("EVERY?", TFT_W / 2, 78, 3);

  drawEditNumber();

  drawText("minutes", 175, 181, 2);

  // Add and subtract time
  #if TEXT_SHADOW
    tft.fillRect(80 + 2, 246 + 2, 22, 6, SHADOW_COL);
    tft.fillRect(88 + 2, 238 + 2, 6, 22, SHADOW_COL);
    tft.fillRect(131 + 2, 246 + 2, 22, 6, SHADOW_COL);
  #endif

  tft.fillRect(80, 246, 22, 6, TXT_COL);
  tft.fillRect(88, 238, 6, 22, TXT_COL);
  tft.fillRect(131, 246, 22, 6, TXT_COL);

  drawText("Tap number to save!", TFT_W / 2, 305, 1, false);
}

void changeMinutes(int delta){
  int n = editMinutes + delta;
  if(n < MIN_MINUTES) n = MIN_MINUTES;
  if(n > MAX_MINUTES) n = MAX_MINUTES;
  if(n != editMinutes){
    editMinutes = n;
    drawEditNumber();
  }
}

// -------------------- ALARM SCREEN -------------------

void drawAlarm(){
  drawBackground();

  drawText("EXERCISE", TFT_W / 2, 85, 4);
  drawText("TIME!", TFT_W / 2, 134, 4);
  drawText("START", TFT_W / 2, 210, 3);
}

void startAlarm() {
  screen = SCR_ALARM;
  drawAlarm();
}


// -------------------- WATER ME SCREEN -------------------

void drawWater(){
  drawBackground();
  
  for(int i = 0; i < 5; i++){
    drawText("WATER ME!", TFT_W / 2, WATER_ROWS_Y[i], 4);
  }
}

// Interrupts whatever screen is showing (main, edit or exercise alarm).
void startWater(){
  // The exercise alarm was on screen: remember it so it isn't lost.
  if(screen == SCR_ALARM) exerciseAlarmPending = true;

  // Pause the exercise timer. remainingSec is kept, so Start continues from here.
  running = false;

  // Edit screen: unsaved edit is dropped (editMinutes is reloaded on the next Edit).
  screen = SCR_WATER;
  drawWater();
}

// Soil is moist again.
void endWater(){
  if(exerciseAlarmPending){
    exerciseAlarmPending = false;
#if RESUME_ALARM_AFTER_WATER
    // WATER ME went first, now let the exercise alarm have its turn.
    startAlarm();
    return;
#else
    remainingSec = durationSec();   // discard the interrupted alarm
#endif
  }

  running = false;                  // timer stays paused; user presses Start
  lastTickMs = millis();
  screen = SCR_MAIN;
  drawMain();
}


// =========== SOIL SENSOR ==============

int readSoilPercent(){
  uint32_t sum = 0;
  for(int i = 0; i < 8; i++) sum += analogRead(SOIL_PIN);   // average out noise
  int raw = sum / 8;

  // map() handles the inverted range: dry raw -> 0 %, wet raw -> 100 %
  int pct = map(raw, SOIL_DRY_RAW, SOIL_WET_RAW, 0, 100);
  return constrain(pct, 0, 100);
}

void updateSoil(uint32_t now){
  if(now - lastSoilSample < SOIL_SAMPLE_MS) return;
  lastSoilSample = now;

  soilPct = readSoilPercent();

#if DEBUG_SOIL
  if(now - lastSoilPrint >= 1000){
    lastSoilPrint = now;
    Serial.printf("Soil: %d%% (%s)\n", soilPct, soilDry ? "DRY" : "MOIST");
  }
#endif

  // Hysteresis: two different thresholds depending on the current state
  bool wantDry = soilDry ? (soilPct < SOIL_MOIST_ABOVE) : (soilPct < SOIL_DRY_BELOW);

  if(wantDry == soilDry){
    soilChanging = false;           // reading agrees with current state
    return;
  }

  // Reading disagrees: only accept it once it has held long enough
  if(!soilChanging){
    soilChanging = true;
    soilChangeAt = now;
    return;
  }
  if(now - soilChangeAt < SOIL_CONFIRM_MS) return;

  soilChanging = false;
  soilDry = wantDry;

  if(soilDry && screen != SCR_WATER) startWater();
  else if(!soilDry && screen == SCR_WATER) endWater();
}


// =========== TOUCH HANDLING ==============
bool readTouch(int16_t &x, int16_t &y){
  if(!ts.touched()) return false;

  TS_Point p = ts.getPoint();
  int16_t tx = p.x, ty = p.y;

  #if TOUCH_SWAP_XY
    int16_t t = tx, tx = ty, ty = t;
  #endif
  #if TOUCH_FLIP_X
    tx = TFT_W - 1 - tx;
  #endif
  #if TOUCH_FLIP_Y
    ty = TFT_H - 1 - ty;
  #endif

  x = tx;
  y = ty;
  return true;
}

void handlePress(int x, int y){
  switch(screen){
    case SCR_MAIN:
      if(inBox(x, y, START_X, ROW1_Y, 110, 42)) { // START
        if(!running){
          if(remainingSec <= 0) remainingSec = durationSec();
          running = true;
          lastTickMs = millis();
          drawMarks();
        }
      }else if(inBox(x, y, RESET_X, ROW1_Y, 110, 42)){ // RESET
        running = false;
        remainingSec = durationSec();
        drawTime();
        drawMarks();
      }else if(inBox(x, y, START_X, ROW2_Y, 110, 42)){ // PAUSE
        if(running){
          running = false;
          drawMarks();
        }
      }else if(inBox(x, y, RESET_X, ROW2_Y, 110, 42)){ // EDIT
        running = false;
        editMinutes = exerciseMinutes;
        screen = SCR_EDIT;
        drawEdit();
      }
    break;

    case SCR_EDIT:
      if(inBox(x, y, PLUS_X, PM_Y, 50, 60)){
        changeMinutes(+1);
      }else if(inBox(x, y, MINUS_X, PM_Y, 50, 60)){
        changeMinutes(-1);
      }else if(inBox(x, y, TFT_W / 2, NUM_Y, TFT_W, 80)){
        exerciseMinutes = editMinutes;
        remainingSec = durationSec();
        running = false;
        screen = SCR_MAIN;
        drawMain();
      }
    break;

    case SCR_ALARM:
      if(inBox(x, y, TFT_W / 2, 210, 170, 70)){
        remainingSec = durationSec();
        running = AUTO_RESTART ? true : false;
        lastTickMs = millis();
        screen = SCR_MAIN;
        drawMain();
      }
    break; 

    case SCR_WATER:
      // No buttons: this screen only closes when the soil is moist again.
    break;
  }
}

void handleHold(int x, int y, uint32_t now) {
  if(screen != SCR_EDIT) return;
  if(now - touchDownAt < 500 || now - lastRepeat < 120) return;
  if(inBox(x, y, PLUS_X, PM_Y, 50, 60)){
    lastRepeat = now;
    changeMinutes(+1);
  }else if(inBox(x, y, MINUS_X, PM_Y, 50, 60)){
    lastRepeat = now;
    changeMinutes(-1);
  }
}

void handleTouch(uint32_t now){
  int16_t x, y;

  if(readTouch(x, y)) {
    touchLastSeen = now;
    if(!touchDown){
      touchDown = true;
      touchDownAt = now;
      lastRepeat = now;
      
      handlePress(x, y);
    }else {
      handleHold(x, y, now);
    }
  } else if(touchDown && now - touchLastSeen > 80){
    touchDown = false;
  }
}

void setup(){
  Serial.begin(115200);

  SPI.begin(TFT_SCK, TFT_MISO, TFT_MOSI, TFT_CS);
  Wire.begin(I2C_SDA, I2C_SCL);

  tft.begin(20000000);
  tft.setRotation(0);

  if(!ts.begin(40)) Serial.println("Touch chip not found");

  analogReadResolution(12);
  analogSetPinAttenuation(SOIL_PIN, ADC_11db);   // full 0-3.3 V range

  remainingSec = durationSec();
  screen = SCR_MAIN;

  // If the soil is already dry at boot, go straight to WATER ME
  soilPct = readSoilPercent();
  soilDry = soilPct < SOIL_DRY_BELOW;
  if(soilDry) startWater();
  else drawMain();
}

void loop() {
  handleTouch(millis());

  uint32_t now = millis();

  // SOIL CHECK (before the countdown, so WATER ME always wins a tie)
  updateSoil(now);

  // COUNTDOWN
  if(screen == SCR_MAIN && running){
    bool changed = false;
    while((int32_t)(now - lastTickMs) >= 1000 && remainingSec > 0){
      lastTickMs += 1000UL;
      remainingSec--;
      changed = true;
    }
    if(changed) drawTime();
    if(remainingSec <= 0){
      running = false;
      startAlarm();
    }
  }
}