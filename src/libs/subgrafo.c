#include "subgrafo.h"

#include "acesso_grafo.h"
#include "exportacao_dot.h"
#include "medicao.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SUBGRAFO_COD_PADRAO "AAP"
#define SUBGRAFO_RAIO_PADRAO 2
#define TAMANHO_CAMINHO 256

static char *duplicar_string(const char *origem) {
    size_t len;
    char *copia;

    if (origem == NULL) {
        copia = (char *)calloc(1, sizeof(char));
        return copia;
    }

    len = strlen(origem);
    copia = (char *)malloc(len + 1);
    if (copia == NULL) return NULL;
    memcpy(copia, origem, len + 1);
    return copia;
}

static DadosEstacao *clonar_dados_estacao(const DadosEstacao *origem, int novo_id) {
    DadosEstacao *copia = (DadosEstacao *)calloc(1, sizeof(DadosEstacao));
    if (copia == NULL) return NULL;

    copia->id = novo_id;
    copia->latitude = origem->latitude;
    copia->longitude = origem->longitude;
    copia->tempo_transferencia = origem->tempo_transferencia;
    copia->code = duplicar_string(origem->code);
    copia->nome = duplicar_string(origem->nome);

    if (copia->code == NULL || copia->nome == NULL) {
        free(copia->code);
        free(copia->nome);
        free(copia);
        return NULL;
    }
    return copia;
}

static int *construir_mapa_indices(int qtd_total, const int *indices, int qtd_indices,
                                   int **unicos_out, int *qtd_unicos_out) {
    int *mapa = (int *)malloc((size_t)qtd_total * sizeof(int));
    int *unicos = (int *)malloc((size_t)qtd_indices * sizeof(int));
    int qtd_unicos = 0;

    if (mapa == NULL || unicos == NULL) {
        free(mapa);
        free(unicos);
        return NULL;
    }

    for (int i = 0; i < qtd_total; i++) mapa[i] = -1;

    for (int i = 0; i < qtd_indices; i++) {
        int idx = indices[i];
        if (idx >= 0 && idx < qtd_total && mapa[idx] == -1) {
            mapa[idx] = qtd_unicos;
            unicos[qtd_unicos++] = idx;
        }
    }

    *unicos_out = unicos;
    *qtd_unicos_out = qtd_unicos;
    return mapa;
}

