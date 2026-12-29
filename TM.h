#pragma once
#include <stdint.h>

#define rol_nbit(head, count) __asm__( \
    "rol %1, %0"                       \
    : "+r"(*(head))                    \
    : "cI"((uint8_t)(count))           \
    : "cc")
#define ror_nbit(head, count) __asm__( \
    "ror %1, %0"                       \
    : "+r"(*(head))                    \
    : "cI"((uint8_t)(count))           \
    : "cc")

#define zero_bit_at_head(tape, head) \
    (*(tape) &= ~((typeof(*(tape)))(head)))
#define one_bit_at_head(tape, head) \
    (*(tape) |= ((typeof(*(tape)))(head)))

typedef enum TapeMoveDirection : uint8_t
{
    NONE = '.',
    LEFT = 'l',
    RIGHT = 'r'
} TapeMoveDirection;

typedef struct TMTransition
{
    bool writeBit;
    TapeMoveDirection tapeMoveDirection;
    int8_t nextStateIndex; // -1 => halt
} TMTransition;

typedef struct TMState
{
    TMTransition readOne;
    TMTransition readZero;
} TMState;

typedef struct TMInstance
{
    TMState *states;
    
    uint16_t tape;
    uint16_t head;

    int8_t activeStateIndex;
} TMInstance;

int8_t move_tape(TMTransition transition, uint16_t *tape, uint16_t *head)
{
    if (transition.writeBit)
        one_bit_at_head(tape, *head);
    else
        zero_bit_at_head(tape, *head);

    switch (transition.tapeMoveDirection)
    {
    case LEFT:
        rol_nbit(head, 1);
        break;
    case RIGHT:
        ror_nbit(head, 1);
        break;

    case NONE:
        break;
    }

    return transition.nextStateIndex;
}

// progresses TM by a step and returns true if machine halted
bool process_TM_machine(TMInstance *TM)
{
    // get the active state
    TMState currentState = TM->states[TM->activeStateIndex];

    // decide transition + operate on tape and head + udpate active state
    if (TM->tape & TM->head) // pointed to bit is 1
        TM->activeStateIndex = move_tape(currentState.readOne, &(TM->tape), &(TM->head));
    else
        TM->activeStateIndex = move_tape(currentState.readZero, &(TM->tape), &(TM->head));

    // decide if halted
    if (TM->activeStateIndex < 0)
        return true;
    else
        return false;
}