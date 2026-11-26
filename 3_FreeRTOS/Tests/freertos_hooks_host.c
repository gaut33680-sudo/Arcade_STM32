/* Fonctions que FreeRTOS demande à l'application (version PC). */
#include <stdio.h>
#include <stdlib.h>

#include "FreeRTOS.h"
#include "task.h"

/* Mémoire de la tâche « idle » (allocation statique) */
static StaticTask_t idleTcb;
static StackType_t idleStack[ configMINIMAL_STACK_SIZE ];

void vApplicationGetIdleTaskMemory( StaticTask_t ** tcb, StackType_t ** stack, configSTACK_DEPTH_TYPE * size )
{
    *tcb = &idleTcb;
    *stack = idleStack;
    *size = configMINIMAL_STACK_SIZE;
}

void vAssertCalled( const char * file, unsigned long line )
{
    fprintf( stderr, "FreeRTOS : assertion fausse dans %s, ligne %lu\n", file, line );
    abort();
}
