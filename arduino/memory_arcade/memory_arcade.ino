/*
  Memory Arcade - Simon memory game (Computer Toolkit, Tier 2)

  The LEDs show a growing sequence of colours, the player repeats it with
  the 4 buttons. Node-RED keeps the scores and the statistics.

  Start a game: wave your hand in front of the ultrasonic sensor,
                press the joystick, or flip the switch on the dashboard.
  Choose a mode (while idle): push the joystick left/right
                or use the dropdown on the dashboard.
                0 = Klassiek, 1 = Omgekeerd (repeat backwards), 2 = Snel

  Arduino -> Node-RED (9600 baud, one line per message)
    D;L=512;P=700;U=23.4;G=2;M=0;V=450;S=5        status, 2x per second
        L ldr raw 0-1023, P potentiometer raw 0-1023, U distance cm,
        G state (0 idle,1 show,2 input,3 over,4 win), M mode, V ms per note, S sequence length
    E;START;M=0                                   a game starts
    E;PRESS;I=3;C=1;X=1;MS=412                    a button press (C expected, X pressed colour)
    E;TIMEOUT;I=3;C=1                             too slow
    E;OVER;N=6;M=0                                game over, N = rounds completed
  Node-RED -> Arduino
    C;START=1|0  C;MODE=0|1|2  C;TMO=ms  C;DARK=pct  C;SOUND=1|0  C;RESET=1

  Colours: 0 red, 1 green, 2 blue, 3 yellow.
  Libraries: none (only built-in Arduino functions).
  The LEDs sit on PWM pins so the LDR can dim them at night.
*/

// ===== PINS =====
const uint8_t LED_PIN[4] = {5, 6, 9, 10};   // red, green, blue, yellow (PWM pins)
const uint8_t BTN_PIN[4] = {2, 3, 4, 7};    // buttons to GND (internal pull-up)
const uint8_t PIN_BUZZ = 8;                 // passive buzzer
const uint8_t PIN_TRIG = 11, PIN_ECHO = 13; // HC-SR04
const uint8_t PIN_JSW  = 12;                // joystick button
const uint8_t PIN_LDR = A0, PIN_POT = A1, PIN_JX = A2, PIN_SEED = A5;

// ===== SETTINGS =====
const uint16_t NOTE_HZ[4] = {262, 330, 392, 523};
const uint8_t MAX_LEN = 32;
const unsigned long STATUS_MS = 500, DIST_MS = 200, SENSOR_MS = 100;
const float WAVE_CM = 15.0;                 // hand closer than this = start
const unsigned long WAVE_HOLD_MS = 400;
const unsigned long IDLE_LOCK_MS = 1500;    // ignore waves right after a game

// ===== STATE =====
enum State : uint8_t { S_IDLE = 0, S_SHOW = 1, S_INPUT = 2, S_OVER = 3, S_WIN = 4 };
State state = S_IDLE;

uint8_t seq[MAX_LEN];
uint8_t len = 0;
uint8_t mode = 0, gameMode = 0;             // selected mode / mode of the running game
unsigned long timeoutMs = 5000;             // adjustable from the dashboard
uint8_t darkPct = 25;                       // adjustable: below this light % = night mode
bool soundOn = true;

int ldrRaw = 0, potRaw = 0;
float distCm = 0;
unsigned int stepMs = 450;
uint8_t brightness = 255;

uint8_t showIdx = 0, inIdx = 0, animStep = 0;
bool showLedOn = false;
unsigned long tNext = 0, tPrompt = 0, tIdle = 0, ledOffAt = 0, modeFlashUntil = 0;
unsigned long tSensor = 0, tDist = 0, tStatus = 0;

bool btnLast[4] = {false, false, false, false};
bool btnStable[4] = {false, false, false, false};
unsigned long btnSince[4] = {0, 0, 0, 0};

// ===== SETUP / LOOP =====
void setup() {
  Serial.begin(9600);
  for (uint8_t i = 0; i < 4; i++) {
    pinMode(LED_PIN[i], OUTPUT);
    pinMode(BTN_PIN[i], INPUT_PULLUP);
  }
  pinMode(PIN_BUZZ, OUTPUT);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_JSW, INPUT_PULLUP);
  randomSeed(analogRead(PIN_SEED));          // floating pin = random seed
  readSensors();
  enterIdle();
}

