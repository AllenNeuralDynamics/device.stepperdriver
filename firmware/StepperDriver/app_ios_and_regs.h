#ifndef _APP_IOS_AND_REGS_H_
#define _APP_IOS_AND_REGS_H_
#include "cpu.h"

void init_ios(void);
/************************************************************************/
/* Definition of input pins                                             */
/************************************************************************/
// ENCODER0_A               Description: Encoder 0 A
// ENCODER0_B               Description: Encoder 0 B
// ENCODER1_A               Description: Encoder 1 A
// ENCODER1_B               Description: Encoder 1 B
// ENCODER2_A               Description: Encoder 2 A
// ENCODER2_B               Description: Encoder 3 B
// INPUT0                   Description: Digital input 0
// INPUT1                   Description: Digital input 1
// INPUT2                   Description: Digital input 2
// INPUT3                   Description: Digital input 3
// ERROR_M0                 Description: Error report for motor 0
// ERROR_M1                 Description: Error report for motor 1
// ERROR_M2                 Description: Error report for motor 2
// ERROR_M3                 Description: Error report for motor 3
// EMERGENCY                Description: Emergency input

#define read_ENCODER0_A read_io(PORTD, 4)         // ENCODER0_A
#define read_ENCODER0_B read_io(PORTD, 5)         // ENCODER0_B
#define read_ENCODER1_A read_io(PORTE, 4)         // ENCODER1_A
#define read_ENCODER1_B read_io(PORTE, 5)         // ENCODER1_B
#define read_ENCODER2_A read_io(PORTF, 4)         // ENCODER2_A
#define read_ENCODER2_B read_io(PORTF, 5)         // ENCODER2_B
#define read_INPUT0 read_io(PORTK, 5)             // INPUT0
#define read_INPUT1 read_io(PORTQ, 2)             // INPUT1
#define read_INPUT2 read_io(PORTC, 5)             // INPUT2
#define read_INPUT3 read_io(PORTH, 7)             // INPUT3
#define read_ERROR_M0 read_io(PORTC, 2)           // ERROR_M0
#define read_ERROR_M1 read_io(PORTD, 2)           // ERROR_M1
#define read_ERROR_M2 read_io(PORTE, 2)           // ERROR_M2
#define read_ERROR_M3 read_io(PORTJ, 5)           // ERROR_M3
#define read_EMERGENCY read_io(PORTQ, 0)          // EMERGENCY

/************************************************************************/
/* Definition of output pins                                            */
/************************************************************************/
// LED_STATE                Description: State LED
// LED_POWER                Description: Power LED
// LED_M0                   Description: Motor 0 LED
// LED_M1                   Description: Motor 1 LED
// LED_M2                   Description: Motor 2 LED
// LED_M3                   Description: Motor 3 LED (DON'T USE YET)
// STEP_M0                  Description: Motor 0 step control
// STEP_M1                  Description: Motor 1 step control
// STEP_M2                  Description: Motor 2 step control
// STEP_M3                  Description: Motor 3 step control
// DIR_M0                   Description: Motor 0 direction control
// DIR_M1                   Description: Motor 1 direction control
// DIR_M2                   Description: Motor 2 direction control
// DIR_M3                   Description: Motor 3 direction control
// CFG0_M0                  Description: Motor 0 configuration pin 0
// CFG1_M0                  Description: Motor 0 configuration pin 1
// CFG2_M0                  Description: Motor 0 configuration pin 2
// CFG3_M0                  Description: Motor 0 configuration pin 3
// CFG5_M0                  Description: Motor 0 configuration pin 5
// CFG6_M0                  Description: Motor 0 configuration pin 6
// CFG7_M0                  Description: Motor 0 configuration pin 7
// DRIVE_ENABLE_M0          Description: Motor 0 drive enable
// CFG0_M1                  Description: Motor 1 configuration pin 0
// CFG1_M1                  Description: Motor 1 configuration pin 1
// CFG2_M1                  Description: Motor 1 configuration pin 2
// CFG3_M1                  Description: Motor 1 configuration pin 3
// CFG5_M1                  Description: Motor 1 configuration pin 5
// CFG6_M1                  Description: Motor 1 configuration pin 6
// CFG7_M1                  Description: Motor 1 configuration pin 7
// DRIVE_ENABLE_M1          Description: Motor 1 drive enable
// CFG0_M2                  Description: Motor 2 configuration pin 0
// CFG1_M2                  Description: Motor 2 configuration pin 1
// CFG2_M2                  Description: Motor 2 configuration pin 2
// CFG3_M2                  Description: Motor 2 configuration pin 3
// CFG5_M2                  Description: Motor 2 configuration pin 5
// CFG6_M2                  Description: Motor 2 configuration pin 6
// CFG7_M2                  Description: Motor 2 configuration pin 7
// DRIVE_ENABLE_M2          Description: Motor 2 drive enable
// CFG0_M3                  Description: Motor 3 configuration pin 0
// CFG1_M3                  Description: Motor 3 configuration pin 1
// CFG2_M3                  Description: Motor 3 configuration pin 2
// CFG3_M3                  Description: Motor 3 configuration pin 3
// CFG5_M3                  Description: Motor 3 configuration pin 5
// CFG6_M3                  Description: Motor 3 configuration pin 6
// CFG7_M3                  Description: Motor 3 configuration pin 7
// DRIVE_ENABLE_M3          Description: Motor 3 drive enable

/* LED_STATE */
#define set_LED_STATE set_io(PORTA, 6)
#define clr_LED_STATE clear_io(PORTA, 6)
#define tgl_LED_STATE toggle_io(PORTA, 6)
#define read_LED_STATE read_io(PORTA, 6)

/* LED_POWER */
#define set_LED_POWER set_io(PORTJ, 2)
#define clr_LED_POWER clear_io(PORTJ, 2)
#define tgl_LED_POWER toggle_io(PORTJ, 2)
#define read_LED_POWER read_io(PORTJ, 2)

/* LED_M0 */
#define set_LED_M0 set_io(PORTH, 3)
#define clr_LED_M0 clear_io(PORTH, 3)
#define tgl_LED_M0 toggle_io(PORTH, 3)
#define read_LED_M0 read_io(PORTH, 3)

/* LED_M1 */
#define set_LED_M1 set_io(PORTH, 4)
#define clr_LED_M1 clear_io(PORTH, 4)
#define tgl_LED_M1 toggle_io(PORTH, 4)
#define read_LED_M1 read_io(PORTH, 4)

/* LED_M2 */
#define set_LED_M2 set_io(PORTJ, 0)
#define clr_LED_M2 clear_io(PORTJ, 0)
#define tgl_LED_M2 toggle_io(PORTJ, 0)
#define read_LED_M2 read_io(PORTJ, 0)

/* LED_M3 */
#define set_LED_M3 set_io(PORTQ, 1)
#define clr_LED_M3 clear_io(PORTQ, 1)
#define tgl_LED_M3 toggle_io(PORTQ, 1)
#define read_LED_M3 read_io(PORTQ, 1)

/* STEP_M0 */
#define set_STEP_M0 set_io(PORTC, 0)
#define clr_STEP_M0 clear_io(PORTC, 0)
#define tgl_STEP_M0 toggle_io(PORTC, 0)
#define read_STEP_M0 read_io(PORTC, 0)

