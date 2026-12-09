#ifndef CPU_HPP
#define CPU_HPP

#include "defines.hpp"
#include "memory.hpp"
#include "gerenciador_blocos.hpp"

#include <cstdint>
#include <cstddef>
#include <array>

struct ContextoCPU {
    std::array<uint16_t, NUM_REGISTRADORES> R{};
    uint16_t PC = OS_RESERVED_MEM;
    uint16_t IR = 0;
    bool haltStatus = false;
};

class CPU {
private:
    uint16_t R[NUM_REGISTRADORES];
    uint16_t PC;
    uint16_t IR;
    bool haltStatus;

    std::size_t baseMemoria;
    std::size_t limiteMemoria;
    std::size_t inicioCodigo;

    int pidProcesso = -1;
    GerenciadorBlocos* gerenciadorBlocos = nullptr;

    void ULA(uint16_t opcode, uint16_t regDest,
             uint16_t regF1, uint16_t regF2);

    void validarRegistrador(uint16_t indice) const;
    void validarEnderecoInstrucao(std::size_t endereco) const;

public:
    CPU();

    void reset();
    void setPC(std::size_t startAddress);
    bool isHalted() const;

    ContextoCPU salvarContexto() const;
    void restaurarContexto(const ContextoCPU& contexto);

    void step();
    void imprimirEstado() const;

    void configurarRegiaoMemoria(int pid, std::size_t base, std::size_t limite);
    void configurarGerenciadorBlocos(GerenciadorBlocos* gerenciador);
};

#endif
