#!/usr/bin/env bash
# Retélécharge les bibliothèques si le dossier Libs/ a été vidé ou abîmé.
# Normalement inutile : les fichiers nécessaires sont déjà fournis dans ce dossier.
# Nécessite git. Durée : ~1 min.
set -euo pipefail
cd "$(dirname "$0")"

if [ ! -f FreeRTOS-Kernel/tasks.c ]; then
  git clone --depth 1 --branch V11.1.0 https://github.com/FreeRTOS/FreeRTOS-Kernel.git FreeRTOS-Kernel
fi

if [ -d STM32CubeH7/Drivers/STM32H7xx_HAL_Driver/Src ]; then
  echo "STM32CubeH7 déjà présent."
  exit 0
fi

git clone --depth 1 --filter=blob:none --sparse https://github.com/STMicroelectronics/STM32CubeH7.git STM32CubeH7
cd STM32CubeH7
git sparse-checkout set --no-cone '/Drivers/CMSIS/Include/*' '/.gitmodules'
git submodule update --init --depth 1 \
  Drivers/STM32H7xx_HAL_Driver \
  Drivers/CMSIS/Device/ST/STM32H7xx \
  Drivers/BSP/STM32H747I-DISCO \
  Drivers/BSP/Components/Common \
  Drivers/BSP/Components/otm8009a \
  Drivers/BSP/Components/nt35510 \
  Drivers/BSP/Components/is42s32800j
echo "Bibliothèques prêtes dans Libs/."
