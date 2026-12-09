#include "gerenciador_blocos.hpp"
#include "memory.hpp"
#include <algorithm>
#include <iostream>
#include <stdexcept>

GerenciadorBlocos::GerenciadorBlocos(PoliticaSubstituicao politica)
    : politica(politica), contadorAcessos(0) {
    for (auto& quadro : quadros) {
        quadro = QuadroFisico{};
    }
}

bool GerenciadorBlocos::registrarProcesso(
    int pid,
    const std::array<uint16_t, TAM_PARTICAO>& conteudo
) {
    if (pid < 0 || processos.find(pid) != processos.end()) {
        return false;
    }

    MemoriaProcesso memoria;

    for (std::size_t i = 0; i < BLOCOS_POR_PARTICAO; ++i) {
        std::copy(
            conteudo.begin() + i * TAM_BLOCO,
            conteudo.begin() + (i + 1) * TAM_BLOCO,
            memoria.disco[i].begin()
        );
    }

    processos.emplace(pid, std::move(memoria));

    return true;
}

bool GerenciadorBlocos::removerProcesso(int pid) {
    auto it = processos.find(pid);

    if (it == processos.end()) {
        return false;
    }

    for (std::size_t i = 0; i < BLOCOS_RESIDENTES; ++i) {
        if (quadros[i].pid != pid) {
            continue;
        }

        if (quadros[i].numeroBloco < 0 ||
            static_cast<std::size_t>(quadros[i].numeroBloco) >= BLOCOS_POR_PARTICAO) {
            throw std::logic_error("Metadados do quadro invalidos ao remover processo.");
        }

        auto& bloco = it->second.blocos[quadros[i].numeroBloco];

        if (!bloco.residente || bloco.quadro != static_cast<int>(i)) {
            throw std::logic_error("Inconsistencia entre quadro e bloco ao remover processo.");
        }

        std::size_t endereco = INICIO_QUADROS + i * TAM_BLOCO;

        std::fill(
            RAM + endereco,
            RAM + endereco + TAM_BLOCO,
            0
        );

        bloco.residente = false;
        bloco.quadro = -1;
        bloco.sujo = false;

        quadros[i] = QuadroFisico{};
    }

    processos.erase(it);

    return true;
}

ResultadoAcessoBloco GerenciadorBlocos::acessarBloco(
    int pid,
    std::size_t numeroBloco,
    bool escrita
) {
    auto processo = processos.find(pid);

    if (processo == processos.end()) {
        throw std::runtime_error("Processo nao registrado.");
    }

    if (numeroBloco >= BLOCOS_POR_PARTICAO) {
        throw std::out_of_range("Numero de bloco invalido.");
    }

    ++contadorAcessos;

    auto& bloco = processo->second.blocos[numeroBloco];

    if (bloco.residente) {
        if (bloco.quadro < 0 ||
            static_cast<std::size_t>(bloco.quadro) >= BLOCOS_RESIDENTES) {
            throw std::logic_error("Quadro associado ao bloco invalido.");
        }

        std::size_t quadro = static_cast<std::size_t>(bloco.quadro);
        const auto& quadroAtual = quadros[quadro];

        if (quadroAtual.pid != pid ||
            quadroAtual.numeroBloco != static_cast<int>(numeroBloco)) {
            throw std::logic_error("Inconsistencia entre bloco e quadro.");
        }

        quadros[quadro].ultimoAcesso = contadorAcessos;
        bloco.ultimoAcesso = contadorAcessos;

        if (escrita) {
            bloco.sujo = true;
        }

        ++totalHits;

        return {true, false, numeroBloco, 0, quadro};
    }

    ++totalMisses;

    std::size_t quadroLivre = BLOCOS_RESIDENTES;

    for (std::size_t i = 0; i < BLOCOS_RESIDENTES; ++i) {
        if (quadros[i].pid == -1) {
            quadroLivre = i;
            break;
        }
    }

    bool houveSubstituicao = false;
    std::size_t blocoSubstituido = 0;
    int pidSubstituido = -1;

    if (quadroLivre == BLOCOS_RESIDENTES) {
        houveSubstituicao = true;
        quadroLivre = 0;

        for (std::size_t i = 1; i < BLOCOS_RESIDENTES; ++i) {
            std::uint64_t atual = politica == PoliticaSubstituicao::FIFO
                ? quadros[i].carregamento
                : quadros[i].ultimoAcesso;

            std::uint64_t escolhido = politica == PoliticaSubstituicao::FIFO
                ? quadros[quadroLivre].carregamento
                : quadros[quadroLivre].ultimoAcesso;

            if (atual < escolhido) {
                quadroLivre = i;
            }
        }

        auto& vitima = quadros[quadroLivre];

        if (vitima.pid < 0 ||
            vitima.numeroBloco < 0 ||
            static_cast<std::size_t>(vitima.numeroBloco) >= BLOCOS_POR_PARTICAO) {
            throw std::logic_error("Metadados do quadro vitima invalidos.");
        }

        pidSubstituido = vitima.pid;
        blocoSubstituido = static_cast<std::size_t>(vitima.numeroBloco);

        auto processoVitima = processos.find(pidSubstituido);

        if (processoVitima == processos.end()) {
            throw std::logic_error("Processo da vitima nao encontrado.");
        }

        auto& blocoAntigo =
            processoVitima->second.blocos[blocoSubstituido];

        if (!blocoAntigo.residente ||
            blocoAntigo.quadro != static_cast<int>(quadroLivre)) {
            throw std::logic_error("Inconsistencia entre vitima e bloco.");
        }

        if (blocoAntigo.sujo) {
            std::size_t enderecoQuadro =
                INICIO_QUADROS + quadroLivre * TAM_BLOCO;

            std::copy(
                RAM + enderecoQuadro,
                RAM + enderecoQuadro + TAM_BLOCO,
                processoVitima->second.disco[blocoSubstituido].begin()
            );

            RegistrarAcessoDisco();
            ++totalPageOuts;
            blocoAntigo.sujo = false;
        }

        blocoAntigo.residente = false;
        blocoAntigo.quadro = -1;
    }

    auto& quadro = quadros[quadroLivre];

    quadro.pid = pid;
    quadro.numeroBloco = static_cast<int>(numeroBloco);
    quadro.carregamento = contadorAcessos;
    quadro.ultimoAcesso = contadorAcessos;

    bloco.residente = true;
    bloco.quadro = static_cast<int>(quadroLivre);
    bloco.carregamento = contadorAcessos;
    bloco.ultimoAcesso = contadorAcessos;
    bloco.sujo = escrita;

    std::size_t enderecoQuadro = INICIO_QUADROS + quadroLivre * TAM_BLOCO;

    std::copy(
        processo->second.disco[numeroBloco].begin(),
        processo->second.disco[numeroBloco].end(),
        RAM + enderecoQuadro
    );

    RegistrarAcessoDisco();
    ++totalPageIns;

    return {
        false,
        houveSubstituicao,
        numeroBloco,
        blocoSubstituido,
        quadroLivre,
        pidSubstituido
    };
}

