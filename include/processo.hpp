#ifndef PROCESSO_HPP
#define PROCESSO_HPP

#include "cpu.hpp"
#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>

enum class EstadoProcesso {
    PRONTO,
    EXECUTANDO,
    BLOQUEADO,
    TERMINADO
};

// BLOCO DE CONTROLE DE PROCESSO
struct PCB {
    int pid;
    EstadoProcesso estado;

    int prioridade;
    std::size_t tempoChegada;
    std::size_t estimativaDuracao;
    std::size_t instrucoesExecutadas;

    std::size_t primeiroInicio;
    std::size_t instanteTermino;
    std::size_t tempoEspera;
    std::size_t inicioEspera;

    std::size_t baseMemoria;
    std::size_t limiteMemoria;

    ContextoCPU contexto;
};

class Processo {
private:
    PCB pcb;
    std::string nome;

    std::vector<uint16_t> instrucoes;
    std::vector<uint16_t> dadosIniciais;

public:
    Processo(
        int pid,
        const std::string& nome,
        const std::vector<uint16_t>& instrucoes,
        const std::vector<uint16_t>& dadosIniciais,
        int prioridade = 0,
        std::size_t tempoChegada = 0
    );

    int getPID() const;
    const std::string& getNome() const;

    EstadoProcesso getEstado() const;
    void setEstado(EstadoProcesso estado);

    int getPrioridade() const;
    void setPrioridade(int prioridade);

    std::size_t getTempoChegada() const;
    std::size_t getEstimativaDuracao() const;
    std::size_t getInstrucoesExecutadas() const;

    void registrarInstrucaoExecutada();

    std::size_t getBaseMemoria() const;
    std::size_t getLimiteMemoria() const;

    void setRegiaoMemoria(
        std::size_t base,
        std::size_t limite
    );

    ContextoCPU getContexto() const;
    void setContexto(const ContextoCPU& contexto);

    const std::vector<uint16_t>& getInstrucoes() const;
    const std::vector<uint16_t>& getDadosIniciais() const;

    std::size_t getPrimeiroInicio() const;
    void setPrimeiroInicio(std::size_t instante);

    std::size_t getInstanteTermino() const;
    void setInstanteTermino(std::size_t instante);

    std::size_t getTempoEspera() const;
    void adicionarTempoEspera(std::size_t tempo);

    std::size_t getInicioEspera() const;
    void setInicioEspera(std::size_t instante);
};

#endif
