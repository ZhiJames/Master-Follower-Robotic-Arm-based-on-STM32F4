#include "tracking.h"
#include <stddef.h>

#define COUNTS_PER_REV  4096
#define HALF_REV        2048
#define SERVO_POS_MIN   0
#define SERVO_POS_MAX   4095

bool Tracking_CalculateTarget(
    uint16_t current_angle,
    uint16_t master_initial,
    uint16_t servo_initial,
    uint16_t *target)
{
    if(target == NULL){
        return false;
    }

    // Calculate angular displacement
    int32_t delta = (int32_t)current_angle - master_initial;

    // Correct angle wraparound
    if(delta > HALF_REV){
        delta -= COUNTS_PER_REV;
    }
    else if(delta < -HALF_REV){
        delta += COUNTS_PER_REV;
    }

    // Calculate follower target
    int32_t position = (int32_t)servo_initial + delta;

    // Validate servo position
    if(position < SERVO_POS_MIN || position > SERVO_POS_MAX){
        return false;
    }

    *target = (uint16_t)position;

    return true;
}
