# Simulador RISC 16-bits com Processamento Multicore

Projeto individual desenvolvido para a disciplina de Sistemas Operacionais. Consiste em um simulador de arquitetura RISC de 16 bits, expandido para oferecer execução multicore, gerenciamento de processos, escalonamento e gerenciamento de memória com paginação.

## Funcionalidades

- **Arquitetura RISC 16-bits:** conjunto de instruções com operações aritméticas, lógicas, transferência de dados e controle de fluxo.
- **Processamento multicore:** execução de processos em múltiplos núcleos, cada um com sua própria CPU e contexto de execução.
- **Gerenciamento de processos:** controle de estados, identificação por PID e salvamento/restauração de contexto.
- **Escalonamento:** implementação das políticas FCFS, SJN, Round Robin e Prioridade.
- **Gerenciamento de memória:** divisão da memória em partições destinadas aos processos.
- **Paginação sob demanda:** divisão dos processos em blocos, com quatro quadros físicos compartilhados entre os processos.
- **Substituição de blocos:** implementação das políticas FIFO e LRU.
- **Write-back:** gravação de blocos modificados no armazenamento de apoio antes da substituição.
- **Métricas de memória:** contabilização de hits, misses, page-ins, page-outs, acessos à RAM e custos simulados de I/O.
- **Métricas de desempenho:** cálculo de tempo médio de espera, tempo médio de retorno, utilização média da CPU, eficiência por núcleo e throughput global.
- **Registro de resultados:** geração automática de arquivos de log com as métricas de desempenho dos experimentos.

## Arquitetura

O simulador utiliza uma RAM de 65.536 palavras de 16 bits, com uma área inicial de 512 posições reservada ao Sistema Operacional.

A memória destinada aos processos é organizada em partições de 4.096 palavras. Cada partição é dividida em 16 blocos de 256 palavras.

O gerenciamento de blocos utiliza quatro quadros físicos compartilhados entre os processos. Quando um bloco solicitado não está residente, o gerenciador seleciona um quadro livre ou substitui um bloco conforme a política configurada.

O conteúdo dos processos é mantido em um armazenamento de apoio simulado em memória. Os blocos são carregados para os quadros físicos conforme a necessidade de acesso.

Cada núcleo possui uma CPU independente. Os núcleos compartilham o mesmo gerenciador de blocos e, consequentemente, os quadros físicos.

## Conjunto de Instruções

| Instrução | Opcode | Descrição |
|---|---|---|
| LOAD | `0x1` | Carrega um dado da memória para um registrador |
| ADD | `0x2` | Soma valores de registradores |
| STORE | `0x3` | Armazena um registrador na memória |
| SUB | `0x4` | Subtrai valores de registradores |
| AND | `0x5` | Operação lógica AND |
| OR | `0x6` | Operação lógica OR |
| BEQ | `0x7` | Desvio condicional |
| JUMP | `0x8` | Desvio incondicional |
| HALT | `0xF` | Finaliza a execução do processo |

## Estrutura do Projeto

```text
.
├── include/
│   ├── cpu.hpp
│   ├── defines.hpp
│   ├── escalonador.hpp
│   ├── gerenciador_blocos.hpp
│   ├── gerenciador_memoria.hpp
│   ├── memory.hpp
│   ├── nucleo.hpp
│   ├── processo.hpp
│   └── so.hpp
├── src/
│   ├── cpu.cpp
│   ├── escalonador.cpp
│   ├── gerenciador_blocos.cpp
│   ├── gerenciador_memoria.cpp
│   ├── memory.cpp
│   ├── nucleo.cpp
│   ├── processo.cpp
│   └── so.cpp
├── tests/
│   ├── teste_blocos.cpp
│   └── teste_paginacao.cpp
├── main.cpp
├── Makefile
├── README.md
└── .gitignore
```

A pasta `logs/` é criada automaticamente durante a execução do simulador para armazenar os resultados dos experimentos.

## Compilação e Execução

### Pré-requisitos

- Compilador C++ com suporte ao C++17, como GCC ou Clang.
- GNU Make para utilizar o Makefile no Linux.

### Windows (PowerShell)

Na raiz do projeto, execute:

```powershell
g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude main.cpp src/cpu.cpp src/memory.cpp src/so.cpp src/processo.cpp src/nucleo.cpp src/escalonador.cpp src/gerenciador_memoria.cpp src/gerenciador_blocos.cpp -o simulador.exe
```

Execute o simulador:

```powershell
.\simulador.exe
```

### Linux

Com o compilador GCC e o GNU Make instalados, execute na raiz do projeto:

```bash
make
```

Execute o simulador:

```bash
./simulador.exe
```

## Testes

Os testes estão separados do programa principal e podem ser compilados individualmente.

**Teste do gerenciamento de blocos:**

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude tests/teste_blocos.cpp src/gerenciador_blocos.cpp src/memory.cpp -o teste_blocos
./teste_blocos
```

**Teste de paginação:**

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude tests/teste_paginacao.cpp src/gerenciador_blocos.cpp src/memory.cpp -o teste_paginacao
./teste_paginacao
```

## Métricas e Logs

Durante a execução, o simulador apresenta métricas de memória e desempenho no terminal.

Os arquivos de desempenho são gerados automaticamente na pasta `logs/`:

- `experimento_1_nucleo.txt`: resultados da execução com um núcleo.
- `experimento_2_nucleos.txt`: resultados da execução com dois núcleos.

São registrados, entre outros indicadores, o tempo médio de espera, o tempo médio de retorno, a utilização da CPU, a distribuição de instruções por núcleo, o throughput global e a quantidade de processos concluídos.

## Autor

**Thales Guerreiro Lima Gomes de Castro**

Projeto acadêmico desenvolvido individualmente para a disciplina de Sistemas Operacionais.