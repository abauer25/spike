#include <Arduino.h>
#include <AccelStepper.h>
#include <FastLED.h>

// Pins
#define LED        2
#define In1        27
#define In2        26
#define In3        25
#define In4        33
#define adcPin     13
#define LED_PIN    32

// LEDs
#define NUM_LEDS   50

// Moteur
#define POS_BOTTOM         0
#define POS_TOP            8800

// Plaque de pression
#define PRESSURE_THRESHOLD 1000

// Parcours
#define RACE_DURATION_SEC  300
#define RACE_DURATION_MS   (RACE_DURATION_SEC * 1000UL)

// Désactiver les LEDs pour ST_IDLE, ST_RISING et ST_DESCENDING
// #define DISABLE_LEDS_MOTION

// Animation idle
#define CHASE_SLOW_MS      150UL
#define CHASE_FAST_MS      5UL
#define CHASE_WIDTH        3
#define CIRCLE_LEDS        32   // LEDs 0-31 : cercle rotatif, LEDs 32-49 : clignotement

const CRGB COLOR_IDLE       = CRGB::Red;
const CRGB COLOR_RISING     = CRGB::Red;
const CRGB COLOR_AT_TOP     = CRGB::Blue;
const CRGB COLOR_DESCENDING = CRGB::Yellow;
const CRGB COLOR_RESET      = CRGB::White;
const CRGB COLOR_TIME_UP    = CRGB::Red;

enum State { ST_IDLE, ST_RISING, ST_AT_TOP, ST_DESCENDING, ST_RESET, ST_TIME_UP };

AccelStepper stepper(AccelStepper::HALF4WIRE, In1, In3, In2, In4);
CRGB leds[NUM_LEDS];
State    state         = ST_IDLE;
uint32_t raceStartTime = 0;

bool isPressured() {
  static bool     debounced  = false;
  static bool     rawLast    = false;
  static uint32_t stableTime = 0;

  bool raw = analogRead(adcPin) < PRESSURE_THRESHOLD;
  if (raw != rawLast) {
    stableTime = millis();
    rawLast    = raw;
  }
  if (millis() - stableTime > 50) {
    debounced = rawLast;
  }
  return debounced;
}

void setLEDs(CRGB color) {
  static CRGB lastColor = CRGB::Black;
  if (color == lastColor) return;
  fill_solid(leds, NUM_LEDS, color);
  FastLED.show();
  lastColor = color;
}

State nextState(State current, bool pressed) {
  static bool     lastPressed        = false;
  static bool     waitingSecondPress = false;
  static uint32_t firstPressTime     = 0;

  bool pressEdge = pressed && !lastPressed;
  lastPressed = pressed;

  if (current != ST_AT_TOP && current != ST_TIME_UP) waitingSecondPress = false;

  switch (current) {
    case ST_IDLE:
      if (millis() - raceStartTime >= RACE_DURATION_MS) return ST_TIME_UP;
      return pressed ? ST_RISING : ST_IDLE;

    case ST_RISING:
      if (!pressed)                    return ST_DESCENDING;
      if (stepper.distanceToGo() == 0) return ST_AT_TOP;
      return ST_RISING;

    case ST_AT_TOP:
      if (pressEdge) {
        uint32_t elapsed = millis() - firstPressTime;
        if (waitingSecondPress && elapsed >= 200 && elapsed < 1000) {
          waitingSecondPress = false;
          return ST_RESET;
        }
        waitingSecondPress = true;
        firstPressTime = millis();
      }
      if (waitingSecondPress && millis() - firstPressTime >= 1000) {
        waitingSecondPress = false;
      }
      return ST_AT_TOP;

    case ST_DESCENDING:
      if (pressed)                     return ST_RISING;
      if (stepper.distanceToGo() == 0) return ST_IDLE;
      return ST_DESCENDING;

    case ST_RESET:
      if (stepper.distanceToGo() == 0) return ST_IDLE;
      return ST_RESET;

    case ST_TIME_UP:
      if (pressEdge) {
        uint32_t elapsed = millis() - firstPressTime;
        if (waitingSecondPress && elapsed >= 200 && elapsed < 1000) {
          waitingSecondPress = false;
          return ST_RESET;
        }
        waitingSecondPress = true;
        firstPressTime = millis();
      }
      if (waitingSecondPress && millis() - firstPressTime >= 1000) {
        waitingSecondPress = false;
      }
      return ST_TIME_UP;
  }
  return ST_IDLE;
}

