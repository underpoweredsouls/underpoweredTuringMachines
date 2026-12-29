#include "../TM.h"
TMInstance TM = {
    .tape = 0b0000'0000'0000'0000,
    .head = 0b0000'0000'0000'0001,
    .states = (TMState[]){
        // q0:
        (TMState){.readOne = {.writeBit = 1, .tapeMoveDirection = LEFT, .nextStateIndex = 1},
                  .readZero = {.writeBit = 1, .tapeMoveDirection = RIGHT, .nextStateIndex = 1}},
        // q1:
        (TMState){.readOne = {.writeBit = 0, .tapeMoveDirection = LEFT, .nextStateIndex = 2},
                  .readZero = {.writeBit = 1, .tapeMoveDirection = LEFT, .nextStateIndex = 0}},
        // q2:
        (TMState){.readOne = {.writeBit = 1, .tapeMoveDirection = LEFT, .nextStateIndex = 3},
                  .readZero = {.writeBit = 1, .tapeMoveDirection = RIGHT, .nextStateIndex = -1 /*halt*/}},
        // q3:
        (TMState){.readOne = {.writeBit = 0, .tapeMoveDirection = RIGHT, .nextStateIndex = 0},
                  .readZero = {.writeBit = 1, .tapeMoveDirection = RIGHT, .nextStateIndex = 3}}},
    .activeStateIndex = 0};

#ifdef ANALYSIS
// q0's run count should be 1 here
uint64_t statesRunCounts[4] = {1, 0, 0, 0};
#endif