/* STEP_M1 */
#define set_STEP_M1 set_io(PORTD, 0)
#define clr_STEP_M1 clear_io(PORTD, 0)
#define tgl_STEP_M1 toggle_io(PORTD, 0)
#define read_STEP_M1 read_io(PORTD, 0)

/* STEP_M2 */
#define set_STEP_M2 set_io(PORTE, 0)
#define clr_STEP_M2 clear_io(PORTE, 0)
#define tgl_STEP_M2 toggle_io(PORTE, 0)
#define read_STEP_M2 read_io(PORTE, 0)

/* STEP_M3 */
#define set_STEP_M3 set_io(PORTF, 0)
#define clr_STEP_M3 clear_io(PORTF, 0)
#define tgl_STEP_M3 toggle_io(PORTF, 0)
#define read_STEP_M3 read_io(PORTF, 0)

/* DIR_M0 */
#define set_DIR_M0 set_io(PORTC, 1)
#define clr_DIR_M0 clear_io(PORTC, 1)
#define tgl_DIR_M0 toggle_io(PORTC, 1)
#define read_DIR_M0 read_io(PORTC, 1)

/* DIR_M1 */
#define set_DIR_M1 set_io(PORTD, 1)
#define clr_DIR_M1 clear_io(PORTD, 1)
#define tgl_DIR_M1 toggle_io(PORTD, 1)
#define read_DIR_M1 read_io(PORTD, 1)

/* DIR_M2 */
#define set_DIR_M2 set_io(PORTE, 1)
#define clr_DIR_M2 clear_io(PORTE, 1)
#define tgl_DIR_M2 toggle_io(PORTE, 1)
#define read_DIR_M2 read_io(PORTE, 1)

/* DIR_M3 */
#define set_DIR_M3 set_io(PORTF, 1)
#define clr_DIR_M3 clear_io(PORTF, 1)
#define tgl_DIR_M3 toggle_io(PORTF, 1)
#define read_DIR_M3 read_io(PORTF, 1)

/* CFG0_M0 */
#define set_CFG0_M0 set_io(PORTA, 0)
#define clr_CFG0_M0 clear_io(PORTA, 0)
#define tgl_CFG0_M0 toggle_io(PORTA, 0)
#define read_CFG0_M0 read_io(PORTA, 0)

/* CFG1_M0 */
#define set_CFG1_M0 set_io(PORTA, 1)
#define clr_CFG1_M0 clear_io(PORTA, 1)
#define tgl_CFG1_M0 toggle_io(PORTA, 1)
#define read_CFG1_M0 read_io(PORTA, 1)

/* CFG2_M0 */
#define set_CFG2_M0 set_io(PORTA, 2)
#define clr_CFG2_M0 clear_io(PORTA, 2)
#define tgl_CFG2_M0 toggle_io(PORTA, 2)
#define read_CFG2_M0 read_io(PORTA, 2)

/* CFG3_M0 */
#define set_CFG3_M0 set_io(PORTA, 3)
#define clr_CFG3_M0 clear_io(PORTA, 3)
#define tgl_CFG3_M0 toggle_io(PORTA, 3)
#define read_CFG3_M0 read_io(PORTA, 3)

/* CFG5_M0 */
#define set_CFG5_M0 set_io(PORTA, 5)
#define clr_CFG5_M0 clear_io(PORTA, 5)
#define tgl_CFG5_M0 toggle_io(PORTA, 5)
#define read_CFG5_M0 read_io(PORTA, 5)

/* CFG6_M0 */
#define set_CFG6_M0 set_io(PORTA, 7)
#define clr_CFG6_M0 clear_io(PORTA, 7)
#define tgl_CFG6_M0 toggle_io(PORTA, 7)
#define read_CFG6_M0 read_io(PORTA, 7)

/* CFG7_M0 */
#define set_CFG7_M0 set_io(PORTC, 4)
#define clr_CFG7_M0 clear_io(PORTC, 4)
#define tgl_CFG7_M0 toggle_io(PORTC, 4)
#define read_CFG7_M0 read_io(PORTC, 4)

/* DRIVE_ENABLE_M0 */
#define set_DRIVE_ENABLE_M0 clear_io(PORTC, 3)
#define clr_DRIVE_ENABLE_M0 set_io(PORTC, 3)
#define tgl_DRIVE_ENABLE_M0 toggle_io(PORTC, 3)
#define read_DRIVE_ENABLE_M0 read_io(PORTC, 3)

/* CFG0_M1 */
#define set_CFG0_M1 set_io(PORTB, 0)
#define clr_CFG0_M1 clear_io(PORTB, 0)
#define tgl_CFG0_M1 toggle_io(PORTB, 0)
#define read_CFG0_M1 read_io(PORTB, 0)

/* CFG1_M1 */
#define set_CFG1_M1 set_io(PORTB, 1)
#define clr_CFG1_M1 clear_io(PORTB, 1)
#define tgl_CFG1_M1 toggle_io(PORTB, 1)
#define read_CFG1_M1 read_io(PORTB, 1)

/* CFG2_M1 */
#define set_CFG2_M1 set_io(PORTB, 2)
#define clr_CFG2_M1 clear_io(PORTB, 2)
#define tgl_CFG2_M1 toggle_io(PORTB, 2)
#define read_CFG2_M1 read_io(PORTB, 2)

/* CFG3_M1 */
#define set_CFG3_M1 set_io(PORTB, 3)
#define clr_CFG3_M1 clear_io(PORTB, 3)
#define tgl_CFG3_M1 toggle_io(PORTB, 3)
#define read_CFG3_M1 read_io(PORTB, 3)

/* CFG5_M1 */
#define set_CFG5_M1 set_io(PORTB, 5)
#define clr_CFG5_M1 clear_io(PORTB, 5)
#define tgl_CFG5_M1 toggle_io(PORTB, 5)
#define read_CFG5_M1 read_io(PORTB, 5)

/* CFG6_M1 */
#define set_CFG6_M1 set_io(PORTB, 6)
#define clr_CFG6_M1 clear_io(PORTB, 6)
#define tgl_CFG6_M1 toggle_io(PORTB, 6)
#define read_CFG6_M1 read_io(PORTB, 6)

/* CFG7_M1 */
#define set_CFG7_M1 set_io(PORTB, 7)
#define clr_CFG7_M1 clear_io(PORTB, 7)
#define tgl_CFG7_M1 toggle_io(PORTB, 7)
#define read_CFG7_M1 read_io(PORTB, 7)

/* DRIVE_ENABLE_M1 */
#define set_DRIVE_ENABLE_M1 clear_io(PORTD, 3)
#define clr_DRIVE_ENABLE_M1 set_io(PORTD, 3)
#define tgl_DRIVE_ENABLE_M1 toggle_io(PORTD, 3)
#define read_DRIVE_ENABLE_M1 read_io(PORTD, 3)

/* CFG0_M2 */
#define set_CFG0_M2 set_io(PORTD, 6)
#define clr_CFG0_M2 clear_io(PORTD, 6)
#define tgl_CFG0_M2 toggle_io(PORTD, 6)
#define read_CFG0_M2 read_io(PORTD, 6)