void GerenciadorBlocos::setPolitica(PoliticaSubstituicao novaPolitica) {
    politica = novaPolitica;
}

PoliticaSubstituicao GerenciadorBlocos::getPolitica() const {
    return politica;
}

void GerenciadorBlocos::imprimirEstado() const {
    std::cout << "===== QUADROS FISICOS =====" << std::endl;

    for (std::size_t i = 0; i < BLOCOS_RESIDENTES; i++) {
        const auto& quadro = quadros[i];

        std::cout << "Quadro " << i << ": ";

        if (quadro.pid == -1) {
            std::cout << "Livre";
        } else {
            std::cout << "PID " << quadro.pid
                      << " | Bloco " << quadro.numeroBloco;
        }

        std::cout << std::endl;
    }
}

uint16_t GerenciadorBlocos::lerPalavra(
    int pid,
    std::size_t enderecoLogico
) {
    if (enderecoLogico >= TAM_PARTICAO) {
        throw std::out_of_range("Endereco logico invalido.");
    }

    std::size_t numeroBloco = enderecoLogico / TAM_BLOCO;
    std::size_t deslocamento = enderecoLogico % TAM_BLOCO;

    ResultadoAcessoBloco resultado =
        acessarBloco(pid, numeroBloco);

    std::size_t enderecoFisico =
        INICIO_QUADROS + resultado.quadro * TAM_BLOCO + deslocamento;

    return LerMemoria(enderecoFisico);
}

void GerenciadorBlocos::escreverPalavra(
    int pid,
    std::size_t enderecoLogico,
    uint16_t dado
) {
    if (enderecoLogico >= TAM_PARTICAO) {
        throw std::out_of_range("Endereco logico invalido.");
    }

    std::size_t numeroBloco = enderecoLogico / TAM_BLOCO;
    std::size_t deslocamento = enderecoLogico % TAM_BLOCO;

    ResultadoAcessoBloco resultado =
        acessarBloco(pid, numeroBloco, true);

    std::size_t enderecoFisico =
        INICIO_QUADROS + resultado.quadro * TAM_BLOCO + deslocamento;

    EscreverMemoria(enderecoFisico, dado);
}

std::uint64_t GerenciadorBlocos::getTotalHits() const {
    return totalHits;
}

std::uint64_t GerenciadorBlocos::getTotalMisses() const {
    return totalMisses;
}

std::uint64_t GerenciadorBlocos::getTotalPageIns() const {
    return totalPageIns;
}

std::uint64_t GerenciadorBlocos::getTotalPageOuts() const {
    return totalPageOuts;
}