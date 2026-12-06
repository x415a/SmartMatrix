#include "controls.h"
#include "HardwareSerial.h"
#include "define.h"
#include "button.h"
#include "clock.h"
#include "error.h"
#include "effects.h"


#define ID_BITS(x) uint8_t(x) << 6
#define ST_BITS(x) uint8_t(x) << 2
#define TRANSITION(a, b, c, d) (uint16_t)((ID_BITS(a)) << 8) | ((ID_BITS(b)) << 6) | ((ST_BITS(c)) << 4) | ((ST_BITS(d)) >> 2)
#define TRANS_COMPARE(a, b, c) ((uint16_t)((ID_BITS(a)) << 8) | ((ID_BITS(b)) << 6) | ((ST_BITS(c)) << 4))

static uint8_t current_state = STATE_PLAYING_EFFECT;

Alarm *alarm = nullptr;

uint16_t control_schema[] = {
    TRANSITION(BUTTON_1_ID, EVENT_FLAG_CLICK, STATE_PLAYING_EFFECT, STATE_NEXT_EFFECT),
    TRANSITION(BUTTON_1_ID, EVENT_FLAG_LONG_PRESS, STATE_PLAYING_EFFECT, STATE_CONF_EFFECT),
    TRANSITION(BUTTON_1_ID, EVENT_FLAG_LONG_PRESS, STATE_CONF_EFFECT, STATE_PLAYING_EFFECT),

    TRANSITION(BUTTON_1_ID, EVENT_FLAG_DOUBLE_CLICK, STATE_PLAYING_EFFECT, STATE_SET_ALARM),
    TRANSITION(BUTTON_1_ID, EVENT_FLAG_DOUBLE_CLICK, STATE_SET_ALARM, STATE_SET_BLACKOUT),

    TRANSITION(BUTTON_1_ID, EVENT_FLAG_CLICK, STATE_ALARM_CLOCK, STATE_ALARM_CLOCK_ABORTED)};

void initControls()
{
    pinMode(MAIN_POWER_TR_PIN, OUTPUT);
    powerOn();

    alarm = (Alarm*)findEffectByType<Alarm>();

    if (current_state == STATE_PLAYING_EFFECT) {
        getCurrentEffect()->enter();
    }
}

void readyBlink()
{
    for (int i = 0, st = 0; i < 10; ++i)
    {
        digitalWrite(LED_SIGNAL_PIN, st = !st);
        delay(100);
    }
}

void setCurrentState(uint8_t state)
{
#ifdef DEBUG
    Serial.print("STM: switch ");
    Serial.print(current_state);
    Serial.print("->");
    Serial.println(state);
#endif
    current_state = state;
}

template <uint8_t N>
bool _changeCurrentState(uint16_t (&arr)[N], uint8_t button_id, uint8_t event_type)
{
    bool success = false;
    for (uint8_t i = 0; i < N; ++i)
    {
        if (_checkoutTransition(button_id, event_type, arr[i]))
        {
            setCurrentState(_extractTransitionState(arr[i]));
            success = true;
            break;
        }
    }
    return success;
}

bool _checkoutTransition(uint8_t btn, uint8_t ev, uint16_t trans)
{
    return !(trans & 0xffc0 ^ TRANS_COMPARE(btn, ev, current_state));
}

uint8_t _extractTransitionState(uint16_t trans)
{
    return trans & 0x3f;
}

void handleButtonClickEvent(uint8_t button_id, uint8_t event_type)
{
#ifdef DEBUG
    Serial.println("STM: new ev");
#endif

    if (!_changeCurrentState(control_schema, button_id, event_type))
    {
#ifdef DEBUG
        Serial.println();
        Serial.println("STM: 404");
#endif
    }
}

void powerOn() {
#ifdef DEBUG
    Serial.println("PWR: ON");
#endif
    digitalWrite(MAIN_POWER_TR_PIN, HIGH);
}

void powerOff() {
#ifdef DEBUG
    Serial.println("PWR: OFF");
#endif
    digitalWrite(MAIN_POWER_TR_PIN, LOW);
}

void updateStateMachine() {
    if (alarm->isReady() && current_state != STATE_ALARM_CLOCK && current_state != STATE_ALARM_CLOCK_ABORTED) {
        alarm->enter();
        setCurrentState(STATE_ALARM_CLOCK);
    }

    switch (current_state) {
    case STATE_PLAYING_EFFECT:
        getCurrentEffect()->update();
        break;
    case STATE_NEXT_EFFECT:
        getCurrentEffect()->exit();
        resetMatrix();
        nextEffect()->enter();
        setCurrentState(STATE_PLAYING_EFFECT);
        break;
    case STATE_PREV_EFFECT:
        getCurrentEffect()->exit();
        resetMatrix();
        previousEffect()->enter();
        setCurrentState(STATE_PLAYING_EFFECT);
        break;
    case STATE_ALARM_CLOCK:
        alarm->update();
        if (!alarm->isEnded()) {
            break;
        }
    case STATE_ALARM_CLOCK_ABORTED:
        alarm->abort();
        alarm->exit();
        setEffectByIndex(0);
        getCurrentEffect()->enter();
        setCurrentState(STATE_PLAYING_EFFECT);
        break;
    default:
        emitError(ERROR_STATES_MACHINE, "STM_INV");
    }
}
