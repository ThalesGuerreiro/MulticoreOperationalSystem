#include "processo.hpp"
#include <stdexcept>

Processo::Processo(
    int pid,
    const std::string& nome,
    const std::vector<uint16_t>& instrucoes,
    const std::vector<uint16_t>& dadosIniciais,
    int prioridade,
    std::size_t tempoChegada
) {
    if (instrucoes.empty()) {
        throw std::invalid_argument(
            "Um processo precisa possuir instrucoes."
        );
    }

    pcb.pid = pid;
    pcb.estado = EstadoProcesso::PRONTO;

    pcb.prioridade = prioridade;
    pcb.tempoChegada = tempoChegada;
    pcb.estimativaDuracao = instrucoes.size();
    pcb.instrucoesExecutadas = 0;
    pcb.primeiroInicio = 0;
    pcb.instanteTermino = 0;
    pcb.tempoEspera = 0;
    pcb.inicioEspera = 0;

    pcb.baseMemoria = 0;
    pcb.limiteMemoria = 0;

    pcb.contexto = ContextoCPU{};

    this->nome = nome;
    this->instrucoes = instrucoes;
    this->dadosIniciais = dadosIniciais;
}

int Processo::getPID() const {
    return pcb.pid;
}

const std::string& Processo::getNome() const {
    return nome;
}

EstadoProcesso Processo::getEstado() const {
    return pcb.estado;
}

void Processo::setEstado(EstadoProcesso estado) {
    pcb.estado = estado;
}

int Processo::getPrioridade() const {
    return pcb.prioridade;
}

void Processo::setPrioridade(int prioridade) {
    pcb.prioridade = prioridade;
}

std::size_t Processo::getTempoChegada() const {
    return pcb.tempoChegada;
}

std::size_t Processo::getEstimativaDuracao() const {
    return pcb.estimativaDuracao;
}

std::size_t Processo::getInstrucoesExecutadas() const {
    return pcb.instrucoesExecutadas;
}

void Processo::registrarInstrucaoExecutada() {
    pcb.instrucoesExecutadas++;
}

std::size_t Processo::getBaseMemoria() const {
    return pcb.baseMemoria;
}

std::size_t Processo::getLimiteMemoria() const {
    return pcb.limiteMemoria;
}

void Processo::setRegiaoMemoria(
    std::size_t base,
    std::size_t limite
) {
    if (limite <= base) {
        throw std::invalid_argument(
            "Regiao de memoria invalida."
        );
    }

    pcb.baseMemoria = base;
    pcb.limiteMemoria = limite;
}

ContextoCPU Processo::getContexto() const {
    return pcb.contexto;
}

void Processo::setContexto(const ContextoCPU& contexto) {
    pcb.contexto = contexto;
}

const std::vector<uint16_t>& Processo::getInstrucoes() const {
    return instrucoes;
}

const std::vector<uint16_t>& Processo::getDadosIniciais() const {
    return dadosIniciais;
}

std::size_t Processo::getPrimeiroInicio() const {
    return pcb.primeiroInicio;
}

void Processo::setPrimeiroInicio(std::size_t instante) {
    pcb.primeiroInicio = instante;
}

std::size_t Processo::getInstanteTermino() const {
    return pcb.instanteTermino;
}

void Processo::setInstanteTermino(std::size_t instante) {
    pcb.instanteTermino = instante;
}

std::size_t Processo::getTempoEspera() const {
    return pcb.tempoEspera;
}

void Processo::adicionarTempoEspera(std::size_t tempo) {
    pcb.tempoEspera += tempo;
}

std::size_t Processo::getInicioEspera() const {
    return pcb.inicioEspera;
}

void Processo::setInicioEspera(std::size_t instante) {
    pcb.inicioEspera = instante;
}