#include "trajectory.h"
#include <stdint.h>
#include <math.h>
#include <stddef.h>

void Trajectory_Init(
    Trajectory_t *trajectory,
    float amplitude,
    float frequency,
    float phase,
    uint16_t center
){
    trajectory->amplitude = amplitude;
    trajectory->frequency = frequency;
    trajectory->phase = phase;
    trajectory->center = center;
    trajectory->start_time = 0;
}

void Trajectory_Start(Trajectory_t *trajectory, uint32_t currentT){
    trajectory->start_time = currentT;
}

float Trajectory_Sine(const Trajectory_t *trajectory, uint32_t currentT){
    //calculate the elapsed time in s
    uint32_t elaspsed_time_ms = currentT - trajectory->start_time;
    float time_s = (float)elaspsed_time_ms / 1000.0f;

    //apply sinusoidal equation
    float position = trajectory->center + trajectory->amplitude * sinf(2.0f * PI * trajectory->frequency * time_s + trajectory->phase);

    return position;
}

bool Trajectory_Valid(const Trajectory_t *trajectory, uint16_t min_position, uint16_t max_position){
    if(trajectory == NULL){
        return false;
    }

    //validaete mechincal limits
    if(min_position > max_position || max_position > 4095){
        return false;
    }

    //validate traj parameters
    if(!isfinite(trajectory->amplitude)     ||
        !isfinite(trajectory->frequency)    ||
        !isfinite(trajectory->phase)        ||
        trajectory->frequency <= 0.0f){
            return false;
        }
    
    //trajectory boundaries
    float amplitude = fabsf(trajectory->amplitude);
    float lower = trajectory->center - amplitude;
    float upper = trajectory->center + amplitude;

    if(lower < min_position || upper > max_position){
        return false;
    }

    return true;
}


