#pragma once

#include "connections.h"
#include "math.h"

#define DEBUG
#define BOD_RATE 115200
#define STRMACRO(A) __XSTRMACRO(A)
#define __XSTRMACRO(A) #A

#define ALARM_CLOCK_HOUR 6
#define ALARM_CLOCK_MIN 30
#define ALARM_CLOCK_DUR 40
#define ALARM_CLOCK_STAY_AFTER_DUR 15

// #define RTC_SET_CURRENT_TIME
// #define REWRITE_STORAGE
