#include <Keypad.h>
#include <LiquidCrystal.h>
#include <avr/wdt.h>
#include <string.h>

#define LED_PIN 2
#define BACKLIGHT_PIN 3
#define BUZZER_PIN 4
#define EXPLODE_PIN -1

#define MAX_COUNTDOWN 999
#define MAX_INPUT 16

LiquidCrystal lcd(A0, A1, A2, A3, A4, A5);

const byte ROWS = 4;
const byte COLS = 4;
char keys[ROWS][COLS] = {
  { '1', '2', '3', 'A' },
  { '4', '5', '6', 'B' },
  { '7', '8', '9', 'C' },
  { '*', '0', '#', 'D' }
};
byte rowPins[ROWS] = { 5, 6, 7, 8 };
byte colPins[COLS] = { 12, 11, 10, 9 };
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

enum SystemState {
  STATE_IDLE,
  STATE_SET_TIME,
  STATE_SET_DEFUSE,
  STATE_ARMED,
  STATE_INPUT_DEFUSE,
  STATE_EXPLODED,
  STATE_DEFUSED,
  STATE_SHUTDOWN
};
SystemState currentState = STATE_IDLE;

const char* CORRECT_PASSWORD = "7355608";
char defusePassword[MAX_INPUT + 1] = "";
char inputBuffer[MAX_INPUT + 1] = "";
int inputLen = 0;

int countdownTime = 40;
int configuredTime = 40;

unsigned long previousMillis = 0;
unsigned long fastEffectMillis = 0;
unsigned long effectStartMillis = 0;
unsigned long lastHintTime = 0;
unsigned long ledOffMillis = 0;
unsigned long lastDPressMs = 0;

bool buzzerEnabled = true;
bool backlightBlinkEnabled = true;
bool ledBlinkEnabled = true;

int dPressCount = 0;

inline void explodePinInit() {
#if EXPLODE_PIN >= 0
  pinMode(EXPLODE_PIN, OUTPUT);
  digitalWrite(EXPLODE_PIN, LOW);
#endif
}
inline void explodePinSet(uint8_t level) {
#if EXPLODE_PIN >= 0
  digitalWrite(EXPLODE_PIN, level);
#else
  (void)level;
#endif
}

void clearLCDLine(byte row) {
  lcd.setCursor(0, row);
  lcd.print(F("                "));
}

void setup() {
  wdt_disable();
  MCUSR = 0;

  lcd.begin(16, 2);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BACKLIGHT_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  explodePinInit();

  randomSeed(analogRead(A6) ^ millis() ^ micros());
  digitalWrite(BACKLIGHT_PIN, HIGH);

  lcd.setCursor(0, 0);
  lcd.print(F("ENTER PASSWORD:"));
}

void loop() {
  char key = keypad.getKey();
  unsigned long currentMillis = millis();

  if (ledOffMillis > 0 && currentMillis >= ledOffMillis) {
    digitalWrite(LED_PIN, LOW);
    ledOffMillis = 0;
  }

  if (key == 'D') {
    if (currentMillis - lastDPressMs < 1000) dPressCount++;
    else dPressCount = 1;
    lastDPressMs = currentMillis;
    if (dPressCount >= 3 && currentState != STATE_EXPLODED && currentState != STATE_DEFUSED) {
      shutdownSystem();
    }
  } else if (key) {
    playKeyBeep();
  }

  switch (currentState) {
    case STATE_IDLE:
      handleIdleInput(key);
      break;

    case STATE_SET_TIME:
      handleSetTime(key);
      break;

    case STATE_SET_DEFUSE:
      handleSetDefuse(key);
      break;

    case STATE_ARMED:
    case STATE_INPUT_DEFUSE:
      {
        updateCountdown();
        if (currentState != STATE_ARMED && currentState != STATE_INPUT_DEFUSE) break;

        if (key == 'A') {
          handleRandomEvent();
          if (currentState == STATE_INPUT_DEFUSE) drawDefuseScreen();
          else if (currentState == STATE_ARMED) updateArmedDisplay();
          break;
        }

        if (key == 'C') {
          buzzerEnabled = !buzzerEnabled;
          backlightBlinkEnabled = !backlightBlinkEnabled;
          ledBlinkEnabled = !ledBlinkEnabled;
          break;
        }

        if (currentState == STATE_ARMED) {
          if (key == 'B') {
            currentState = STATE_INPUT_DEFUSE;
            inputLen = 0;
            inputBuffer[0] = '\0';
            drawDefuseScreen();
          }
        } else {
          handleDefuseInput(key);
        }
        break;
      }

    case STATE_EXPLODED:
      playExplosionEffect();
      if (key == '*') resetToIdle();
      break;

    case STATE_DEFUSED:
      if (key == '*') resetToIdle();
      break;

    case STATE_SHUTDOWN:
      break;
  }
}

