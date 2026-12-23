#include "Timer.h"

bool isReady(Timer &t) {
    unsigned long now = millis();

    // Check if interval has elapsed
    if (now - t.last >= t.interval) {
        t.last = now;
        return true;
    }

    return false;
}
