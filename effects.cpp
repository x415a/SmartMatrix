#include "effects.h"
#include "HardwareSerial.h"
#include "button.h"
#include "controls.h"
#include "potentiometer.h"
#include "clock.h"


template <uint8_t N>
Effect* _getEffectByNumber(Effect* (&)[N], uint8_t);
template <uint8_t N>
uint8_t _getEffectsCount(Effect* (&)[N]);

static uint8_t _current_effect = 0;
static Effect* _effects_queue[4], * _effects_storage[5];

Blackout::Blackout() {}

void Blackout::enter() {
  clearMatrix(true);
  powerOff();
}

void Blackout::exit() {
  resetMatrix();
  powerOn();
}

void Blackout::event(uint8_t event_type) {}

void Blackout::update() {}


StaticAmbient::StaticAmbient(): hue(0), brt(255), mode(MODE_NORMAL) {}

void StaticAmbient::event(uint8_t event_type) {
  switch (mode) {
    case MODE_NORMAL:
      if (event_type == EVENT_FLAG_DOUBLE_CLICK) mode = MODE_SET_BRT;
      break;
    case MODE_SET_BRT:
      if (event_type == EVENT_FLAG_CLICK) mode = MODE_NORMAL;
      break;
  }
}

void StaticAmbient::update() {
  bool update = false;
  uint16_t pt = getPtInterpolatedValue(0, 255);

  switch (mode) {
    case MODE_NORMAL:
      if (hue != pt) {
        hue = pt;
        update = true;
      }
      break;
    case MODE_SET_BRT:
      if (brt != pt) {
        brt = pt;
        update = true;
      }
      break;
  }

  if (update) {
    fillMatrix(CHSV(hue, 255, brt));
    refreshMatrix();
  }
}

void StaticAmbient::enter() {
  fillMatrix(CHSV(hue = getPtInterpolatedValue(0, 255), 255, brt));
  refreshMatrix();
}

void StaticAmbient::exit() {}


Ambient::Ambient(): fill(false), led(0), last_update(0), beta(0) {}

void Ambient::update() {
  if (!fill) {
    if (getMillisDelay(last_update) > delay_) {
      hue += AMBIENT_CHANGE_STEP;
      fill = true;
      beta = getClockTimestamp() % 1024;
      loop = MTX_NUM_LEDS / gcd(beta, MTX_NUM_LEDS);
    }
  } else if (getMillisDelay(last_update) > AMBIENT_CHANGE_DELAY) {
    setMatrixLED(calculateLED(), CHSV(calculateHue(), 255, brt));
    refreshMatrix();
    last_update = millis();
    if (++led >= MTX_NUM_LEDS) {
      fill = false;
      led = 0;
    }
  }
}

uint16_t Ambient::calculateLED() {
  uint8_t xled = (uint32_t) ((led * beta + led / loop) % MTX_NUM_LEDS);
  return (uint32_t) (xled * beta + xled / loop) % MTX_NUM_LEDS;
}


uint8_t Ambient::calculateHue() {
  return hue + getPtInterpolatedValue(0, 255);
}


void Ambient::enter() {
  StaticAmbient::enter();
  hue = getClockTimestamp();
}


Clock::Clock() {}

void Clock::enter() {
    setBrightness(getPtInterpolatedValue(0, 255));
    refreshMatrix();
}


void Clock::exit() {
    clearMatrix(false);
    resetBrightness();
}

void Clock::update() {
    updateCommonClock();
}

void Clock::event(uint8_t event_type) {
}


Alarm::Alarm(): hour(ALARM_CLOCK_HOUR), mins(ALARM_CLOCK_MIN), duration(ALARM_CLOCK_DUR),
waiting(ALARM_CLOCK_STAY_AFTER_DUR), color(CRGB(ALARM_CLOCK_COLOR)) {
    updateStartTime();
}

void Alarm::enter() {
    clearMatrix(true);
    fillMatrix(color);
    setBrightness(0);
    powerOn();
#ifdef DEBUG
    Serial.println("ALR: started");
#endif
}

void Alarm::exit() {
    #ifdef DEBUG
    Serial.println("ALR: ended");
    #endif
    resetMatrix();
}

void Alarm::abort() {
  aborted = getCurrentDayMinutes() < end_time;
}


void Alarm::update() {
  uint16_t cur_min = getCurrentDayMinutes();
  if (last_update == cur_min) {
    return;
  }
  last_update = cur_min;

  if (cur_min < end_time) {
    // TODO: Добавить переход через полночь
    setBrightness((uint8_t) ((cur_min - start_time) * 255.0 / (duration - 1)));
    refreshMatrix();
  }
}

bool Alarm::isReady() {
    uint16_t cur_min = getCurrentDayMinutes();
    if (cur_min < start_time || cur_min >= end_time) {
        aborted = false;
    }
    return enabled && !aborted && start_time <= cur_min && cur_min < end_time;
}

bool Alarm::isEnded() {
    return aborted || getCurrentDayMinutes() >= (end_time + waiting) % 1440;
}

void Alarm::event(uint8_t event_type) {}


void Alarm::updateStartTime() {
    start_time = hour * 60 + mins;
    start_time = (start_time > duration) ? start_time - duration : 1440 - duration + start_time;
    end_time = (start_time + duration) % 1440;
}


void initEffects() {
    #ifdef DEBUG
    Serial.println("EFF: init");
    #endif

    _effects_storage[0] = _effects_queue[0] = new Blackout();
    _effects_storage[1] = _effects_queue[1] = new Clock();
    _effects_storage[2] = _effects_queue[2] = new Ambient();
    _effects_storage[3] = _effects_queue[3] = new StaticAmbient();
    _effects_storage[4] = new Alarm();
}


void setEffectByIndex(uint8_t index) {
  _current_effect = index % _getEffectsCount(_effects_queue);
}


Effect* nextEffect() {
  return _getEffectByNumber(_effects_queue, ++_current_effect);
}


Effect* previousEffect() {
  return _getEffectByNumber(_effects_queue, --_current_effect);
}


Effect* getCurrentEffect() {
  return _getEffectByNumber(_effects_queue, _current_effect);
}


template <uint8_t N>
Effect* _getEffectByNumber(Effect* (&arr)[N], uint8_t num) {
  return arr[num % N];
}


template <uint8_t N>
uint8_t _getEffectsCount(Effect* (&arr)[N]) {
  return N;
}


Effect* findEffectById(const void* targetId) {
  for (uint8_t i = 0; i < _getEffectsCount(_effects_storage); i++) {
    if (_effects_storage[i] != nullptr && _effects_storage[i]->getTypeId() == targetId) {
      return _effects_storage[i];
    }
  }
  return nullptr;
}
