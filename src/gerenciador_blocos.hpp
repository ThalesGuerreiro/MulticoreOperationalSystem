#ifndef GERENCIADOR_BLOCOS_HPP
#define GERENCIADOR_BLOCOS_HPP

#include "defines.hpp"
#include <array>
#include <cstdint>
#include <unordered_map>

enum class PoliticaSubstituicao {
    FIFO,
    LRU
};

struct BlocoMemoria {
    bool residente = false;
    int quadro = -1;
    bool sujo = false;
    std::uint64_t carregamento = 0;
    std::uint64_t ultimoAcesso = 0;
};

struct ResultadoAcessoBloco {
    bool hit = false;
    bool houveSubstituicao = false;
    std::size_t blocoSolicitado = 0;
    std::size_t blocoSubstituido = 0;
    std::size_t quadro = 0;
    int pidSubstituido = -1;
};

class GerenciadorBlocos {
private:
    struct MemoriaProcesso {
        std::array<BlocoMemoria, BLOCOS_POR_PARTICAO> blocos;
        std::array<std::array<uint16_t, TAM_BLOCO>, BLOCOS_POR_PARTICAO> disco;
    };

    struct QuadroFisico {
        int pid = -1;
        int numeroBloco = -1;
        std::uint64_t carregamento = 0;
        std::uint64_t ultimoAcesso = 0;
    };

    PoliticaSubstituicao politica;
    std::unordered_map<int, MemoriaProcesso> processos;
    std::uint64_t contadorAcessos;
    std::array<QuadroFisico, BLOCOS_RESIDENTES> quadros;

    std::uint64_t totalHits = 0;
    std::uint64_t totalMisses = 0;
    std::uint64_t totalPageIns = 0;
    std::uint64_t totalPageOuts = 0;

public:
    explicit GerenciadorBlocos(PoliticaSubstituicao politica = PoliticaSubstituicao::FIFO);

    bool registrarProcesso(int pid, const std::array<uint16_t, TAM_PARTICAO>& conteudo);

    bool removerProcesso(int pid);

    ResultadoAcessoBloco acessarBloco(int pid, std::size_t numeroBloco, bool escrita = false);

    void setPolitica(PoliticaSubstituicao novaPolitica);

    PoliticaSubstituicao getPolitica() const;

    void imprimirEstado() const;

    uint16_t lerPalavra(int pid, std::size_t enderecoLogico);

    void escreverPalavra(int pid, std::size_t enderecoLogico, uint16_t dado);

    std::uint64_t getTotalHits() const;
    std::uint64_t getTotalMisses() const;
    std::uint64_t getTotalPageIns() const;
    std::uint64_t getTotalPageOuts() const;
};

#endif