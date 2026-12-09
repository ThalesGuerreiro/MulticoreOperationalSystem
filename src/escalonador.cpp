#include "escalonador.hpp"
#include <algorithm>
#include <iostream>
#include <stdexcept>

Escalonador::Escalonador(std::size_t quantidadeNucleos, PoliticaEscalonamento politica, std::size_t quantum, PoliticaSubstituicao politicaMemoria) 
    : gerenciadorMemoria(politicaMemoria), politica(politica), quantum(quantum), relogio(0) {

    if (quantidadeNucleos == 0) {
        throw std::invalid_argument("Quantidade de nucleos invalida.");
    }

    if (politica == PoliticaEscalonamento::ROUND_ROBIN && quantum == 0) {
        throw std::invalid_argument("Quantum deve ser maior que zero.");
    }

    ciclosQuantum.resize(quantidadeNucleos, 0);

    for (std::size_t i = 0; i < quantidadeNucleos; ++i) {
        auto nucleo = std::make_unique<Nucleo>(static_cast<int>(i));
        nucleo->configurarGerenciadorBlocos(
            gerenciadorMemoria.getGerenciadorBlocos()
        );
        nucleos.push_back(std::move(nucleo));
    }
}

void Escalonador::adicionarProcesso(std::shared_ptr<Processo> processo) {
    if (!processo) {
        throw std::invalid_argument("Processo invalido.");
    }

    pendentes.push_back(processo);
}

void Escalonador::admitirProcessos() {
    auto it = pendentes.begin();

    while (it != pendentes.end()) {
        if ((*it)->getTempoChegada() > relogio) {
            ++it;
            continue;
        }

        if (gerenciadorMemoria.carregarProcesso(*it)) {
            filaProntos.push_back(*it);
            it = pendentes.erase(it);
        } else {
            ++it;
        }
    }
}

std::shared_ptr<Processo> Escalonador::escolherProcesso() {
    if (filaProntos.empty()) {
        return nullptr;
    }

    auto escolhido = filaProntos.begin();

    if (politica == PoliticaEscalonamento::SJN) {
        escolhido = std::min_element(
            filaProntos.begin(),
            filaProntos.end(),
            [](const auto& a, const auto& b) {
                if (a->getEstimativaDuracao() != b->getEstimativaDuracao()) {
                    return a->getEstimativaDuracao() < b->getEstimativaDuracao();
                }
                return a->getTempoChegada() < b->getTempoChegada();
            }
        );
    }

    if (politica == PoliticaEscalonamento::PRIORIDADE) {
        escolhido = std::max_element(
            filaProntos.begin(),
            filaProntos.end(),
            [](const auto& a, const auto& b) {
                if (a->getPrioridade() != b->getPrioridade()) {
                    return a->getPrioridade() < b->getPrioridade();
                }
                return a->getTempoChegada() > b->getTempoChegada();
            }
        );
    }

    auto processo = *escolhido;
    filaProntos.erase(escolhido);

    return processo;
}

void Escalonador::selecionarProcessos() {
    for (std::size_t i = 0; i < nucleos.size(); i++) {
        if (!nucleos[i]->estaOcupado() && !filaProntos.empty()) {
            auto processo = escolherProcesso();

            nucleos[i]->atribuirProcesso(processo);
            ciclosQuantum[i] = 0;

            std::cout << "Nucleo " << i
                      << " recebeu PID " << processo->getPID()
                      << " - " << processo->getNome()
                      << " (estimativa: " << processo->getEstimativaDuracao()
                      << " instrucoes)" << std::endl;
        }
    }
}

bool Escalonador::existemNucleosOcupados() const {
    for (const auto& nucleo : nucleos) {
        if (nucleo->estaOcupado()) {
            return true;
        }
    }

    return false;
}

bool Escalonador::existemProcessosAtivos() const {
    return !pendentes.empty() ||
           !filaProntos.empty() ||
           existemNucleosOcupados();
}

void Escalonador::executar() {
    while (existemProcessosAtivos()) {
        admitirProcessos();
        selecionarProcessos();

        if (!existemNucleosOcupados() && !filaProntos.empty()) {
            continue;
        }

        if (!existemNucleosOcupados() && !pendentes.empty()) {
            std::size_t proximaChegada = pendentes.front()->getTempoChegada();

            for (const auto& processo : pendentes) {
                proximaChegada = std::min(
                    proximaChegada,
                    processo->getTempoChegada()
                );
            }

            relogio = std::max(relogio, proximaChegada);
            continue;
        }

        for (std::size_t i = 0; i < nucleos.size(); i++) {
            if (!nucleos[i]->estaOcupado()) {
                continue;
            }

            auto finalizado = nucleos[i]->executarCiclo();

            if (finalizado) {
                gerenciadorMemoria.liberarProcesso(finalizado->getPID());
            }

            if (politica == PoliticaEscalonamento::ROUND_ROBIN &&
                nucleos[i]->estaOcupado()) {

                ciclosQuantum[i]++;

                if (ciclosQuantum[i] >= quantum) {
                    auto processo = nucleos[i]->liberarProcesso();

                    if (processo) {
                        filaProntos.push_back(processo);
                    }

                    ciclosQuantum[i] = 0;
                }
            }
        }

        relogio++;
    }
}

std::size_t Escalonador::getRelogio() const {
    return relogio;
}

void Escalonador::imprimirEstado() const {
    std::cout << "===== ESTADO DO ESCALONADOR =====" << std::endl;
    std::cout << "Relogio global: " << relogio << std::endl;
    std::cout << "Processos prontos: " << filaProntos.size() << std::endl;
    std::cout << "Processos pendentes: " << pendentes.size() << std::endl;

    for (const auto& nucleo : nucleos) {
        nucleo->imprimirEstado();
    }
}

void Escalonador::imprimirMetricasMemoria() const {
    auto gerenciador = gerenciadorMemoria.getGerenciadorBlocos();

    std::cout << "\n===== METRICAS DE MEMORIA =====\n";
    std::cout << "Cache hits: " << gerenciador->getTotalHits() << '\n';
    std::cout << "Cache misses: " << gerenciador->getTotalMisses() << '\n';
    std::cout << "Page-ins: " << gerenciador->getTotalPageIns() << '\n';
    std::cout << "Page-outs: " << gerenciador->getTotalPageOuts() << '\n';
}