GrafoLista *construir_subgrafo_lista(GrafoLista *grafo, const int *indices, int qtd_indices) {
    if (grafo == NULL || indices == NULL || qtd_indices <= 0) return NULL;

    int qtd_total = (int)grafo->qtd_no;
    int *unicos = NULL;
    int qtd_unicos = 0;
    int *mapa = construir_mapa_indices(qtd_total, indices, qtd_indices, &unicos, &qtd_unicos);
    if (mapa == NULL || qtd_unicos == 0) {
        free(mapa);
        free(unicos);
        return NULL;
    }

    GrafoLista *sub = (GrafoLista *)calloc(1, sizeof(GrafoLista));
    if (sub == NULL) {
        free(mapa);
        free(unicos);
        return NULL;
    }

    sub->qtd_no = (unsigned int)qtd_unicos;
    sub->lista = (No **)calloc((size_t)qtd_unicos, sizeof(No *));
    if (sub->lista == NULL) {
        free(sub);
        free(mapa);
        free(unicos);
        return NULL;
    }

    for (int i = 0; i < qtd_unicos; i++) {
        int orig = unicos[i];
        No *cabeca = (No *)calloc(1, sizeof(No));
        DadosEstacao *dados = clonar_dados_estacao(grafo->lista[orig]->dados, i + 1);
        if (cabeca == NULL || dados == NULL) {
            free(cabeca);
            if (dados != NULL) {
                free(dados->code);
                free(dados->nome);
                free(dados);
            }
            Liberar_Grafo(sub);
            free(mapa);
            free(unicos);
            return NULL;
        }
        cabeca->vertice = i + 1;
        cabeca->peso = 0.0;
        cabeca->dados = dados;
        cabeca->proximo = NULL;
        sub->lista[i] = cabeca;
    }

    /* Conta arestas induzidas */
    unsigned int qtd_arestas = 0;
    for (unsigned int i = 0; i < grafo->qtd_arestas; i++) {
        int u = grafo->arestas[i]->source->vertice - 1;
        int v = grafo->arestas[i]->target->vertice - 1;
        if (u >= 0 && u < qtd_total && v >= 0 && v < qtd_total &&
            mapa[u] >= 0 && mapa[v] >= 0) {
            qtd_arestas++;
        }
    }

    sub->arestas = qtd_arestas > 0 ? (Aresta **)calloc(qtd_arestas, sizeof(Aresta *)) : NULL;
    if (qtd_arestas > 0 && sub->arestas == NULL) {
        Liberar_Grafo(sub);
        free(mapa);
        free(unicos);
        return NULL;
    }

    unsigned int pos = 0;
    for (unsigned int i = 0; i < grafo->qtd_arestas; i++) {
        Aresta *orig_a = grafo->arestas[i];
        int u = orig_a->source->vertice - 1;
        int v = orig_a->target->vertice - 1;
        if (u < 0 || u >= qtd_total || v < 0 || v >= qtd_total) continue;
        if (mapa[u] < 0 || mapa[v] < 0) continue;

        int nu = mapa[u];
        int nv = mapa[v];

        Aresta *nova = (Aresta *)calloc(1, sizeof(Aresta));
        DadosAresta *dados_a = (DadosAresta *)calloc(1, sizeof(DadosAresta));
        No *no_adj = (No *)calloc(1, sizeof(No));
        if (nova == NULL || dados_a == NULL || no_adj == NULL) {
            free(nova);
            free(dados_a);
            free(no_adj);
            sub->qtd_arestas = pos;
            Liberar_Grafo(sub);
            free(mapa);
            free(unicos);
            return NULL;
        }

        dados_a->id_source = nu;
        dados_a->id_target = nv;
        dados_a->source = sub->lista[nu]->dados->code;
        dados_a->target = sub->lista[nv]->dados->code;
        dados_a->distancia = orig_a->dados->distancia;
        dados_a->tempo_viagem = orig_a->dados->tempo_viagem;
        dados_a->peso = orig_a->dados->peso;

        nova->source = sub->lista[nu];
        nova->target = sub->lista[nv];
        nova->dados = dados_a;
        sub->arestas[pos++] = nova;

        no_adj->vertice = nv + 1;
        no_adj->peso = dados_a->peso;
        no_adj->dados = sub->lista[nv]->dados;
        no_adj->proximo = NULL;

        No *cursor = sub->lista[nu];
        while (cursor->proximo != NULL) cursor = cursor->proximo;
        cursor->proximo = no_adj;
    }

    sub->qtd_arestas = pos;
    free(mapa);
    free(unicos);
    return sub;
}

