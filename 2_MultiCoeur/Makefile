# =====================================================================================
#  Arcade STM32 — version multicœur (M4 : jeu, M7 : affichage)
#  Point d'entrée de la version : tape  make help  pour la liste des commandes.
#  Les pilotes ST et le noyau FreeRTOS viennent de ../Libs (fournis, rien à télécharger).
# =====================================================================================

NOM         := Arcade STM32 — version multicœur (M4 : jeu, M7 : affichage)
BIN         := Arcade.hex Arcade_CM7.bin Arcade_CM7.elf Arcade_CM4.bin Arcade_CM4.elf
TESTS       := run threads
CLANG_FLAGS := -std=c++17 -IGame/Inc -IPlatform/Host
CLANG_SRC   := $(wildcard Game/Src/*.cpp Platform/Host/*.cpp Tests/*.cpp)

# --- Compilation du firmware ----------------------------------------------------------
all: firmware

firmware:
	$(MAKE) -C Firmware
	@mkdir -p Binaries
	cp $(addprefix Firmware/build/,$(BIN)) Binaries/
	@echo ">> $(NOM) : Binaries/Arcade.hex prêt à flasher"

flash: firmware
	$(MAKE) -C Firmware flash

# --- Tests sur PC (macOS / Linux, compilateur C++ du système) -------------------------
tests:
	$(MAKE) -C Tests $(TESTS)

# --- VS Code : compile_commands.json pour clangd (arbre des classes, navigation) --------
vscode:
	@{ printf '['; sep=''; for f in $(CLANG_SRC); do \
	    printf '%s\n  {"directory": "%s", "file": "%s", "command": "c++ %s -c %s"}' "$$sep" "$(CURDIR)" "$$f" "$(CLANG_FLAGS)" "$$f"; \
	    sep=','; done; printf '\n]\n'; } > compile_commands.json
	@echo ">> compile_commands.json généré (relance VS Code ou « clangd: Restart language server »)"

# --- Ménage -----------------------------------------------------------------------------
clean:
	$(MAKE) -C Firmware clean
	$(MAKE) -C Tests clean

help:
	@echo "$(NOM)"
	@echo "  make          compile le firmware et copie Arcade.hex dans Binaries/"
	@echo "  make tests    lance les tests sur PC"
	@echo "  make flash    programme la carte (STM32CubeProgrammer CLI)"
	@echo "  make vscode   génère compile_commands.json pour VS Code"
	@echo "  make clean    supprime les fichiers de compilation"

.PHONY: all firmware flash tests vscode clean help

# Démonstration : le même test SANS verrou -> ThreadSanitizer détecte la course
race:
	$(MAKE) -C Tests race
.PHONY: race
