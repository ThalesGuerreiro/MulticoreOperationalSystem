#include "so.hpp"
#include "processo.hpp"
#include <iostream>
#include <vector>
#include <cstdint>
#include <memory>

std::vector<uint16_t> criarInstrucoes() {
    std::vector<uint16_t> instrucoes = {
        0x100A,
        0x300C
    };

    instrucoes.insert(instrucoes.end(), 1100, 0x2111);
    instrucoes.push_back(0x120C);
    instrucoes.push_back(0xF000);

    return instrucoes;
}

std::vector<std::shared_ptr<Processo>> criarProcessos() {
    auto instrucoes = criarInstrucoes();

    return {
        std::make_shared<Processo>(
            1, "Processo A", instrucoes,
            std::vector<uint16_t>{111}, 1, 0
        ),
        std::make_shared<Processo>(
            2, "Processo B", instrucoes,
            std::vector<uint16_t>{222}, 2, 0
        )
    };
}

void executarExperimento(int quantidadeNucleos) {
    std::cout << "\n========================================\n";
    std::cout << " EXPERIMENTO COM " << quantidadeNucleos << " NUCLEO(S)\n";
    std::cout << "========================================\n";

    SistemaOperacional os;
    auto processos = criarProcessos();

    os.executarMulticore(
        processos,
        quantidadeNucleos,
        PoliticaEscalonamento::ROUND_ROBIN,
        2,
        PoliticaSubstituicao::FIFO
    );
}

int main() {
    executarExperimento(1);
    executarExperimento(2);

    return 0;
}
