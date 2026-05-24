# Cascaded Boost Converter with AI Neural Network Control

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![STM32](https://img.shields.io/badge/STM32-G431RB-blue)](https://www.st.com/)
[![Keil](https://img.shields.io/badge/IDE-Keil%20MDK-green)](https://www.keil.com/)
[![Version](https://img.shields.io/badge/version-1.0.0-blue)](https://github.com/your-repo/cascaded-boost-ai-controller)

## Overview

AI-controlled two-stage cascaded boost converter for high-voltage applications using STM32G431RB microcontroller. A neural network replaces traditional PID controllers, providing optimal duty cycle control under varying load and input voltage conditions.

## Features

- **Two-stage cascaded boost converter** - Higher voltage gain with reduced stress on components
- **Neural network controller** - Trained offline with Vref-oriented dataset
- **Real-time monitoring** - 3.5" TFT display (ILI9488) with 320x480 resolution
- **6-key navigation interface** - UP, DOWN, LEFT, RIGHT, SELECT, START/STOP
- **Soft-start protection** - Gradual duty cycle ramp-up at startup
- **Over-voltage protection** - Latching shutdown at VOUT_MAX_SAFE (200V)
- **Display smoothing** - EMA filter for flicker-free values
- **Thread-safe UI** - Race-condition free snapshot transfer

## Hardware Specifications

| Component | Specification |
|-----------|---------------|
| MCU | STM32G431RB (170 MHz, FPU) |
| PWM Frequency | ~3 kHz (configurable to 30 kHz) |
| ADC | 12-bit with oversampling (200Hz) |
| Display | 3.5" TFT, ILI9488, 320x480, SPI |
| Current Sensor | ACS712-20A |
| Input Voltage | 8-32V |
| Output Voltage | Up to 200V (programmable) |

## Neural Network Architecture
Input(7) → Dense(128,ReLU) → Dense(64,ReLU) → Dense(32,ReLU) → Dense(16,ReLU) → [D1(sigmoid), D2(sigmoid)]

### Input Vector
| Index | Signal | Description |
|-------|--------|-------------|
| 0 | Vin | Input voltage (V) |
| 1 | Vint | Intermediate voltage (V) |
| 2 | Iint | Intermediate current (A) |
| 3 | Vout | Output voltage (V) |
| 4 | Iout | Output current (A) |
| 5 | Vref | Reference voltage (V) |
| 6 | error | Vout - Vref (V) |

### Performance on STM32G431RB
- **Flash**: ~12.3 KB (weights) + 37.6 KB (code)
- **RAM**: ~2.6 KB
- **Inference Time**: ~36 µs @ 170 MHz

## Pin Configuration

### PWM Outputs
| Signal | Pin | Timer | Channel |
|--------|-----|-------|---------|
| PWM Stage 1 | PB4 | TIM16 | CH1 |
| PWM Stage 2 | PB10 | TIM2 | CH3 |

### ADC Inputs
| Signal | Pin | ADC | Channel |
|--------|-----|-----|---------|
| Vin | PC4 | ADC2 | IN5 |
| Iint | PA7 | ADC2 | IN4 |
| Iout | PA0 | ADC1 | IN1 |
| Vout | PA1 | ADC1 | IN2 |
| Vint | PB0 | ADC1 | IN15 |

### Keypad (Active Low)
| Key | Pin | Port |
|-----|-----|------|
| UP | PD2 | GPIOD |
| DOWN | PC10 | GPIOC |
| LEFT | PA15 | GPIOA |
| RIGHT | PC11 | GPIOC |
| SELECT | PB7 | GPIOB |
| START/STOP | PC12 | GPIOC |

### Display (ILI9488 - SPI2)
| Signal | Pin | Port |
|--------|-----|------|
| MISO | PA10 | GPIOA |
| SCK | PB13 | GPIOB |
| MOSI | PB15 | GPIOB |
| RESET | PB2 | GPIOB |
| DC | PB1 | GPIOB |
| CS | PC8 | GPIOC |

## Getting Started

### Prerequisites

- **Keil MDK** (v5 or later) with ARM Compiler v6
- **STM32CubeMX** for pin configuration
- **STM32CubeProgrammer** for flashing
- **Python 3.8+** (for ML model training, optional)

### Building the Project

 Clone this repository
   
   git clone https://github.com/your-username/cascaded-boost-ai-controller.git

   Open the project in Keil MDK


Add all source files to the project:

Core/Src/*.c

Configure include paths:

Core/Inc

Build the project (F7)

Flashing
Connect ST-Link to the target

Click Load (F8) in Keil

Or use STM32CubeProgrammer with the generated .hex file

Calibration
Voltage divider ratios and current sensor offsets are defined in power_control.c:
#define VIN_DIVIDER_RATIO    10.95f
#define VINT_DIVIDER_RATIO   43.93f
#define VOUT_DIVIDER_RATIO   89.32f
#define IINT_ZERO_VADC       1.1898f
#define IOUT_ZERO_VADC       1.228f

Adjust these values based on your actual hardware measurements.

Directory Structure
cascaded-boost-ai-controller/
├── Core/           # STM32 firmware source code
│   ├── Inc/        # Header files
│   └── Src/        # Implementation files
├── ML_Tools/       # Python scripts for neural network training
├── Hardware/       # Pinout and hardware documentation
├── Docs/           # Additional documentation
├── .gitignore      # Git ignore rules
├── LICENSE         # MIT License
└── README.md       # This file

License
This project is licensed under the MIT License - see the LICENSE file for details.

Author
SRRasaei - GitHub

Acknowledgments
Thanks to the open-source community for ILI9488 driver reference

STM32CubeMX for peripheral configuration

References
STM32G431RB Datasheet

ILI9488 Datasheet

ACS712 Datasheet
