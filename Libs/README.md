# Bibliothèques externes (communes aux trois versions)

Ces fichiers ne sont **pas** écrits pour le projet : ce sont les bibliothèques officielles, réduites
aux seuls fichiers dont le projet a besoin. Les trois versions les utilisent via `../Libs` (voir la
variable `CUBE` et `RTOS` en tête de chaque `Firmware/Makefile`).

| Dossier | Origine | Version | Licence | Utilisé par |
|---|---|---|---|---|
| `STM32CubeH7/Drivers/STM32H7xx_HAL_Driver` | ST, STM32CubeH7 | HAL 1.11.7 | BSD-3-Clause | les 3 versions |
| `STM32CubeH7/Drivers/CMSIS` | Arm (cœur) + ST (registres du STM32H747) | CMSIS 5 | Apache-2.0 / BSD-3 | les 3 versions |
| `STM32CubeH7/Drivers/BSP` | ST : carte STM32H747I-DISCO, écran (otm8009a, nt35510), SDRAM (is42s32800j) | — | BSD-3-Clause | les 3 versions |
| `FreeRTOS-Kernel` | FreeRTOS : noyau, port Cortex-M (`GCC/ARM_CM4F`), port PC (`ThirdParty/GCC/Posix`) | V11.1.0 | MIT | `3_FreeRTOS` |

Si ce dossier a été vidé : `bash get_libs.sh` retélécharge tout depuis GitHub (nécessite `git`).