void loop() {                                // only schedules tasks, never blocks
  unsigned long now = millis();
  if (now - tSensor >= SENSOR_MS) { tSensor = now; readSensors(); }
  if (state != S_INPUT && now - tDist >= DIST_MS) { tDist = now; readDistance(); }
  if (now - tStatus >= STATUS_MS) { tStatus = now; sendStatus(); }
  readSerialCommands();
  int pressed = readButtons();
  switch (state) {
    case S_IDLE:  updateIdle(now);           break;
    case S_SHOW:  updateShow(now);           break;
    case S_INPUT: updateInput(now, pressed); break;
    case S_WIN:   updateWin(now);            break;
    case S_OVER:  updateOver(now);           break;
  }
}

// ===== SENSORS =====
void readSensors() {
  ldrRaw = analogRead(PIN_LDR);              // 10-bit ADC: 0..1023
  potRaw = analogRead(PIN_POT);
  int lightPct = (int)(ldrRaw * 100L / 1023);
  brightness = (lightPct < darkPct) ? 60 : 255;          // automatic night mode
  stepMs = map(potRaw, 0, 1023, 800, 200);               // knob = speed
  if (gameMode == 2 && state != S_IDLE) stepMs = stepMs * 6 / 10;   // fast mode
}

void readDistance() {                        // HC-SR04: echo time (us) / 58 = cm
  digitalWrite(PIN_TRIG, LOW);  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH); delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);
  unsigned long us = pulseIn(PIN_ECHO, HIGH, 12000UL);
  if (us == 0) { distCm = 0; return; }       // 0 = nothing in range
  distCm = us / 58.0;
}

int readButtons() {                          // debounced, returns index of a new press or -1
  int pressed = -1;
  unsigned long now = millis();
  for (uint8_t i = 0; i < 4; i++) {
    bool raw = (digitalRead(BTN_PIN[i]) == LOW);
    if (raw != btnLast[i]) { btnLast[i] = raw; btnSince[i] = now; }
    if (now - btnSince[i] > 25 && raw != btnStable[i]) {
      btnStable[i] = raw;
      if (raw && pressed < 0) pressed = i;
    }
  }
  return pressed;
}

// ===== OUTPUT HELPERS =====
void ledOn(uint8_t i)  { analogWrite(LED_PIN[i], brightness); }
void allLedsOff()      { for (uint8_t i = 0; i < 4; i++) analogWrite(LED_PIN[i], 0); }
void allLedsOn()       { for (uint8_t i = 0; i < 4; i++) ledOn(i); }
void playTone(unsigned int hz, unsigned int ms) { if (soundOn) tone(PIN_BUZZ, hz, ms); }

// ===== GAME LOGIC =====
uint8_t expectedColor(uint8_t i) {           // reverse mode: repeat the sequence backwards
  return (gameMode == 1) ? seq[len - 1 - i] : seq[i];
}

void addColor() { if (len < MAX_LEN) seq[len++] = random(0, 4); }

void enterIdle() {
  state = S_IDLE; len = 0; ledOffAt = 0;
  allLedsOff();
  tIdle = millis();
}

void startGame() {
  if (state != S_IDLE) return;
  gameMode = mode;
  len = 0;
  addColor();
  Serial.print("E;START;M="); Serial.println(gameMode);
  enterShow();
}

void enterShow() {
  state = S_SHOW; showIdx = 0; showLedOn = false; ledOffAt = 0;
  allLedsOff();
  tNext = millis() + 600;
}

void enterInput() {
  state = S_INPUT; inIdx = 0;
  allLedsOff();
  tPrompt = millis();
}

void gameOver(uint8_t score) {
  state = S_OVER; animStep = 0; tNext = millis(); ledOffAt = 0;
  Serial.print("E;OVER;N="); Serial.print(score);
  Serial.print(";M="); Serial.println(gameMode);
}

void updateIdle(unsigned long now) {
  readJoystick(now);
  if (now < modeFlashUntil) { allLedsOff(); ledOn(mode); }   // LED n = mode n
  else allLedsOff();
  if (now - tIdle > IDLE_LOCK_MS) checkWave(now);
}

void readJoystick(unsigned long now) {       // left/right = choose mode, press = start
  static bool armed = true;
  static bool lastSw = HIGH;
  int x = analogRead(PIN_JX);
  if (x > 400 && x < 600) armed = true;
  else if (armed && (x > 800 || x < 200)) {
    mode = (x > 800) ? (mode + 1) % 3 : (mode + 2) % 3;
    armed = false;
    modeFlashUntil = now + 700;
    playTone(NOTE_HZ[mode], 100);
  }
  bool sw = digitalRead(PIN_JSW);
  if (lastSw == HIGH && sw == LOW) startGame();
  lastSw = sw;
}

