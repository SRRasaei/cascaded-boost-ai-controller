/**
 * @file    power_control.h
 * @brief   Power Control Module for Cascaded Boost Converter
 * @version 1.0.0
 * @date    2026-05-24
 * @author  Seyed Reza Rasaei
 *
 * @details Manages:
 *          - ADC reading and filtering (voltages and currents)
 *          - PWM duty cycle control for both converter stages
 *          - Soft-start sequence
 *          - Neural network input preparation
 *          - Safe snapshot transfer for UI (race-condition free)
 *
 * @note    All sensor variables are written only via power_read_sensors()
 *          The main loop reads via power_get_snapshot()
 * @see     https://github.com/your-repo/cascaded-boost-stm32
 */

#ifndef POWER_CONTROL_H
#define POWER_CONTROL_H

#include "main.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * Duty Cycle Limits
 * ============================================================================*/
#define DUTY_MIN          0.05f     /* Minimum duty cycle (5%) */
#define DUTY_MAX          0.80f     /* Maximum duty cycle (80%) */

/* ============================================================================
 * Safety Voltage Limits
 * ============================================================================*/
#define VOUT_MAX_SAFE     200.0f    /* Over-voltage protection threshold (V) */
#define VOUT_OVP_HYST      5.0f     /* OVP hysteresis (V) */
#define VIN_MIN_SAFE       8.0f     /* Minimum input voltage (V) */
#define VIN_MAX_SAFE      32.0f     /* Maximum input voltage (V) */

/* ============================================================================
 * Global Sensor Variables
 *
 * @warning Written ONLY via power_read_sensors()
 *          Read by main loop via power_get_snapshot() for race-condition safety
 * ============================================================================*/
extern float Vin;     /* Input voltage (V)   */
extern float Vint;    /* Intermediate voltage (V)   */
extern float Iint;    /* Intermediate current (A)   */
extern float Vout;    /* Output voltage (V)   */
extern float Iout;    /* Output current (A)   */
extern float Vref;    /* Reference voltage (V)    */

/* Duty cycles computed by neural network */
extern float ai_duty1;
extern float ai_duty2;

/* Neural network input array [NN_INPUT_SIZE = 7] */
extern float ai_input[7];

/* Synchronization flags between ISR and main loop */
extern volatile uint8_t sensors_ready;
extern volatile uint8_t control_tick;

/* ============================================================================
 * Public Functions
 * ============================================================================*/

/**
 * @brief Initialize power control hardware
 * @details Starts PWM timers and sets initial duty cycles to minimum
 */
void power_control_init(void);

/**
 * @brief Read and filter sensor values
 * @details Called from control loop at 200Hz
 */
void power_read_sensors(void);

/**
 * @brief Safe sensor reading when system is stopped
 * @details Only effective when system_running == 0
 */
void power_read_sensors_safe(void);

/**
 * @brief Get sensor snapshot for display (race-condition free)
 * @param vin    Output: Input voltage
 * @param vint   Output: Intermediate voltage
 * @param iint   Output: Intermediate current
 * @param vout   Output: Output voltage
 * @param iout   Output: Output current
 * @param vref   Output: Reference voltage
 * @param duty1  Output: Stage 1 duty cycle
 * @param duty2  Output: Stage 2 duty cycle
 * @return 1 = new data available, 0 = no change
 */
uint8_t power_get_snapshot(float *vin,   float *vint, float *iint,
                            float *vout,  float *iout, float *vref,
                            float *duty1, float *duty2);

/**
 * @brief Prepare neural network input array
 * @details Must be called after power_read_sensors()
 *
 * Array layout:
 *   ai_input[0] = Vin
 *   ai_input[1] = Vint
 *   ai_input[2] = Iint
 *   ai_input[3] = Vout
 *   ai_input[4] = Iout
 *   ai_input[5] = Vref
 *   ai_input[6] = Vout - Vref (error)
 */
void power_build_nn_inputs(void);

/**
 * @brief Apply duty cycles to PWM outputs
 * @param d1 Duty cycle for stage 1
 * @param d2 Duty cycle for stage 2
 */
void power_apply_duty_cycles(float d1, float d2);

/**
 * @brief Clamp duty cycle to [DUTY_MIN, DUTY_MAX]
 * @param duty Input duty cycle
 * @return Clamped duty cycle
 */
float saturate_duty(float duty);

/**
 * @brief Set PWM duty cycle for stage 1 (TIM16_CH1 - PB4)
 * @param duty Duty cycle (0.0 to 1.0)
 */
void set_pwm1_duty(float duty);

/**
 * @brief Set PWM duty cycle for stage 2 (TIM2_CH3 - PB10)
 * @param duty Duty cycle (0.0 to 1.0)
 */
void set_pwm2_duty(float duty);

/**
 * @brief Start soft-start sequence
 * @details Ramps duty cycle from SS_START_DUTY to SS_END_DUTY
 *          Call before enabling TIM6 interrupt
 */
void soft_start(void);

/**
 * @brief Process soft-start sequence
 * @details Must be called on every control_tick
 */
void soft_start_process(void);

/**
 * @brief Check if soft-start is complete
 * @return 1 = completed or not started, 0 = in progress
 */
uint8_t soft_start_is_done(void);

#ifdef __cplusplus
}
#endif

#endif /* POWER_CONTROL_H */