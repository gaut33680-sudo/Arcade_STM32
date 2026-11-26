/* Configuration de FreeRTOS pour la carte (Cortex-M7 du STM32H747, port GCC/ARM_CM4F comme
   dans les exemples FreeRTOS de ST pour cette carte). Voir aussi Tests/FreeRTOSConfig.h (PC). */
#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

#include <stdint.h>
extern uint32_t SystemCoreClock;  /* 400 MHz après SystemClock_Config() */

#define configUSE_PREEMPTION                    1        /* une tâche plus prioritaire prête passe devant */
#define configCPU_CLOCK_HZ                      ( SystemCoreClock )
#define configTICK_RATE_HZ                      1000     /* 1 tick = 1 ms */
#define configMAX_PRIORITIES                    5
#define configMINIMAL_STACK_SIZE                256      /* pile de la tâche IDLE (mots de 32 bits) */
#define configMAX_TASK_NAME_LEN                 12
#define configTICK_TYPE_WIDTH_IN_BITS           TICK_TYPE_WIDTH_32_BITS
#define configUSE_MUTEXES                       1
#define configUSE_RECURSIVE_MUTEXES             0
#define configUSE_COUNTING_SEMAPHORES           0
#define configQUEUE_REGISTRY_SIZE               0
#define configSUPPORT_STATIC_ALLOCATION         1        /* tout est alloué statiquement... */
#define configSUPPORT_DYNAMIC_ALLOCATION        0        /* ... aucun malloc, pas de heap_x.c */
#define configUSE_TIMERS                        0
#define configUSE_CO_ROUTINES                   0
#define configUSE_IDLE_HOOK                     0
#define configUSE_TICK_HOOK                     0
#define configCHECK_FOR_STACK_OVERFLOW          2        /* débordement de pile -> LED rouge */

#define INCLUDE_vTaskDelete                     1
#define INCLUDE_vTaskSuspend                    1
#define INCLUDE_xTaskDelayUntil                 1
#define INCLUDE_vTaskDelay                      1
#define INCLUDE_xTaskGetSchedulerState          1
#define INCLUDE_xTaskGetCurrentTaskHandle       1

/* Priorités des interruptions (Cortex-M : 4 bits sur le STM32H7, 0 = la plus haute).
   Le noyau tourne à la priorité la plus basse ; les interruptions de priorité 5 à 15 peuvent
   appeler les fonctions ...FromISR() de FreeRTOS (aucune ne le fait dans ce projet). */
#define configPRIO_BITS                                 4
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY         15
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY    5
#define configKERNEL_INTERRUPT_PRIORITY         ( configLIBRARY_LOWEST_INTERRUPT_PRIORITY << ( 8 - configPRIO_BITS ) )
#define configMAX_SYSCALL_INTERRUPT_PRIORITY    ( configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << ( 8 - configPRIO_BITS ) )

/* Erreur de configuration détectée par FreeRTOS : on s'arrête (visible au débogueur). */
#define configASSERT( x )    if( ( x ) == 0 ) { taskDISABLE_INTERRUPTS(); for( ; ; ) {} }

/* Gestionnaires d'exceptions du noyau, branchés directement dans la table des vecteurs.
   SysTick_Handler n'est PAS redirigé : il est partagé avec la HAL (voir stm32h7xx_it.c). */
#define vPortSVCHandler       SVC_Handler
#define xPortPendSVHandler    PendSV_Handler

#endif /* FREERTOS_CONFIG_H */
