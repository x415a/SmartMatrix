#pragma once

#include "Arduino.h"
#include "FastLED.h"
#include "matrix.h"
#include "define.h"


#define AMBIENT_CIRCLE_DURATION 30  // mins for 0-255 hue circle 
#define AMBIENT_CHANGE_DELAY 3      // msec between 2 leds update
#define AMBIENT_CHANGE_STEP 17      // hue step increment

#define AMBIENT_STEP_DURATION_MS ((uint32_t) AMBIENT_CIRCLE_DURATION * 60 * 1000 / 255)
#define AMBIENT_SHIFT_MS ((uint32_t) MTX_W * MTX_H * AMBIENT_CHANGE_DELAY)


struct Effect {
  virtual void enter() = 0;
  virtual void exit() = 0;
  virtual void update() = 0;
  virtual void event(uint8_t) = 0;
  virtual const void* getTypeId() const = 0;
  virtual ~Effect() = default;
};


template <typename Derived, typename Base = Effect>
struct EffectBase : public Base {
public:
  using Base::Base;

  static const void* typeId() {
    static char id;
    return &id;
  }

  const void* getTypeId() const override {
    return typeId();
  }
};


void initEffects();
Effect* nextEffect();
Effect* previousEffect();
Effect* getCurrentEffect();
void setEffectByIndex(uint8_t);


Effect* findEffectById(const void* targetId);
template <typename T> Effect* findEffectByType() { return findEffectById(T::typeId()); }


struct Blackout: public EffectBase<Blackout> {
  Blackout();
  void enter() override;
  void update() override;
  void event(uint8_t) override;
  void exit() override;
};


struct StaticAmbient : public EffectBase<StaticAmbient> {
  StaticAmbient();
  void enter() override;
  void update() override;
  void event(uint8_t) override;
  void exit() override;

  protected:
    uint8_t hue, brt, mode;
    enum Modes { MODE_NORMAL, MODE_SET_BRT };
};


struct Ambient : public EffectBase<Ambient, StaticAmbient> {
  Ambient();
  void update();
  void enter();

  protected:
    uint8_t fill;
    uint16_t led, beta, loop;
    uint32_t last_update;
    const uint32_t delay_ = (AMBIENT_STEP_DURATION_MS > AMBIENT_SHIFT_MS) ? AMBIENT_STEP_DURATION_MS - AMBIENT_SHIFT_MS : 0;

    uint16_t calculateLED();
    uint8_t calculateHue();
};


struct Clock : public EffectBase<Clock> {
  Clock();
  void enter() override;
  void update() override;
  void event(uint8_t) override;
  void exit() override;

  protected:
    enum Modes { MODE_NORMAL, MODE_SET_HOUR, MODE_SET_MIN, MODE_SET_COLOR };
};


struct Alarm : public EffectBase<Alarm> {
  Alarm();
  void enter() override;
  void update() override;
  void event(uint8_t) override;
  void exit() override;

  void abort();
  bool isReady();
  bool isEnded();

  protected:
    uint8_t hour = 0, mins = 0, duration = 0, waiting = 0,
    enabled = true, aborted = false;
    uint16_t start_time = 0, end_time = 0, last_update = 0;
    CRGB color;
    enum Modes { MODE_ACTIVATED, MODE_WAITING, MODE_SET_HOUR, MODE_SET_MIN };

    void updateStartTime();
};
