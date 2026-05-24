/**
 * @file    power_control.c
 * @brief   Power Control Module Implementation
 * @version 1.0.0
 * @date    2026-05-24
 * @author  Seyed Reza Rasaei
 *
 * @details Implements:
 *          - ADC reading with oversampling and IIR filtering
 *          - Voltage divider calibration
 *          - ACS712 current sensor interface
 *          - PWM duty cycle control
 *          - Soft-start ramp generator
 *          - Thread-safe snapshot for UI updates
 */

#include "power_control.h"
#include "main.h"
#include <math.h>
#include <string.h>

/* ============================================================================
 * Peripheral Handles (defined by CubeMX)
 * ============================================================================*/
extern ADC_HandleTypeDef hadc1;
extern ADC_HandleTypeDef hadc2;
extern TIM_HandleTypeDef htim16;   /* Stage 1 PWM — PB4 */
extern TIM_HandleTypeDef htim2;    /* Stage 2 PWM — PB10 */

/* ============================================================================
 * Hardware Configuration
 * ============================================================================*/

/* Voltage dividers (calibrated with multimeter) */
#define VIN_DIVIDER_RATIO    10.95f    /* PC4  ADC2_IN5  */
#define VINT_DIVIDER_RATIO   43.93f    /* PB0  ADC1_IN15 */
#define VOUT_DIVIDER_RATIO   89.32f    /* PA1  ADC1_IN2  */

/* ACS712 zero-current voltage offset (measured with multimeter) */
#define IINT_ZERO_VADC       1.1898f   /* PA7  ADC2_IN4  */
#define IOUT_ZERO_VADC       1.228f    /* PA0  ADC1_IN1  */

/* ADC configuration */
#define ADC_REF_VOLTAGE      3.3f      /* Reference voltage (V) */
#define ADC_RESOLUTION       4095.0f   /* 12-bit ADC resolution */
#define ADC_IIR_ALPHA_V      0.04f     /* Voltage IIR filter coefficient */
#define ADC_IIR_ALPHA_I      0.02f     /* Current IIR filter coefficient (smoother) */

/* ADC channels */
#define ADC2_CH_VIN          ADC_CHANNEL_5    /* PC4 */
#define ADC2_CH_IINT         ADC_CHANNEL_4    /* PA7 */
#define ADC1_CH_IOUT         ADC_CHANNEL_1    /* PA0 */
#define ADC1_CH_VOUT         ADC_CHANNEL_2    /* PA1 */
#define ADC1_CH_VINT         ADC_CHANNEL_15   /* PB0 */

/* ACS712-20A current sensor */
#define ACS712_ZERO_VOLT     2.5f      /* Zero-current output voltage (V) */
#define ACS712_SENS          0.100f    /* Sensitivity: 100 mV/A */

/* PWM — ARR=333, so CCR_MAX = 334 */
#define PWM_PERIOD           333U

/* Soft-start parameters */
#define SS_STEPS             50U       /* Number of ramp steps */
#define SS_STEP_MS           20U       /* Time between steps (ms) */
#define SS_START_DUTY        0.05f     /* Initial duty cycle */
#define SS_END_DUTY          0.30f     /* Final duty cycle after soft-start */

/* ============================================================================
 * Global Sensor Variables
 * ============================================================================*/
float Vin   = 0.0f;
float Vint  = 0.0f;
float Iint  = 0.0f;
float Vout  = 0.0f;
float Iout  = 0.0f;
float Vref  = 20.0f;

/* Neural network output duty cycles */
float ai_duty1 = DUTY_MIN;
float ai_duty2 = DUTY_MIN;

/* Neural network input array */
float ai_input[7];

/* Synchronization flags */
volatile uint8_t sensors_ready = 0U;
volatile uint8_t control_tick  = 0U;

/* ============================================================================
 * Snapshot Structure (race-condition free transfer to display)
 * ============================================================================*/
typedef struct {
    float vin, vint, iint, vout, iout, vref;
    float duty1, duty2;
} SensorSnapshot_t;

static SensorSnapshot_t s_snapshot = {0};

/* ============================================================================
 * Soft-start State
 * ============================================================================*/
static uint8_t  s_ss_active    = 0U;
static float    s_ss_duty      = SS_START_DUTY;
static float    s_ss_step      = 0.0f;
static uint32_t s_ss_last_tick = 0U;

/* ============================================================================
 * Internal ADC Functions
 * ============================================================================*/

/**
 * @brief Read a single ADC channel
 * @param hadc    ADC handle
 * @param channel ADC channel to read
 * @return Raw ADC value (0-4095)
 */