/* CFG1_M2 */
#define set_CFG1_M2 set_io(PORTD, 7)
#define clr_CFG1_M2 clear_io(PORTD, 7)
#define tgl_CFG1_M2 toggle_io(PORTD, 7)
#define read_CFG1_M2 read_io(PORTD, 7)

/* CFG2_M2 */
#define set_CFG2_M2 set_io(PORTE, 6)
#define clr_CFG2_M2 clear_io(PORTE, 6)
#define tgl_CFG2_M2 toggle_io(PORTE, 6)
#define read_CFG2_M2 read_io(PORTE, 6)

/* CFG3_M2 */
#define set_CFG3_M2 set_io(PORTE, 7)
#define clr_CFG3_M2 clear_io(PORTE, 7)
#define tgl_CFG3_M2 toggle_io(PORTE, 7)
#define read_CFG3_M2 read_io(PORTE, 7)

/* CFG5_M2 */
#define set_CFG5_M2 set_io(PORTH, 1)
#define clr_CFG5_M2 clear_io(PORTH, 1)
#define tgl_CFG5_M2 toggle_io(PORTH, 1)
#define read_CFG5_M2 read_io(PORTH, 1)

/* CFG6_M2 */
#define set_CFG6_M2 set_io(PORTH, 2)
#define clr_CFG6_M2 clear_io(PORTH, 2)
#define tgl_CFG6_M2 toggle_io(PORTH, 2)
#define read_CFG6_M2 read_io(PORTH, 2)

/* CFG7_M2 */
#define set_CFG7_M2 set_io(PORTH, 5)
#define clr_CFG7_M2 clear_io(PORTH, 5)
#define tgl_CFG7_M2 toggle_io(PORTH, 5)
#define read_CFG7_M2 read_io(PORTH, 5)

/* DRIVE_ENABLE_M2 */
#define set_DRIVE_ENABLE_M2 clear_io(PORTE, 3)
#define clr_DRIVE_ENABLE_M2 set_io(PORTE, 3)
#define tgl_DRIVE_ENABLE_M2 toggle_io(PORTE, 3)
#define read_DRIVE_ENABLE_M2 read_io(PORTE, 3)

/* CFG0_M3 */
#define set_CFG0_M3 set_io(PORTH, 6)
#define clr_CFG0_M3 clear_io(PORTH, 6)
#define tgl_CFG0_M3 toggle_io(PORTH, 6)
#define read_CFG0_M3 read_io(PORTH, 6)

/* CFG1_M3 */
#define set_CFG1_M3 set_io(PORTJ, 1)
#define clr_CFG1_M3 clear_io(PORTJ, 1)
#define tgl_CFG1_M3 toggle_io(PORTJ, 1)
#define read_CFG1_M3 read_io(PORTJ, 1)

/* CFG2_M3 */
#define set_CFG2_M3 set_io(PORTJ, 3)
#define clr_CFG2_M3 clear_io(PORTJ, 3)
#define tgl_CFG2_M3 toggle_io(PORTJ, 3)
#define read_CFG2_M3 read_io(PORTJ, 3)

/* CFG3_M3 */
#define set_CFG3_M3 set_io(PORTJ, 4)
#define clr_CFG3_M3 clear_io(PORTJ, 4)
#define tgl_CFG3_M3 toggle_io(PORTJ, 4)
#define read_CFG3_M3 read_io(PORTJ, 4)

/* CFG5_M3 */
#define set_CFG5_M3 set_io(PORTJ, 7)
#define clr_CFG5_M3 clear_io(PORTJ, 7)
#define tgl_CFG5_M3 toggle_io(PORTJ, 7)
#define read_CFG5_M3 read_io(PORTJ, 7)

/* CFG6_M3 */
#define set_CFG6_M3 set_io(PORTK, 3)
#define clr_CFG6_M3 clear_io(PORTK, 3)
#define tgl_CFG6_M3 toggle_io(PORTK, 3)
#define read_CFG6_M3 read_io(PORTK, 3)

/* CFG7_M3 */
#define set_CFG7_M3 set_io(PORTK, 4)
#define clr_CFG7_M3 clear_io(PORTK, 4)
#define tgl_CFG7_M3 toggle_io(PORTK, 4)
#define read_CFG7_M3 read_io(PORTK, 4)

/* DRIVE_ENABLE_M3 */
#define set_DRIVE_ENABLE_M3 clear_io(PORTF, 7)
#define clr_DRIVE_ENABLE_M3 set_io(PORTF, 7)
#define tgl_DRIVE_ENABLE_M3 toggle_io(PORTF, 7)
#define read_DRIVE_ENABLE_M3 read_io(PORTF, 7)

