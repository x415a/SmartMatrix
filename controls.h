#pragma once

#include "Arduino.h"


#define BUTTON_1_ID 1


// MAX ID: 63
#define STATE_PLAYING_EFFECT 1
#define STATE_NEXT_EFFECT 2
#define STATE_PREV_EFFECT 3
#define STATE_CONF_EFFECT 4
#define STATE_SET_BLACKOUT 5
#define STATE_SET_ALARM 6


#define STATE_ALARM_CLOCK 6
#define STATE_ALARM_CLOCK_ABORTED 7


void initControls();
void readyBlink();
void powerOn();
void powerOff();
void updateStateMachine();
void setCurrentState(uint8_t);
void handleButtonClickEvent(uint8_t, uint8_t);
