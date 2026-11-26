# =====================================================================================
#  Arcade (Pong, Space Invaders, Pacman) — STM32H747I-DISCO — VERSION DOUBLE CŒUR
#  Compilation en ligne de commande (alternative à STM32CubeIDE).
#  Deux programmes : Cortex-M7 (affichage, Flash 0x08000000) et Cortex-M4 (jeu, Flash 0x08100000),
#  réunis dans un seul Arcade.hex.
#
#  Prérequis : arm-none-eabi-gcc (GNU Arm Embedded Toolchain) et make
#    macOS :  brew install --cask gcc-arm-embedded
#  Le plus simple : depuis le dossier de la version, tape  make  (voir ../Makefile).
#  Depuis ce dossier Firmware :
#    make          -> build/Arcade.hex (CM7 + CM4) et les .bin
#    make flash    (si STM32CubeProgrammer CLI est installé)
#    make clean
#  Les pilotes ST sont fournis dans ../../Libs (aucun téléchargement).
# =====================================================================================

LIBS    ?= ../../Libs
CUBE    ?= $(LIBS)/STM32CubeH7
PREFIX  ?= arm-none-eabi-

# Si arm-none-eabi-gcc n'est pas dans le PATH, on le cherche aux endroits d'installation habituels :
# Homebrew, Arm GNU Toolchain (.pkg), STM32CubeCLT, STM32CubeIDE.
ifeq ($(shell command -v $(PREFIX)gcc 2>/dev/null),)
  ARM_DIRS  := /opt/homebrew/bin /usr/local/bin \
               $(wildcard /Applications/ArmGNUToolchain/*/arm-none-eabi/bin) \
               $(wildcard /opt/ST/STM32CubeCLT*/GNU-tools-for-STM32/bin) \
               $(wildcard /Applications/STM32CubeIDE.app/Contents/Eclipse/plugins/com.st.stm32cube.ide.mcu.externaltools.gnu-tools-for-stm32*/tools/bin)
  ARM_FOUND := $(firstword $(foreach d,$(ARM_DIRS),$(wildcard $(d)/$(PREFIX)gcc)))
  ifneq ($(ARM_FOUND),)
    override PREFIX := $(dir $(ARM_FOUND))$(PREFIX)
  endif
endif
CC      := $(PREFIX)gcc
CXX     := $(PREFIX)g++
AS      := $(PREFIX)gcc -x assembler-with-cpp
OBJCOPY := $(PREFIX)objcopy
SIZE    := $(PREFIX)size
BUILD   := build

HAL := $(CUBE)/Drivers/STM32H7xx_HAL_Driver
BSP := $(CUBE)/Drivers/BSP/STM32H747I-DISCO
CMP := $(CUBE)/Drivers/BSP/Components

# --- Sources communes HAL -------------------------------------------------------------
HAL_COMMON := stm32h7xx_hal.c stm32h7xx_hal_cortex.c stm32h7xx_hal_rcc.c stm32h7xx_hal_rcc_ex.c \
              stm32h7xx_hal_pwr.c stm32h7xx_hal_pwr_ex.c stm32h7xx_hal_gpio.c stm32h7xx_hal_hsem.c \
              stm32h7xx_hal_exti.c stm32h7xx_hal_dma.c stm32h7xx_hal_dma_ex.c stm32h7xx_hal_mdma.c

# --- Sources C++ du jeu : qui va sur quel cœur ? -------------------------------------
# Communes aux deux cœurs : images (le M4 en a besoin pour les tailles, le M7 pour les pixels)
GAME_COMMON := ../Game/Src/Images.cpp ../Game/Src/ImageTable.cpp
# Cortex-M4 : le modèle (jeux, entités), le contrôleur, la vue « observateur » et sa boucle
GAME_CM4 := $(addprefix ../Game/Src/,ArcadeM4.cpp MainM4.cpp Controller.cpp View.cpp GameFactory.cpp \
              Game.cpp Entity.cpp GridEntity.cpp Pong.cpp Spaceinvaders.cpp Invaders.cpp \
              PacmanGame.cpp Maze.cpp Random.cpp)
# Cortex-M7 : le dessin (Renderer, Canvas, police) et sa boucle
GAME_CM7 := $(addprefix ../Game/Src/,ArcadeM7.cpp MainM7.cpp Renderer.cpp Canvas.cpp Font.cpp)