/************************************************************************/
/* Registers' structure                                                 */
/************************************************************************/
typedef struct
{
    uint8_t REG_ENABLE_DRIVER;
    uint8_t REG_DISABLE_DRIVER;
    uint8_t REG_ENABLE_ENCODERS;
    uint8_t REG_DISABLE_ENCODERS;
    uint8_t REG_ENABLE_DIGITAL_INPUTS;
    uint8_t REG_DISABLE_DIGITAL_INPUTS;
    uint8_t REG_MOTOR0_OPERATION_MODE;
    uint8_t REG_MOTOR1_OPERATION_MODE;
    uint8_t REG_MOTOR2_OPERATION_MODE;
    uint8_t REG_MOTOR3_OPERATION_MODE;
    uint8_t REG_MOTOR0_MICROSTEP_RESOLUTION;
    uint8_t REG_MOTOR1_MICROSTEP_RESOLUTION;
    uint8_t REG_MOTOR2_MICROSTEP_RESOLUTION;
    uint8_t REG_MOTOR3_MICROSTEP_RESOLUTION;
    float REG_MOTOR0_MAXIMUM_RUN_CURRENT;
    float REG_MOTOR1_MAXIMUM_RUN_CURRENT;
    float REG_MOTOR2_MAXIMUM_RUN_CURRENT;
    float REG_MOTOR3_MAXIMUM_RUN_CURRENT;
    uint8_t REG_MOTOR0_HOLD_CURRENT_REDUCTION;
    uint8_t REG_MOTOR1_HOLD_CURRENT_REDUCTION;
    uint8_t REG_MOTOR2_HOLD_CURRENT_REDUCTION;
    uint8_t REG_MOTOR3_HOLD_CURRENT_REDUCTION;
    uint16_t REG_MOTOR0_STEP_INTERVAL;
    uint16_t REG_MOTOR1_STEP_INTERVAL;
    uint16_t REG_MOTOR2_STEP_INTERVAL;
    uint16_t REG_MOTOR3_STEP_INTERVAL;
    uint16_t REG_MOTOR0_MAXIMUM_STEP_INTERVAL;
    uint16_t REG_MOTOR1_MAXIMUM_STEP_INTERVAL;
    uint16_t REG_MOTOR2_MAXIMUM_STEP_INTERVAL;
    uint16_t REG_MOTOR3_MAXIMUM_STEP_INTERVAL;
    uint16_t REG_MOTOR0_STEP_ACCELERATION_INTERVAL;
    uint16_t REG_MOTOR1_STEP_ACCELERATION_INTERVAL;
    uint16_t REG_MOTOR2_STEP_ACCELERATION_INTERVAL;
    uint16_t REG_MOTOR3_STEP_ACCELERATION_INTERVAL;
    uint8_t REG_ENCODER_MODE;
    uint8_t REG_ENCODER_SAMPLING_RATE;
    uint8_t REG_INPUT0_OP_MODE;
    uint8_t REG_INPUT1_OP_MODE;
    uint8_t REG_INPUT2_OP_MODE;
    uint8_t REG_INPUT3_OP_MODE;
    uint8_t REG_INTERLOCK_ENABLED;
    uint8_t REG_ACCUMULATED_STEPS_SAMPLING_RATE;
    uint8_t REG_MOTOR_STOPPED;
    uint8_t REG_MOTOR_OVER_VOLTAGE_DETECTION;
    uint8_t REG_MOTOR_RAISED_ERROR;
    int16_t REG_ENCODERS[3];
    uint8_t REG_DIGITAL_INPUT_STATE;
    uint8_t REG_DEVICE_STATE;
    int32_t REG_MOVE_RELATIVE[4];
    int32_t REG_MOTOR0_MOVE_RELATIVE;
    int32_t REG_MOTOR1_MOVE_RELATIVE;
    int32_t REG_MOTOR2_MOVE_RELATIVE;
    int32_t REG_MOTOR3_MOVE_RELATIVE;
    int32_t REG_MOVE_ABSOLUTE[4];
    int32_t REG_MOTOR0_MOVE_ABSOLUTE;
    int32_t REG_MOTOR1_MOVE_ABSOLUTE;
    int32_t REG_MOTOR2_MOVE_ABSOLUTE;
    int32_t REG_MOTOR3_MOVE_ABSOLUTE;
    int32_t REG_ACCUMULATED_STEPS[4];
    int32_t REG_MOTOR0_ACCUMULATED_STEPS;
    int32_t REG_MOTOR1_ACCUMULATED_STEPS;
    int32_t REG_MOTOR2_ACCUMULATED_STEPS;
    int32_t REG_MOTOR3_ACCUMULATED_STEPS;
    int32_t REG_MAX_POSITION[4];
    int32_t REG_MOTOR0_MAX_POSITION;
    int32_t REG_MOTOR1_MAX_POSITION;
    int32_t REG_MOTOR2_MAX_POSITION;
    int32_t REG_MOTOR3_MAX_POSITION;
    int32_t REG_MIN_POSITION[4];
    int32_t REG_MOTOR0_MIN_POSITION;
    int32_t REG_MOTOR1_MIN_POSITION;
    int32_t REG_MOTOR2_MIN_POSITION;
    int32_t REG_MOTOR3_MIN_POSITION;
    int32_t REG_STEP_RELATIVE[4];
    int32_t REG_MOTOR0_STEP_RELATIVE;
    int32_t REG_MOTOR1_STEP_RELATIVE;
    int32_t REG_MOTOR2_STEP_RELATIVE;
    int32_t REG_MOTOR3_STEP_RELATIVE;
    uint8_t REG_STOP_MOTORS;
    uint8_t REG_RESET_MOTORS;
    uint8_t REG_RESET_ENCODERS;
    uint8_t REG_RESERVED0;
    uint8_t REG_RESERVED1;
    uint8_t REG_RESERVED2;
    uint8_t REG_RESERVED3;
    uint8_t REG_RESERVED4;
    uint8_t REG_RESERVED5;
    uint8_t REG_RESERVED6;
    uint8_t REG_RESERVED7;
    uint16_t REG_RESERVED8;
    uint16_t REG_RESERVED9;
    uint16_t REG_RESERVED10;
    uint16_t REG_RESERVED11;
    uint16_t REG_RESERVED12;
    uint16_t REG_RESERVED13;
    int16_t REG_RESERVED14;
    int16_t REG_RESERVED15;
    uint8_t REG_RESERVED16;
    uint8_t REG_TRIGGER_QUICK_MOVEMENT;
    float REG_MOTOR1_QUICK_MOVEMENT_PULSE_DISTANCE;
    float REG_MOTOR2_QUICK_MOVEMENT_PULSE_DISTANCE;
    float REG_MOTOR1_QUICK_MOVEMENT_NOMINAL_SPEED;
    float REG_MOTOR2_QUICK_MOVEMENT_NOMINAL_SPEED;
    float REG_MOTOR1_QUICK_MOVEMENT_INITIAL_SPEED;
    float REG_MOTOR2_QUICK_MOVEMENT_INITIAL_SPEED;
    float REG_MOTOR1_QUICK_MOVEMENT_ACCELERATION;
    float REG_MOTOR2_QUICK_MOVEMENT_ACCELERATION;
    float REG_MOTOR1_QUICK_MOVEMENT_DISTANCE;
    float REG_MOTOR2_QUICK_MOVEMENT_DISTANCE;
    uint32_t REG_MOTOR0_ACCELERATION;
    uint32_t REG_MOTOR1_ACCELERATION;
    uint32_t REG_MOTOR2_ACCELERATION;
    uint32_t REG_MOTOR3_ACCELERATION;
    uint8_t REG_HOME_MOTORS;
    uint8_t REG_HOMING_STATE;
    uint8_t REG_HOMING_CONFIG[4];
    uint16_t REG_HOMING_STEP_INTERVAL[4];
    uint16_t REG_HOMING_SLOW_STEP_INTERVAL[4];
    uint32_t REG_HOMING_SEARCH_DISTANCE[4];
    uint16_t REG_HOMING_BACKOFF[4];
    uint8_t REG_RESET_STATUS[4];
} AppRegs;