GrafoMatriz *construir_subgrafo_matriz(GrafoMatriz *grafo, const int *indices, int qtd_indices) {
    if (grafo == NULL || indices == NULL || qtd_indices <= 0) return NULL;

    int qtd_total = grafo->qtd_estacoes;
    int *unicos = NULL;
    int qtd_unicos = 0;
    int *mapa = construir_mapa_indices(qtd_total, indices, qtd_indices, &unicos, &qtd_unicos);
    if (mapa == NULL || qtd_unicos == 0) {
        free(mapa);
        free(unicos);
        return NULL;
    }

    GrafoMatriz *sub = (GrafoMatriz *)calloc(1, sizeof(GrafoMatriz));
    if (sub == NULL) {
        free(mapa);
        free(unicos);
        return NULL;
    }

    sub->qtd_estacoes = qtd_unicos;
    sub->dados_estacao = (DadosEstacao **)calloc((size_t)qtd_unicos, sizeof(DadosEstacao *));
    sub->matriz = (double **)calloc((size_t)qtd_unicos, sizeof(double *));
    if (sub->dados_estacao == NULL || sub->matriz == NULL) {
        free(sub->dados_estacao);
        free(sub->matriz);
        free(sub);
        free(mapa);
        free(unicos);
        return NULL;
    }

    for (int i = 0; i < qtd_unicos; i++) {
        sub->dados_estacao[i] = clonar_dados_estacao(grafo->dados_estacao[unicos[i]], i + 1);
        sub->matriz[i] = (double *)calloc((size_t)qtd_unicos, sizeof(double));
        if (sub->dados_estacao[i] == NULL || sub->matriz[i] == NULL) {
            for (int j = 0; j <= i; j++) {
                if (sub->dados_estacao[j] != NULL) {
                    free(sub->dados_estacao[j]->code);
                    free(sub->dados_estacao[j]->nome);
                    free(sub->dados_estacao[j]);
                }
                free(sub->matriz[j]);
            }
            free(sub->dados_estacao);
            free(sub->matriz);
            free(sub);
            free(mapa);
            free(unicos);
            return NULL;
        }
    }

    /* Conta e copia arestas induzidas preservando metadados */
    int qtd_arestas = 0;
    for (int i = 0; i < grafo->qtd_arestas; i++) {
        DadosAresta *da = grafo->dados_arestas[i];
        if (da == NULL) continue;
        if (da->id_source >= 0 && da->id_source < qtd_total &&
            da->id_target >= 0 && da->id_target < qtd_total &&
            mapa[da->id_source] >= 0 && mapa[da->id_target] >= 0) {
            qtd_arestas++;
        }
    }

    sub->dados_arestas = qtd_arestas > 0 ? (DadosAresta **)calloc((size_t)qtd_arestas, sizeof(DadosAresta *)) : NULL;
    if (qtd_arestas > 0 && sub->dados_arestas == NULL) {
        liberar_grafo_matriz(&sub);
        free(mapa);
        free(unicos);
        return NULL;
    }

    int pos = 0;
    for (int i = 0; i < grafo->qtd_arestas; i++) {
        DadosAresta *orig = grafo->dados_arestas[i];
        if (orig == NULL) continue;
        if (orig->id_source < 0 || orig->id_source >= qtd_total ||
            orig->id_target < 0 || orig->id_target >= qtd_total) continue;
        int nu = mapa[orig->id_source];
        int nv = mapa[orig->id_target];
        if (nu < 0 || nv < 0) continue;

        DadosAresta *copia = (DadosAresta *)calloc(1, sizeof(DadosAresta));
        if (copia == NULL) {
            sub->qtd_arestas = pos;
            liberar_grafo_matriz(&sub);
            free(mapa);
            free(unicos);
            return NULL;
        }
        copia->id_source = nu;
        copia->id_target = nv;
        copia->source = sub->dados_estacao[nu]->code;
        copia->target = sub->dados_estacao[nv]->code;
        copia->distancia = orig->distancia;
        copia->tempo_viagem = orig->tempo_viagem;
        copia->peso = orig->peso;

        sub->dados_arestas[pos++] = copia;
        sub->matriz[nu][nv] = copia->peso;
    }

    sub->qtd_arestas = pos;
    free(mapa);
    free(unicos);
    return sub;
}

