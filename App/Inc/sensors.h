#ifndef SENSORS_H
#define SENSORS_H

#include <stdint.h>

#define JOINT_NUM           3

void Sensors_Read(float *joint_angle, uint8_t *valid);

#endif
