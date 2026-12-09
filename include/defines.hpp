#ifndef DEFINES_HPP
#define DEFINES_HPP

#include <cstdint>
#include <cstddef>

// Processos 
enum Opcodes {
    OP_LOAD  = 0x1, // Traz dado da Memória -> Registrador
    OP_ADD   = 0x2, // Soma
    OP_STORE = 0x3, // Salva Registrador -> Memória
    OP_SUB   = 0x4, // Subtração
    OP_AND   = 0x5, // Lógica AND
    OP_OR    = 0x6, // Lógica OR
    OP_BEQ   = 0x7, // Branch if Equal
    OP_JUMP  = 0x8, // Salto incondicional
    OP_HALT  = 0xF  // Fim do job
};

constexpr std::size_t TAM_RAM = (std::size_t{1} << 16);
constexpr std::size_t OS_RESERVED_MEM = 512; // Primeiros 512 endereços são do SO
constexpr std::size_t NUM_REGISTRADORES = 8;

constexpr std::size_t TAM_PARTICAO = 4096;
constexpr std::size_t TAM_AREA_DADOS = 256;
constexpr std::size_t OFFSET_CODIGO = TAM_AREA_DADOS;
constexpr std::size_t QUANTIDADE_PARTICOES = (TAM_RAM - OS_RESERVED_MEM) / TAM_PARTICAO;

constexpr std::size_t TAM_BLOCO = 256;
constexpr std::size_t BLOCOS_POR_PARTICAO = TAM_PARTICAO / TAM_BLOCO;
constexpr std::size_t BLOCOS_RESIDENTES = 4;

constexpr std::size_t INICIO_QUADROS = TAM_RAM - BLOCOS_RESIDENTES * TAM_BLOCO;
constexpr std::size_t FIM_QUADROS = TAM_RAM;


static_assert(TAM_RAM == 65536, "A RAM deve possuir 65536 posicoes.");
static_assert(OS_RESERVED_MEM < TAM_RAM, "A area reservada deve caber na RAM.");
static_assert(
    OS_RESERVED_MEM + QUANTIDADE_PARTICOES * TAM_PARTICAO <= INICIO_QUADROS,
    "As particoes e os quadros fisicos nao podem se sobrepor."
);

#endif