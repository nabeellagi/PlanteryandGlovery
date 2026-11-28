#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32
#define OLED_ADDR 0x3C

#define BTN_PIN D1 


// TUNEABLES 
const unsigned long SESSION_MS = 60 * 1000;
const unsigned long STOP_MS = 3 * 1000;
const unsigned long COOLDOWN_MS = 3 * 1000;
const unsigned long TRY_AGAIN_MS = 2 * 1000;
const unsigned long DONE_MS = 4 * 1000;

const float ACC_THRESH = 2.0;
const float GYRO_THRESH = 1.5;

const int REPS_NEEDED = 1;
const unsigned long REP_WINDOW = 3000;
const unsigned long REP_MIN_GAP = 200;

Adafruit_MPU6050 mpu;
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

enum State {
  IDLE,
  WAIT_MOVE,
  EXERCISING,
  COOLDOWN, 
  TRY_AGAIN,
  DONE
};

State state = IDLE;

unsigned long stateStart = 0;
unsigned long sessionStart = 0;
unsigned long lastMoveTime = 0;
unsigned long lastRepTime = 0;
unsigned long lastSample = 0;
unsigned long lastDraw = 0;

unsigned long repTimes[REPS_NEEDED] = {0};
int repIdx = 0;

bool wasMoving = false;
bool movingNow = false;

bool lastBtn = HIGH;
unsigned long lastBtnChange = 0;

// HELPER FUNCS

void setState(State s) {
  state = s;
  stateStart = millis();
}

void resetReps() {
  for(int i = 0; i < REPS_NEEDED; i++) repTimes[i] = 0;
  repIdx = 0;
  wasMoving = false;
}

// Draw one or two lines
void showScreen(const char* l1, const char* l2 = "", uint8_t size = 1) {
  display.clearDisplay();
  display.setTextSize(size);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println(l1);
  if(size == 1) display.setCursor(0, 16);
  display.println(l2);
  display.display();
}

// ESP-NOW PLACEHOLDER
bool startRequested = false;
void onStartSignal() { startRequested = true; };

bool buttonPressed() {
  bool b = digitalRead(BTN_PIN);
  bool pressed = false;

  if(b != lastBtn && millis() - lastBtnChange > 50){
    lastBtnChange = millis();
    if (b == LOW) pressed = true;
    lastBtn = b;
  }
  return pressed;
}

bool updateMotion() {
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  float accMag = sqrt(a.acceleration.x * a.acceleration.x +
  a.acceleration.y * a.acceleration.y +
  a.acceleration.z * a.acceleration.z);

  float gyroMag = sqrt(g.gyro.x * g.gyro.x +
  g.gyro.y * g.gyro.y +
  g.gyro.z * g.gyro.z);

  movingNow = (fabs(accMag - 9.81) > ACC_THRESH) || (gyroMag > GYRO_THRESH);
  unsigned long now = millis();

  if (movingNow) lastMoveTime = now;

  // Count rep on each rising edge of a movement
  bool detected = false;
  if(movingNow && !wasMoving && now - lastRepTime > REP_MIN_GAP) {
    lastRepTime = now;
    repTimes[repIdx] = now;
    repIdx = (repIdx + 1)%REPS_NEEDED;
    unsigned long oldest = repTimes[repIdx];
    if (oldest != 0 && now - oldest <= REP_WINDOW) detected = true;
  }
  wasMoving = movingNow;
  return detected;
}


void setup() {
  Serial.begin(115200);
  pinMode(BTN_PIN, INPUT_PULLUP);

  Wire.begin(D4, D5);

  if(!mpu.begin(0x68, &Wire)) {
    Serial.println("Failed to find MPU6050");
    while(1) {
      delay(10);
    }
  }

  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);

  if(!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)){
    Serial.println("Failed to find OLED");
    while(1){
      delay(10);
    }
  }

  showScreen("GLOVERY!", "Waiting for signal..");
  delay(1000);
  setState(IDLE);
}

void loop() {
  unsigned long now = millis();

  bool exerciseDetected = false;
  if(now - lastSample >= 20) {
    lastSample = now;
    exerciseDetected = updateMotion();
  }

  switch(state){

    case IDLE:
      if(buttonPressed() || startRequested) {
        startRequested = false;
        resetReps();
        setState(WAIT_MOVE);
      }
    break;

    case WAIT_MOVE:
      if(exerciseDetected){
        sessionStart = now;
        lastMoveTime = now;
        setState(EXERCISING);
      }
    break;

    case EXERCISING:
      if(now - sessionStart >= SESSION_MS) { // SESSION OVER
        setState(DONE);
      }else if(now - lastMoveTime >= STOP_MS){ // Stopped for 3s
        setState(COOLDOWN);
      }
    break;

    case COOLDOWN:
      if(now - sessionStart >= SESSION_MS){
        setState(DONE);
      }else if(movingNow){
        setState(EXERCISING);
      }else if(now - stateStart >= COOLDOWN_MS){
        setState(TRY_AGAIN);
      }
    break;

    case TRY_AGAIN:
      if(now - stateStart >= TRY_AGAIN_MS) {
        resetReps();
        setState(WAIT_MOVE);
      }
    break;

    case DONE:
      if(now - stateStart >= DONE_MS) setState(IDLE);
    break;

  }

  if(now - lastDraw >= 100){
    lastDraw = now;
    char buf[40];

    switch(state){
      case IDLE:
        showScreen("GLOVERY", "Press btn to start");
      break;

      case WAIT_MOVE:
        showScreen("EXERCISE START", "Sorry to keep you waiting!~");
      break;

      case EXERCISING: {
        int left = (SESSION_MS - (now - sessionStart)) / 1000;
        snprintf(buf, sizeof(buf), "Keep going princess! Time left : %d", left);
        showScreen("EXERCISE DETECTED!", buf);
      }
      break;

      case COOLDOWN: {
        int left = (COOLDOWN_MS -  (now - stateStart)) / 1000 + 1;
        snprintf(buf, sizeof(buf), "Keep going... %d", left);
        showScreen("YOU GOT THIS", buf);
      }
      break;

      case TRY_AGAIN:
        showScreen("TRY AGAIN!");
      break;

      case DONE:
        showScreen("YOU DID IT!");
      break;
    }
  }
}
