#ifndef ROBOT_ARM_H
#define ROBOT_ARM_H

#include <stdint.h>
#include <stdbool.h>
#include "sensors.h"
#include "stm32f4xx_hal.h"
#include "tracking.h"
#include "trajectory.h"

//Robot Arm FSM States
typedef enum{
    ARM_IDLE = 0,
    ARM_TRACKING,       //master-follower mode
    ARM_TRAJECTORY,     //Arm controlled by software generated trajectory
    ARM_FAULT
} ArmState_t;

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

    //software generated trajectory
    Trajectory_t trajectory;

    //status
    uint8_t sensor_valid;
    uint8_t tracking_en;
    bool servo_valid;
}Joint_t;

//Higher level struct for Robot Arm
typedef struct{
    Joint_t joints[JOINT_NUM];
    ArmState_t state;

    bool logging_enabled;
    bool calibrated;
} RobotArm_t;

bool RobotArm_Init(Joint_t *joints);
bool RobotArm_ReadSensors(Joint_t *joints);
bool RobotArm_ReadPosition(Joint_t *joints);
void RoboArm_Track(Joint_t *joints);

//Robot Arm FSM
void RobotArm_Update(RobotArm_t *arm);

//robot arm trajectory follow
bool RobotArm_StartTrajectory(RobotArm_t *arm);
bool RobotArm_UpdateTrajectory(RobotArm_t *arm);

#endif
