#ifndef MINING_H
#define MINING_H

#include "attendance.h"

typedef struct {
    AttendanceSystem *system;
} MiningSimulator;

// Initialize mining simulator
void init_mining_simulator(MiningSimulator *simulator, AttendanceSystem *system);

// Solo mining
int solo_mine(MiningSimulator *simulator);

// Pool mining
void pool_mine(MiningSimulator *simulator, int num_miners);

// Cloud mining
void cloud_mine(MiningSimulator *simulator, int rental_duration, int hashrate);

#endif