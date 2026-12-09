#ifndef GERENCIADOR_MEMORIA_HPP
#define GERENCIADOR_MEMORIA_HPP

#include "processo.hpp"
#include "gerenciador_blocos.hpp"
#include <array>
#include <memory>

class GerenciadorMemoria {
private:
    std::array<bool, QUANTIDADE_PARTICOES> particoes;
    std::array<std::shared_ptr<Processo>, QUANTIDADE_PARTICOES> processos;
    GerenciadorBlocos gerenciadorBlocos;

public:
    explicit GerenciadorMemoria(
        PoliticaSubstituicao politica = PoliticaSubstituicao::FIFO
    );

    bool carregarProcesso(const std::shared_ptr<Processo>& processo);
    bool liberarProcesso(int pid);

    std::size_t getParticoesLivres() const;
    void imprimirMapaMemoria() const;

    GerenciadorBlocos* getGerenciadorBlocos() const;
};

#endif
