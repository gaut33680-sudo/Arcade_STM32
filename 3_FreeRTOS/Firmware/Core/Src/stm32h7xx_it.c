/* Gestionnaires d'interruptions du Cortex-M7. */
#include "main.h"
#include "stm32h7xx_it.h"

#include "FreeRTOS.h"
#include "task.h"

extern void xPortSysTickHandler(void);  /* dans FreeRTOS-Kernel/portable/GCC/ARM_CM4F/port.c */

/* Exceptions du cœur ---------------------------------------------------------*/
void NMI_Handler(void) {}
void HardFault_Handler(void)  { while (1) {} }
void MemManage_Handler(void)  { while (1) {} }
void BusFault_Handler(void)   { while (1) {} }
void UsageFault_Handler(void) { while (1) {} }
void DebugMon_Handler(void) {}
/* SVC_Handler et PendSV_Handler sont fournis par FreeRTOS (voir FreeRTOSConfig.h) :
   SVC lance la première tâche, PendSV fait les changements de tâche. */

/* SysTick, toutes les 1 ms, sert à DEUX horloges :
   - celle de la HAL (HAL_GetTick, HAL_Delay), utilisée aussi avant le démarrage de FreeRTOS ;
   - celle de FreeRTOS (vTaskDelay, vTaskDelayUntil...), une fois l'ordonnanceur lancé. */
void SysTick_Handler(void)
{
  HAL_IncTick();
  if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED)
  {
    xPortSysTickHandler();
  }
}

/* Le BSP active ces IRQ dans le NVIC lors de BSP_LCD_Init() ; le jeu ne les utilise pas
   (échange de tampons par scrutation du LTDC, DMA2D en scrutation), mais on les relie aux
   gestionnaires HAL par sécurité plutôt que de tomber dans Default_Handler. */
void LTDC_IRQHandler(void)
{
  HAL_LTDC_IRQHandler(&hlcd_ltdc);
}

void DMA2D_IRQHandler(void)
{
  HAL_DMA2D_IRQHandler(&hlcd_dma2d);
}

void DSI_IRQHandler(void)
{
  HAL_DSI_IRQHandler(&hlcd_dsi);
}
