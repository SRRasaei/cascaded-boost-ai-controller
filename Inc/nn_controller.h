/**
 * @file    nn_controller.h
 * @brief   Neural Network Controller for Cascaded Boost Converter
 * @version 1.0.0
 * @date    2026-05-24
 * @author  Seyed Reza Rasaei
 * @details This module replaces the traditional PID controller with an
 *          artificial neural network (ANN) for optimal duty cycle control
 *          of a two-stage cascaded boost converter.
 *
 * @par Network Architecture:
 *      Input(7) → Dense(64, ReLU) → Dense(32, ReLU) → Dense(16, ReLU)
 *                → [D1(sigmoid), D2(sigmoid)]
 *
 * @par Input Vector (7 dimensions):
 *      - [0] Vin     : Input voltage (V)
 *      - [1] Vint    : Intermediate voltage (V)
 *      - [2] Iint    : Intermediate current (A)
 *      - [3] Vout    : Output voltage (V)
 *      - [4] Iout    : Output current (A)
 *      - [5] Vref    : Reference voltage (V)
 *      - [6] error   : Vout - Vref (V)
 *
 * @par Performance on STM32G431RB:
 *      - Flash: ~12.3 KB
 *      - RAM:   ~512 bytes (inference buffers)
 *      - Time:  ~36 µs @ 170 MHz (with FPU)
 *
 * @see    https://github.com/your-repo/cascaded-boost-stm32
 */

#ifndef NN_CONTROLLER_H
#define NN_CONTROLLER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/* ============================================================================
 * Architecture Constants
 * ============================================================================*/

/**
 * @brief Number of input features for the neural network
 */
#define NN_INPUT_SIZE    7U

/**
 * @brief Number of output values (D1 and D2 duty cycles)
 */
#define NN_OUTPUT_SIZE   2U

/* ============================================================================
 * Function Prototypes
 * ============================================================================*/

/**
 * @brief Initialize the neural network controller
 * @details Resets internal state variables. Call once at system startup.
 */
void nn_controller_init(void);

/**
 * @brief Compute duty cycles using the neural network
 *
 * @param inputs   Array of 7 input values:
 *                 [Vin, Vint, Iint, Vout, Iout, Vref, error]
 * @param d1_out   Output: Duty cycle for stage 1 [DUTY_MIN, DUTY_MAX]
 * @param d2_out   Output: Duty cycle for stage 2 [DUTY_MIN, DUTY_MAX]
 */
void nn_predict_duty(const float inputs[NN_INPUT_SIZE],
                     float *d1_out,
                     float *d2_out);

/**
 * @brief Reset internal controller state
 * @details Call before each system start. The neural network itself is
 *          stateless, but this resets the output low-pass filter.
 */
void nn_controller_reset(void);

/**
 * @brief Get the last computed duty cycles
 * @param d1   Output: Last D1 value
 * @param d2   Output: Last D2 value
 */
void nn_get_last_duty(float *d1, float *d2);

#ifdef __cplusplus
}
#endif

#endif /* NN_CONTROLLER_H */