static int selecionar_bfs(const AcessoGrafo *acesso, int origem, int raio,
                          int **indices_out, int *qtd_out,
                          const char *representacao) {
    double inicio = medicao_agora_ms();
    int n = acesso->qtd_vertices;
    int *dist = (int *)malloc((size_t)n * sizeof(int));
    int *fila = (int *)malloc((size_t)n * sizeof(int));
    int *selecionados = (int *)malloc((size_t)n * sizeof(int));
    if (dist == NULL || fila == NULL || selecionados == NULL) {
        free(dist);
        free(fila);
        free(selecionados);
        return 0;
    }

    for (int i = 0; i < n; i++) dist[i] = -1;

    int ini = 0, fim = 0, qtd = 0;
    dist[origem] = 0;
    fila[fim++] = origem;
    selecionados[qtd++] = origem;

    while (ini < fim) {
        int u = fila[ini++];
        if (dist[u] >= raio) continue;

        CursorVizinhos cursor;
        for (int v = acesso->iniciar_vizinhos(acesso->grafo, u, &cursor);
             v >= 0;
             v = acesso->proximo_vizinho(acesso->grafo, u, &cursor)) {
            if (dist[v] == -1) {
                dist[v] = dist[u] + 1;
                fila[fim++] = v;
                selecionados[qtd++] = v;
            }
        }
    }

    double tempo = medicao_agora_ms() - inicio;
    medicao_registrar("BFS (subgrafo)", representacao, "subgrafo", tempo,
                      (size_t)n * 3 * sizeof(int));

    free(dist);
    free(fila);
    *indices_out = selecionados;
    *qtd_out = qtd;
    return 1;
}

static int selecionar_codigos(const AcessoGrafo *acesso, const char *texto,
                              int **indices_out, int *qtd_out) {
    if (texto == NULL || texto[0] == '\0') return 0;

    char *copia = duplicar_string(texto);
    if (copia == NULL) return 0;

    int capacidade = 16;
    int qtd = 0;
    int *indices = (int *)malloc((size_t)capacidade * sizeof(int));
    if (indices == NULL) {
        free(copia);
        return 0;
    }

    char *p = copia;
    while (*p != '\0') {
        while (*p != '\0' && (isspace((unsigned char)*p) || *p == ',' || *p == ';')) p++;
        if (*p == '\0') break;

        char *inicio = p;
        while (*p != '\0' && !isspace((unsigned char)*p) && *p != ',' && *p != ';') p++;
        if (*p != '\0') {
            *p = '\0';
            p++;
        }

        int idx = buscar_indice_estacao(acesso, inicio);
        if (idx < 0) {
            printf("Aviso: estacao '%s' nao encontrada (ignorada).\n", inicio);
            continue;
        }

        if (qtd >= capacidade) {
            capacidade *= 2;
            int *novo = (int *)realloc(indices, (size_t)capacidade * sizeof(int));
            if (novo == NULL) {
                free(indices);
                free(copia);
                return 0;
            }
            indices = novo;
        }
        indices[qtd++] = idx;
    }

    free(copia);
    if (qtd == 0) {
        free(indices);
        return 0;
    }

    *indices_out = indices;
    *qtd_out = qtd;
    return 1;
}

static int exportar_subgrafo_indices_lista(GrafoLista *grafo, const int *indices, int qtd_indices, const char *nome_base) {
    char txt_path[TAMANHO_CAMINHO];
    char dot_path[TAMANHO_CAMINHO];

    GrafoLista *sub = construir_subgrafo_lista(grafo, indices, qtd_indices);
    if (sub == NULL) {
        printf("\nSelecao vazia ou falha ao construir subgrafo.\n");
        return 0;
    }

    snprintf(txt_path, sizeof(txt_path), "output/lista/subgrafo/%s.txt", nome_base);
    snprintf(dot_path, sizeof(dot_path), "output/lista/subgrafo/%s.dot", nome_base);

    imprimir_lista(sub, txt_path);
    imprimir_lista_dot(sub, dot_path);

    printf("\nSubgrafo (lista) exportado com %u estacoes e %u arestas dirigidas:\n",
           sub->qtd_no, sub->qtd_arestas);
    printf("  %s\n", txt_path);
    printf("  %s\n", dot_path);

    Liberar_Grafo(sub);
    return 1;
}

