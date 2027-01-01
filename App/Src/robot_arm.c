#include "robot_arm.h"
#include "sensors.h"
#include "sts3215.h"
#include <stdio.h>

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
