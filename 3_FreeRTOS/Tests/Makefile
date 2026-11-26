# Tests sur PC (macOS / Linux) avec le vrai noyau FreeRTOS (port POSIX) :
#   make -C Tests run        (temps réel, environ 40 s)
# Le noyau FreeRTOS est fourni dans ../../Libs/FreeRTOS-Kernel.
# SAN= (vide) désactive AddressSanitizer/UBSan si ton Mac pose problème :  make tests SAN=
SAN      ?= -fsanitize=address,undefined
CXX      ?= c++
CC       ?= cc
RTOS     ?= ../../Libs/FreeRTOS-Kernel
POSIX    := $(RTOS)/portable/ThirdParty/GCC/Posix
INC      := -I. -I../Game/Inc -I../Platform/Host -I$(RTOS)/include -I$(POSIX) -I$(POSIX)/utils
CFLAGS   := -g -O1 -pthread $(INC)
CXXFLAGS := -std=c++17 -g -O1 -Wall -Wextra -Wshadow -Werror -pthread $(SAN) $(INC)

GAME_SRC := $(wildcard ../Game/Src/*.cpp) ../Platform/Host/Platform_host.cpp sim_main.cpp
RTOS_SRC := $(RTOS)/tasks.c $(RTOS)/list.c $(RTOS)/queue.c $(POSIX)/port.c $(POSIX)/utils/wait_for_event.c \
            freertos_hooks_host.c
RTOS_OBJ := $(patsubst %.c,obj/%.o,$(notdir $(RTOS_SRC)))

obj/%.o: $(RTOS)/%.c FreeRTOSConfig.h
	@mkdir -p obj
	$(CC) $(CFLAGS) -c $< -o $@
obj/%.o: $(POSIX)/%.c FreeRTOSConfig.h
	@mkdir -p obj
	$(CC) $(CFLAGS) -c $< -o $@
obj/%.o: $(POSIX)/utils/%.c
	@mkdir -p obj
	$(CC) $(CFLAGS) -c $< -o $@
obj/%.o: %.c FreeRTOSConfig.h
	@mkdir -p obj
	$(CC) $(CFLAGS) -c $< -o $@

sim: $(GAME_SRC) $(RTOS_OBJ) $(wildcard ../Game/Inc/*.hpp)
	$(CXX) $(CXXFLAGS) $(GAME_SRC) $(RTOS_OBJ) -o $@

# Délai maximal : si le noyau FreeRTOS ne démarre pas sur PC (cela arrive sur macOS avec le port
# POSIX de FreeRTOS), le test est arrêté au lieu de bloquer le terminal.
TIMEOUT  ?= 120

run: sim
	@echo ">> Tests de la version FreeRTOS en temps réel : environ 50 s (arrêt automatique après $(TIMEOUT) s)"
	@mkdir -p out
	@./sim & pid=$$!; \
	 ( sleep $(TIMEOUT); if kill -0 $$pid 2>/dev/null; then kill -9 $$pid; \
	   echo; echo "ARRET : le test FreeRTOS n'a pas fini en $(TIMEOUT) s."; \
	   echo "Sur macOS, le port POSIX de FreeRTOS (simulation sur PC) peut bloquer au démarrage."; \
	   echo "Le firmware de la carte n'est pas concerné : il ne dépend pas de ce test."; fi ) & guard=$$!; \
	 wait $$pid; status=$$?; kill $$guard 2>/dev/null; wait $$guard 2>/dev/null; exit $$status

clean:
	rm -rf sim sim.dSYM obj out

.PHONY: run clean
