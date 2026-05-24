/* ============================================================================
 * nn_controller.c — Neural Network Duty Controller
 * Version 1.0
 *
 * This module performs neural network inference for the cascaded boost
 * converter. The NN outputs optimal duty cycles for both stages.
 *
 * Safety mechanisms:
 *   1. LPF applied to NN outputs (smooth duty transitions)
 *   2. NaN/Inf protection
 *   3. Duty clamping inside [DUTY_MIN, DUTY_MAX]
 *
 * The actual neural network weights and inference function are defined in:
 *   cascaded_model_weights.h
 * ============================================================================
 */

#include "nn_controller.h"
#include "power_control.h"
#include "cascaded_model_weights.h"
#include <math.h>

/* Last valid duty cycles (used for LPF and fallback protection) */
static float s_last_d1 = DUTY_MIN;
static float s_last_d2 = DUTY_MIN;

/* ============================================================================
 * Initialization
 * ============================================================================*/
void nn_controller_init(void)
{
    s_last_d1 = DUTY_MIN;
    s_last_d2 = DUTY_MIN;
}

void nn_controller_reset(void)
{
    s_last_d1 = DUTY_MIN;
    s_last_d2 = DUTY_MIN;
}

/* ============================================================================
 * Neural Network Duty Prediction
 * ============================================================================*/
void nn_predict_duty(const float inputs[NN_INPUT_SIZE],
                     float *d1_out, float *d2_out)
{
    float d1 = DUTY_MIN;
    float d2 = DUTY_MIN;

    /* Run neural network inference */
    nn_inference(inputs, &d1, &d2);

    /* Low-pass filter for smoother duty transitions */
    #define D_LPF_ALPHA  0.3f
    d1 = D_LPF_ALPHA * d1 + (1.0f - D_LPF_ALPHA) * s_last_d1;
    d2 = D_LPF_ALPHA * d2 + (1.0f - D_LPF_ALPHA) * s_last_d2;

    /* Validate outputs */
    if (!isfinite(d1) || d1 < DUTY_MIN || d1 > DUTY_MAX)
        d1 = s_last_d1;

    if (!isfinite(d2) || d2 < DUTY_MIN || d2 > DUTY_MAX)
        d2 = s_last_d2;

    /* Save filtered values */
    s_last_d1 = d1;
    s_last_d2 = d2;

    /* Return results */
    *d1_out = d1;
    *d2_out = d2;
}

/* ============================================================================
 * Read last duty values
 * ============================================================================*/
void nn_get_last_duty(float *d1, float *d2)
{
    *d1 = s_last_d1;
    *d2 = s_last_d2;
}