static int exportar_subgrafo_indices_matriz(GrafoMatriz *grafo, const int *indices,
                                            int qtd_indices, const char *nome_base) {
    char txt_path[TAMANHO_CAMINHO];
    char dot_path[TAMANHO_CAMINHO];

    GrafoMatriz *sub = construir_subgrafo_matriz(grafo, indices, qtd_indices);
    if (sub == NULL) {
        printf("\nSelecao vazia ou falha ao construir subgrafo.\n");
        return 0;
    }

    snprintf(txt_path, sizeof(txt_path), "output/matriz/subgrafo/%s.txt", nome_base);
    snprintf(dot_path, sizeof(dot_path), "output/matriz/subgrafo/%s.dot", nome_base);

    imprimir_matriz(sub, txt_path);
    imprimir_matriz_dot(sub, dot_path);

    printf("\nSubgrafo (matriz) exportado com %d estacoes e %d arestas dirigidas:\n",
           sub->qtd_estacoes, sub->qtd_arestas);
    printf("  %s\n", txt_path);
    printf("  %s\n", dot_path);

    liberar_grafo_matriz(&sub);
    return 1;
}

int exportar_subgrafo_por_estacao_lista(GrafoLista *grafo, const char *codigo_central, int raio) {
    if (grafo == NULL || codigo_central == NULL || codigo_central[0] == '\0' || raio < 0) {
        printf("\nParametros invalidos para selecao por estacao.\n");
        return 0;
    }
    AcessoGrafo acesso = criar_acesso_lista(grafo);
    int origem = buscar_indice_estacao(&acesso, codigo_central);
    if (origem < 0) {
        printf("\nEstacao '%s' nao encontrada na malha.\n", codigo_central);
        return 0;
    }

    int *indices = NULL;
    int qtd = 0;
    if (!selecionar_bfs(&acesso, origem, raio, &indices, &qtd, "lista")) {
        printf("\nFalha ao coletar vizinhanca da estacao '%s'.\n", codigo_central);
        return 0;
    }

    char nome_base[128];
    snprintf(nome_base, sizeof(nome_base), "subgrafo_%s_r%d", codigo_central, raio);
    int ok = exportar_subgrafo_indices_lista(grafo, indices, qtd, nome_base);
    free(indices);
    return ok;
}

int exportar_subgrafo_por_estacao_matriz(GrafoMatriz *grafo, const char *codigo_central, int raio) {
    if (grafo == NULL || codigo_central == NULL || codigo_central[0] == '\0' || raio < 0) {
        printf("\nParametros invalidos para selecao por estacao.\n");
        return 0;
    }
    AcessoGrafo acesso = criar_acesso_matriz(grafo);
    int origem = buscar_indice_estacao(&acesso, codigo_central);
    if (origem < 0) {
        printf("\nEstacao '%s' nao encontrada na malha.\n", codigo_central);
        return 0;
    }

    int *indices = NULL;
    int qtd = 0;
    if (!selecionar_bfs(&acesso, origem, raio, &indices, &qtd, "matriz")) {
        printf("\nFalha ao coletar vizinhanca da estacao '%s'.\n", codigo_central);
        return 0;
    }

    char nome_base[128];
    snprintf(nome_base, sizeof(nome_base), "subgrafo_%s_r%d", codigo_central, raio);
    int ok = exportar_subgrafo_indices_matriz(grafo, indices, qtd, nome_base);
    free(indices);
    return ok;
}

int exportar_subgrafo_por_codigos_lista(GrafoLista *grafo, const char *codigos_texto) {
    if (grafo == NULL || codigos_texto == NULL || codigos_texto[0] == '\0') {
        printf("\nSelecao vazia: informe ao menos um codigo de estacao.\n");
        return 0;
    }
    AcessoGrafo acesso = criar_acesso_lista(grafo);
    int *indices = NULL;
    int qtd = 0;
    if (!selecionar_codigos(&acesso, codigos_texto, &indices, &qtd)) {
        printf("\nNenhuma estacao valida foi encontrada na lista informada.\n");
        return 0;
    }

    int ok = exportar_subgrafo_indices_lista(grafo, indices, qtd, "subgrafo_codigos");
    free(indices);
    return ok;
}

