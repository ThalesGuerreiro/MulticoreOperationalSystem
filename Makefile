CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Wpedantic -Iinclude

SRC = src/cpu.cpp \
      src/memory.cpp \
      src/so.cpp \
      src/processo.cpp \
      src/nucleo.cpp \
      src/escalonador.cpp \
      src/gerenciador_memoria.cpp \
      src/gerenciador_blocos.cpp

all: simulador.exe

simulador.exe: main.cpp $(SRC)
	$(CXX) $(CXXFLAGS) $^ -o $@

teste_blocos.exe: tests/teste_blocos.cpp src/gerenciador_blocos.cpp src/memory.cpp
	$(CXX) $(CXXFLAGS) $^ -o $@

teste_paginacao.exe: tests/teste_paginacao.cpp src/gerenciador_blocos.cpp src/memory.cpp
	$(CXX) $(CXXFLAGS) $^ -o $@

testes: teste_blocos.exe teste_paginacao.exe

clean:
	rm -f simulador.exe teste_blocos.exe teste_paginacao.exe

.PHONY: all testes clean