static uint32_t adc_read_ch(ADC_HandleTypeDef *hadc, uint32_t channel)
{
    static uint32_t last_ch1 = 0xFFFFFFFFU;
    static uint32_t last_ch2 = 0xFFFFFFFFU;
    uint32_t *last_ch = (hadc->Instance == ADC1) ? &last_ch1 : &last_ch2;

    /* Reconfigure channel if changed */
    if (*last_ch != channel) {
        ADC_ChannelConfTypeDef cfg = {0};
        cfg.Channel      = channel;
        cfg.Rank         = ADC_REGULAR_RANK_1;
        cfg.SamplingTime = ADC_SAMPLETIME_12CYCLES_5;
        cfg.SingleDiff   = ADC_SINGLE_ENDED;
        HAL_ADC_ConfigChannel(hadc, &cfg);
        *last_ch = channel;
    }

    HAL_ADC_Start(hadc);
    if (HAL_ADC_PollForConversion(hadc, 1U) == HAL_OK) {
        return HAL_ADC_GetValue(hadc);
    }
    return 0U;
}

/**
 * @brief Read ADC channel with oversampling
 * @param hadc    ADC handle
 * @param channel ADC channel to read
 * @param n       Number of samples to average
 * @return Oversampled ADC value
 */
static uint32_t adc_read_oversampled(ADC_HandleTypeDef *hadc,
                                      uint32_t channel, uint8_t n)
{
    uint32_t sum = 0U;
    for (uint8_t i = 0U; i < n; i++) {
        sum += adc_read_ch(hadc, channel);
    }
    return sum / n;
}

/**
 * @brief Read voltage with divider ratio
 * @param hadc    ADC handle
 * @param channel ADC channel
 * @param ratio   Voltage divider ratio (R1+R2)/R2
 * @return Voltage in volts
 */
static float read_voltage(ADC_HandleTypeDef *hadc,
                           uint32_t channel, float ratio)
{
    uint32_t raw  = adc_read_ch(hadc, channel);
    float    vpin = ((float)raw * ADC_REF_VOLTAGE) / ADC_RESOLUTION;
    return vpin * ratio;
}

/**
 * @brief Read current from ACS712 sensor
 * @param hadc    ADC handle
 * @param channel ADC channel
 * @return Current in amperes
 */
static float read_current(ADC_HandleTypeDef *hadc, uint32_t channel)
{
    uint32_t raw  = adc_read_oversampled(hadc, channel, 16U);
    float    vadc = ((float)raw * ADC_REF_VOLTAGE) / ADC_RESOLUTION;
    float    vsns = vadc * 2.0f;  /* 10k/10k voltage divider */

    /* Select appropriate zero-current offset */
    float voffset = (channel == ADC1_CH_IOUT) ? IOUT_ZERO_VADC * 2.0f :
                    (channel == ADC2_CH_IINT) ? IINT_ZERO_VADC * 2.0f :
                                                ACS712_ZERO_VOLT;

    float i = (vsns - voffset) / ACS712_SENS;

    /* Dead-zone: zero out noise for very small currents */
    return (i > -0.02f && i < 0.02f) ? 0.0f : i;
}

/**
 * @brief Update snapshot with current sensor values
 */
static void snapshot_update(void)
{
    s_snapshot.vin   = Vin;
    s_snapshot.vint  = Vint;
    s_snapshot.iint  = Iint;
    s_snapshot.vout  = Vout;
    s_snapshot.iout  = Iout;
    s_snapshot.vref  = Vref;
    s_snapshot.duty1 = ai_duty1;
    s_snapshot.duty2 = ai_duty2;
    sensors_ready    = 1U;
}

/* ============================================================================
 * Public Functions
 * ============================================================================*/

/**
 * @brief Initialize power control hardware
 */
