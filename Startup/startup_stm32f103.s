; STM32F103C8T6 Startup — ARM Compiler V6 (armclang)

                .syntax unified
                .cpu cortex-m3
                .thumb

                .section .vectors, "a"
                .align 2
                .global __Vectors

__Vectors:
                .word   0x20005000
                .word   Reset_Handler
                .word   NMI_Handler
                .word   HardFault_Handler
                .word   MemManage_Handler
                .word   BusFault_Handler
                .word   UsageFault_Handler
                .word   0
                .word   0
                .word   0
                .word   0
                .word   SVC_Handler
                .word   DebugMon_Handler
                .word   0
                .word   PendSV_Handler
                .word   SysTick_Handler
                .word   WWDG_IRQHandler
                .word   PVD_IRQHandler
                .word   TAMPER_IRQHandler
                .word   RTC_IRQHandler
                .word   FLASH_IRQHandler
                .word   RCC_IRQHandler
                .word   EXTI0_IRQHandler
                .word   EXTI1_IRQHandler
                .word   EXTI2_IRQHandler
                .word   EXTI3_IRQHandler
                .word   EXTI4_IRQHandler

                .section .text
                .thumb_func
                .global Reset_Handler
Reset_Handler:
                bl      main
                b       .

                .macro  DEF_IRQ name
                .thumb_func
                .weak   \name
                .global \name
\name:          b       .
                .endm

                DEF_IRQ NMI_Handler
                DEF_IRQ HardFault_Handler
                DEF_IRQ MemManage_Handler
                DEF_IRQ BusFault_Handler
                DEF_IRQ UsageFault_Handler
                DEF_IRQ SVC_Handler
                DEF_IRQ DebugMon_Handler
                DEF_IRQ PendSV_Handler
                DEF_IRQ SysTick_Handler
                DEF_IRQ WWDG_IRQHandler
                DEF_IRQ PVD_IRQHandler
                DEF_IRQ TAMPER_IRQHandler
                DEF_IRQ RTC_IRQHandler
                DEF_IRQ FLASH_IRQHandler
                DEF_IRQ RCC_IRQHandler
                DEF_IRQ EXTI0_IRQHandler
                DEF_IRQ EXTI1_IRQHandler
                DEF_IRQ EXTI2_IRQHandler
                DEF_IRQ EXTI3_IRQHandler
                DEF_IRQ EXTI4_IRQHandler

                .end
