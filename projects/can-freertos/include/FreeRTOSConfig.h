#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H
#define configCPU_CLOCK_HZ                   72000000UL
#define configTICK_RATE_HZ                   1000U
#define configUSE_PREEMPTION                 1
#define configUSE_IDLE_HOOK                  0
#define configUSE_TICK_HOOK                  0
#define configUSE_16_BIT_TICKS               0
#define configMAX_PRIORITIES                 4
#define configMINIMAL_STACK_SIZE             128
#define configTOTAL_HEAP_SIZE                (12 * 1024)
#define configMAX_TASK_NAME_LEN              12
#define configUSE_MUTEXES                    0
#define configUSE_TIMERS                     0
#define configCHECK_FOR_STACK_OVERFLOW       0
#define configUSE_MALLOC_FAILED_HOOK         0
#define configKERNEL_INTERRUPT_PRIORITY      (15u << 4)
#define configMAX_SYSCALL_INTERRUPT_PRIORITY (5u << 4)
#define INCLUDE_vTaskDelay                   1
#define INCLUDE_xTaskDelayUntil              1
#define INCLUDE_vTaskSuspend                 1

#define vPortSVCHandler SVC_Handler
#define xPortPendSVHandler PendSV_Handler
#define xPortSysTickHandler SysTick_Handler
#endif
