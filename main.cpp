#include "src/so.hpp"
#include "src/processo.hpp"
#include <iostream>
#include <vector>
#include <cstdint>
#include <memory>

int main() {
    SistemaOperacional os;

    std::vector<uint16_t> instrucoes = {
        0x100A,
        0x110B,
        0x2201,
        0x320C,
        0xF000
    };

    std::vector<uint16_t> dados1 = {5, 7};
    std::vector<uint16_t> dados2 = {10, 20};
    std::vector<uint16_t> dados3 = {3, 4};

    os.executarJob(1, "log/soma_simples.txt", instrucoes, dados1);

    std::cout << "Iniciando teste de protecao da memoria..." << std::endl;

    try {
        LerMemoria(150);
    } catch (const std::exception& e) {
        std::cout << "[INTERRUPCAO]: " << e.what() << std::endl;
    }

    std::vector<uint16_t> instrucoesTeste = {
    0x100A,
    0x300C
    };

    instrucoesTeste.insert(instrucoesTeste.end(), 1100, 0x2111);

    instrucoesTeste.push_back(0x120C);
    instrucoesTeste.push_back(0xF000);

    std::vector<std::shared_ptr<Processo>> processos = {
        std::make_shared<Processo>(1, "Processo A", instrucoesTeste, std::vector<uint16_t>{111}, 1, 0),
        std::make_shared<Processo>(2, "Processo B", instrucoesTeste, std::vector<uint16_t>{222}, 2, 0)
    };

    os.executarMulticore(
        processos,
        2,
        PoliticaEscalonamento::ROUND_ROBIN,
        2,
        PoliticaSubstituicao::FIFO
    );

    return 0;
}