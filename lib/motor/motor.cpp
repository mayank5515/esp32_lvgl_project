#include "motor.h"

#include <Arduino.h>
#include "screen_sequence.h"

/******************************************************
 * Internal Variables
 ******************************************************/

static volatile bool forwardStopRequest = false;
static volatile bool reverseStopRequest = false;
static volatile bool firingStartRequest = false;

static volatile bool firingCycleCompleted = false;

static MotorState motorState = IDLE;

static int motorDuty = 0;

static uint32_t stateTimer = 0;

/*
/******************************************************
 * Public APIs
 ******************************************************/

void Motor_Init()
{
    pinMode(MOTOR_IN1_PIN, OUTPUT);
    pinMode(MOTOR_IN2_PIN, OUTPUT);

    ledcSetup(
        MOTOR_FWD_CHANNEL,
        MOTOR_PWM_FREQ,
        MOTOR_PWM_RESOLUTION);

    ledcSetup(
        MOTOR_REV_CHANNEL,
        MOTOR_PWM_FREQ,
        MOTOR_PWM_RESOLUTION);

    ledcAttachPin(
        MOTOR_IN1_PIN,
        MOTOR_FWD_CHANNEL);

    ledcAttachPin(
        MOTOR_IN2_PIN,
        MOTOR_REV_CHANNEL);

    ledcWrite(MOTOR_FWD_CHANNEL, 0);
    ledcWrite(MOTOR_REV_CHANNEL, 0);

    digitalWrite(MOTOR_IN1_PIN, LOW);
    digitalWrite(MOTOR_IN2_PIN, LOW);

    stateTimer = millis();
}

void Motor_StartFiring()
{
    if (motorState == IDLE)
    {
        firingStartRequest = true;
    }
}

void Motor_RequestForwardStop()
{
    forwardStopRequest = true;
}

void Motor_RequestReverseStop()
{
    reverseStopRequest = true;
}

bool Motor_IsIdle()
{
    return (motorState == IDLE);
}

MotorState Motor_GetState()
{
    return motorState;
}

bool Motor_IsCycleCompleted()
{
    return firingCycleCompleted;
}

void Motor_ClearCycleCompleted()
{
    firingCycleCompleted = false;
}

/**************************
 * @brief Motor state machine.
 *
 * Controls bidirectional motor operation with:
 *  - Forward soft start
 *  - Forward run
 *  - Pause
 *  - Reverse soft start
 *  - Reverse run
 *  - Pause
 *
 * Also supports immediate stop requests from external buttons.
 **************************/
