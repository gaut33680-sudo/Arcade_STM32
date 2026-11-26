# Tests sur PC (macOS / Linux) :  make -C Tests run
CXX      ?= c++
# SAN= (vide) désactive AddressSanitizer/UBSan si ton Mac pose problème :  make tests SAN=
SAN      ?= -fsanitize=address,undefined
CXXFLAGS ?= -std=c++17 -O1 -g -Wall -Wextra -Wshadow -Werror $(SAN)
INC      := -I../Game/Inc -I../Platform/Host

GAME_SRC := $(filter-out ../Game/Src/Main.cpp,$(wildcard ../Game/Src/*.cpp))
SRC      := $(GAME_SRC) ../Platform/Host/Platform_host.cpp sim_main.cpp

sim: $(SRC) $(wildcard ../Game/Inc/*.hpp)
	$(CXX) $(CXXFLAGS) $(INC) $(SRC) -o $@

run: sim
	@echo ">> Tests de la version de base : environ 20 s (les parties en pilote auto ne s'affichent pas)"
	mkdir -p out && ./sim

clean:
	rm -rf sim sim.dSYM out

.PHONY: run clean
