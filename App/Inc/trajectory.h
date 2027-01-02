#ifndef TRAJECTORY_H
#define TRAJECTORY_H

#include <stdint.h>
#include <stdbool.h>

#define PI                  3.14159265f

typedef struct{
    float amplitude;        //encoder counts (unit)
    float frequency;        // Hz
    float phase;            // Radians
    uint16_t center;        // encoder counts
    uint32_t start_time;    // ms
}Trajectory_t;

void Trajectory_Init(
    Trajectory_t *trajectory,
    float amplitude,
    float frequency,
    float phase,
    uint16_t center
);

void Trajectory_Start(Trajectory_t *trajectory, uint32_t currentT);

float Trajectory_Sine(const Trajectory_t *trajectory, uint32_t currentT);

bool Trajectory_Valid(const Trajectory_t *trajectory, uint16_t min_position, uint16_t max_position);

#endif