/************************************************************************/
/* Registers' address                                                   */
/************************************************************************/
/* Registers */
#define ADD_REG_ENABLE_DRIVER                           32 // U8     Enables the drivers selected in the bit-mask. If a driver is already enabled, it remains enabled. The write is refused while the interlock connector does not match InterlockEnabled, or if a selected driver has a latched fault (see MotorRaisedError). After the interlock permits the device again, the drivers switch on only once it has matched for 250 ms (see DeviceState).
#define ADD_REG_DISABLE_DRIVER                          33 // U8     Disables the driver for a specific stepper motor, which prevents current from being sent to the motor or load. If the driver is already disabled, the driver remains disabled. Also stops the motor, cancels any move queued behind the current one, and clears its homed bit.
#define ADD_REG_ENABLE_ENCODERS                         34 // U8     Specifies a set of port quadrature counters to enable in the device.
#define ADD_REG_DISABLE_ENCODERS                        35 // U8     Specifies a set of port quadrature counters to disable in the device.
#define ADD_REG_ENABLE_DIGITAL_INPUTS                   36 // U8     Specifies a set of digital inputs to enable in the device.
#define ADD_REG_DISABLE_DIGITAL_INPUTS                  37 // U8     Specifies a set of digital inputs to disable in the device.
#define ADD_REG_MOTOR0_OPERATION_MODE                   38 // U8     Configures the operation mode for motor 0.
#define ADD_REG_MOTOR1_OPERATION_MODE                   39 // U8     Configures the operation mode for motor 1.
#define ADD_REG_MOTOR2_OPERATION_MODE                   40 // U8     Configures the operation mode for motor 2.
#define ADD_REG_MOTOR3_OPERATION_MODE                   41 // U8     Configures the operation mode for motor 3.
#define ADD_REG_MOTOR0_MICROSTEP_RESOLUTION             42 // U8     Configures the microstep resolution for motor 0.
#define ADD_REG_MOTOR1_MICROSTEP_RESOLUTION             43 // U8     Configures the microstep resolution for motor 1.
#define ADD_REG_MOTOR2_MICROSTEP_RESOLUTION             44 // U8     Configures the microstep resolution for motor 2.
#define ADD_REG_MOTOR3_MICROSTEP_RESOLUTION             45 // U8     Configures the microstep resolution for motor 3.
#define ADD_REG_MOTOR0_MAXIMUM_RUN_CURRENT              46 // FLOAT  Configures the maximum run RMS current per phase for motor 0.
#define ADD_REG_MOTOR1_MAXIMUM_RUN_CURRENT              47 // FLOAT  Configures the maximum run RMS current per phase for motor 1.
#define ADD_REG_MOTOR2_MAXIMUM_RUN_CURRENT              48 // FLOAT  Configures the maximum run RMS current per phase for motor 2.
#define ADD_REG_MOTOR3_MAXIMUM_RUN_CURRENT              49 // FLOAT  Configures the maximum run RMS current per phase for motor 3.
#define ADD_REG_MOTOR0_HOLD_CURRENT_REDUCTION           50 // U8     Configures the hold current reduction for motor 0.
#define ADD_REG_MOTOR1_HOLD_CURRENT_REDUCTION           51 // U8     Configures the hold current reduction for motor 1.
#define ADD_REG_MOTOR2_HOLD_CURRENT_REDUCTION           52 // U8     Configures the hold current reduction for motor 2.
#define ADD_REG_MOTOR3_HOLD_CURRENT_REDUCTION           53 // U8     Configures the hold current reduction for motor 3.
#define ADD_REG_MOTOR0_STEP_INTERVAL                    54 // U16    Configures the time between step motor pulses (us) when running at nominal speed for motor 0. This is the cruise speed of the trapezoidal profile. The range is 10 to 16000 us (firmware 0.9 allowed 100 to 20000); the upper limit is the 16-bit pulse timer at 0.25 us resolution.
#define ADD_REG_MOTOR1_STEP_INTERVAL                    55 // U16    Configures the time between step motor pulses (us) when running at nominal speed for motor 1.
#define ADD_REG_MOTOR2_STEP_INTERVAL                    56 // U16    Configures the time between step motor pulses (us) when running at nominal speed for motor 2.
#define ADD_REG_MOTOR3_STEP_INTERVAL                    57 // U16    Configures the time between step motor pulses (us) when running at nominal speed for motor 3.
#define ADD_REG_MOTOR0_MAXIMUM_STEP_INTERVAL            58 // U16    Configures the time between step motor pulses (us) used when starting or stopping a movement for motor 0. This is the start/stop speed of the trapezoidal profile. The range is 10 to 16000 us (firmware 0.9 allowed 100 to 20000); the upper limit is the 16-bit pulse timer at 0.25 us resolution.
#define ADD_REG_MOTOR1_MAXIMUM_STEP_INTERVAL            59 // U16    Configures the time between step motor pulses (us) used when starting or stopping a movement for motor 1.
#define ADD_REG_MOTOR2_MAXIMUM_STEP_INTERVAL            60 // U16    Configures the time between step motor pulses (us) used when starting or stopping a movement for motor 2.
#define ADD_REG_MOTOR3_MAXIMUM_STEP_INTERVAL            61 // U16    Configures the time between step motor pulses (us) used when starting or stopping a movement for motor 3.
#define ADD_REG_MOTOR0_STEP_ACCELERATION_INTERVAL       62 // U16    Deprecated since firmware 1.0, kept for compatibility. Writing this register sets Motor0Acceleration to the constant acceleration that reproduces the duration of the old ramp (which removed this many microseconds from the pulse interval on every pulse). Prefer Motor0Acceleration.
#define ADD_REG_MOTOR1_STEP_ACCELERATION_INTERVAL       63 // U16    Deprecated since firmware 1.0, see Motor0StepAccelerationInterval. Prefer Motor1Acceleration.
#define ADD_REG_MOTOR2_STEP_ACCELERATION_INTERVAL       64 // U16    Deprecated since firmware 1.0, see Motor0StepAccelerationInterval. Prefer Motor2Acceleration.
#define ADD_REG_MOTOR3_STEP_ACCELERATION_INTERVAL       65 // U16    Deprecated since firmware 1.0, see Motor0StepAccelerationInterval. Prefer Motor3Acceleration.
#define ADD_REG_ENCODER_MODE                            66 // U8     Configures the operation mode of the quadrature encoder.
#define ADD_REG_ENCODER_SAMPLING_RATE                   67 // U8     Configures the sampling rate of the quadrature encoder event.
#define ADD_REG_INPUT0_OP_MODE                          68 // U8     Configures the operation mode for digital input 0.
#define ADD_REG_INPUT1_OP_MODE                          69 // U8     Configures the operation mode for digital input 1.
#define ADD_REG_INPUT2_OP_MODE                          70 // U8     Configures the operation mode for digital input 2.
#define ADD_REG_INPUT3_OP_MODE                          71 // U8     Configures the operation mode for digital input 3.
#define ADD_REG_INTERLOCK_ENABLED                       72 // U8     Configures the external interlock connector state (Open or Closed) that permits the drivers to be on. The interlock is a firmware switch for turning the motors off, not a safety function. Whenever the connector stops matching this setting, including straight after a write to this register, every driver switches off at once, all motion and queued moves are cancelled, and the homed bits clear. The drivers that were enabled switch back on once the connector has matched again for 250 ms, except any with a latched fault.
#define ADD_REG_ACCUMULATED_STEPS_SAMPLING_RATE         73 // U8     Configures the dispatch rate of the accumulated steps event.
#define ADD_REG_MOTOR_STOPPED                           74 // U8     Emitted when any of the motors stops.
#define ADD_REG_MOTOR_OVER_VOLTAGE_DETECTION            75 // U8     Contains a bit mask specifying the motor where the over voltage detection and protection mechanism occurred, which can happen when the there's a quick deceleration from a high velocity or when the motor stalls (not implemented).
#define ADD_REG_MOTOR_RAISED_ERROR                      76 // U8     Contains a bit mask specifying the motor that triggered the error which can be happen in case of short-circuit or driver temperature above 165 degrees celsius.
#define ADD_REG_ENCODERS                                77 // I16    Contains the quadrature encoder readings.
#define ADD_REG_DIGITAL_INPUT_STATE                     78 // U8     Reflects the state of the digital input lines.
#define ADD_REG_DEVICE_STATE                            79 // U8     Contains the state of the device. Enabled means the interlock permits the device and has done so for 250 ms, so enabled drivers may be on; Disabled means every driver is off. An event is sent on each change.
#define ADD_REG_MOVE_RELATIVE                           80 // I32    Moves all motors by the number of steps written in this array register and set the direction according to the value's signal. If a motor is disable, the user should set the value to 0.
#define ADD_REG_MOTOR0_MOVE_RELATIVE                    81 // I32    Moves motor 0 by the number of steps written in this register and set the direction according to the value's signal.
#define ADD_REG_MOTOR1_MOVE_RELATIVE                    82 // I32    Moves motor 1 by the number of steps written in this register and set the direction according to the value's signal.
#define ADD_REG_MOTOR2_MOVE_RELATIVE                    83 // I32    Moves motor 2 by the number of steps written in this register and set the direction according to the value's signal.
#define ADD_REG_MOTOR3_MOVE_RELATIVE                    84 // I32    Moves motor 3 by the number of steps written in this register and set the direction according to the value's signal.
#define ADD_REG_MOVE_ABSOLUTE                           85 // I32    Moves all motors to the absolute position written in this array register. If a motor is disable, the user should set the value to 0.
#define ADD_REG_MOTOR0_MOVE_ABSOLUTE                    86 // I32    Moves motor 0 to the absolute position written in this register.
#define ADD_REG_MOTOR1_MOVE_ABSOLUTE                    87 // I32    Moves motor 1 to the absolute position written in this register.
#define ADD_REG_MOTOR2_MOVE_ABSOLUTE                    88 // I32    Moves motor 2 to the absolute position written in this register.
#define ADD_REG_MOTOR3_MOVE_ABSOLUTE                    89 // I32    Moves motor 3 to the absolute position written in this register.
#define ADD_REG_ACCUMULATED_STEPS                       90 // I32    Contains the accumulated steps of all motors. Write a value to set the accumulated steps. An event will be emitted with a dispatch rate defined in AccumulatedStepsSamplingRate.
#define ADD_REG_MOTOR0_ACCUMULATED_STEPS                91 // I32    Contains the accumulated number of steps of motor 0. Write a value to set the current number of accumulated steps.
#define ADD_REG_MOTOR1_ACCUMULATED_STEPS                92 // I32    Contains the accumulated number of steps of motor 1. Write a value to set the current number of accumulated steps.
#define ADD_REG_MOTOR2_ACCUMULATED_STEPS                93 // I32    Contains the accumulated number of steps of motor 2. Write a value to set the current number of accumulated steps.
#define ADD_REG_MOTOR3_ACCUMULATED_STEPS                94 // I32    Contains the accumulated number of steps of motor 3. Write a value to set the current number of accumulated steps.
#define ADD_REG_MAX_POSITION                            95 // I32    Defines the limit of the accumulated steps for the positive movement of all motors. The device will not let the motors move further than this value. A value equal to 0 will disable the limits.
#define ADD_REG_MOTOR0_MAX_POSITION                     96 // I32    Specifies the limit of the accumulated steps for the positive movement of motor 0. The device will not let the motor move further than this value. A value equal to 0 disables the feature.
#define ADD_REG_MOTOR1_MAX_POSITION                     97 // I32    Specifies the limit of the accumulated steps for the positive movement of motor 1. The device will not let the motor move further than this value. A value equal to 0 disables the feature.
#define ADD_REG_MOTOR2_MAX_POSITION                     98 // I32    Specifies the limit of the accumulated steps for the positive movement of motor 2. The device will not let the motor move further than this value. A value equal to 0 disables the feature.
#define ADD_REG_MOTOR3_MAX_POSITION                     99 // I32    Specifies the limit of the accumulated steps for the positive movement of motor 3. The device will not let the motor move further than this value. A value equal to 0 disables the feature.
#define ADD_REG_MIN_POSITION                           100 // I32    Defines the limit of the accumulated steps for the negative movement of all motors. The device will not let the motors move further than this value. A value equal to 0 will disable the limits.
#define ADD_REG_MOTOR0_MIN_POSITION                    101 // I32    Specifies the limit of the accumulated steps for the negative movement of motor 0. The device will not let the motor move further than this value. A value equal to 0 disables the feature.
#define ADD_REG_MOTOR1_MIN_POSITION                    102 // I32    Specifies the limit of the accumulated steps for the negative movement of motor 1. The device will not let the motor move further than this value. A value equal to 0 disables the feature.
#define ADD_REG_MOTOR2_MIN_POSITION                    103 // I32    Specifies the limit of the accumulated steps for the negative movement of motor 2. The device will not let the motor move further than this value. A value equal to 0 disables the feature.
#define ADD_REG_MOTOR3_MIN_POSITION                    104 // I32    Specifies the limit of the accumulated steps for the negative movement of motor 3. The device will not let the motor move further than this value. A value equal to 0 disables the feature.
#define ADD_REG_STEP_RELATIVE                          105 // I32    Runs all motors continuously at the step interval (us) given by this array, without acceleration ramp; the sign gives the direction and 0 stops. Since firmware 1.0 speed changes and stops take effect within 1 ms, a direction change stops the motor before reversing, travel limits are honoured, and the write is refused if the pulse rates of all moving motors would exceed the CPU budget. Intervals above 16000 us are refused, and 1-9 us stops the motor like 0. All four values are checked before any motor changes, so a refused write changes no motor, and the motors that start are admitted to the CPU budget together. A motor that is homing must be given 0, which leaves its homing running; any other value for it refuses the write.
#define ADD_REG_MOTOR0_STEP_RELATIVE                   106 // I32    Runs motor 0 continuously at the step interval (us) given by this register, without acceleration ramp. The sign gives the direction and 0 stops. Intervals above 16000 us are refused. See StepRelative for the firmware 1.0 behaviour.
#define ADD_REG_MOTOR1_STEP_RELATIVE                   107 // I32    Runs motor 1 continuously at the step interval (us) given by this register, without acceleration ramp. The sign gives the direction and 0 stops. Intervals above 16000 us are refused. See StepRelative for the firmware 1.0 behaviour.
#define ADD_REG_MOTOR2_STEP_RELATIVE                   108 // I32    Runs motor 2 continuously at the step interval (us) given by this register, without acceleration ramp. The sign gives the direction and 0 stops. Intervals above 16000 us are refused. See StepRelative for the firmware 1.0 behaviour.
#define ADD_REG_MOTOR3_STEP_RELATIVE                   109 // I32    Runs motor 3 continuously at the step interval (us) given by this register, without acceleration ramp. The sign gives the direction and 0 stops. Intervals above 16000 us are refused. See StepRelative for the firmware 1.0 behaviour.
#define ADD_REG_STOP_MOTORS                            110 // U8     Stops the motors selected in the bit-mask at the next pulse. Also cancels homing and any move queued behind the current one, so nothing starts after the stop.
#define ADD_REG_RESET_MOTORS                           111 // U8     Resets the internal motor driver which also clears any eventual error (not implemented).
#define ADD_REG_RESET_ENCODERS                         112 // U8     Resets the encoder.
#define ADD_REG_RESERVED0                              113 // U8     Contains the CFG configuration pins of the TMC2210 driver that controls motor 0.
#define ADD_REG_RESERVED1                              114 // U8     Contains the CFG configuration pins of the TMC2210 driver that controls motor 1.
#define ADD_REG_RESERVED2                              115 // U8     Contains the CFG configuration pins of the TMC2210 driver that controls motor 2.
#define ADD_REG_RESERVED3                              116 // U8     Contains the CFG configuration pins of the TMC2210 driver that controls motor 3.
#define ADD_REG_RESERVED4                              117 // U8     Contains the raw data of the digital potentiometer that controls current limit of motor 0.
#define ADD_REG_RESERVED5                              118 // U8     Contains the raw data of the digital potentiometer that controls current limit of motor 1.
#define ADD_REG_RESERVED6                              119 // U8     Contains the raw data of the digital potentiometer that controls current limit of motor 2.
#define ADD_REG_RESERVED7                              120 // U8     Contains the raw data of the digital potentiometer that controls current limit of motor 3.
#define ADD_REG_RESERVED8                              121 // U16    Reserved register.
#define ADD_REG_RESERVED9                              122 // U16    Reserved register.
#define ADD_REG_RESERVED10                             123 // U16    Reserved register.
#define ADD_REG_RESERVED11                             124 // U16    Reserved register.
#define ADD_REG_RESERVED12                             125 // U16    Reserved register.
#define ADD_REG_RESERVED13                             126 // U16    Reserved register.
#define ADD_REG_RESERVED14                             127 // I16    Reserved register.
#define ADD_REG_RESERVED15                             128 // I16    Reserved register.
#define ADD_REG_RESERVED16                             129 // U8     Reserved register.
#define ADD_REG_TRIGGER_QUICK_MOVEMENT                 130 // U8     Triggers a quick movement on motors 1 and/or 2 using the Quick* settings. Since firmware 1.0 this runs the same trapezoidal engine as MoveRelative; the write is refused if the move would exceed the CPU budget (see Motor0Acceleration), or if the nominal or initial speed is above 100000 pulses per second.
#define ADD_REG_MOTOR1_QUICK_MOVEMENT_PULSE_DISTANCE   131 // FLOAT  Sets the distance travelled per pulse, in micrometers, for quick movements of motor 1 (e.g. 1.25 for 8 microsteps on a 2 mm lead).
#define ADD_REG_MOTOR2_QUICK_MOVEMENT_PULSE_DISTANCE   132 // FLOAT  Sets the distance travelled per pulse, in micrometers, for quick movements of motor 2.
#define ADD_REG_MOTOR1_QUICK_MOVEMENT_NOMINAL_SPEED    133 // FLOAT  Sets the target speed for a quick movement, in millimeters per second, for the Motor 1.
#define ADD_REG_MOTOR2_QUICK_MOVEMENT_NOMINAL_SPEED    134 // FLOAT  Sets the target speed for a quick movement, in millimeters per second, for the Motor 2.
#define ADD_REG_MOTOR1_QUICK_MOVEMENT_INITIAL_SPEED    135 // FLOAT  Sets the initial speed for a quick movement, in millimeters per second, for the Motor 1.
#define ADD_REG_MOTOR2_QUICK_MOVEMENT_INITIAL_SPEED    136 // FLOAT  Sets the initial speed for a quick movement, in millimeters per second, for the Motor 2.
#define ADD_REG_MOTOR1_QUICK_MOVEMENT_ACCELERATION     137 // FLOAT  Sets the acceleration for a quick movement, in meters per second^2, for the Motor 1.
#define ADD_REG_MOTOR2_QUICK_MOVEMENT_ACCELERATION     138 // FLOAT  Sets the acceleration for a quick movement, in meters per second^2, for the Motor 2.
#define ADD_REG_MOTOR1_QUICK_MOVEMENT_DISTANCE         139 // FLOAT  Sets the travel distance of a quick movement, in millimeters, for the Motor 1.
#define ADD_REG_MOTOR2_QUICK_MOVEMENT_DISTANCE         140 // FLOAT  Sets the travel distance of a quick movement, in millimeters, for the Motor 2.
#define ADD_REG_MOTOR0_ACCELERATION                    141 // U32    Acceleration of motor 0 in steps per second squared, used by every move. The motor accelerates from the speed given by Motor0MaximumStepInterval to the speed given by Motor0StepInterval, cruises, and decelerates symmetrically (trapezoidal profile). Moves are refused when the pulse rates of all moving motors together exceed the device's CPU budget: each motor costs about 2.5 us per pulse and the total must stay below 30% of the CPU (e.g. one motor at 10 us between pulses, or four at 34 us).
#define ADD_REG_MOTOR1_ACCELERATION                    142 // U32    Acceleration of motor 1 in steps per second squared, used by every move.
#define ADD_REG_MOTOR2_ACCELERATION                    143 // U32    Acceleration of motor 2 in steps per second squared, used by every move.
#define ADD_REG_MOTOR3_ACCELERATION                    144 // U32    Acceleration of motor 3 in steps per second squared, used by every move.
#define ADD_REG_HOME_MOTORS                            145 // U8     Starts homing the motors in the bit mask against the endstop configured in HomingConfig. Each motor runs its own sequence: if the sensor is already triggered it first moves away until it releases (at most 4 x HomingBackoff pulses), then searches toward it at HomingStepInterval (at most HomingSearchDistance pulses), backs off by HomingBackoff pulses, and approaches again at HomingSlowStepInterval (at most 2 x HomingBackoff pulses). The sensor is caught in an interrupt and the motor stops at the next pulse; that point becomes position 0. A motor that is moving is stopped first. Motors already homing are not restarted, so a later write can add motors while others are still homing. The write is refused if a selected driver is disabled, its HomingSearchDistance is 0, or the motors would exceed the CPU budget (see Motor0Acceleration). While homing, the motor's travel limits are ignored (the limit registers are not changed), moves written to it are refused, InputNOpMode stops do not apply to it, and it emits no MotorStopped events; the outcome is reported by HomingState. StopMotors cancels homing, and DisableDigitalInputs is refused for an endstop input in use. Acceleration and start speed come from MotorNAcceleration and MotorNMaximumStepInterval.
#define ADD_REG_HOMING_STATE                           146 // U8     Homing state of all motors, emitted whenever it changes. A motor is homed after a successful homing; it is no longer homed when homing starts again, fails or is cancelled, when its driver is disabled, or on a driver error or emergency stop.
#define ADD_REG_HOMING_CONFIG                          147 // U8     Endstop configuration of each motor. Bits 0-1 select the digital input (0-3) wired to the endstop; bit 4 (0x10) set means the endstop is at the positive end of travel (default: negative end); bit 5 (0x20) set means the sensor pulls the line low when triggered (default: the line goes high when triggered). Homing enables the input's interrupt, and with it its DigitalInputState events. Default: motor n uses input n, negative end, active high.
#define ADD_REG_HOMING_STEP_INTERVAL                   148 // U16    Time between pulses, in microseconds, while searching for the endstop and backing off from it (default 100).
#define ADD_REG_HOMING_SLOW_STEP_INTERVAL              149 // U16    Time between pulses, in microseconds, for the final approach to the endstop (default 500). The motor stops about 300 us after the sensor edge, so the stop lands within one pulse of the edge at 400 us and above, but 3 pulses past it at 100 us (measured; the offset is the same every time). At speed the carriage also leads the step count by up to tens of pulses, so a slow final approach is what makes position 0 repeatable.
#define ADD_REG_HOMING_SEARCH_DISTANCE                 150 // U32    Maximum number of pulses travelled while searching for the endstop; set it a little above the travel of the stage (e.g. 25600 = 32 mm at 1.25 um for a 30 mm stage). Homing fails if the sensor is not found within it. This is the only protection against a disconnected or dead endstop: an unplugged input reads as "not triggered" for an active-high sensor, so the motor searches the full distance and pushes against the hard stop for whatever part of it lies beyond the travel. The default 0 refuses HomeMotors for that motor until it is set.
#define ADD_REG_HOMING_BACKOFF                         151 // U16    Pulses to move away from the endstop between the search and the final approach (default 800). Must be larger than the sensor's hysteresis, or homing fails.
#define ADD_REG_RESET_STATUS                           152 // U8     Why the device last started, kept across resets. The firmware is watched by a watchdog: if it stops running, the board resets within milliseconds and every motor stops. After a watchdog, halt or motion-check reset (Cause 2, 3 or 4) the drivers stay off, even if EnableDriver was saved, until the host writes EnableDriver again. Positions and homing are lost in any reset, so re-home after one.

