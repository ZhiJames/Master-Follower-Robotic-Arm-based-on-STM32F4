#ifndef TRACKING_H
#define TRACKING_H

#include <stdint.h>
#include <stdbool.h>

bool Tracking_CalculateTarget(
    uint16_t current_angle,
    uint16_t master_initial,
    uint16_t servo_initial,
    uint16_t *target
);

#endif
