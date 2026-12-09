#ifndef NUCLEO_HPP
#define NUCLEO_HPP

#include "cpu.hpp"
#include "processo.hpp"
#include "gerenciador_blocos.hpp"
#include <memory>

class Nucleo {
private:
    int id;
    CPU cpu;
    std::shared_ptr<Processo> processoAtual;
    bool ocupado;
    GerenciadorBlocos* gerenciadorBlocos = nullptr;

public:
    explicit Nucleo(int id);

    int getID() const;
    bool estaOcupado() const;
    bool temProcesso() const;

    std::shared_ptr<Processo> getProcessoAtual() const;

    void atribuirProcesso(std::shared_ptr<Processo> processo);
    std::shared_ptr<Processo> executarCiclo();
    std::shared_ptr<Processo> liberarProcesso();

    void imprimirEstado() const;

    void configurarGerenciadorBlocos(GerenciadorBlocos* gerenciador);
};

#endif