/************************************************************************/
/* StepperDriver registers' memory limits                               */
/*                                                                      */
/* DON'T change the APP_REGS_ADD_MIN value !!!                          */
/* DON'T change these names !!!                                         */
/************************************************************************/
/* Memory limits */
#define APP_REGS_ADD_MIN                    0x20
#define APP_REGS_ADD_MAX                    0x98
#define APP_NBYTES_OF_REG_BANK              404

/************************************************************************/
/* Registers' bits                                                      */
/************************************************************************/
#define B_MOTOR0                                                (1<<0)       //
#define B_MOTOR1                                                (1<<1)       //
#define B_MOTOR2                                                (1<<2)       //
#define B_MOTOR3                                                (1<<3)       //
#define B_ENCODER0                                              (1<<0)       //
#define B_ENCODER1                                              (1<<1)       //
#define B_ENCODER2                                              (1<<2)       //
#define B_INPUT0                                                (1<<0)       //
#define B_INPUT1                                                (1<<1)       //
#define B_INPUT2                                                (1<<2)       //
#define B_INPUT3                                                (1<<3)       //
#define B_INPUT0                                                (1<<0)       //
#define B_INPUT1                                                (1<<1)       //
#define B_INPUT2                                                (1<<2)       //
#define B_INPUT3                                                (1<<3)       //
#define B_INPUT0_CHANGED                                        (1<<4)       //
#define B_INPUT1_CHANGED                                        (1<<5)       //
#define B_INPUT2_CHANGED                                        (1<<6)       //
#define B_INPUT3_CHANGED                                        (1<<7)       //
#define MSK_ENCODER_MODE_CONFIG                                 0x01         //
#define GM_ENCODER_MODE_CONFIG_POSITION                         0x00         //
#define GM_ENCODER_MODE_CONFIG_DISPLACEMENT                     0x01         //
#define MSK_ENCODER_SAMPLING_RATE_CONFIG                        0x03         //
#define GM_ENCODER_SAMPLING_RATE_CONFIG_RATE100_HZ              0x00         //
#define GM_ENCODER_SAMPLING_RATE_CONFIG_RATE200_HZ              0x01         //
#define GM_ENCODER_SAMPLING_RATE_CONFIG_RATE250_HZ              0x02         //
#define GM_ENCODER_SAMPLING_RATE_CONFIG_RATE500_HZ              0x03         //
#define MSK_MOTOR_OPERATION_MODE                                0x01         //
#define GM_MOTOR_OPERATION_MODE_QUIET_MODE                      0x00         //
#define GM_MOTOR_OPERATION_MODE_DYNAMIC_MOVEMENTS               0x01         //
#define MSK_MICROSTEP_RESOLUTION                                0x03         //
#define GM_MICROSTEP_RESOLUTION_MICROSTEP8                      0x00         //
#define GM_MICROSTEP_RESOLUTION_MICROSTEP16                     0x01         //
#define GM_MICROSTEP_RESOLUTION_MICROSTEP32                     0x02         //
#define GM_MICROSTEP_RESOLUTION_MICROSTEP64                     0x03         //
#define MSK_HOLD_CURRENT_REDUCTION                              0x03         //
#define GM_HOLD_CURRENT_REDUCTION_REDUCTION_TO50_PERCENT        0x00         //
#define GM_HOLD_CURRENT_REDUCTION_REDUCTION_TO25_PERCENT        0x01         //
#define GM_HOLD_CURRENT_REDUCTION_REDUCTION_TO12_PERCENT        0x02         //
#define GM_HOLD_CURRENT_REDUCTION_NO_REDUCTION                  0x03         //
#define MSK_INPUT_OP_MODE_CONFIG                                0x3F         //
#define GM_INPUT_OP_MODE_CONFIG_EVENT_ONLY                      0x00         //
#define GM_INPUT_OP_MODE_CONFIG_STOP_MOTOR0_ON_RISING           0x10         //
#define GM_INPUT_OP_MODE_CONFIG_STOP_MOTOR1_ON_RISING           0x11         //
#define GM_INPUT_OP_MODE_CONFIG_STOP_MOTOR2_ON_RISING           0x12         //
#define GM_INPUT_OP_MODE_CONFIG_STOP_MOTOR3_ON_RISING           0x13         //
#define GM_INPUT_OP_MODE_CONFIG_STOP_MOTOR0_ON_FALLING          0x20         //
#define GM_INPUT_OP_MODE_CONFIG_STOP_MOTOR1_ON_FALLING          0x21         //
#define GM_INPUT_OP_MODE_CONFIG_STOP_MOTOR2_ON_FALLING          0x22         //
#define GM_INPUT_OP_MODE_CONFIG_STOP_MOTOR3_ON_FALLING          0x23         //
#define MSK_TRIGGER_CONFIG                                      0x01         //
#define GM_TRIGGER_CONFIG_FALLING_EDGE                          0x00         //
#define GM_TRIGGER_CONFIG_RISING_EDGE                           0x01         //
#define MSK_INTERLOCK_ENABLED_CONFIG                            0x01         //
#define GM_INTERLOCK_ENABLED_CONFIG_CLOSED                      0x00         //
#define GM_INTERLOCK_ENABLED_CONFIG_OPEN                        0x01         //
#define MSK_ACCUMULATED_STEPS_SAMPLING_RATE_CONFIG              0x03         //
#define GM_ACCUMULATED_STEPS_SAMPLING_RATE_CONFIG_DISABLED      0x00         //
#define GM_ACCUMULATED_STEPS_SAMPLING_RATE_CONFIG_RATE10_HZ     0x01         //
#define GM_ACCUMULATED_STEPS_SAMPLING_RATE_CONFIG_RATE50_HZ     0x02         //
#define GM_ACCUMULATED_STEPS_SAMPLING_RATE_CONFIG_RATE100_HZ    0x03         //
#define MSK_DEVICE_STATE_MODE                                   0x01         //
#define GM_DEVICE_STATE_MODE_DISABLED                           0x00         //
#define GM_DEVICE_STATE_MODE_ENABLED                            0x01         //

#endif /* _APP_REGS_H_ */
