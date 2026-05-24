/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    main.c
  * @brief   Power System — AI Neural Network Controller
  * @version 1.0.0
  * @date    2026-05-24
  * @author  Seyed Reza Rasaei
  * @details This is the main firmware for a two-stage cascaded boost converter
  *          controlled by an artificial neural network (ANN).
  *
  * @par Key Features:
  *          - Neural network controller (replaces traditional PID)
  *          - 1kHz control loop (TIM6 interrupt)
  *          - 200Hz ADC sampling with IIR filtering
  *          - 50Hz NN inference (~36µs execution time)
  *          - Soft-start sequence for safe operation
  *          - Over-voltage protection
  *          - 3.5" TFT touch display with ILI9488 driver
  *          - 6-key navigation interface
  *
  * @par Changes from previous version:
  *          - Complete removal of PID controller
  *          - Replaced with nn_controller (neural network)
  *          - Cleaner, well-documented control loop structure
  *          - soft_start_is_done() ensures NN only takes over after soft-start
  *
  * @see     https://github.com/your-repo/cascaded-boost-stm32
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "adc.h"
#include "spi.h"
#include "tim.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "power_control.h"
#include "nn_controller.h"
#include "ili9488.h"
#include "key.h"
#include "menu_manager.h"
#include "screens.h"
#include "variables.h"
#include <math.h>
#include <stdio.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* ============================================================================
 * Timing Constants for Main Loop
 * ============================================================================*/
#define DISPLAY_REFRESH_MS    250U    /* 4Hz display refresh rate */
#define OVP_CHECK_MS          100U    /* 10Hz over-voltage check rate */

/* ============================================================================
 * Control Loop Decimation (1kHz TIM6 base frequency)
 * ============================================================================*/
#define ADC_DECIMATION_FACTOR   5U    /* 200Hz = 1kHz / 5 */
#define NN_DECIMATION_FACTOR   20U    /* 50Hz = 1kHz / 20 */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_ADC1_Init();
  MX_ADC2_Init();
  MX_SPI2_Init();
  MX_TIM1_Init();
  MX_TIM6_Init();
  MX_TIM8_Init();
  MX_TIM2_Init();
  MX_TIM16_Init();
  MX_TIM7_Init();
  /* USER CODE BEGIN 2 */

    /* 1. STM32G4 internal ADC calibration */
    HAL_ADCEx_Calibration_Start(&hadc1, ADC_SINGLE_ENDED);
    HAL_ADCEx_Calibration_Start(&hadc2, ADC_SINGLE_ENDED);

    /* 2. Initialize power control hardware and AI controller */
    power_control_init();
    nn_controller_init();

    /* 3. Initialize display and menu system */
    ILI9488_Init();
    fillScreen(ILI9488_BLACK);
    Menu_Init();

    /* 4. Initialize keypad */
    Key_Init();

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

    /* ============================================================
     * Block 1: Keypad Input Processing
     * ============================================================*/
    Key_Code_t key = Key_GetEvent();
    if (key != KEY_NONE) {
        Menu_ProcessInput(key);
    }

    /* ============================================================
     * Block 2: Control Loop (executed at 1kHz from TIM6 ISR)
     *
     * Timing:
     *   ADC read     → 200Hz (every 5 ticks)
     *   NN inference → 50Hz (every 20 ticks) ~36µs
     * ============================================================*/
    if (control_tick)
    {
        control_tick = 0U;

        /* 2.1 Soft-start: always processed first */
        soft_start_process();

        if (system_running)
        {
            /* 2.2 Read sensors — 200Hz */
            static uint8_t adc_decim = 0U;
            if (++adc_decim >= ADC_DECIMATION_FACTOR) {
                adc_decim = 0U;
                power_read_sensors();
                power_build_nn_inputs();
            }

            /* 2.3 Neural network inference — 50Hz
             *     Only active after soft-start completes */
            static uint8_t nn_decim = 0U;
            if (++nn_decim >= NN_DECIMATION_FACTOR) {
                nn_decim = 0U;
                if (soft_start_is_done()) {
                    nn_predict_duty(ai_input, &ai_duty1, &ai_duty2);
                }
            }

            /* 2.4 Apply duty cycles to PWM outputs */
            power_apply_duty_cycles(ai_duty1, ai_duty2);
        }
    }

    /* ============================================================
     * Block 3: Display Refresh — 4Hz (every 250ms)
     * ============================================================*/
    static uint32_t t_display = 0U;
    uint32_t now = HAL_GetTick();
    if ((now - t_display) >= DISPLAY_REFRESH_MS) {
        t_display = now;
        Update_Parameters();
        if (currentScreen > SCREEN_MAIN_MENU) {
            screens[currentScreen]();
        }
    }

    /* ============================================================
     * Block 4: Over-Voltage Protection — 10Hz (every 100ms)
     *          Latches off when Vout exceeds VOUT_MAX_SAFE
     * ============================================================*/
    static uint32_t t_ovp = 0U;
    if ((HAL_GetTick() - t_ovp) >= OVP_CHECK_MS) {
        t_ovp = HAL_GetTick();
        if (system_running && (Vout > VOUT_MAX_SAFE)) {
            /* Stop control loop timer */
            HAL_TIM_Base_Stop_IT(&htim6);
            /* Set duty cycles to minimum */
            set_pwm1_duty(DUTY_MIN);
            set_pwm2_duty(DUTY_MIN);
            /* Clear AI outputs */
            ai_duty1 = DUTY_MIN;
            ai_duty2 = DUTY_MIN;
            /* Update system state */
            system_running = 0U;
            /* Reset controller */
            nn_controller_reset();
            /* Refresh display */
            Screen_Invalidate(currentScreen);
            screens[currentScreen]();
        }
    }

  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1_BOOST);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV6;
  RCC_OscInitStruct.PLL.PLLN = 85;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* ============================================================================
 * TIM6 ISR — 1kHz → set control_tick flag
 * ============================================================================*/
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM6) {
        control_tick = 1U;
    }
}

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
