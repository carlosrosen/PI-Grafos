#define _POSIX_C_SOURCE 199309L /* habilita clock_gettime no Linux */

#include "medicao.h"
#include "exportacao_dot.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <time.h>
#endif

double medicao_agora_ms(void){
#ifdef _WIN32
    static LARGE_INTEGER frequencia;
    LARGE_INTEGER agora;

    if(frequencia.QuadPart == 0) QueryPerformanceFrequency(&frequencia);
    QueryPerformanceCounter(&agora);
    return (double)agora.QuadPart * 1000.0 / (double)frequencia.QuadPart;
#else
    struct timespec agora;

    clock_gettime(CLOCK_MONOTONIC, &agora);
    return (double)agora.tv_sec * 1000.0 + (double)agora.tv_nsec / 1000000.0;
#endif
}

static size_t tamanho_texto(const char *texto){
    return texto != NULL ? strlen(texto) + 1 : 0;
}

size_t medicao_memoria_lista(const GrafoLista *grafo){
    if(grafo == NULL) return 0;

    size_t total = sizeof(GrafoLista) + (size_t)grafo->qtd_no * sizeof(No *) + (size_t)grafo->qtd_arestas * sizeof(Aresta *);

    for(unsigned int i = 0; i < grafo->qtd_no; i++){
        No *cabeca = grafo->lista[i];
        if(cabeca == NULL) continue;

        total += sizeof(No);
        if(cabeca->dados != NULL){
            total += sizeof(DadosEstacao) + tamanho_texto(cabeca->dados->code) + tamanho_texto(cabeca->dados->nome);
        }
        for(No *vizinho = cabeca->proximo; vizinho != NULL; vizinho = vizinho->proximo){
            total += sizeof(No);
        }
    }

    for(unsigned int i = 0; i < grafo->qtd_arestas; i++){
        if(grafo->arestas[i] == NULL) continue;
        total += sizeof(Aresta) + sizeof(DadosAresta);
    }

    return total;
}

size_t medicao_memoria_matriz(const GrafoMatriz *grafo){
    if(grafo == NULL) return 0;

    size_t n = (size_t)grafo->qtd_estacoes;
    size_t total = sizeof(GrafoMatriz) + n * sizeof(double *) + n * n * sizeof(double) + n * sizeof(DadosEstacao *) + (size_t)grafo->qtd_arestas * sizeof(DadosAresta *);

    for(int i = 0; i < grafo->qtd_estacoes; i++){
        DadosEstacao *dados = grafo->dados_estacao[i];
        if(dados == NULL) continue;
        total += sizeof(DadosEstacao)
               + tamanho_texto(dados->code)
               + tamanho_texto(dados->nome);
    }

    for(int i = 0; i < grafo->qtd_arestas; i++){
        if(grafo->dados_arestas[i] == NULL) continue;
        total += sizeof(DadosAresta);
    }

    return total;
}

static void registrar_em_arquivo(const char *caminho, const char *data, const char *linha){
    if(!garantir_diretorio_arquivo(caminho)) return;

    FILE *arquivo = fopen(caminho, "a");
    if(arquivo == NULL) return;

    fprintf(arquivo, "%s | %s\n", data, linha);
    fclose(arquivo);
}

void medicao_registrar(const char *algoritmo, const char *representacao, const char *modulo, double tempo_ms, size_t memoria_bytes){
    char linha[256];
    char caminho[128];
    char data[32];
    const char *pasta = strcmp(representacao, "matriz") == 0 ? "output/matriz" : "output/lista";

    snprintf(linha, sizeof linha,
             "[medicao] %s (%s) | tempo: %.4f ms | memoria estimada da execucao: %.2f KB",
             algoritmo, representacao, tempo_ms, (double)memoria_bytes / 1024.0);

    printf("\n%s\n", linha);
    fflush(stdout);

    time_t agora = time(NULL);
    strftime(data, sizeof data, "%Y-%m-%d %H:%M:%S", localtime(&agora));

    snprintf(caminho, sizeof caminho, "%s/metricas.txt", pasta);
    registrar_em_arquivo(caminho, data, linha);

    if(modulo != NULL && modulo[0] != '\0'){
        snprintf(caminho, sizeof caminho, "%s/%s/metricas.txt", pasta, modulo);
        registrar_em_arquivo(caminho, data, linha);
    }
}
