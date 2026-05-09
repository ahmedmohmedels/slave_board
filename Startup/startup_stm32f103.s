; STM32F103C8T6 Startup — ARM Compiler V6 (armasm legacy syntax)

                PRESERVE8
                THUMB

                AREA    RESET, DATA, READONLY
                EXPORT  __Vectors

__Vectors
                DCD     0x20005000
                DCD     Reset_Handler
                DCD     NMI_Handler
                DCD     HardFault_Handler
                DCD     MemManage_Handler
                DCD     BusFault_Handler
                DCD     UsageFault_Handler
                DCD     0
                DCD     0
                DCD     0
                DCD     0
                DCD     SVC_Handler
                DCD     DebugMon_Handler
                DCD     0
                DCD     PendSV_Handler
                DCD     SysTick_Handler
                DCD     WWDG_IRQHandler
                DCD     PVD_IRQHandler
                DCD     TAMPER_IRQHandler
                DCD     RTC_IRQHandler
                DCD     FLASH_IRQHandler
                DCD     RCC_IRQHandler
                DCD     EXTI0_IRQHandler
                DCD     EXTI1_IRQHandler
                DCD     EXTI2_IRQHandler
                DCD     EXTI3_IRQHandler
                DCD     EXTI4_IRQHandler

                AREA    |.text|, CODE, READONLY

Reset_Handler   PROC
                EXPORT  Reset_Handler
                IMPORT  main
                BL      main
                B       .
                ENDP

                MACRO
                DEF_IRQ $name
$name           PROC
                EXPORT  $name [WEAK]
                B       .
                ENDP
                MEND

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

                END
