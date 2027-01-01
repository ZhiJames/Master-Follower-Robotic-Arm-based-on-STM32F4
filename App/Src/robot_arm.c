#include "robot_arm.h"
#include "as5600.h"
#include "sensors.h"
#include "stm32f4xx_hal_def.h"
#include "sts3215.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "tca9548a.h"

bool RobotArm_ReadSensors(Joint_t *joints){
    bool result = true;

    for(uint8_t i = 0; i < JOINT_NUM; i++){
        if(TCA9548A_SelectChn(joints[i].sensor_chn) != HAL_OK){
            result = false;
            continue;
        }

        if(AS5600_Raw_Angle(&joints[i].master_initial) != HAL_OK){
            result = false;
            continue;
        }

        joints->sensor_valid = true;

    }
    return result;
}

bool RobotArm_ReadPosition(Joint_t *joints){
    bool result = true;
    
    for(uint8_t i = 0; i < JOINT_NUM; i++){
        if(!STS3215_Ping(joints[i].servo_id)){
            result = false;
        }
        if(!STS3215_ReadPosition(joints[i].servo_id, &joints[i].servo_current)){
            result = false;
        }
    }

    return result;
}


bool RobotArm_Init(Joint_t *joints){
    bool ready = true;

    for(uint8_t i = 0; i < JOINT_NUM; i++){
        if(!STS3215_Ping(joints[i].servo_id)){
            printf("Servo %u not responding\r\n", (unsigned)joints[i].servo_id);
            ready = false;
        }
    }
    return ready;
}
