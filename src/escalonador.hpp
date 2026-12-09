#ifndef ESCALONADOR_HPP
#define ESCALONADOR_HPP

#include "nucleo.hpp"
#include "processo.hpp"
#include "gerenciador_memoria.hpp"
#include <cstddef>
#include <deque>
#include <memory>
#include <vector>

enum class PoliticaEscalonamento {
    FCFS,
    SJN,
    ROUND_ROBIN,
    PRIORIDADE
};

class Escalonador {
private:
    GerenciadorMemoria gerenciadorMemoria;

    PoliticaEscalonamento politica;
    std::size_t quantum;
    std::size_t relogio;

    std::vector<std::unique_ptr<Nucleo>> nucleos;
    std::vector<std::shared_ptr<Processo>> pendentes;
    std::deque<std::shared_ptr<Processo>> filaProntos;
    std::vector<std::size_t> ciclosQuantum;

    void admitirProcessos();
    void selecionarProcessos();
    std::shared_ptr<Processo> escolherProcesso();
    bool existemProcessosAtivos() const;
    bool existemNucleosOcupados() const;

public:
    Escalonador(
        std::size_t quantidadeNucleos,
        PoliticaEscalonamento politica,
        std::size_t quantum = 1,
        PoliticaSubstituicao politicaMemoria = PoliticaSubstituicao::FIFO
    );

    void adicionarProcesso(std::shared_ptr<Processo> processo);
    void executar();

    std::size_t getRelogio() const;
    void imprimirEstado() const;
    void imprimirMetricasMemoria() const;
};

#endif