void checkWave(unsigned long now) {          // hand close to the sensor for a moment
  static unsigned long since = 0;
  bool nearHand = (distCm > 2 && distCm < WAVE_CM);
  if (!nearHand) { since = 0; return; }
  if (since == 0) since = now;
  else if (now - since > WAVE_HOLD_MS) { since = 0; startGame(); }
}

void updateShow(unsigned long now) {         // plays the sequence without blocking
  if (now < tNext) return;
  if (!showLedOn) {
    if (showIdx >= len) { enterInput(); return; }
    uint8_t c = seq[showIdx];                 // always shown in original order
    ledOn(c);
    playTone(NOTE_HZ[c], stepMs);
    showLedOn = true;
    tNext = now + stepMs;
  } else {
    allLedsOff();
    showLedOn = false;
    showIdx++;
    tNext = now + stepMs / 3;
  }
}

void updateInput(unsigned long now, int pressed) {
  if (ledOffAt && now >= ledOffAt) { allLedsOff(); ledOffAt = 0; }

  if (now - tPrompt > timeoutMs) {            // too slow = game over
    Serial.print("E;TIMEOUT;I="); Serial.print(inIdx + 1);
    Serial.print(";C="); Serial.println(expectedColor(inIdx));
    gameOver(len - 1);
    return;
  }
  if (pressed < 0) return;

  uint8_t expected = expectedColor(inIdx);
  unsigned long ms = now - tPrompt;           // reaction time for this press
  Serial.print("E;PRESS;I="); Serial.print(inIdx + 1);
  Serial.print(";C="); Serial.print(expected);
  Serial.print(";X="); Serial.print(pressed);
  Serial.print(";MS="); Serial.println(ms);

  ledOn(pressed);
  playTone(NOTE_HZ[pressed], 150);
  ledOffAt = now + 150;

  if (pressed != expected) { gameOver(len - 1); return; }
  inIdx++;
  tPrompt = now;
  if (inIdx >= len) {                         // round completed
    state = S_WIN; tNext = now + 600; ledOffAt = 0;
    allLedsOn();
    playTone(NOTE_HZ[3], 300);
  }
}

void updateWin(unsigned long now) {
  if (now < tNext) return;
  allLedsOff();
  if (len >= MAX_LEN) { gameOver(len); return; }   // maximum reached = perfect game
  addColor();
  enterShow();
}

void updateOver(unsigned long now) {         // 3 red-ish blinks with a low tone, then idle
  if (now < tNext) return;
  if (animStep >= 6) { enterIdle(); return; }
  if (animStep % 2 == 0) { allLedsOn(); playTone(120, 200); }
  else allLedsOff();
  animStep++;
  tNext = now + 250;
}

// ===== SERIAL PROTOCOL =====
void sendStatus() {
  Serial.print("D;L="); Serial.print(ldrRaw);
  Serial.print(";P=");  Serial.print(potRaw);
  Serial.print(";U=");  Serial.print(distCm, 1);
  Serial.print(";G=");  Serial.print((uint8_t)state);
  Serial.print(";M=");  Serial.print(mode);
  Serial.print(";V=");  Serial.print(stepMs);
  Serial.print(";S=");  Serial.println(len);
}

void readSerialCommands() {
  static char buf[40];
  static uint8_t n = 0;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n') { buf[n] = 0; handleCommand(buf); n = 0; }
    else if (c != '\r' && n < sizeof(buf) - 1) buf[n++] = c;
  }
}

bool isKey(const char* key, size_t keyLen, const char* name) {
  return strlen(name) == keyLen && strncmp(key, name, keyLen) == 0;
}

void handleCommand(const char* cmd) {        // format: C;KEY=value
  if (strncmp(cmd, "C;", 2) != 0) return;
  const char* key = cmd + 2;
  const char* eq = strchr(key, '=');
  if (!eq) return;
  size_t keyLen = eq - key;
  const char* val = eq + 1;

  if      (isKey(key, keyLen, "START")) { if (atoi(val)) startGame(); else enterIdle(); }
  else if (isKey(key, keyLen, "MODE"))  { mode = constrain(atoi(val), 0, 2); }
  else if (isKey(key, keyLen, "TMO"))   { timeoutMs = constrain(atol(val), 1000L, 10000L); }
  else if (isKey(key, keyLen, "DARK"))  { darkPct = constrain(atoi(val), 0, 100); }
  else if (isKey(key, keyLen, "SOUND")) { soundOn = (atoi(val) != 0); if (!soundOn) noTone(PIN_BUZZ); }
  else if (isKey(key, keyLen, "RESET")) { enterIdle(); }
}
