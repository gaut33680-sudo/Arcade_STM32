/**
  * Arcade (Pong, Space Invaders, Pacman) — STM32H747I-DISCO — VERSION DOUBLE CŒUR
  * Programme du Cortex-M7 : initialisation de la carte, puis AFFICHAGE.
  *
  * Répartition du travail :
  *   - Cortex-M4 (240 MHz max, ici 200 MHz) : le jeu (modèle + contrôleur + joystick) ;
  *   - Cortex-M7 (400 MHz) : l'écran (Renderer + double tampon).
  * Ils communiquent par une Scene en mémoire partagée (SRAM4), protégée par le sémaphore
  * matériel n°1 (HSEM).
  *
  * Démarrage (séquence classique des projets double cœur de ST) :
  *   1. les deux cœurs démarrent ensemble ; le M4 se met aussitôt en veille (STOP) ;
  *   2. le M7 attend qu'il dorme, configure les horloges, le MPU, les broches...
  *   3. le M7 remet la Scene partagée à zéro, puis réveille le M4 avec le sémaphore n°0 ;
  *   4. chacun lance sa boucle : Arcade_MainM4() d'un côté, Arcade_Main() de l'autre.
  *
  * Initialisation système reprise de l'exemple officiel ST
  * "Projects/STM32H747I-DISCO/Examples/DMA2D/DMA2D_RegToMemWithLCD" (STM32CubeH7).
  */
#include "main.h"
#include "App.h"

#define HSEM_ID_0 (0U) /* sémaphore matériel n°0 : réveil du Cortex-M4 */

static void MPU_Config(void);
static void CPU_CACHE_Enable(void);
static void SystemClock_Config(void);

int main(void)
{
  int32_t timeout;

  /* 1. Attendre que le Cortex-M4 soit en veille (domaine D2 arrêté) avant de toucher aux horloges */
  timeout = 0xFFFF;
  while ((__HAL_RCC_GET_FLAG(RCC_FLAG_D2CKRDY) != RESET) && (timeout-- > 0)) {}

  /* 2. MPU (SDRAM en write-through, SRAM4 partagée non cacheable) + caches L1 du Cortex-M7 */
  MPU_Config();
  CPU_CACHE_Enable();

  /* HAL : SysTick à 1 ms (HAL_GetTick), priorités NVIC */
  HAL_Init();

  /* Horloge système à 400 MHz depuis le quartz HSE 25 MHz */
  SystemClock_Config();

  /* Toutes les broches sont configurées ICI, par le M7, avant de réveiller le M4 :
     le M4 se contentera de les lire (joystick, WAKEUP) et d'inverser la LED bleue. */
  BSP_LED_Init(LED_GREEN);
  BSP_LED_Init(LED_RED);
  BSP_LED_Init(LED_BLUE);
  BSP_LED_On(LED_GREEN);
  BSP_JOY_Init(JOY1, JOY_MODE_GPIO, JOY_ALL);
  BSP_PB_Init(BUTTON_WAKEUP, BUTTON_MODE_GPIO);

  /* 3. Scene partagée remise à zéro, puis réveil du Cortex-M4 (notification du sémaphore n°0) */
  Arcade_SharedInit();
  __DSB();  /* la remise à zéro est bien écrite en SRAM4 avant le réveil du M4 */
  __HAL_RCC_HSEM_CLK_ENABLE();
  HAL_HSEM_FastTake(HSEM_ID_0);
  HAL_HSEM_Release(HSEM_ID_0, 0);

  /* Attendre qu'il soit réveillé (domaine D2 de nouveau actif) */
  timeout = 0xFFFF;
  while ((__HAL_RCC_GET_FLAG(RCC_FLAG_D2CKRDY) == RESET) && (timeout-- > 0)) {}
  if (timeout < 0)
  {
    BSP_LED_On(LED_RED);  /* le M4 ne répond pas : l'écran affichera « Démarrage du Cortex-M4... » */
  }

  /* 4. L'affichage : ne rend la main qu'en cas d'échec d'initialisation de l'écran */
  Arcade_Main();

  BSP_LED_Off(LED_GREEN);
  BSP_LED_On(LED_RED);
  while (1)
  {
  }
}

/**
  * System Clock Configuration (identique à l'exemple ST)
  *   System Clock source = PLL (HSE 25 MHz), SYSCLK = 400 MHz, HCLK = 200 MHz
  *   VDD = 3.3 V, alimentation par SMPS (USE_PWR_DIRECT_SMPS_SUPPLY, voir ExitRun0Mode)
  */
