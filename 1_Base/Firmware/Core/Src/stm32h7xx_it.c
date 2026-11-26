/* Gestionnaires d'interruptions du Cortex-M7. */
#include "main.h"
#include "stm32h7xx_it.h"

/* Exceptions du cœur ---------------------------------------------------------*/
void NMI_Handler(void) {}
void HardFault_Handler(void)  { while (1) {} }
void MemManage_Handler(void)  { while (1) {} }
void BusFault_Handler(void)   { while (1) {} }
void UsageFault_Handler(void) { while (1) {} }
void SVC_Handler(void) {}
void DebugMon_Handler(void) {}
void PendSV_Handler(void) {}

/* Base de temps HAL (HAL_GetTick) : 1 ms */
void SysTick_Handler(void)
{
  HAL_IncTick();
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
