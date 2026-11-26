# Tests sur PC (macOS / Linux) de la version double cœur :
#   make -C Tests run       test séquentiel (M4 puis M7 à chaque ms) + captures dans Tests/out/
#   make -C Tests threads   2 vrais threads (M4 et M7) + ThreadSanitizer
#   make -C Tests race      démonstration : même test SANS verrou -> ThreadSanitizer alerte
CXX      ?= c++
# SAN= (vide) désactive AddressSanitizer/UBSan si ton Mac pose problème :  make tests SAN=
SAN      ?= -fsanitize=address,undefined
# ThreadSanitizer : désactivé lui aussi quand SAN est vide
TSAN     ?= $(if $(strip $(SAN)),-fsanitize=thread)
WARN     := -std=c++17 -g -Wall -Wextra -Wshadow -Werror
INC      := -I../Game/Inc -I../Platform/Host

GAME_SRC := $(wildcard ../Game/Src/*.cpp)
HOST_SRC := ../Platform/Host/Platform_host.cpp ../Platform/Host/Ipc_host.cpp
DEPS     := $(GAME_SRC) $(HOST_SRC) $(wildcard ../Game/Inc/*.hpp) $(wildcard ../Platform/Host/*.hpp)

sim: sim_main.cpp $(DEPS)
	$(CXX) $(WARN) -O1 $(SAN) $(INC) $(GAME_SRC) $(HOST_SRC) sim_main.cpp -o $@

sim_threads: sim_threads.cpp $(DEPS)
	$(CXX) $(WARN) -O1 $(TSAN) -pthread $(INC) $(GAME_SRC) $(HOST_SRC) sim_threads.cpp -o $@

run: sim
	@echo ">> Tests de la version multicœur : environ 30 s"
	mkdir -p out && ./sim

threads: sim_threads
	@echo ">> M4 et M7 dans 2 vrais threads$(if $(TSAN), sous ThreadSanitizer, (sans ThreadSanitizer)) : environ 30 s"
	mkdir -p out && TSAN_OPTIONS=halt_on_error=1 ./sim_threads

race: sim_threads
	@test -n "$(TSAN)" || { echo "La démonstration a besoin de ThreadSanitizer (ne pas utiliser SAN=)."; exit 1; }
	mkdir -p out && ARCADE_SANS_VERROU=1 TSAN_OPTIONS=halt_on_error=1 ./sim_threads || echo "=> course détectée, comme prévu"

clean:
	rm -rf sim sim.dSYM sim_threads sim_threads.dSYM out

.PHONY: run threads race clean
