#include "nucleo.hpp"
#include <iostream>
#include <stdexcept>

Nucleo::Nucleo(int id)
    : id(id), ocupado(false) {
}

int Nucleo::getID() const {
    return id;
}

bool Nucleo::estaOcupado() const {
    return ocupado;
}

bool Nucleo::temProcesso() const {
    return processoAtual != nullptr;
}

std::shared_ptr<Processo> Nucleo::getProcessoAtual() const {
    return processoAtual;
}

void Nucleo::atribuirProcesso(std::shared_ptr<Processo> processo) {
    if (!processo) {
        throw std::invalid_argument("Processo invalido.");
    }

    if (ocupado) {
        throw std::runtime_error("Nucleo ja esta ocupado.");
    }

    processoAtual = processo;

    cpu.configurarRegiaoMemoria(
        processoAtual->getPID(),
        processoAtual->getBaseMemoria(),
        processoAtual->getLimiteMemoria()
    );

    cpu.restaurarContexto(processo->getContexto());

    processoAtual->setEstado(EstadoProcesso::EXECUTANDO);
    ocupado = true;
}

std::shared_ptr<Processo> Nucleo::executarCiclo() {
    if (!processoAtual) {
        return nullptr;
    }

    if (cpu.isHalted()) {
        processoAtual->setContexto(cpu.salvarContexto());
        processoAtual->setEstado(EstadoProcesso::TERMINADO);
        ocupado = false;

        auto finalizado = processoAtual;
        processoAtual.reset();
        cpu.reset();

        return finalizado;
    }

    cpu.step();

    processoAtual->setContexto(cpu.salvarContexto());
    processoAtual->registrarInstrucaoExecutada();

    if (cpu.isHalted()) {
        processoAtual->setEstado(EstadoProcesso::TERMINADO);
        ocupado = false;

        auto finalizado = processoAtual;
        processoAtual.reset();
        cpu.reset();

        return finalizado;
    }

    return nullptr;
}

std::shared_ptr<Processo> Nucleo::liberarProcesso() {
    if (!processoAtual) {
        return nullptr;
    }

    processoAtual->setContexto(cpu.salvarContexto());

    if (processoAtual->getEstado() == EstadoProcesso::EXECUTANDO) {
        processoAtual->setEstado(EstadoProcesso::PRONTO);
    }

    std::shared_ptr<Processo> processoLiberado = processoAtual;

    processoAtual.reset();
    ocupado = false;
    cpu.reset();

    return processoLiberado;
}

void Nucleo::imprimirEstado() const {
    std::cout << "Nucleo " << id << ": ";

    if (!ocupado || processoAtual == nullptr) {
        std::cout << "Livre" << std::endl;
        return;
    }

    std::cout << "Executando PID " << processoAtual->getPID()
              << " - " << processoAtual->getNome() << std::endl;

    cpu.imprimirEstado();
}

void Nucleo::configurarGerenciadorBlocos(GerenciadorBlocos* gerenciador) {
    gerenciadorBlocos = gerenciador;
    cpu.configurarGerenciadorBlocos(gerenciador);
}