int exportar_subgrafo_por_codigos_matriz(GrafoMatriz *grafo, const char *codigos_texto) {
    if (grafo == NULL || codigos_texto == NULL || codigos_texto[0] == '\0') {
        printf("\nSelecao vazia: informe ao menos um codigo de estacao.\n");
        return 0;
    }
    AcessoGrafo acesso = criar_acesso_matriz(grafo);
    int *indices = NULL;
    int qtd = 0;
    if (!selecionar_codigos(&acesso, codigos_texto, &indices, &qtd)) {
        printf("\nNenhuma estacao valida foi encontrada na lista informada.\n");
        return 0;
    }

    int ok = exportar_subgrafo_indices_matriz(grafo, indices, qtd, "subgrafo_codigos");
    free(indices);
    return ok;
}

int exportar_subgrafo_por_intervalo_lista(GrafoLista *grafo, int inicio, int fim) {
    if (grafo == NULL) return 0;
    int n = (int)grafo->qtd_no;
    if (inicio < 1 || fim < inicio || fim > n) {
        printf("\nIntervalo invalido. Informe valores entre 1 e %d (inicio <= fim).\n", n);
        return 0;
    }

    int qtd = fim - inicio + 1;
    int *indices = (int *)malloc((size_t)qtd * sizeof(int));
    if (indices == NULL) return 0;
    for (int i = 0; i < qtd; i++) indices[i] = (inicio - 1) + i;

    char nome_base[128];
    snprintf(nome_base, sizeof(nome_base), "subgrafo_intervalo_%d_%d", inicio, fim);
    int ok = exportar_subgrafo_indices_lista(grafo, indices, qtd, nome_base);
    free(indices);
    return ok;
}

int exportar_subgrafo_por_intervalo_matriz(GrafoMatriz *grafo, int inicio, int fim) {
    if (grafo == NULL) return 0;
    int n = grafo->qtd_estacoes;
    if (inicio < 1 || fim < inicio || fim > n) {
        printf("\nIntervalo invalido. Informe valores entre 1 e %d (inicio <= fim).\n", n);
        return 0;
    }

    int qtd = fim - inicio + 1;
    int *indices = (int *)malloc((size_t)qtd * sizeof(int));
    if (indices == NULL) return 0;
    for (int i = 0; i < qtd; i++) indices[i] = (inicio - 1) + i;

    char nome_base[128];
    snprintf(nome_base, sizeof(nome_base), "subgrafo_intervalo_%d_%d", inicio, fim);
    int ok = exportar_subgrafo_indices_matriz(grafo, indices, qtd, nome_base);
    free(indices);
    return ok;
}

int exportar_subgrafo_padrao_lista(GrafoLista *grafo) {
    if (grafo == NULL || grafo->qtd_no == 0) return 0;
    AcessoGrafo acesso = criar_acesso_lista(grafo);
    const char *codigo = buscar_indice_estacao(&acesso, SUBGRAFO_COD_PADRAO) >= 0
                             ? SUBGRAFO_COD_PADRAO
                             : grafo->lista[0]->dados->code;
    return exportar_subgrafo_por_estacao_lista(grafo, codigo, SUBGRAFO_RAIO_PADRAO);
}

int exportar_subgrafo_padrao_matriz(GrafoMatriz *grafo) {
    if (grafo == NULL || grafo->qtd_estacoes == 0) return 0;
    AcessoGrafo acesso = criar_acesso_matriz(grafo);
    const char *codigo = buscar_indice_estacao(&acesso, SUBGRAFO_COD_PADRAO) >= 0
                             ? SUBGRAFO_COD_PADRAO
                             : grafo->dados_estacao[0]->code;
    return exportar_subgrafo_por_estacao_matriz(grafo, codigo, SUBGRAFO_RAIO_PADRAO);
}
