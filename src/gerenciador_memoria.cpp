#include "gerenciador_memoria.hpp"
#include "memory.hpp"
#include <algorithm>
#include <iostream>
#include <stdexcept>

GerenciadorMemoria::GerenciadorMemoria(PoliticaSubstituicao politica)
    : gerenciadorBlocos(politica) {
    particoes.fill(false);
    processos.fill(nullptr);
}

bool GerenciadorMemoria::carregarProcesso(
    const std::shared_ptr<Processo>& processo
) {
    if (!processo) {
        throw std::invalid_argument("Processo invalido.");
    }

    if (processo->getEstado() == EstadoProcesso::TERMINADO) {
        throw std::runtime_error("Processo ja terminado.");
    }

    if (processo->getInstrucoes().size() > TAM_PARTICAO - TAM_AREA_DADOS) {
        throw std::runtime_error("Programa excede o espaco de codigo.");
    }

    if (processo->getDadosIniciais().size() > TAM_AREA_DADOS - 10) {
        throw std::runtime_error("Dados excedem o espaco reservado.");
    }

    for (const auto& residente : processos) {
        if (residente && residente->getPID() == processo->getPID()) {
            throw std::runtime_error("PID ja possui particao alocada.");
        }
    }

    for (std::size_t i = 0; i < QUANTIDADE_PARTICOES; i++) {
        if (particoes[i]) {
            continue;
        }

        std::size_t base = OS_RESERVED_MEM + i * TAM_PARTICAO;
        std::size_t limite = base + TAM_PARTICAO;

        std::array<uint16_t, TAM_PARTICAO> conteudo{};

        const auto& dados = processo->getDadosIniciais();
        const auto& instrucoes = processo->getInstrucoes();

        for (std::size_t j = 0; j < dados.size(); j++) {
            conteudo[10 + j] = dados[j];
        }

        for (std::size_t j = 0; j < instrucoes.size(); j++) {
            conteudo[OFFSET_CODIGO + j] = instrucoes[j];
        }

        if (!gerenciadorBlocos.registrarProcesso(
            processo->getPID(),
            conteudo
        )) {
            return false;
        }

        processo->setRegiaoMemoria(base, limite);

        ContextoCPU contexto = processo->getContexto();
        contexto.PC = static_cast<uint16_t>(base + OFFSET_CODIGO);
        contexto.IR = 0;
        contexto.haltStatus = false;
        processo->setContexto(contexto);

        particoes[i] = true;
        processos[i] = processo;

        return true;
    }

    return false;
}

bool GerenciadorMemoria::liberarProcesso(int pid) {
    for (std::size_t i = 0; i < QUANTIDADE_PARTICOES; i++) {
        if (!particoes[i] || !processos[i]) {
            continue;
        }

        if (processos[i]->getPID() != pid) {
            continue;
        }

        if (!gerenciadorBlocos.removerProcesso(pid)) {
            throw std::runtime_error(
                "Falha ao remover processo do gerenciador de blocos."
            );
        }

        std::size_t base = OS_RESERVED_MEM + i * TAM_PARTICAO;
        std::size_t limite = base + TAM_PARTICAO;

        std::fill(RAM + base, RAM + limite, 0);

        particoes[i] = false;
        processos[i].reset();

        return true;
    }

    return false;
}

std::size_t GerenciadorMemoria::getParticoesLivres() const {
    return std::count(particoes.begin(), particoes.end(), false);
}

void GerenciadorMemoria::imprimirMapaMemoria() const {
    std::cout << "===== MAPA DE MEMORIA =====" << std::endl;
    std::cout << "Area reservada do SO: 0 - "
              << OS_RESERVED_MEM - 1 << std::endl;

    for (std::size_t i = 0; i < QUANTIDADE_PARTICOES; i++) {
        std::size_t base = OS_RESERVED_MEM + i * TAM_PARTICAO;
        std::size_t limite = base + TAM_PARTICAO - 1;

        std::cout << "Particao " << i
                  << " [" << base << " - " << limite << "]: ";

        if (processos[i]) {
            std::cout << "PID " << processos[i]->getPID()
                      << " - " << processos[i]->getNome();
        } else {
            std::cout << "Livre";
        }

        std::cout << std::endl;
    }

    std::cout << "Particoes livres: "
              << getParticoesLivres() << std::endl;
}

GerenciadorBlocos* GerenciadorMemoria::getGerenciadorBlocos() const{
    return const_cast<GerenciadorBlocos*>(&gerenciadorBlocos);
}