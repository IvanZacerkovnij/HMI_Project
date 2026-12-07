#pragma once

#include "enums/Alarms.h"

struct DigitalAlarmContact {
    int address;
    bool activeHigh;
    const char* tag;
    Alarms alarm;
};
