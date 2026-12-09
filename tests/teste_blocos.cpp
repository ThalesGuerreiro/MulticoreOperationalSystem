#include "gerenciador_blocos.hpp"
#include <iostream>
#include <utility>

int main() {
    GerenciadorBlocos gerenciador(PoliticaSubstituicao::LRU);

    std::array<uint16_t, TAM_PARTICAO> conteudo{};
    gerenciador.registrarProcesso(1, conteudo);

    for (std::size_t bloco : {0, 1, 2, 3, 0, 4}) {
        auto resultado = gerenciador.acessarBloco(1, bloco);

        std::cout << "Acessou bloco " << bloco;

        if (resultado.houveSubstituicao) {
            std::cout << " | Substituiu bloco "
                      << resultado.blocoSubstituido;
        }

        std::cout << std::endl;
    }

    gerenciador.imprimirEstado();

    return 0;
}