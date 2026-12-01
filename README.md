# Trabalho do Grau B de Redes I - Batalha Naval

Implementação do jogo **Batalha Naval** em rede via sockets TCP (`AF_INET`), desenvolvida em C++ com suporte a controle de turnos por número de sequência, retransmissão por timeout, reconexão automática (`RETOMAR`) e auditoria de frota ao final da partida (`FROTA`).

## Requisitos

* **Sistema Operacional:** Linux
* **Compilador:** `g++` com suporte a **C++** e **POSIX Threads** (`-pthread`)

## Estrutura do Projeto

```text
.
├── main.cpp          # Loop principal, máquina de estados do protocolo e reconexão
└── libs/
    ├── board.hpp     # Representação dos tabuleiros, validação de jogadas e auditoria da frota
    ├── server.hpp    # Abstração dos socket TCP (servidor/cliente) e buffer
    ├── ship.hpp      # Modelo dos navios e controle de tiros
    └── utils.hpp     # Validação de argumentos CLI e interface de posicionamento
```

## Compilação

No diretório raiz do projeto, execute:

```bash
g++ -fdiagnostics-color=always -g ./code/main.cpp -o ./main
```

## Execução

A partida exige duas instâncias do programa: uma operando como **Servidor** (que inicia atirando) e outra como **Cliente**.

### 1. Iniciar o Servidor

No primeiro terminal, informe a flag `-l` (ou `--listen`) seguida de uma porta válida (`1024` a `65535`, pois ignoramos as well-known ports):

```bash
./main -l 5050
```

### 2. Conectar o Cliente

No segundo terminal, informe a flag `-c` (ou `--connect`), o endereço IPv4 do servidor e a mesma porta:

```bash
./main -c 127.0.0.1 5050
```