# --- Cortex-M7 : l'affichage ------------------------------------------------------------
CM7_C_SRC := Core/Src/main.c Core/Src/stm32h7xx_it.c Core/Src/system_stm32h7xx.c \
             Core/Src/syscalls.c Core/Src/sysmem.c \
             $(addprefix $(HAL)/Src/,$(HAL_COMMON) stm32h7xx_hal_ltdc.c stm32h7xx_hal_ltdc_ex.c \
                stm32h7xx_hal_dsi.c stm32h7xx_hal_dma2d.c stm32h7xx_hal_sdram.c stm32h7xx_ll_fmc.c \
                stm32h7xx_hal_i2c.c stm32h7xx_hal_i2c_ex.c) \
             $(BSP)/stm32h747i_discovery.c $(BSP)/stm32h747i_discovery_bus.c \
             $(BSP)/stm32h747i_discovery_lcd.c $(BSP)/stm32h747i_discovery_sdram.c \
             $(CMP)/otm8009a/otm8009a.c $(CMP)/otm8009a/otm8009a_reg.c \
             $(CMP)/nt35510/nt35510.c $(CMP)/nt35510/nt35510_reg.c \
             $(CMP)/is42s32800j/is42s32800j.c
CM7_CXX_SRC := $(GAME_COMMON) $(GAME_CM7) ../Platform/STM32H747I-DISCO/Platform_cm7.cpp \
               ../Platform/STM32H747I-DISCO/Ipc_stm32.cpp
CM7_ASM_SRC := Startup/startup_stm32h747xihx.s

CM7_INC := -ICore/Inc -I../Game/Inc -I$(HAL)/Inc -I$(CUBE)/Drivers/CMSIS/Device/ST/STM32H7xx/Include \
           -I$(CUBE)/Drivers/CMSIS/Include -I$(BSP) -I$(CMP)/Common
CM7_DEFS := -DSTM32H747xx -DUSE_HAL_DRIVER -DUSE_STM32H747I_DISCO -DCORE_CM7 -DUSE_PWR_DIRECT_SMPS_SUPPLY
CM7_ARCH := -mcpu=cortex-m7 -mthumb -mfpu=fpv5-d16 -mfloat-abi=hard

# --- Cortex-M4 : le jeu --------------------------------------------------------------------
CM4_C_SRC := CM4/main_cm4.c CM4/stm32h7xx_it_cm4.c CM4/syscalls_cm4.c CM4/sysmem_cm4.c \
             Core/Src/system_stm32h7xx.c \
             $(addprefix $(HAL)/Src/,$(HAL_COMMON))
CM4_CXX_SRC := $(GAME_COMMON) $(GAME_CM4) ../Platform/STM32H747I-DISCO/Platform_cm4.cpp \
               ../Platform/STM32H747I-DISCO/Ipc_stm32.cpp
CM4_ASM_SRC := CM4/startup_stm32h747xihx_cm4.s
CM4_INC  := -ICM4 -I../Game/Inc -I$(HAL)/Inc -I$(CUBE)/Drivers/CMSIS/Device/ST/STM32H7xx/Include \
            -I$(CUBE)/Drivers/CMSIS/Include
CM4_DEFS := -DSTM32H747xx -DUSE_HAL_DRIVER -DCORE_CM4 -DUSE_PWR_DIRECT_SMPS_SUPPLY
CM4_ARCH := -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard

COMMON_FLAGS := -Os -g3 -ffunction-sections -fdata-sections -Wall -MMD -MP
CXX_ONLY     := -std=gnu++17 -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-use-cxa-atexit -Wextra -Wshadow
LDFLAGS_BASE := --specs=nano.specs --specs=nosys.specs -Wl,--gc-sections -Wl,--print-memory-usage

obj = $(addprefix $(BUILD)/$(1)/,$(addsuffix .o,$(subst ../,,$(patsubst $(LIBS)/%,Libs/%,$(2)))))

CM7_OBJ := $(call obj,cm7,$(CM7_C_SRC) $(CM7_CXX_SRC) $(CM7_ASM_SRC))
CM4_OBJ := $(call obj,cm4,$(CM4_C_SRC) $(CM4_CXX_SRC) $(CM4_ASM_SRC))

all: $(BUILD)/Arcade.hex $(BUILD)/Arcade_CM7.bin $(BUILD)/Arcade_CM4.bin

check-drivers:
	@command -v $(CC) >/dev/null 2>&1 || { echo; \
	  echo "ERREUR : le compilateur ARM ($(CC)) est introuvable sur cet ordinateur."; \
	  echo "  Installe-le :   brew install --cask gcc-arm-embedded"; \
	  echo "  puis ouvre un NOUVEAU terminal et relance make."; \
	  echo "  (Binaries/Arcade.hex est deja compile : tu peux le flasher sans rien installer.)"; echo; exit 1; }
	@test -d $(HAL)/Src || (echo "Pilotes ST absents : dossier Libs/ introuvable ($(CUBE)), ou lance : bash ../../Libs/get_libs.sh" && false)

