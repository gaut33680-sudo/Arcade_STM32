# =====================================================================================
#  Arcade STM32 — Pong, Space Invaders, Pacman sur STM32H747I-DISCO
#  Trois versions du même projet :
#    1_Base        superboucle sur le Cortex-M7
#    2_MultiCoeur  le Cortex-M4 fait tourner le jeu, le Cortex-M7 dessine
#    3_FreeRTOS    une tâche FreeRTOS par thread Java, sur le Cortex-M7
#
#  make            compile les trois firmwares (chacun -> <version>/Binaries/Arcade.hex)
#  make base | multicoeur | rtos     une seule version
#  make tests      lance les tests sur PC des trois versions (~2 min 30)
#  make clean      supprime tous les fichiers de compilation
# =====================================================================================

VERSIONS := 1_Base 2_MultiCoeur 3_FreeRTOS

all: $(VERSIONS)

$(VERSIONS):
	$(MAKE) -C $@

base:       ; $(MAKE) -C 1_Base
multicoeur: ; $(MAKE) -C 2_MultiCoeur
rtos:       ; $(MAKE) -C 3_FreeRTOS

tests:
	@for v in $(VERSIONS); do echo "===== Tests $$v ====="; $(MAKE) -C $$v tests || exit 1; done

clean:
	@for v in $(VERSIONS); do $(MAKE) -C $$v clean; done

help:
	@sed -n '2,13p' Makefile

.PHONY: all $(VERSIONS) base multicoeur rtos tests clean help
