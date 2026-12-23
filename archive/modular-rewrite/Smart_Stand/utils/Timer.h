#ifndef TIMER_H
#define TIMER_H

#include <Arduino.h>

/**
 * @brief Simple timer structure for non-blocking delays
 */
struct Timer {
    unsigned long last;      // Last trigger time in milliseconds
    unsigned long interval;  // Interval between triggers in milliseconds
};

/**
 * @brief Check if timer is ready to trigger
 * @param t Reference to timer structure
 * @return true if interval has elapsed, false otherwise
 */
bool isReady(Timer &t);

#endif // TIMER_H
