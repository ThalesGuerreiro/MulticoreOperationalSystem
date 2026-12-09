#include "escalonador.hpp"
#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <fstream>

Escalonador::Escalonador(std::size_t quantidadeNucleos, PoliticaEscalonamento politica, std::size_t quantum, PoliticaSubstituicao politicaMemoria) 
    : gerenciadorMemoria(politicaMemoria), politica(politica), quantum(quantum), relogio(0) {

    if (quantidadeNucleos == 0) {
        throw std::invalid_argument("Quantidade de nucleos invalida.");
    }

    if (politica == PoliticaEscalonamento::ROUND_ROBIN && quantum == 0) {
        throw std::invalid_argument("Quantum deve ser maior que zero.");
    }

    ciclosQuantum.resize(quantidadeNucleos, 0);
    ciclosOcupados.resize(quantidadeNucleos, 0);
    ciclosOciosos.resize(quantidadeNucleos, 0);
    instrucoesPorNucleo.resize(quantidadeNucleos, 0);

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
            (*it)->setInicioEspera(relogio);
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

            processo->adicionarTempoEspera(relogio - processo->getInicioEspera());

            if (processo->getInstrucoesExecutadas() == 0) {
                processo->setPrimeiroInicio(relogio);
            }

            nucleos[i]->atribuirProcesso(processo);
            ciclosQuantum[i] = 0;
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

            std::size_t intervalo = proximaChegada > relogio
                ? proximaChegada - relogio
                : 0;

            for (auto& ciclos : ciclosOciosos) {
                ciclos += intervalo;
            }

            relogio = std::max(relogio, proximaChegada);
            continue;
        }

        for (std::size_t i = 0; i < nucleos.size(); i++) {
            if (!nucleos[i]->estaOcupado()) {
                ciclosOciosos[i]++;
                continue;
            }

            ciclosOcupados[i]++;

            auto finalizado = nucleos[i]->executarCiclo();
            instrucoesPorNucleo[i]++;

            if (finalizado) {
                finalizado->setInstanteTermino(relogio + 1);
                processosConcluidos.push_back(finalizado);
                gerenciadorMemoria.liberarProcesso(finalizado->getPID());
            }

            if (politica == PoliticaEscalonamento::ROUND_ROBIN &&
                nucleos[i]->estaOcupado()) {

                ciclosQuantum[i]++;

                if (ciclosQuantum[i] >= quantum) {
                    auto processo = nucleos[i]->liberarProcesso();

                    if (processo) {
                        processo->setInicioEspera(relogio + 1);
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

void Escalonador::imprimirMetricasDesempenho() const {
    std::cout << "\n===== METRICAS DE DESEMPENHO =====\n";

    std::size_t totalEspera = 0;
    std::size_t totalRetorno = 0;
    std::size_t quantidadeConcluidos = 0;
    std::size_t totalInstrucoes = 0;

    for (const auto& processo : processosConcluidos) {
        std::size_t retorno =
            processo->getInstanteTermino() -
            processo->getTempoChegada();

        totalEspera += processo->getTempoEspera();
        totalRetorno += retorno;
        quantidadeConcluidos++;
    }

    for (std::size_t quantidade : instrucoesPorNucleo) {
        totalInstrucoes += quantidade;
    }

    if (quantidadeConcluidos > 0) {
        std::cout << "Tempo medio de espera: "
                  << static_cast<double>(totalEspera) / quantidadeConcluidos
                  << '\n';

        std::cout << "Tempo medio de retorno: "
                  << static_cast<double>(totalRetorno) / quantidadeConcluidos
                  << '\n';
    }

    std::size_t totalCiclos = 0;
    std::size_t ciclosOcupadosTotal = 0;

    for (std::size_t i = 0; i < nucleos.size(); ++i) {
        std::size_t total = ciclosOcupados[i] + ciclosOciosos[i];

        double utilizacao = total > 0
            ? 100.0 * ciclosOcupados[i] / total
            : 0.0;

        double eficiencia = totalInstrucoes > 0
            ? 100.0 * instrucoesPorNucleo[i] / totalInstrucoes
            : 0.0;

        totalCiclos += total;
        ciclosOcupadosTotal += ciclosOcupados[i];

        std::cout << "Nucleo " << i
                  << " - Ocupados: " << ciclosOcupados[i]
                  << " | Ociosos: " << ciclosOciosos[i]
                  << " | Utilizacao: " << utilizacao << "%"
                  << " | Eficiencia: " << eficiencia << "%\n";
    }

    double utilizacaoMedia = nucleos.empty()
        ? 0.0
        : 100.0 * ciclosOcupadosTotal / totalCiclos;

    double throughput = relogio > 0
        ? static_cast<double>(quantidadeConcluidos) / relogio
        : 0.0;

    std::cout << "Utilizacao media da CPU: "
              << utilizacaoMedia << "%\n";

    std::cout << "Throughput global: "
              << throughput << " processos/ciclo\n";
}

void Escalonador::salvarMetricasDesempenho(const std::string& caminho) const {
    std::ofstream arquivo(caminho);

    if (!arquivo.is_open()) {
        throw std::runtime_error("Nao foi possivel criar o arquivo de metricas.");
    }

    std::size_t totalEspera = 0;
    std::size_t totalRetorno = 0;
    std::size_t quantidadeConcluidos = processosConcluidos.size();
    std::size_t totalInstrucoes = 0;

    for (const auto& processo : processosConcluidos) {
        totalEspera += processo->getTempoEspera();
        totalRetorno += processo->getInstanteTermino()
                      - processo->getTempoChegada();
    }

    for (std::size_t quantidade : instrucoesPorNucleo) {
        totalInstrucoes += quantidade;
    }

    arquivo << "===== METRICAS DE DESEMPENHO =====\n";

    if (quantidadeConcluidos > 0) {
        arquivo << "Tempo medio de espera: "
                << static_cast<double>(totalEspera) / quantidadeConcluidos << '\n';

        arquivo << "Tempo medio de retorno: "
                << static_cast<double>(totalRetorno) / quantidadeConcluidos << '\n';
    }

    std::size_t ciclosOcupadosTotal = 0;
    std::size_t ciclosTotais = 0;

    for (std::size_t i = 0; i < nucleos.size(); ++i) {
        std::size_t total = ciclosOcupados[i] + ciclosOciosos[i];

        double utilizacao = total > 0
            ? 100.0 * ciclosOcupados[i] / total
            : 0.0;

        double eficiencia = totalInstrucoes > 0
            ? 100.0 * instrucoesPorNucleo[i] / totalInstrucoes
            : 0.0;

        ciclosOcupadosTotal += ciclosOcupados[i];
        ciclosTotais += total;

        arquivo << "Nucleo " << i
                << " - Ocupados: " << ciclosOcupados[i]
                << " | Ociosos: " << ciclosOciosos[i]
                << " | Utilizacao: " << utilizacao << "%"
                << " | Eficiencia: " << eficiencia << "%\n";
    }

    double utilizacaoMedia = ciclosTotais > 0
        ? 100.0 * ciclosOcupadosTotal / ciclosTotais
        : 0.0;

    double throughput = relogio > 0
        ? static_cast<double>(quantidadeConcluidos) / relogio
        : 0.0;

    arquivo << "Utilizacao media da CPU: " << utilizacaoMedia << "%\n";
    arquivo << "Throughput global: " << throughput << " processos/ciclo\n";
    arquivo << "Ciclos do escalonador: " << relogio << '\n';
    arquivo << "Processos concluidos: " << quantidadeConcluidos << '\n';
}