void handleIdleInput(char key) {
  if (!key) return;

  if (key >= '0' && key <= '9') {
    if (inputLen < MAX_INPUT) {
      inputBuffer[inputLen++] = key;
      inputBuffer[inputLen] = '\0';
      lcd.setCursor(inputLen - 1, 1);
      lcd.print('*');
    }
  } else if (key == '*') {
    inputLen = 0;
    inputBuffer[0] = '\0';
    clearLCDLine(1);
  } else if (key == '#') {
    if (strcmp(inputBuffer, CORRECT_PASSWORD) == 0) {
      startCountdown();
    } else {
      lcd.setCursor(0, 1);
      lcd.print(F("ERR             "));
      tone(BUZZER_PIN, 200, 300);
      delay(1000);
      inputLen = 0;
      inputBuffer[0] = '\0';
      clearLCDLine(1);
    }
  } else if (key == 'A') {
    currentState = STATE_SET_TIME;
    inputLen = 0;
    inputBuffer[0] = '\0';
    lcd.clear();
    lcd.print(F("SET TIME:"));
    lcd.setCursor(0, 1);
  } else if (key == 'B') {
    currentState = STATE_SET_DEFUSE;
    inputLen = 0;
    inputBuffer[0] = '\0';
    lcd.clear();
    lcd.print(F("SET DEFUSE:"));
  } else if (key == 'C') {
    if (millis() - lastHintTime >= 3000) {
      int len = strlen(CORRECT_PASSWORD);
      if (inputLen < len) {
        char hintChar = CORRECT_PASSWORD[inputLen];
        lcd.setCursor(inputLen, 1);
        lcd.print(hintChar);
        delay(1000);
        inputBuffer[inputLen++] = hintChar;
        inputBuffer[inputLen] = '\0';
        lcd.setCursor(inputLen - 1, 1);
        lcd.print('*');
        lastHintTime = millis();
      }
    }
  }
}

void handleSetTime(char key) {
  if (!key) return;

  if (key >= '0' && key <= '9') {
    if (inputLen < 3) {
      inputBuffer[inputLen++] = key;
      inputBuffer[inputLen] = '\0';
      lcd.setCursor(inputLen - 1, 1);
      lcd.print(key);
    }
  } else if (key == '*') {
    inputLen = 0;
    inputBuffer[0] = '\0';
    lcd.setCursor(0, 1);
    lcd.print(F("   "));
  } else if (key == '#') {
    if (inputLen > 0) {
      countdownTime = atoi(inputBuffer);
      if (countdownTime > MAX_COUNTDOWN) countdownTime = MAX_COUNTDOWN;
      if (countdownTime < 1) countdownTime = 1;
      configuredTime = countdownTime;
    }
    currentState = STATE_IDLE;
    lcd.clear();
    lcd.print(F("ENTER PASSWORD:"));
    inputLen = 0;
    inputBuffer[0] = '\0';
  }
}

void handleSetDefuse(char key) {
  if (!key) return;

  if (key >= '0' && key <= '9') {
    if (inputLen < MAX_INPUT) {
      inputBuffer[inputLen++] = key;
      inputBuffer[inputLen] = '\0';
      lcd.setCursor((inputLen - 1) % 16, 1);
      lcd.print('*');
    }
  } else if (key == '*') {
    inputLen = 0;
    inputBuffer[0] = '\0';
    clearLCDLine(1);
  } else if (key == '#') {
    if (inputLen == 0) {
      lcd.setCursor(0, 1);
      lcd.print(F("EMPTY! ENTER..."));
      delay(1000);
      clearLCDLine(1);
      return;
    }
    strcpy(defusePassword, inputBuffer);
    currentState = STATE_IDLE;
    lcd.clear();
    lcd.print(F("ENTER PASSWORD:"));
    inputLen = 0;
    inputBuffer[0] = '\0';
  }
}

void handleDefuseInput(char key) {
  if (!key) return;

  if (key >= '0' && key <= '9') {
    if (inputLen < MAX_INPUT) {
      inputBuffer[inputLen++] = key;
      inputBuffer[inputLen] = '\0';
      lcd.setCursor((inputLen - 1) % 16, 1);
      lcd.print('*');
    }
  } else if (key == '*') {
    inputLen = 0;
    inputBuffer[0] = '\0';
    clearLCDLine(1);
  } else if (key == '#') {
    if (strlen(defusePassword) == 0 || strcmp(inputBuffer, defusePassword) != 0) {
      explode();
    } else {
      defuseSuccess();
    }
  }
}

