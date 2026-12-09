#include "../src/gerenciador_blocos.hpp"
#include "../src/memory.hpp"
#include <array>
#include <iostream>

int main() {
    GerenciadorBlocos gerenciador(PoliticaSubstituicao::FIFO);

    std::array<uint16_t, TAM_PARTICAO> conteudo1{};
    std::array<uint16_t, TAM_PARTICAO> conteudo2{};

    conteudo1[0] = 111;
    conteudo2[0] = 222;

    gerenciador.registrarProcesso(1, conteudo1);
    gerenciador.registrarProcesso(2, conteudo2);

    std::cout << "===== TESTE DE PAGE-OUT =====\n";

    for (std::size_t i = 0; i < BLOCOS_RESIDENTES; ++i) {
        gerenciador.acessarBloco(1, i);
    }

    gerenciador.escreverPalavra(1, 0, 999);

    int discoInicial = acessosDisco;
    int clockInicial = clockGlobal;

    gerenciador.acessarBloco(1, BLOCOS_RESIDENTES);

    int discoPageOut = acessosDisco - discoInicial;
    int clockPageOut = clockGlobal - clockInicial;

    std::cout << "\nSubstituicao de bloco sujo:\n";
    std::cout << "Acessos ao disco: " << discoPageOut << '\n';
    std::cout << "Clock consumido: " << clockPageOut << '\n';

    bool pageOutAprovado =
        discoPageOut == 2 &&
        clockPageOut == 100;

    std::cout << "\nRecarregando bloco 0:\n";

    gerenciador.acessarBloco(1, 0);
    uint16_t valorRecuperado = gerenciador.lerPalavra(1, 0);

    bool recuperacaoAprovada = valorRecuperado == 999;

    std::cout << "Valor recuperado: " << valorRecuperado << '\n';

    std::cout << "\nPage-out: "
              << (pageOutAprovado ? "APROVADO" : "REPROVADO") << '\n';

    std::cout << "Preservacao dos dados: "
              << (recuperacaoAprovada ? "APROVADO" : "REPROVADO") << '\n';

    bool aprovado = pageOutAprovado && recuperacaoAprovada;

    std::cout << "\n===== RESULTADO GERAL =====\n";
    std::cout << (aprovado ? "TODOS OS TESTES APROVADOS"
                           : "HOUVE FALHA NOS TESTES") << '\n';

    std::cout << "\n===== METRICAS DO GERENCIADOR =====\n";
    std::cout << "Hits: " << gerenciador.getTotalHits() << '\n';
    std::cout << "Misses: " << gerenciador.getTotalMisses() << '\n';
    std::cout << "Page-ins: " << gerenciador.getTotalPageIns() << '\n';
    std::cout << "Page-outs: " << gerenciador.getTotalPageOuts() << '\n';

    return aprovado ? 0 : 1;
}
