#include "robot_arm.h"
#include "as5600.h"
#include "sensors.h"
#include "stm32f4xx_hal.h"
#include "stm32f4xx_hal_def.h"
#include "sts3215.h"
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "tca9548a.h"
#include "trajectory.h"

bool RobotArm_ReadSensors(Joint_t *joints){
    bool result = true;

    for(uint8_t i = 0; i < JOINT_NUM; i++){
        joints[i].sensor_valid = false;
        if(TCA9548A_SelectChn(joints[i].sensor_chn) != HAL_OK){
            result = false;
            continue;
        }

        if(AS5600_Raw_Angle(&joints[i].master_current) != HAL_OK){
            result = false;
            continue;
        }

        joints[i].sensor_valid = true;

    }
    return result;
}

//need correction
bool RobotArm_ReadPosition(Joint_t *joints){
    bool result = true;
    
    for(uint8_t i = 0; i < JOINT_NUM; i++){
        joints[i].servo_valid = false;

        if(!STS3215_ReadPosition(joints[i].servo_id, &joints[i].servo_current)){
            result = false;
            continue;
        }
        joints[i].servo_valid = true;
    }

    return result;
}


bool RobotArm_Init(Joint_t *joints){
    bool ready = true;

    for(uint8_t i = 0; i < JOINT_NUM; i++){
        joints[i].tracking_en = false;
        if(!STS3215_Ping(joints[i].servo_id)){
            printf("Servo %u not responding\r\n", (unsigned)joints[i].servo_id);
            ready = false;
        }
    }

    if(!RobotArm_ReadPosition(joints)){
        ready = false;
    }

    return ready;
}

//FSM
void RobotArm_Update(RobotArm_t *arm){
    switch(arm->state){
        case ARM_IDLE:
            if(!RobotArm_ReadPosition(arm->joints)){
                arm->state = ARM_FAULT;
            }
            break;
        
        case ARM_TRACKING:
            //later
            break;
        
        case ARM_TRAJECTORY:
            if(!RobotArm_UpdateTrajectory(arm)){
                arm->state = ARM_FAULT;
            }
            break;
        
        case ARM_FAULT:
            //to prevent further motion
            break;
        
        default:
            arm->state = ARM_FAULT;
            break;
    }
}

bool RobotArm_StartTrajectory(RobotArm_t *arm){
    if(arm->state != ARM_IDLE){
        return false;
    }

    for(uint8_t i = 0; i < JOINT_NUM; i++){
        if(!Trajectory_Valid(&arm->joints[i].trajectory, arm->joints[i].min_position, arm->joints[i].max_position)){
            return false;
        }
    }

    uint32_t time_now = HAL_GetTick();
    //init servo time
    for(uint8_t i = 0; i < JOINT_NUM; i++){
        Trajectory_Start(&arm->joints[i].trajectory, time_now);
    }

    //fsm transition
    arm->state = ARM_TRAJECTORY;

    return true;
}

bool RobotArm_UpdateTrajectory(RobotArm_t *arm){
    if(arm == NULL || arm->state != ARM_TRAJECTORY){
        return false;
    }

    uint32_t time_now = HAL_GetTick();
    uint16_t target[JOINT_NUM];

    for(uint8_t i = 0; i < JOINT_NUM; i++){
        float position = Trajectory_Sine(&arm->joints[i].trajectory, time_now);
        if(!isfinite(position) || 
            position < arm->joints[i].min_position || 
            position > arm->joints[i].max_position || 
            position > 4095.0f){
            return false;
        }
        target[i] = (uint16_t)lroundf(position);
    }

    //upate joint targets
    for(uint8_t i = 0; i < JOINT_NUM; i++){
        arm->joints[i].target = target[i];
    }

    return true;
}
