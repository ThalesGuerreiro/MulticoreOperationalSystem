#include "so.hpp"
#include "escalonador.hpp"
#include "processo.hpp"
#include <iostream>
#include <iomanip>
#include <exception>
#include <stdexcept>
#include <filesystem>

void SistemaOperacional::carregarJob(const std::vector<uint16_t>& jobInstrucoes,
                                     const std::vector<uint16_t>& dadosIniciais) {
    const std::size_t baseMemoria = OS_RESERVED_MEM;

    if (dadosIniciais.size() < 2) {
    throw std::runtime_error("Job invalido: dados iniciais insuficientes!");
    }

    if (jobInstrucoes.empty()) {
        throw std::runtime_error("Job invalido: programa sem instrucoes!");
    }

    if (jobInstrucoes.size() > TAM_RAM - baseMemoria) {
        throw std::runtime_error("Job invalido: programa excede a RAM disponivel!");
    }

    // Carrega as instruções do job na RAM (a partir do endereço base)
    for (size_t i = 0; i < jobInstrucoes.size(); i++) {
        RAM[baseMemoria + i] = jobInstrucoes[i];
    }

    // Simula a carga de variáveis nas posições 10, 11 e 12 (relativas ao Job)
    // A = dadosIniciais[0], B = dadosIniciais[1], C = 0 (inicialmente)
    RAM[baseMemoria + 10] = dadosIniciais[0];
    RAM[baseMemoria + 11] = dadosIniciais[1];
    RAM[baseMemoria + 12] = 0;   // Variável C (inicializada com 0)

    cpu.setPC(static_cast<uint16_t>(baseMemoria));
}

void SistemaOperacional::executarJob(int idJob,
                                     const std::string& nomeJob,
                                     const std::vector<uint16_t>& inst,
                                     const std::vector<uint16_t>& dados) {
    std::cout << "\n===================================================" << std::endl;
    std::cout << "[SIMULADOR RISC 16-BITS] - EXECUCAO EM LOTE" << std::endl;
    std::cout << "===================================================" << std::endl;
    std::cout << "Carregando Job " << idJob << ": " << nomeJob << "..." << std::endl;

    // Limpa estatísticas e contexto da CPU
    clockGlobal     = 0;
    instExecutadas  = 0;
    acessosMemoria  = 0;
    acessosDisco    = 0;
    cpu.reset();

    // Loader: copia o job para a RAM
    carregarJob(inst, dados);

    // Laço de execução bare-metal (sequencial)
    try {
        while (!cpu.isHalted()) {
            cpu.step();
        }
        std::cout << "Execucao finalizada (HALT encontrado)." << std::endl;
    } catch (const std::exception& e) {
        std::cout << "\n[ERRO CRITICO] " << e.what() << std::endl;
        std::cout << "O Job " << idJob << " foi abortado pelo Sistema Operacional." << std::endl;
    }

    // Exibe o estado final da CPU
    cpu.imprimirEstado();

    // Exibe as estatísticas do job
    std::cout << "--- ESTATISTICAS DO JOB ---" << std::endl;
    std::cout << "Instrucoes Executadas: " << instExecutadas << std::endl;
    std::cout << "Acessos a Memoria (RAM): " << acessosMemoria << std::endl;
    std::cout << "Acessos ao Disco (I/O): " << acessosDisco << std::endl;
    std::cout << "CLOCK TOTAL DESTE JOB: " << clockGlobal << " ciclos" << std::endl;
    std::cout << "===================================================\n" << std::endl;
}

void SistemaOperacional::executarMulticore(
    const std::vector<std::shared_ptr<Processo>>& processos,
    std::size_t quantidadeNucleos,
    PoliticaEscalonamento politica,
    std::size_t quantum,
    PoliticaSubstituicao politicaMemoria) {

    std::cout << "\n===================================================" << std::endl;
    std::cout << "[SIMULADOR RISC 16-BITS] - EXECUCAO MULTICORE" << std::endl;
    std::cout << "===================================================" << std::endl;

    clockGlobal = 0;
    instExecutadas = 0;
    acessosMemoria = 0;
    acessosDisco = 0;

    Escalonador escalonador(
        quantidadeNucleos,
        politica,
        quantum,
        politicaMemoria
    );

    for (const auto& processo : processos) {
        escalonador.adicionarProcesso(processo);
    }

    escalonador.executar();

    std::cout << "\n--- RESULTADOS DOS PROCESSOS ---" << std::endl;

    for (const auto& processo : processos) {
        std::cout << "PID: " << processo->getPID()
                << " | Nome: " << processo->getNome()
                << " | Instrucoes: " << processo->getInstrucoesExecutadas()
                << " | Resultado (R2): "
                << processo->getContexto().R[2]
                << " | Estado: ";

        if (processo->getEstado() == EstadoProcesso::TERMINADO) {
            std::cout << "TERMINADO";
        } else {
            std::cout << "NAO TERMINADO";
        }

        std::cout << std::endl;
    }

    escalonador.imprimirEstado();
    escalonador.imprimirMetricasMemoria();
    escalonador.imprimirMetricasDesempenho();

    std::filesystem::create_directories("logs");

    std::string nomeArquivo = quantidadeNucleos == 1
        ? "logs/experimento_1_nucleo.txt"
        : "logs/experimento_2_nucleos.txt";

    escalonador.salvarMetricasDesempenho(nomeArquivo);

    std::cout << "Metricas salvas em: " << nomeArquivo << '\n';

    std::cout << "\n--- ESTATISTICAS MULTICORE ---" << std::endl;
    std::cout << "Instrucoes Executadas: " << instExecutadas << std::endl;
    std::cout << "Acessos a Memoria (RAM): " << acessosMemoria << std::endl;
    std::cout << "Acessos ao Disco (I/O): " << acessosDisco << std::endl;
    std::cout << "Ciclos do escalonador: " << escalonador.getRelogio() << std::endl;
    std::cout << "Custo acumulado de memoria e I/O: " << clockGlobal << " ciclos" << std::endl;
    std::cout << "===================================================\n" << std::endl;
}