void power_control_init(void)
{
    HAL_TIM_PWM_Start(&htim16, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(&htim2,  TIM_CHANNEL_3);
    set_pwm1_duty(DUTY_MIN);
    set_pwm2_duty(DUTY_MIN);
}

/**
 * @brief Read and filter sensor values (called at 200Hz)
 */
void power_read_sensors(void)
{
    static float fVin  = 0.0f;
    static float fVint = 0.0f;
    static float fVout = 0.0f;
    static float fIint = 0.0f;
    static float fIout = 0.0f;
    float raw;

    /* Read and filter input voltage */
    raw  = read_voltage(&hadc2, ADC2_CH_VIN,  VIN_DIVIDER_RATIO);
    fVin = ADC_IIR_ALPHA_V * raw + (1.0f - ADC_IIR_ALPHA_V) * fVin;
    Vin  = fVin;

    /* Read and filter intermediate voltage */
    raw   = read_voltage(&hadc1, ADC1_CH_VINT, VINT_DIVIDER_RATIO);
    fVint = ADC_IIR_ALPHA_V * raw + (1.0f - ADC_IIR_ALPHA_V) * fVint;
    Vint  = fVint;

    /* Read and filter output voltage */
    raw   = read_voltage(&hadc1, ADC1_CH_VOUT, VOUT_DIVIDER_RATIO);
    fVout = ADC_IIR_ALPHA_V * raw + (1.0f - ADC_IIR_ALPHA_V) * fVout;
    Vout  = fVout;

    /* Read and filter intermediate current */
    raw   = read_current(&hadc2, ADC2_CH_IINT);
    fIint = ADC_IIR_ALPHA_I * raw + (1.0f - ADC_IIR_ALPHA_I) * fIint;
    Iint  = fIint;

    /* Read and filter output current */
    raw   = read_current(&hadc1, ADC1_CH_IOUT);
    fIout = ADC_IIR_ALPHA_I * raw + (1.0f - ADC_IIR_ALPHA_I) * fIout;
    Iout  = fIout;

    /* Update snapshot for display */
    snapshot_update();
}

/**
 * @brief Safe sensor reading when system is stopped
 */
void power_read_sensors_safe(void)
{
    extern uint8_t system_running;
    if (system_running) return;

    Vin  = read_voltage(&hadc2, ADC2_CH_VIN,  VIN_DIVIDER_RATIO);
    Vint = read_voltage(&hadc1, ADC1_CH_VINT, VINT_DIVIDER_RATIO);
    Vout = read_voltage(&hadc1, ADC1_CH_VOUT, VOUT_DIVIDER_RATIO);
    Iint = read_current(&hadc2, ADC2_CH_IINT);
    Iout = read_current(&hadc1, ADC1_CH_IOUT);

    snapshot_update();
}

/**
 * @brief Get sensor snapshot for display (race-condition free)
 */
uint8_t power_get_snapshot(float *vin,   float *vint, float *iint,
                            float *vout,  float *iout, float *vref,
                            float *duty1, float *duty2)
{
    if (!sensors_ready) return 0U;
    sensors_ready = 0U;

    *vin   = s_snapshot.vin;
    *vint  = s_snapshot.vint;
    *iint  = s_snapshot.iint;
    *vout  = s_snapshot.vout;
    *iout  = s_snapshot.iout;
    *vref  = s_snapshot.vref;
    *duty1 = s_snapshot.duty1;
    *duty2 = s_snapshot.duty2;
    return 1U;
}

/**
 * @brief Prepare neural network input array
 */
void power_build_nn_inputs(void)
{
    ai_input[0] = Vin;
    ai_input[1] = Vint;
    ai_input[2] = Iint;
    ai_input[3] = Vout;
    ai_input[4] = Iout;
    ai_input[5] = Vref;
    ai_input[6] = Vout - Vref;   /* Error term */
}

/**
 * @brief Apply duty cycles to PWM outputs
 */
void power_apply_duty_cycles(float d1, float d2)
{
    set_pwm1_duty(d1);
    set_pwm2_duty(d2);
}

/**
 * @brief Clamp duty cycle to valid range
 */
float saturate_duty(float duty)
{
    if (duty > DUTY_MAX) return DUTY_MAX;
    if (duty < DUTY_MIN) return DUTY_MIN;
    return duty;
}

/**
 * @brief Set PWM duty cycle for stage 1
 */
void set_pwm1_duty(float duty)
{
    duty = saturate_duty(duty);
    uint32_t ccr = (uint32_t)(duty * (float)(PWM_PERIOD + 1U));
    __HAL_TIM_SET_COMPARE(&htim16, TIM_CHANNEL_1, ccr);
}

/**
 * @brief Set PWM duty cycle for stage 2
 */
void set_pwm2_duty(float duty)
{
    duty = saturate_duty(duty);
    uint32_t ccr = (uint32_t)(duty * (float)(PWM_PERIOD + 1U));
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_3, ccr);
}

/**
 * @brief Start soft-start sequence
 */
void soft_start(void)
{
    s_ss_duty      = SS_START_DUTY;
    s_ss_step      = (SS_END_DUTY - SS_START_DUTY) / (float)SS_STEPS;
    s_ss_last_tick = HAL_GetTick();
    s_ss_active    = 1U;

    set_pwm1_duty(s_ss_duty);
    set_pwm2_duty(s_ss_duty);
}

/**
 * @brief Process soft-start sequence (call on each control_tick)
 */
void soft_start_process(void)
{
    if (!s_ss_active) return;

    if ((HAL_GetTick() - s_ss_last_tick) >= SS_STEP_MS) {
        s_ss_last_tick = HAL_GetTick();
        s_ss_duty     += s_ss_step;

        if (s_ss_duty >= SS_END_DUTY) {
            s_ss_duty   = SS_END_DUTY;
            s_ss_active = 0U;

            /* Pass final soft-start value to AI for smooth handover */
            ai_duty1 = s_ss_duty;
            ai_duty2 = s_ss_duty;
        }

        set_pwm1_duty(s_ss_duty);
        set_pwm2_duty(s_ss_duty);
    }
}

/**
 * @brief Check if soft-start is complete
 */
uint8_t soft_start_is_done(void)
{
    return (s_ss_active == 0U) ? 1U : 0U;
}