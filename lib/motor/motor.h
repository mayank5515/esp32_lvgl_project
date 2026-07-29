#ifndef MOTOR_H
#define MOTOR_H

#include <Arduino.h>

/* Motor Pin Configuration */

#define mS_Delay 20

#define MOTOR_IN1_PIN 12
#define MOTOR_IN2_PIN 27

#define MOTOR_FWD_CHANNEL 1
#define MOTOR_REV_CHANNEL 2

#define MOTOR_PWM_FREQ 20000
#define MOTOR_PWM_RESOLUTION 8

/* Motor Timing */

#define FWD_RAMP_UP_TIME 60
// #define FWD_RAMP_DOWN_TIME 50
#define FWD_RUN_TIME 7000
#define RVS_RAMP_UP_TIME 60
// #define RVS_RAMP_DOWN_TIME 50
#define RVS_RUN_TIME 7000

#define PAUSE_TIME 500

/*
======================================================
Motor State Machine

IDLE
  |
  V
FORWARD_RAMP_UP
  |
  V
FORWARD_RUN
  |
  V
PAUSE_BEFORE_REV
  |
  V
REVERSE_RAMP_UP
  |
  V
REVERSE_RUN
  |
  V
PAUSE_BEFORE_FWD
  |
  V
COMPLETED
  |
  V
IDLE
======================================================
*/

enum MotorState
{
    IDLE,

    FORWARD_RAMP_UP,
    FORWARD_RUN,
    PAUSE_BEFORE_REV,

    REVERSE_RAMP_UP,
    REVERSE_RUN,
    PAUSE_BEFORE_FWD,

    COMPLETED
};

/******************************************************
 * Initialization
 ******************************************************/

// Configure GPIOs, PWM channels and initialize motor
void Motor_Init();

/******************************************************
 * State Machine
 ******************************************************/

// Call repeatedly from loop()
void Motor_Task();

/******************************************************
 * Commands
 ******************************************************/

// Starts a complete firing cycle
void Motor_StartFiring();

// Request immediate stop while moving forward
void Motor_RequestForwardStop();

// Request immediate stop while moving reverse
void Motor_RequestReverseStop();

/******************************************************
 * Status
 ******************************************************/

// Returns true when motor is not running
bool Motor_IsIdle();

// Returns current motor state
MotorState Motor_GetState();

// Returns true once when the firing cycle completes
bool Motor_IsCycleCompleted();

// Clears completion flag after UI handles it
void Motor_ClearCycleCompleted();

#endif // MOTOR_H