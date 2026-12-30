#include "sensors.h"
#include "as5600.h"
#include "stm32f4xx_hal_i2c.h"
#include "tca9548a.h"
#include <stdint.h>
#include "peripheral_init.h"

void Sensors_Read(float *joint_angle, uint8_t *valid){
    uint16_t three_angle;

    for(uint8_t i = 0; i < JOINT_NUM; i++){
        valid[i] = 0;
        if(TCA9548A_SelectChn(i) == HAL_OK){
            if(AS5600_Raw_Angle(&three_angle) == HAL_OK){
                joint_angle[i] = (float)three_angle * 360.0f / 4096.0f;
                valid[i] = 1;
            }
        }
    }
}