void Motor_Task()
{
    uint32_t now = millis();

    switch (motorState)
    {

    /**************************************************
     * IDLE
     **************************************************/
    case IDLE:
    {
        ledcWrite(MOTOR_FWD_CHANNEL, 0);
        ledcWrite(MOTOR_REV_CHANNEL, 0);

        if (firingStartRequest)
        {
            firingStartRequest = false;

            motorDuty = 0;
            stateTimer = millis();

            screen_sequence_show_firing_progress();

            motorState = FORWARD_RAMP_UP;
        }

        break;
    }

    /**************************************************
     * FORWARD RAMP UP
     **************************************************/
    case FORWARD_RAMP_UP:
    {
        if (now - stateTimer >= FWD_RAMP_UP_TIME)
        {
            if (motorDuty < 255)
            {
                motorDuty += ((255 * mS_Delay) / FWD_RAMP_UP_TIME);

                if (motorDuty > 255)
                    motorDuty = 255;

                ledcWrite(MOTOR_REV_CHANNEL, 0);
                ledcWrite(MOTOR_FWD_CHANNEL, motorDuty);

                Serial.printf(
                    "[%8lu ms] FORWARD_RAMP_UP Duty=%3d (%3d%%)\r\n",
                    now,
                    motorDuty,
                    map(motorDuty, 0, 255, 0, 100));
            }
            else
            {
                Serial.println("Forward Full Speed");

                stateTimer = millis();

                motorState = FORWARD_RUN;
            }
        }

        break;
    }

    /**************************************************
     * FORWARD RUN
     **************************************************/
    case FORWARD_RUN:
    {
        reverseStopRequest = false;

        if (forwardStopRequest)
        {
            forwardStopRequest = false;

            motorState = PAUSE_BEFORE_REV;

            stateTimer = millis();

            Serial.println(
                "PAUSE_BEFORE_REV triggered by GPIO14/D14");
        }
        else if (now - stateTimer >= FWD_RUN_TIME)
        {
            Serial.println(
                "PAUSE_BEFORE_REV triggered after 7 secs");

            motorState = PAUSE_BEFORE_REV;

            stateTimer = millis();
        }

        break;
    }
    /**************************************************
     * PAUSE BEFORE REVERSE
     **************************************************/
    case PAUSE_BEFORE_REV:
    {
        if (now - stateTimer >= PAUSE_TIME)
        {
            motorState = REVERSE_RAMP_UP;
            stateTimer = millis();

            Serial.println("PAUSE_BEFORE_REV");

            motorDuty = 0;
        }

        ledcWrite(MOTOR_REV_CHANNEL, 0);
        ledcWrite(MOTOR_FWD_CHANNEL, 0);

        break;
    }

    /**************************************************
     * REVERSE RAMP UP
     **************************************************/
    case REVERSE_RAMP_UP:
    {
        if (now - stateTimer >= RVS_RAMP_UP_TIME)
        {
            if (motorDuty < 255)
            {
                motorDuty += ((255 * mS_Delay) / RVS_RAMP_UP_TIME);

                if (motorDuty > 255)
                    motorDuty = 255;

                ledcWrite(MOTOR_REV_CHANNEL, motorDuty);
                ledcWrite(MOTOR_FWD_CHANNEL, 0);

                Serial.printf(
                    "[%8lu ms] REVERSE_RAMP_UP Duty=%3d (%3d%%)\r\n",
                    now,
                    motorDuty,
                    map(motorDuty, 0, 255, 0, 100));
            }
            else
            {
                Serial.println("Reverse Full Speed");

                stateTimer = millis();

                motorState = REVERSE_RUN;
            }
        }

        break;
    }

    /**************************************************
     * REVERSE RUN
     **************************************************/
    case REVERSE_RUN:
    {
        forwardStopRequest = false;

        if (reverseStopRequest)
        {
            reverseStopRequest = false;

            Serial.println(
                "PAUSE_BEFORE_FWD triggered by GPIO27 / D27");

            motorState = PAUSE_BEFORE_FWD;

            stateTimer = millis();
        }
        else if (now - stateTimer >= RVS_RUN_TIME)
        {
            Serial.println(
                "PAUSE_BEFORE_FWD triggered after 7 secs");

            motorState = PAUSE_BEFORE_FWD;

            stateTimer = millis();
        }

        break;
    }

    /**************************************************
     * PAUSE BEFORE FORWARD
     **************************************************/
    case PAUSE_BEFORE_FWD:
    {
        Serial.println("PAUSE BEFORE FWD");

        if (now - stateTimer >= PAUSE_TIME)
        {
            motorDuty = 0;

            motorState = COMPLETED;
        }

        ledcWrite(MOTOR_REV_CHANNEL, 0);
        ledcWrite(MOTOR_FWD_CHANNEL, 0);

        break;
    }

    /**************************************************
     * COMPLETED
     **************************************************/
    case COMPLETED:
    {
        Serial.println("COMPLETED !!");

        firingCycleCompleted = true;

        // Cleanup
        forwardStopRequest = false;
        reverseStopRequest = false;
        firingStartRequest = false;

        motorDuty = 0;

        ledcWrite(MOTOR_FWD_CHANNEL, 0);
        ledcWrite(MOTOR_REV_CHANNEL, 0);

        motorState = IDLE;

        break;
    }

    default:
        break;
    }
}