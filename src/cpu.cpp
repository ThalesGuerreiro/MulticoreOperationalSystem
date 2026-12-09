#include "cpu.hpp"
#include <iostream>
#include <iomanip>
#include <stdexcept>

CPU::CPU() {
    reset();
}

void CPU::reset() {
    for (std::size_t i = 0; i < NUM_REGISTRADORES; i++) {
        R[i] = 0;
    }

    PC = OS_RESERVED_MEM;
    IR = 0;
    haltStatus = false;
    baseMemoria = OS_RESERVED_MEM;
    limiteMemoria = TAM_RAM;
    inicioCodigo = OS_RESERVED_MEM;
    pidProcesso = -1;
}

void CPU::setPC(std::size_t startAddress) {
    validarEnderecoInstrucao(startAddress);
    PC = static_cast<uint16_t>(startAddress);
}

bool CPU::isHalted() const {
    return haltStatus;
}

ContextoCPU CPU::salvarContexto() const {
    ContextoCPU contexto;

    for (std::size_t i = 0; i < NUM_REGISTRADORES; i++) {
        contexto.R[i] = R[i];
    }

    contexto.PC = PC;
    contexto.IR = IR;
    contexto.haltStatus = haltStatus;

    return contexto;
}

void CPU::restaurarContexto(const ContextoCPU& contexto) {
    validarEnderecoInstrucao(contexto.PC);

    for (std::size_t i = 0; i < NUM_REGISTRADORES; i++) {
        R[i] = contexto.R[i];
    }

    PC = contexto.PC;
    IR = contexto.IR;
    haltStatus = contexto.haltStatus;
}

void CPU::validarEnderecoInstrucao(std::size_t endereco) const {
    if (endereco < inicioCodigo || endereco >= limiteMemoria) {
        throw std::runtime_error("SEGFAULT: Endereco de codigo invalido!");
    }
}

void CPU::validarRegistrador(uint16_t indice) const {
    if (indice >= NUM_REGISTRADORES) {
        throw std::runtime_error(
            "Registrador invalido! Indice permitido: R0 ate R7."
        );
    }
}

void CPU::ULA(uint16_t opcode, uint16_t regDest,
              uint16_t regF1, uint16_t regF2) {
    validarRegistrador(regDest);
    validarRegistrador(regF1);
    validarRegistrador(regF2);

    switch (opcode) {
        case OP_ADD:
            R[regDest] = R[regF1] + R[regF2];
            break;

        case OP_SUB:
            R[regDest] = R[regF1] - R[regF2];
            break;

        case OP_AND:
            R[regDest] = R[regF1] & R[regF2];
            break;

        case OP_OR:
            R[regDest] = R[regF1] | R[regF2];
            break;

        default:
            throw std::runtime_error("ULA: Opcode invalido!");
    }
}

void CPU::step() {
    if (haltStatus) return;

    validarEnderecoInstrucao(PC);

    if (pidProcesso >= 0 && !gerenciadorBlocos) {
        throw std::runtime_error("Gerenciador de blocos nao configurado.");
    }

    if (pidProcesso >= 0) {
        std::size_t enderecoInstrucao = PC - baseMemoria;
        IR = gerenciadorBlocos->lerPalavra(pidProcesso, enderecoInstrucao);
    } else {
        IR = LerMemoria(PC);
    }

    if (static_cast<std::size_t>(PC) + 1 >= limiteMemoria) {
        throw std::runtime_error(
            "SEGFAULT: PC ultrapassou o limite da RAM!"
        );
    }

    PC++;

    uint16_t opcode   = (IR >> 12) & 0x000F;
    uint16_t regDest  = (IR >> 8) & 0x000F;
    uint16_t regF1    = (IR >> 4) & 0x000F;
    uint16_t regF2    = IR & 0x000F;
    uint16_t endereco = IR & 0x00FF;

    switch (opcode) {
        case OP_LOAD:
            validarRegistrador(regDest);

            if (pidProcesso >= 0) {
                R[regDest] = gerenciadorBlocos->lerPalavra(
                    pidProcesso, endereco
                );
            } else {
                R[regDest] = LerMemoria(baseMemoria + endereco);
            }
            break;

        case OP_STORE:
            validarRegistrador(regDest);

            if (pidProcesso >= 0) {
                gerenciadorBlocos->escreverPalavra(
                    pidProcesso, endereco, R[regDest]
                );
            } else {
                EscreverMemoria(baseMemoria + endereco, R[regDest]);
            }
            break;

        case OP_ADD:
        case OP_SUB:
        case OP_AND:
        case OP_OR:
            ULA(opcode, regDest, regF1, regF2);
            break;

        case OP_BEQ:
            validarRegistrador(regDest);
            validarRegistrador(regF1);

            if (R[regDest] == R[regF1]) {
                std::size_t destino = endereco + inicioCodigo;
                validarEnderecoInstrucao(destino);
                PC = static_cast<uint16_t>(destino);
            }
            break;

        case OP_JUMP: {
            std::size_t destino = (IR & 0x0FFF) + inicioCodigo;
            validarEnderecoInstrucao(destino);
            PC = static_cast<uint16_t>(destino);
            break;
        }

        case OP_HALT:
            haltStatus = true;
            break;

        default:
            throw std::runtime_error("Opcode Invalido detectado!");
    }

    instExecutadas++;
}

void CPU::imprimirEstado() const {
    std::cout << "--- ESTADO DA CPU ---" << std::endl;

    std::cout << "PC: 0x" << std::setfill('0') << std::setw(4)
              << std::hex << PC
              << "   IR: 0x" << std::setw(4) << IR
              << std::dec << std::endl;

    std::cout << "Registradores Gerais:" << std::endl;

    for (std::size_t i = 0; i < NUM_REGISTRADORES; i += 4) {
        std::cout << "R" << i << ": 0x"
                  << std::setfill('0') << std::setw(4) << std::hex << R[i]
                  << "  R" << i + 1 << ": 0x" << std::setw(4) << R[i + 1]
                  << "  R" << i + 2 << ": 0x" << std::setw(4) << R[i + 2]
                  << "  R" << i + 3 << ": 0x" << std::setw(4) << R[i + 3]
                  << std::dec << std::endl;
    }
}

void CPU::configurarRegiaoMemoria(int pid, std::size_t base, std::size_t limite) {
    pidProcesso = pid;
    baseMemoria = base;
    limiteMemoria = limite;
    inicioCodigo = base + OFFSET_CODIGO;
}

void CPU::configurarGerenciadorBlocos(GerenciadorBlocos* gerenciador) {
    gerenciadorBlocos = gerenciador;
}