void handleRandomEvent() {
  int r = random(100);
  lcd.clear();

  if (r < 45) {
    countdownTime += 10;
    if (countdownTime > MAX_COUNTDOWN) countdownTime = MAX_COUNTDOWN;
    lcd.print(F("EXTEND +10s!"));
  } else if (r < 90) {
    countdownTime -= 10;
    if (countdownTime < 0) countdownTime = 0;
    lcd.print(F("FAST -10s!"));
  } else {
    lcd.print(F("BAD LUCK!"));
    delay(1000);
    explode();
    return;
  }

  delay(1500);

  if (currentState != STATE_EXPLODED && countdownTime <= 0) {
    explode();
  }
}

void updateCountdown() {
  unsigned long currentMillis = millis();

  if (currentMillis - previousMillis >= 1000) {
    previousMillis = currentMillis;
    countdownTime--;

    if (currentState == STATE_ARMED) updateArmedDisplay();
    else if (currentState == STATE_INPUT_DEFUSE) drawDefuseScreen();

    digitalWrite(BACKLIGHT_PIN, backlightBlinkEnabled ? HIGH : LOW);

    if (countdownTime > 10) {
      if (buzzerEnabled) tone(BUZZER_PIN, 1000, 100);
      if (ledBlinkEnabled) {
        digitalWrite(LED_PIN, HIGH);
        ledOffMillis = currentMillis + 100;
      }
    }

    if (countdownTime <= 0) {
      explode();
      return;
    }
  }

  if (countdownTime <= 10 && countdownTime > 0) {
    if (currentMillis - fastEffectMillis >= 250) {
      fastEffectMillis = currentMillis;
      if (buzzerEnabled) tone(BUZZER_PIN, 1000, 100);
      if (ledBlinkEnabled) {
        digitalWrite(LED_PIN, HIGH);
        ledOffMillis = currentMillis + 100;
      }
    }
  }
}

void drawDefuseScreen() {
  lcd.clear();
  lcd.print(F("DEFUSE CODE:"));

  lcd.setCursor(13, 0);
  if (countdownTime < 10) {
    lcd.print(F("00"));
    lcd.print(countdownTime);
  } else if (countdownTime < 100) {
    lcd.print('0');
    lcd.print(countdownTime);
  } else {
    lcd.print(countdownTime);
  }

  lcd.setCursor(0, 1);
  for (int i = 0; i < inputLen; i++) lcd.print('*');
}

void updateArmedDisplay() {
  lcd.clear();
  lcd.print(F("BOMB ARMED!"));
  lcd.setCursor(0, 1);
  lcd.print(F("TIME: "));
  lcd.print(countdownTime);
  lcd.print(F("s   "));
}

void playExplosionEffect() {
  if (millis() - effectStartMillis > 100) {
    effectStartMillis = millis();
    tone(BUZZER_PIN, 2500, 80);
    digitalWrite(LED_PIN, !digitalRead(LED_PIN));
    digitalWrite(BACKLIGHT_PIN, HIGH);
  }
}

void playDefusedEffect() {
  digitalWrite(LED_PIN, HIGH);
  digitalWrite(BACKLIGHT_PIN, HIGH);
  explodePinSet(LOW);
  noTone(BUZZER_PIN);
}

void startCountdown() {
  currentState = STATE_ARMED;
  countdownTime = configuredTime;
  inputLen = 0;
  inputBuffer[0] = '\0';
  updateArmedDisplay();
  previousMillis = millis();
  fastEffectMillis = millis();
  if (buzzerEnabled) tone(BUZZER_PIN, 800, 500);
}

void explode() {
  currentState = STATE_EXPLODED;
  effectStartMillis = millis();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(F("!!! BOOM !!!"));
  lcd.setCursor(0, 1);
  lcd.print(F("GAME OVER"));
  explodePinSet(HIGH);
}

void defuseSuccess() {
  currentState = STATE_DEFUSED;
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(F("DEFUSED!"));
  lcd.setCursor(0, 1);
  lcd.print(F("GOOD JOB!"));
  playDefusedEffect();
}

void resetToIdle() {
  currentState = STATE_IDLE;
  inputLen = 0;
  inputBuffer[0] = '\0';
  dPressCount = 0;
  buzzerEnabled = backlightBlinkEnabled = ledBlinkEnabled = true;
  noTone(BUZZER_PIN);
  digitalWrite(LED_PIN, LOW);
  digitalWrite(BACKLIGHT_PIN, HIGH);
  explodePinSet(LOW);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(F("ENTER PASSWORD:"));
}

void playKeyBeep() {
  if (buzzerEnabled) tone(BUZZER_PIN, 2500, 30);
}

void shutdownSystem() {
  currentState = STATE_SHUTDOWN;
  noTone(BUZZER_PIN);
  digitalWrite(LED_PIN, LOW);
  digitalWrite(BACKLIGHT_PIN, LOW);
  explodePinSet(LOW);
  lcd.noDisplay();

  delay(10000);

  wdt_enable(WDTO_15MS);
  for (;;) {}
}