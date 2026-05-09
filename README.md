# main_board_master — STM32F103C8T6 (Blue Pill)

Bare-metal firmware. No HAL, no CMSIS. Direct register access.

## Clock
- 8MHz HSE → PLL x9 → **72MHz SYSCLK**
- APB1: 36MHz | APB2: 72MHz

## Project Structure
```
main_board_master/
├── Inc/
│   ├── stm32f103xx.h   — register definitions & peripheral structs
│   ├── rcc.h / rcc.c   — clock init (72MHz PLL)
│   ├── gpio.h / gpio.c — GPIO pin mode, read, write, toggle
│   ├── uart.h / uart.c — USART1 & USART2 init + send/receive
│   ├── timer.h / timer.c — TIM2 basic, TIM3 PWM
│   └── delay.h / delay.c — SysTick ms/us delay
├── Src/
│   └── main.c          — entry point
├── Startup/
│   └── startup_stm32f103.s — vector table + reset handler
└── Keil/
    └── main_board_master.uvprojx — Keil µVision project
```

## Pin Map
| Function     | Pin  |
|--------------|------|
| Onboard LED  | PC13 |
| UART1 TX     | PA9  |
| UART1 RX     | PA10 |
| UART2 TX     | PA2  |
| UART2 RX     | PA3  |
| TIM3 CH1 PWM | PA6  |
| TIM3 CH2 PWM | PA7  |
| TIM3 CH3 PWM | PB0  |
| TIM3 CH4 PWM | PB1  |

## Build
Open `Keil/main_board_master.uvprojx` in Keil µVision 5, select target `main_board_master`, and build.
