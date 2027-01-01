#ifndef ROBOT_ARM_H
#define ROBOT_ARM_H

#include <stdint.h>
#include <stdbool.h>
#include "stm32f4xx_hal.h"


typedef struct{
    //hardware config
    uint8_t sensor_chn;
    uint8_t servo_id;

    //mechanical config
    uint16_t home_position;
    uint16_t min_position;
    uint16_t max_position;

    //initial position
    uint16_t master_initial;
    uint16_t servo_initial;

    //current position
    uint16_t master_current;
    uint16_t servo_current;

    //tracking
    uint16_t target;

    //status
    uint8_t sensor_valid;
    uint8_t tracking_en;
}Joint_t;

bool RobotArm_Init(Joint_t *joints);
bool RobotArm_ReadSensors(Joint_t *joints);
bool RobotArm_ReadPosition(Joint_t *joints);
void RoboArm_Track(Joint_t *joints);

#endif
