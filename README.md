# Estudo da Malha Ferroviária do Reino Unido

Projeto em C que modela a malha ferroviária do Reino Unido com grafos, usando duas representações: lista e matriz de adjacência.

## Funcionalidades principais

- **Representações do grafo:** permite alternar entre lista e matriz de adjacência durante a execução.
- **Exportação da estrutura:** gera arquivos `.txt` e `.dot` com a estrutura do grafo para análise e visualização.
- **Topologia da malha:** identifica componentes biconexos, vértices de articulação e pontes.
- **Melhor rota (Dijkstra):** calcula o caminho de menor tempo entre duas estações, considerando os tempos de baldeação.
- **Planejamento de expansão (AGM/Kruskal):** seleciona as conexões de menor custo para expandir a malha e gera o grafo resultante em `.dot`.
- **Métricas de execução:** após cada algoritmo, exibe no console o tempo de execução em milissegundos e a estimativa de memória do grafo.

## Estrutura de pastas

```text
PI-Grafos/
├── dataset/    # Dados de estações, conexões e expansão
├── include/    # Cabeçalhos (.h) das bibliotecas
├── src/
│   ├── main.c  # Menu e fluxo principal
│   └── libs/   # Grafos, Dijkstra, topologia, AGM e utilidades
├── output/     # Arquivos gerados pelo programa
├── Dockerfile
└── Makefile
```

## Como executar

### Principal

Requisitos: GCC e Make.

Na raiz do projeto, basta rodar:

```bash
make
```

Esse comando compila todo o projeto e inicia o programa diretamente no terminal.

### Alternativa (Docker)

Requisitos: Docker instalado.

Na raiz do projeto, construa a imagem:

```bash
docker build -t pi-grafos .
```

Depois, execute o container de forma interativa:

```bash
docker run -it --name pi-grafos pi-grafos
```

Dentro do container, compile e inicie o programa com:

```bash
make
```

Para sair do programa, escolha a opção `[0] Sair`. De volta ao shell do container, saia com:

```bash
exit
```

#### Copiando os arquivos gerados do container

Os arquivos gerados pelo programa (`.txt` e `.dot`) ficam em `/app/output` dentro do container. De volta à sua máquina, copie o conteúdo para a pasta `output` do projeto com:

```bash
docker cp pi-grafos:/app/output/. ./output
```

O container continua existindo após a saída. Remova-o com `docker rm pi-grafos` quando não precisar mais dele.

## Fonte dos dados

A base de dados utilizada foi obtida através da plataforma Kaggle:

**UK Train Stations** — https://www.kaggle.com/datasets/bill2bill/uk-train-stations