void updateMotor(State s) {
  switch (s) {
    case ST_IDLE:
      stepper.disableOutputs();
      break;
    case ST_RISING:
      stepper.enableOutputs();
      stepper.moveTo(POS_TOP);
      stepper.run();
      break;
    case ST_AT_TOP:
      stepper.disableOutputs();
      break;
    case ST_DESCENDING:
      stepper.enableOutputs();
      stepper.moveTo(POS_BOTTOM);
      stepper.run();
      break;
    case ST_RESET:
      stepper.enableOutputs();
      stepper.moveTo(POS_BOTTOM);
      stepper.run();
      break;
    case ST_TIME_UP:
      stepper.disableOutputs();
      break;
  }
}

void animateIdle(bool justEntered) {
  static uint32_t lastMove   = 0;
  static uint16_t chasePos   = 0;
  static bool     blinkState = false;

  if (justEntered) {
    lastMove   = millis();
    chasePos   = 0;
    blinkState = false;
  }

  uint32_t elapsed = min(millis() - raceStartTime, RACE_DURATION_MS);
  uint32_t period  = map(elapsed, 0, RACE_DURATION_MS, CHASE_SLOW_MS, CHASE_FAST_MS);

  if (millis() - lastMove >= period) {
    lastMove   = millis();
    chasePos   = (chasePos + 1) % CIRCLE_LEDS;
    blinkState = !blinkState;

    // Cercle rotatif sur LEDs 0 à CIRCLE_LEDS-1
    fill_solid(leds, CIRCLE_LEDS, CRGB::Black);
    for (uint8_t i = 0; i < CHASE_WIDTH; i++) {
      leds[(chasePos + i) % CIRCLE_LEDS] = COLOR_IDLE;
    }

    // Clignotement sur LEDs CIRCLE_LEDS à NUM_LEDS-1
    fill_solid(&leds[CIRCLE_LEDS], NUM_LEDS - CIRCLE_LEDS, blinkState ? COLOR_IDLE : CRGB::Black);

    FastLED.show();
  }
}

void updateLEDs(State s, bool justEntered) {
  switch (s) {
#ifdef DISABLE_LEDS_MOTION
    case ST_IDLE:       if (justEntered) setLEDs(CRGB::Black); break;
    case ST_RISING:     if (justEntered) setLEDs(CRGB::Black); break;
    case ST_DESCENDING: if (justEntered) setLEDs(CRGB::Black); break;
#else
    case ST_IDLE:       animateIdle(justEntered);  break;
    case ST_RISING:     setLEDs(COLOR_RISING);     break;
    case ST_DESCENDING: setLEDs(COLOR_DESCENDING); break;
#endif
    case ST_AT_TOP:     setLEDs(COLOR_AT_TOP);     break;
    case ST_RESET:      setLEDs(COLOR_RESET);      break;
    case ST_TIME_UP:    setLEDs(COLOR_TIME_UP);    break;
  }
}

void setup() {
  Serial.begin(115200);
  stepper.setMaxSpeed(1500.0);
  stepper.setAcceleration(4000.0);
  stepper.setCurrentPosition(POS_BOTTOM);
  pinMode(LED, OUTPUT);
  FastLED.addLeds<WS2811, LED_PIN, RGB>(leds, NUM_LEDS);
  FastLED.setBrightness(150);
  updateLEDs(ST_IDLE, true);
}

void loop() {
  static uint32_t lastPrint = 0;
  if (millis() - lastPrint > 200) {
    Serial.println(analogRead(adcPin));
    lastPrint = millis();
  }

  static State prevState = ST_IDLE;
  bool pressed     = isPressured();
  state            = nextState(state, pressed);
  bool justEntered = (state != prevState);
  State oldState   = prevState;
  prevState        = state;
  if (justEntered && (state == ST_AT_TOP || (state == ST_IDLE && oldState == ST_RESET)))
    raceStartTime = millis();
  updateMotor(state);
  updateLEDs(state, justEntered);
  digitalWrite(LED, state != ST_IDLE ? HIGH : LOW);
}