# Règles CM7
$(BUILD)/cm7/Libs/%.c.o: $(LIBS)/%.c | check-drivers
	@mkdir -p $(dir $@)
	$(CC) $(CM7_ARCH) $(CM7_DEFS) $(CM7_INC) $(COMMON_FLAGS) -std=gnu11 -c $< -o $@
$(BUILD)/cm7/%.c.o: %.c | check-drivers
	@mkdir -p $(dir $@)
	$(CC) $(CM7_ARCH) $(CM7_DEFS) $(CM7_INC) $(COMMON_FLAGS) -std=gnu11 -c $< -o $@
$(BUILD)/cm7/Game/%.cpp.o: ../Game/%.cpp | check-drivers
	@mkdir -p $(dir $@)
	$(CXX) $(CM7_ARCH) $(CM7_DEFS) $(CM7_INC) $(COMMON_FLAGS) $(CXX_ONLY) -c $< -o $@
$(BUILD)/cm7/Platform/%.cpp.o: ../Platform/%.cpp | check-drivers
	@mkdir -p $(dir $@)
	$(CXX) $(CM7_ARCH) $(CM7_DEFS) $(CM7_INC) $(COMMON_FLAGS) $(CXX_ONLY) -c $< -o $@
$(BUILD)/cm7/%.s.o: %.s
	@mkdir -p $(dir $@)
	$(AS) $(CM7_ARCH) -c $< -o $@

$(BUILD)/Arcade_CM7.elf: $(CM7_OBJ) STM32H747XIHX_FLASH.ld
	$(CXX) $(CM7_ARCH) $(CM7_OBJ) -TSTM32H747XIHX_FLASH.ld $(LDFLAGS_BASE) -Wl,-Map=$(BUILD)/Arcade_CM7.map -o $@
	$(SIZE) $@

# Règles CM4
$(BUILD)/cm4/Libs/%.c.o: $(LIBS)/%.c | check-drivers
	@mkdir -p $(dir $@)
	$(CC) $(CM4_ARCH) $(CM4_DEFS) $(CM4_INC) $(COMMON_FLAGS) -std=gnu11 -c $< -o $@
$(BUILD)/cm4/%.c.o: %.c | check-drivers
	@mkdir -p $(dir $@)
	$(CC) $(CM4_ARCH) $(CM4_DEFS) $(CM4_INC) $(COMMON_FLAGS) -std=gnu11 -c $< -o $@
$(BUILD)/cm4/Game/%.cpp.o: ../Game/%.cpp | check-drivers
	@mkdir -p $(dir $@)
	$(CXX) $(CM4_ARCH) $(CM4_DEFS) $(CM4_INC) $(COMMON_FLAGS) $(CXX_ONLY) -c $< -o $@
$(BUILD)/cm4/Platform/%.cpp.o: ../Platform/%.cpp | check-drivers
	@mkdir -p $(dir $@)
	$(CXX) $(CM4_ARCH) $(CM4_DEFS) $(CM4_INC) $(COMMON_FLAGS) $(CXX_ONLY) -c $< -o $@
$(BUILD)/cm4/%.s.o: %.s
	@mkdir -p $(dir $@)
	$(AS) $(CM4_ARCH) -c $< -o $@

$(BUILD)/Arcade_CM4.elf: $(CM4_OBJ) CM4/STM32H747XIHX_FLASH_CM4.ld
	$(CXX) $(CM4_ARCH) $(CM4_OBJ) -TCM4/STM32H747XIHX_FLASH_CM4.ld $(LDFLAGS_BASE) -Wl,-Map=$(BUILD)/Arcade_CM4.map -o $@
	$(SIZE) $@

# Sorties : .bin de chaque cœur et .hex combiné (CM7 0x08000000 + CM4 0x08100000)
$(BUILD)/%.bin: $(BUILD)/%.elf
	$(OBJCOPY) -O binary $< $@
$(BUILD)/%.ihex: $(BUILD)/%.elf
	$(OBJCOPY) -O ihex $< $@
$(BUILD)/Arcade.hex: $(BUILD)/Arcade_CM7.ihex $(BUILD)/Arcade_CM4.ihex
	grep -v '^:00000001FF' $(BUILD)/Arcade_CM7.ihex > $@
	cat $(BUILD)/Arcade_CM4.ihex >> $@

# Programmation via STM32CubeProgrammer (ST-LINK intégré à la carte)
flash: $(BUILD)/Arcade.hex
	STM32_Programmer_CLI -c port=SWD mode=UR -w $< -v -rst

clean:
	rm -rf $(BUILD)

.PHONY: all clean flash check-drivers

-include $(CM7_OBJ:.o=.d) $(CM4_OBJ:.o=.d)