static void SystemClock_Config(void)
{
  RCC_ClkInitTypeDef RCC_ClkInitStruct;
  RCC_OscInitTypeDef RCC_OscInitStruct;
  HAL_StatusTypeDef ret = HAL_OK;

  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);
  while(!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}

  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSIState = RCC_HSI_OFF;
  RCC_OscInitStruct.CSIState = RCC_CSI_OFF;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 5;
  RCC_OscInitStruct.PLL.PLLN = 160;
  RCC_OscInitStruct.PLL.PLLFRACN = 0;
  RCC_OscInitStruct.PLL.PLLP = 2;
  RCC_OscInitStruct.PLL.PLLR = 2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
  RCC_OscInitStruct.PLL.PLLVCOSEL = RCC_PLL1VCOWIDE;
  RCC_OscInitStruct.PLL.PLLRGE = RCC_PLL1VCIRANGE_2;
  ret = HAL_RCC_OscConfig(&RCC_OscInitStruct);
  if(ret != HAL_OK)
  {
    while(1) { ; }
  }

  RCC_ClkInitStruct.ClockType = (RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_D1PCLK1 | RCC_CLOCKTYPE_PCLK1 | \
                                 RCC_CLOCKTYPE_PCLK2  | RCC_CLOCKTYPE_D3PCLK1);
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.SYSCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB3CLKDivider = RCC_APB3_DIV2;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_APB2_DIV2;
  RCC_ClkInitStruct.APB4CLKDivider = RCC_APB4_DIV2;
  ret = HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2);
  if(ret != HAL_OK)
  {
    while(1) { ; }
  }

  /* Cellule de compensation des E/S (recommandée pour le FMC/SDRAM à haute fréquence) */
  __HAL_RCC_CSI_ENABLE();
  __HAL_RCC_SYSCFG_CLK_ENABLE();
  HAL_EnableCompensationCell();
}

static void CPU_CACHE_Enable(void)
{
  SCB_EnableICache();
  SCB_EnableDCache();
}

/**
  * MPU :
  *  - région 0 : zones non définies interdites (évite les accès spéculatifs) ;
  *  - région 1 : SDRAM 32 Mo à 0xD0000000 en "write-through" (framebuffers de l'écran) ;
  *  - région 2 : SRAM4 64 Ko à 0x38000000, NON CACHEABLE et partageable : c'est la mémoire
  *    partagée avec le Cortex-M4. Sans cela, le cache de données du M7 pourrait garder une
  *    vieille copie de la Scene et ne jamais voir les mises à jour faites par le M4.
  *    (Le M4 n'a pas de cache de données : rien à faire de son côté.)
  */
static void MPU_Config(void)
{
  MPU_Region_InitTypeDef MPU_InitStruct;

  HAL_MPU_Disable();

  MPU_InitStruct.Enable = MPU_REGION_ENABLE;
  MPU_InitStruct.BaseAddress = 0x00;
  MPU_InitStruct.Size = MPU_REGION_SIZE_4GB;
  MPU_InitStruct.AccessPermission = MPU_REGION_NO_ACCESS;
  MPU_InitStruct.IsBufferable = MPU_ACCESS_NOT_BUFFERABLE;
  MPU_InitStruct.IsCacheable = MPU_ACCESS_NOT_CACHEABLE;
  MPU_InitStruct.IsShareable = MPU_ACCESS_SHAREABLE;
  MPU_InitStruct.Number = MPU_REGION_NUMBER0;
  MPU_InitStruct.TypeExtField = MPU_TEX_LEVEL0;
  MPU_InitStruct.SubRegionDisable = 0x87;
  MPU_InitStruct.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
  HAL_MPU_ConfigRegion(&MPU_InitStruct);

  MPU_InitStruct.Enable = MPU_REGION_ENABLE;
  MPU_InitStruct.BaseAddress = SDRAM_DEVICE_ADDR;
  MPU_InitStruct.Size = MPU_REGION_SIZE_32MB;
  MPU_InitStruct.AccessPermission = MPU_REGION_FULL_ACCESS;
  MPU_InitStruct.IsBufferable = MPU_ACCESS_NOT_BUFFERABLE;
  MPU_InitStruct.IsCacheable = MPU_ACCESS_CACHEABLE;
  MPU_InitStruct.IsShareable = MPU_ACCESS_NOT_SHAREABLE;
  MPU_InitStruct.Number = MPU_REGION_NUMBER1;
  MPU_InitStruct.TypeExtField = MPU_TEX_LEVEL0;
  MPU_InitStruct.SubRegionDisable = 0x00;
  MPU_InitStruct.DisableExec = MPU_INSTRUCTION_ACCESS_ENABLE;
  HAL_MPU_ConfigRegion(&MPU_InitStruct);

  /* Mémoire « normale » non cacheable = TEX 001, C 0, B 0 */
  MPU_InitStruct.Enable = MPU_REGION_ENABLE;
  MPU_InitStruct.BaseAddress = 0x38000000;
  MPU_InitStruct.Size = MPU_REGION_SIZE_64KB;
  MPU_InitStruct.AccessPermission = MPU_REGION_FULL_ACCESS;
  MPU_InitStruct.IsBufferable = MPU_ACCESS_NOT_BUFFERABLE;
  MPU_InitStruct.IsCacheable = MPU_ACCESS_NOT_CACHEABLE;
  MPU_InitStruct.IsShareable = MPU_ACCESS_SHAREABLE;
  MPU_InitStruct.Number = MPU_REGION_NUMBER2;
  MPU_InitStruct.TypeExtField = MPU_TEX_LEVEL1;
  MPU_InitStruct.SubRegionDisable = 0x00;
  MPU_InitStruct.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
  HAL_MPU_ConfigRegion(&MPU_InitStruct);

  HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT);
}

#ifdef USE_FULL_ASSERT
void assert_failed(uint8_t* file, uint32_t line)
{
  (void)file;
  (void)line;
  while (1)
  {
  }
}
#endif
