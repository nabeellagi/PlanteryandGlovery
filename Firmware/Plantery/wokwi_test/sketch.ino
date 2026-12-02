#include <Wire.h>
#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <Adafruit_FT6206.h>

#define TFT_CS D1
#define TFT_DC D2
#define TFT_RST D3
#define TFT_SCK D8
#define TFT_MISO D9
#define TFT_MOSI D10
#define I2C_SDA D4
#define I2C_SCL D5

#define SOIL_PIN D0

// ================= SETTINGS ===================

#define SECOND_PER_MINUTE 60
#define DEFAULT_MINUTES 30
#define MIN_MINUTES 5
#define MAX_MINUTES 60

#define AUTO_RESTART 0
#define ALARM_BLINK 0
#define SHOW_HINTS 0
#define DEBUG_TOUCH 1

// Touch calibration
#define TOUCH_SWAP_XY 0
#define TOUCH_FLIP_X 1
#define TOUCH_FLIP_Y 1

#define TFT_W 240
#define TFT_H 320


#define SOIL_DRY_RAW 3100
#define SOIL_WET_RAW 1300

#define SOIL_DRY_BELOW 30      // moisture % below this  -> soil is DRY  (show WATER ME)
#define SOIL_MOIST_ABOVE 40    // moisture % above this  -> soil is MOIST (leave WATER ME)

#define SOIL_SAMPLE_MS 250     // how often the sensor is read
#define SOIL_CONFIRM_MS 2000   // a change must hold this long before it counts (debounce)


#define RESUME_ALARM_AFTER_WATER 1

#define DEBUG_SOIL 1

// =============== OBJECTS / STATE ==================

Adafruit_ILI9341 tft(&SPI, TFT_DC, TFT_CS, TFT_RST);
Adafruit_FT6206 ts;

enum Screen { SCR_MAIN, SCR_EDIT, SCR_ALARM, SCR_WATER };
Screen screen = SCR_MAIN;

uint16_t YELLOW, BLACK;
uint16_t fgCol, bgCol;

int exerciseMinutes = DEFAULT_MINUTES;
int editMinutes = DEFAULT_MINUTES;
int32_t remainingSec = DEFAULT_MINUTES * SECOND_PER_MINUTE;
bool running = false;
uint32_t lastTickMs = 0;

bool alarmInv = false;
uint32_t lastBlink = 0;

// Touch Tracking
bool touchDown = false;
uint32_t touchDownAt = 0, touchLastSeen = 0, lastRepeat = 0;

// Soil / Water state
bool soilDry = false;
int soilPct = 100;
bool soilChanging = false;
uint32_t soilChangeAt = 0;
uint32_t lastSoilSample = 0;
uint32_t lastSoilPrint = 0;
bool exerciseAlarmPending = false;

// ==================== LAYOUT CONSTANTS ================

// MAIN

#define TIME_Y 129
#define START_X 58
#define RESET_X 179
#define ROW1_Y 234
#define ROW2_Y 277

// EDIT
#define NUM_X  77
#define NUM_Y 168
#define PLUS_X 91
#define MINUS_X 142
#define PM_Y 249

const int WATER_ROWS_Y[5] = { 52, 108, 165, 222, 279 };


// ======================= HELPERS =========================

int32_t durationSec() { return (int32_t)exerciseMinutes * SECOND_PER_MINUTE; };

void setTheme(bool inverted) {
  fgCol = inverted ? YELLOW : BLACK;
  bgCol = inverted ? BLACK : YELLOW;
}

void drawText(const char *txt, int cx, int cy, uint8_t size, bool bold = true){
  int16_t x1, y1;
  uint16_t w, h;

  tft.setTextSize(size);
  tft.getTextBounds(txt, 0, 0, &x1, &y1, &w, &h);
  
  int x = cx - (int)w / 2 - x1;
  int y = cy - (int)h / 2 - y1;

  tft.setTextColor(fgCol);
  tft.setCursor(x, y);
  tft.print(txt);

  if(bold){
    int off = size / 3;
    if(off < 1) off = 1;
    tft.setCursor(x + off, y);
    tft.print(txt);
  }
}

bool inBox(int x, int y, int cx, int cy, int w, int h){
  return (x >= cx - w / 2 && x <= cx + w / 2 && y >= cy - h / 2 && y <= cy + h / 2);
}


// ====================== SCREENS ==============

// ---------------------- MAIN SCREEN --------------------

void drawTime() {
  char buf[8];
  int m = remainingSec / 60;
  int s = remainingSec % 60;

  snprintf(buf, sizeof(buf), "%02d:%02d", m, s);
  tft.fillRect(0, 98, TFT_W, 62, bgCol);
  drawText(buf, TFT_W / 2, TIME_Y, 6);
}

// Underline current state
void drawMarks() {
  tft.fillRect(START_X - 32, ROW1_Y + 11, 64, 3, bgCol);
  tft.fillRect(START_X - 32, ROW2_Y + 11, 64, 3, bgCol);

  bool paused = !running && remainingSec > 0 && remainingSec < durationSec();

  if (running) tft.fillRect(START_X - 30, ROW1_Y + 11, 60, 3, fgCol);
  else if (paused) tft.fillRect(START_X - 30, ROW2_Y + 11, 60, 3, fgCol);
}

void drawMain(){
  setTheme(false);

  tft.fillScreen(bgCol);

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
  tft.fillRect(0, 132, 133, 74, bgCol);
  drawText(buf, NUM_X, NUM_Y, 9);
}

void drawEdit(){
  setTheme(false);

  tft.fillScreen(bgCol);

  drawText("EXERCISE", TFT_W / 2, 40, 3);
  drawText("EVERY?", TFT_W / 2, 78, 3);

  drawEditNumber();

  drawText("minutes", 175, 181, 2);

  // Add and subtract time

  // Plus
  tft.fillRect(80, 246, 22, 6, BLACK);
  tft.fillRect(88, 238, 6, 22, BLACK);
  // Minus
  tft.fillRect(131, 246, 22, 6, BLACK);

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
  setTheme(alarmInv);
  tft.fillScreen(bgCol);

  drawText("EXERCISE", TFT_W / 2, 85, 4);
  drawText("TIME!", TFT_W / 2, 134, 4);
  drawText("START", TFT_W / 2, 210, 3);
}

void startAlarm() {
  screen = SCR_ALARM;
  alarmInv = false;
  lastBlink = millis();
  drawAlarm();
}


// -------------------- WATER ME SCREEN -------------------

void drawWater(){
  setTheme(false);
  tft.fillScreen(bgCol);

  for(int i = 0; i < 5; i++){
    drawText("WATER ME!", TFT_W / 2, WATER_ROWS_Y[i], 4);
  }
}

void startWater(){
  if(screen == SCR_ALARM) exerciseAlarmPending = true;
  running = false;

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

  YELLOW = tft.color565(233, 250, 103);
  BLACK = ILI9341_BLACK;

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