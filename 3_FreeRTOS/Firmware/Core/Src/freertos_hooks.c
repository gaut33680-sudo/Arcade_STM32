/* Fonctions que FreeRTOS demande à l'application (carte). */
#include "main.h"

#include "FreeRTOS.h"
#include "task.h"

/* Mémoire de la tâche IDLE (allocation statique : configSUPPORT_DYNAMIC_ALLOCATION = 0) */
static StaticTask_t idleTcb;
static StackType_t idleStack[ configMINIMAL_STACK_SIZE ];

void vApplicationGetIdleTaskMemory( StaticTask_t ** tcb, StackType_t ** stack, configSTACK_DEPTH_TYPE * size )
{
  *tcb = &idleTcb;
  *stack = idleStack;
  *size = configMINIMAL_STACK_SIZE;
}

/* Une tâche a débordé de sa pile : LED rouge allumée, verte éteinte, et on s'arrête.
   (Avec le débogueur, pcTaskName donne le nom de la tâche fautive.) */
void vApplicationStackOverflowHook( TaskHandle_t task, char * pcTaskName )
{
  (void)task;
  (void)pcTaskName;
  taskDISABLE_INTERRUPTS();
  BSP_LED_Off( LED_GREEN );
  BSP_LED_On( LED_RED );
  for( ; ; ) {}
}
