#include "topologia.h"

#include "acesso_grafo.h"
#include "exportacao_dot.h"
#include "grafo_biconexo.h"
#include "pontes.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TOPOLOGIA_TOP_N 5
#define TOPOLOGIA_RAIO_PADRAO 2
#define MAX_NOS_DOT_LOCAL 40
#define MAX_NOS_LADO_PONTE 20
#define MAX_ARESTAS_COMP_LEGIVEL 80
#define TAMANHO_CAMINHO 256

typedef struct {
    int indice;
    int pontuacao;
} ItemRank;

static int comparar_rank_desc(const void *a, const void *b) {
    const ItemRank *ia = (const ItemRank *)a;
    const ItemRank *ib = (const ItemRank *)b;
    if (ib->pontuacao != ia->pontuacao) return ib->pontuacao - ia->pontuacao;
    return ia->indice - ib->indice;
}

static int grau_vertice(const AcessoGrafo *acesso, int u) {
    int grau = 0;
    CursorVizinhos cursor;
    for (int v = acesso->iniciar_vizinhos(acesso->grafo, u, &cursor);
         v >= 0;
         v = acesso->proximo_vizinho(acesso->grafo, u, &cursor)) {
        grau++;
    }
    return grau;
}

/* Gera o .dot de um vertice de articulacao com sua vizinhanca BFS (ate raio e limite de nos). */
static int gerar_dot_articulacao(const AcessoGrafo *acesso, int vert_art,
                                 int raio, const char *caminho_dot) {
    int n = acesso->qtd_vertices;
    if (vert_art < 0 || vert_art >= n || raio < 1) return 0;

    int *dist = (int *)malloc((size_t)n * sizeof(int));
    int *fila = (int *)malloc((size_t)n * sizeof(int));
    int *selecionados = (int *)malloc((size_t)n * sizeof(int));
    unsigned char *no_sub = (unsigned char *)calloc((size_t)n, sizeof(unsigned char));
    if (dist == NULL || fila == NULL || selecionados == NULL || no_sub == NULL) {
        free(dist);
        free(fila);
        free(selecionados);
        free(no_sub);
        return 0;
    }

    for (int i = 0; i < n; i++) dist[i] = -1;

    int ini = 0, fim = 0, qtd = 0;
    dist[vert_art] = 0;
    no_sub[vert_art] = 1;
    fila[fim++] = vert_art;
    selecionados[qtd++] = vert_art;

    /* Garante inclusao de todos os vizinhos diretos (distancia 1) e expande ate raio */
    while (ini < fim) {
        int u = fila[ini++];
        if (dist[u] >= raio) continue;

        CursorVizinhos cursor;
        for (int v = acesso->iniciar_vizinhos(acesso->grafo, u, &cursor);
             v >= 0;
             v = acesso->proximo_vizinho(acesso->grafo, u, &cursor)) {
            if (dist[v] != -1) continue;
            if (dist[u] >= 1 && qtd >= MAX_NOS_DOT_LOCAL) continue;
            dist[v] = dist[u] + 1;
            no_sub[v] = 1;
            fila[fim++] = v;
            selecionados[qtd++] = v;
        }
    }

    FILE *fp = abrir_arquivo_saida(caminho_dot);
    if (fp == NULL) {
        free(dist);
        free(fila);
        free(selecionados);
        free(no_sub);
        return 0;
    }

    dot_iniciar_grafo(fp, "VerticeArticulacao", 0);

    for (int i = 0; i < qtd; i++) {
        int v = selecionados[i];
        const char *code = acesso->obter_dados_estacao(acesso->grafo, v)->code;
        if (v == vert_art) {
            dot_escrever_vertice_destaque(fp, code, "red", "darkred", "white");
        } else {
            dot_escrever_vertice_padrao(fp, code);
        }
    }

    fprintf(fp, "\n");
    for (int i = 0; i < qtd; i++) {
        int u = selecionados[i];
        const char *code_u = acesso->obter_dados_estacao(acesso->grafo, u)->code;
        CursorVizinhos cursor;
        for (int v = acesso->iniciar_vizinhos(acesso->grafo, u, &cursor);
             v >= 0;
             v = acesso->proximo_vizinho(acesso->grafo, u, &cursor)) {
            if (no_sub[v] && u < v) {
                const char *code_v = acesso->obter_dados_estacao(acesso->grafo, v)->code;
                dot_escrever_aresta(fp, code_u, code_v, 0, NULL, NULL, NULL);
            }
        }
    }

    dot_finalizar_grafo(fp);
    fclose(fp);

    free(dist);
    free(fila);
    free(selecionados);
    free(no_sub);
    return 1;
}

/* Expande BFS a partir de `origem` sem cruzar a aresta proibida (bloqueio_u, bloqueio_v). */
static void expandir_lado_ponte(const AcessoGrafo *acesso, int origem,
                                int bloqueio_u, int bloqueio_v, int raio,
                                int limite_lado, unsigned char *no_sub,
                                int *selecionados, int *qtd_total) {
    int n = acesso->qtd_vertices;
    int *dist = (int *)malloc((size_t)n * sizeof(int));
    int *fila = (int *)malloc((size_t)n * sizeof(int));
    if (dist == NULL || fila == NULL) {
        free(dist);
        free(fila);
        return;
    }

    for (int i = 0; i < n; i++) dist[i] = -1;

    int ini = 0, fim = 0, qtd_lado = 0;
    dist[origem] = 0;
    if (!no_sub[origem]) {
        no_sub[origem] = 1;
        selecionados[(*qtd_total)++] = origem;
        qtd_lado++;
    }
    fila[fim++] = origem;

    while (ini < fim && qtd_lado < limite_lado) {
        int u = fila[ini++];
        if (dist[u] >= raio) continue;

        CursorVizinhos cursor;
        for (int v = acesso->iniciar_vizinhos(acesso->grafo, u, &cursor);
             v >= 0;
             v = acesso->proximo_vizinho(acesso->grafo, u, &cursor)) {
            if ((u == bloqueio_u && v == bloqueio_v) || (u == bloqueio_v && v == bloqueio_u)) {
                continue;
            }
            if (dist[v] != -1) continue;
            if (qtd_lado >= limite_lado) break;
            dist[v] = dist[u] + 1;
            if (!no_sub[v]) {
                no_sub[v] = 1;
                selecionados[(*qtd_total)++] = v;
                qtd_lado++;
            }
            fila[fim++] = v;
        }
    }

    free(dist);
    free(fila);
}

/* Gera o .dot de uma ponte destacando a aresta (u, v) em vermelho tracejado. */
static int gerar_dot_ponte(const AcessoGrafo *acesso, int pu, int pv,
                           int raio, const char *caminho_dot) {
    int n = acesso->qtd_vertices;
    if (pu < 0 || pu >= n || pv < 0 || pv >= n || raio < 1) return 0;

    unsigned char *no_sub = (unsigned char *)calloc((size_t)n, sizeof(unsigned char));
    int *selecionados = (int *)malloc((size_t)n * sizeof(int));
    if (no_sub == NULL || selecionados == NULL) {
        free(no_sub);
        free(selecionados);
        return 0;
    }

    int qtd = 0;
    expandir_lado_ponte(acesso, pu, pu, pv, raio, MAX_NOS_LADO_PONTE, no_sub, selecionados, &qtd);
    expandir_lado_ponte(acesso, pv, pu, pv, raio, MAX_NOS_LADO_PONTE, no_sub, selecionados, &qtd);

    FILE *fp = abrir_arquivo_saida(caminho_dot);
    if (fp == NULL) {
        free(no_sub);
        free(selecionados);
        return 0;
    }

    dot_iniciar_grafo(fp, "PonteCritica", 0);

    for (int i = 0; i < qtd; i++) {
        int v = selecionados[i];
        const char *code = acesso->obter_dados_estacao(acesso->grafo, v)->code;
        if (v == pu || v == pv) {
            dot_escrever_vertice_destaque(fp, code, "mistyrose", "red", "black");
        } else {
            dot_escrever_vertice_padrao(fp, code);
        }
    }

    fprintf(fp, "\n");
    for (int i = 0; i < qtd; i++) {
        int u = selecionados[i];
        const char *code_u = acesso->obter_dados_estacao(acesso->grafo, u)->code;
        CursorVizinhos cursor;
        for (int v = acesso->iniciar_vizinhos(acesso->grafo, u, &cursor);
             v >= 0;
             v = acesso->proximo_vizinho(acesso->grafo, u, &cursor)) {
            if (no_sub[v] && u < v) {
                const char *code_v = acesso->obter_dados_estacao(acesso->grafo, v)->code;
                int eh_ponte = (u == pu && v == pv) || (u == pv && v == pu);
                if (eh_ponte) {
                    dot_escrever_aresta(fp, code_u, code_v, 0, "dashed", "red", NULL);
                } else {
                    dot_escrever_aresta(fp, code_u, code_v, 0, NULL, NULL, NULL);
                }
            }
        }
    }

    dot_finalizar_grafo(fp);
    fclose(fp);

    free(no_sub);
    free(selecionados);
    return 1;
}

/* Gera o .dot de um componente biconexo destacando eventuais vertices de articulacao. */
static int gerar_dot_biconexo(const AcessoGrafo *acesso, const ResultadoBiconexo *resultado,
                              int idx_comp, const char *caminho_dot) {
    int n = acesso->qtd_vertices;
    if (resultado == NULL || idx_comp < 0 || idx_comp >= resultado->qtd_componentes) return 0;

    const ComponenteBiconexo *comp = &resultado->componentes[idx_comp];
    unsigned char *presente = (unsigned char *)calloc((size_t)n, sizeof(unsigned char));
    unsigned char *externo_declarado = (unsigned char *)calloc((size_t)n, sizeof(unsigned char));
    int *vizinho_externo = (int *)malloc((size_t)n * sizeof(int));
    if (presente == NULL || externo_declarado == NULL || vizinho_externo == NULL) {
        free(presente);
        free(externo_declarado);
        free(vizinho_externo);
        return 0;
    }

    for (int i = 0; i < n; i++) vizinho_externo[i] = -1;

    for (int i = 0; i < comp->qtd_arestas; i++) {
        int u = comp->arestas[i].u;
        int v = comp->arestas[i].v;
        if (u >= 0 && u < n) presente[u] = 1;
        if (v >= 0 && v < n) presente[v] = 1;
    }

    FILE *fp = abrir_arquivo_saida(caminho_dot);
    if (fp == NULL) {
        free(presente);
        free(externo_declarado);
        free(vizinho_externo);
        return 0;
    }

    dot_iniciar_grafo(fp, "ComponenteBiconexo", 0);

    for (int i = 0; i < n; i++) {
        if (!presente[i]) continue;
        const char *code = acesso->obter_dados_estacao(acesso->grafo, i)->code;
        if (resultado->articulacoes[i]) {
            CursorVizinhos cursor;
            dot_escrever_vertice_destaque(fp, code, "red", "darkred", "white");

            for (int v = acesso->iniciar_vizinhos(acesso->grafo, i, &cursor);
                 v >= 0;
                 v = acesso->proximo_vizinho(acesso->grafo, i, &cursor)) {
                if (!presente[v]) {
                    vizinho_externo[i] = v;
                    if (!externo_declarado[v]) {
                        const char *code_ext = acesso->obter_dados_estacao(acesso->grafo, v)->code;
                        dot_escrever_vertice_destaque(fp, code_ext, "lightgray", "gray", "black");
                        externo_declarado[v] = 1;
                    }
                    break;
                }
            }
        } else {
            dot_escrever_vertice_padrao(fp, code);
        }
    }

    fprintf(fp, "\n");
    for (int i = 0; i < comp->qtd_arestas; i++) {
        int u = comp->arestas[i].u;
        int v = comp->arestas[i].v;
        const char *code_u = acesso->obter_dados_estacao(acesso->grafo, u)->code;
        const char *code_v = acesso->obter_dados_estacao(acesso->grafo, v)->code;
        dot_escrever_aresta(fp, code_u, code_v, 0, NULL, NULL, NULL);
    }

    for (int i = 0; i < n; i++) {
        if (!presente[i] || vizinho_externo[i] < 0) continue;
        const char *code = acesso->obter_dados_estacao(acesso->grafo, i)->code;
        const char *code_ext = acesso->obter_dados_estacao(acesso->grafo, vizinho_externo[i])->code;
        dot_escrever_aresta(fp, code, code_ext, 0, "dashed", "gray", NULL);
    }

    dot_finalizar_grafo(fp);
    fclose(fp);

    free(presente);
    free(externo_declarado);
    free(vizinho_externo);
    return 1;
}

static int exportar_top_articulacoes_dot(const AcessoGrafo *acesso,
                                         const ResultadoBiconexo *biconexo,
                                         const char *subpasta) {
    if (biconexo == NULL || biconexo->qtd_articulacoes == 0) return 0;

    int n = acesso->qtd_vertices;
    ItemRank *rank = (ItemRank *)malloc((size_t)n * sizeof(ItemRank));
    if (rank == NULL) return 0;

    int qtd = 0;
    for (int v = 0; v < n; v++) {
        if (biconexo->articulacoes[v]) {
            rank[qtd].indice = v;
            rank[qtd].pontuacao = grau_vertice(acesso, v);
            qtd++;
        }
    }
    qsort(rank, (size_t)qtd, sizeof(ItemRank), comparar_rank_desc);

    int limite = qtd < TOPOLOGIA_TOP_N ? qtd : TOPOLOGIA_TOP_N;
    int gerados = 0;
    for (int i = 0; i < limite; i++) {
        int v = rank[i].indice;
        const char *code = acesso->obter_dados_estacao(acesso->grafo, v)->code;
        char caminho[TAMANHO_CAMINHO];
        snprintf(caminho, sizeof(caminho), "output/%s/articulacoes/articulacao_%s.dot",
                 subpasta, code);
        if (gerar_dot_articulacao(acesso, v, TOPOLOGIA_RAIO_PADRAO, caminho)) {
            printf("  %s\n", caminho);
            gerados++;
        }
    }

    free(rank);
    return gerados;
}

static int exportar_top_pontes_dot(const AcessoGrafo *acesso,
                                   const ListaPontes *pontes,
                                   const char *subpasta) {
    if (pontes == NULL || pontes->quantidade == 0) return 0;

    int qtd = pontes->quantidade;
    ItemRank *rank = (ItemRank *)malloc((size_t)qtd * sizeof(ItemRank));
    if (rank == NULL) return 0;

    /* Prioriza pontes cujos dois lados tenham grau > 1 (mais ilustrativas visualmente) */
    for (int i = 0; i < qtd; i++) {
        int gu = grau_vertice(acesso, pontes->itens[i].u);
        int gv = grau_vertice(acesso, pontes->itens[i].v);
        int bonus = (gu > 1 && gv > 1) ? 1000 : 0;
        rank[i].indice = i;
        rank[i].pontuacao = bonus + gu + gv;
    }
    qsort(rank, (size_t)qtd, sizeof(ItemRank), comparar_rank_desc);

    int limite = qtd < TOPOLOGIA_TOP_N ? qtd : TOPOLOGIA_TOP_N;
    int gerados = 0;
    for (int i = 0; i < limite; i++) {
        Ponte p = pontes->itens[rank[i].indice];
        const char *code_u = acesso->obter_dados_estacao(acesso->grafo, p.u)->code;
        const char *code_v = acesso->obter_dados_estacao(acesso->grafo, p.v)->code;
        char caminho[TAMANHO_CAMINHO];
        snprintf(caminho, sizeof(caminho), "output/%s/pontes/ponte_%s_%s.dot",
                 subpasta, code_u, code_v);
        if (gerar_dot_ponte(acesso, p.u, p.v, TOPOLOGIA_RAIO_PADRAO, caminho)) {
            printf("  %s\n", caminho);
            gerados++;
        }
    }

    free(rank);
    return gerados;
}

static int exportar_top_biconexos_dot(const AcessoGrafo *acesso,
                                      const ResultadoBiconexo *biconexo,
                                      const char *subpasta) {
    if (biconexo == NULL || biconexo->qtd_componentes == 0) return 0;

    int qtd = biconexo->qtd_componentes;
    ItemRank *rank = (ItemRank *)malloc((size_t)qtd * sizeof(ItemRank));
    if (rank == NULL) return 0;

    int elegiveis = 0;
    /* Prioriza componentes nao-triviais legiveis (> 2 arestas e <= MAX_ARESTAS_COMP_LEGIVEL) */
    for (int i = 0; i < qtd; i++) {
        int m = biconexo->componentes[i].qtd_arestas;
        if (m > 2) {
            int bonus = (m <= MAX_ARESTAS_COMP_LEGIVEL) ? 100000 : 0;
            rank[elegiveis].indice = i;
            rank[elegiveis].pontuacao = bonus + m;
            elegiveis++;
        }
    }

    if (elegiveis == 0) {
        for (int i = 0; i < qtd; i++) {
            rank[elegiveis].indice = i;
            rank[elegiveis].pontuacao = biconexo->componentes[i].qtd_arestas;
            elegiveis++;
        }
    }

    qsort(rank, (size_t)elegiveis, sizeof(ItemRank), comparar_rank_desc);

    int limite = elegiveis < TOPOLOGIA_TOP_N ? elegiveis : TOPOLOGIA_TOP_N;
    int gerados = 0;
    for (int i = 0; i < limite; i++) {
        int idx_comp = rank[i].indice;
        char caminho[TAMANHO_CAMINHO];
        snprintf(caminho, sizeof(caminho), "output/%s/biconexos/biconexo_%d.dot",
                 subpasta, idx_comp + 1);
        if (gerar_dot_biconexo(acesso, biconexo, idx_comp, caminho)) {
            printf("  %s (%d arestas)\n", caminho, biconexo->componentes[idx_comp].qtd_arestas);
            gerados++;
        }
    }

    free(rank);
    return gerados;
}

/* ====================== Exportacoes padrao por modulo ====================== */

int exportar_articulacoes_padrao_lista(GrafoLista *grafo) {
    if (grafo == NULL) return 0;
    char txt_path[] = "output/lista/articulacoes/articulacoes.txt";
    ResultadoBiconexo *biconexo = encontrar_biconexos_lista(grafo);
    if (biconexo == NULL) {
        printf("\nFalha ao calcular vertices de articulacao.\n");
        return 0;
    }
    AcessoGrafo acesso = criar_acesso_lista(grafo);
    exportar_vertices_articulacao_lista(grafo, biconexo, txt_path);
    printf("\nVertices de articulacao encontrados: %d\n", biconexo->qtd_articulacoes);
    printf("Arquivos gerados (lista):\n  %s\n", txt_path);
    exportar_top_articulacoes_dot(&acesso, biconexo, "lista");
    liberar_resultado_biconexo(&biconexo);
    return 1;
}

int exportar_articulacoes_padrao_matriz(GrafoMatriz *grafo) {
    if (grafo == NULL) return 0;
    char txt_path[] = "output/matriz/articulacoes/articulacoes.txt";
    ResultadoBiconexo *biconexo = encontrar_biconexos(grafo);
    if (biconexo == NULL) {
        printf("\nFalha ao calcular vertices de articulacao.\n");
        return 0;
    }
    AcessoGrafo acesso = criar_acesso_matriz(grafo);
    exportar_vertices_articulacao_matriz(grafo, biconexo, txt_path);
    printf("\nVertices de articulacao encontrados: %d\n", biconexo->qtd_articulacoes);
    printf("Arquivos gerados (matriz):\n  %s\n", txt_path);
    exportar_top_articulacoes_dot(&acesso, biconexo, "matriz");
    liberar_resultado_biconexo(&biconexo);
    return 1;
}

int exportar_pontes_padrao_lista(GrafoLista *grafo) {
    if (grafo == NULL) return 0;
    char txt_path[] = "output/lista/pontes/pontes.txt";
    ListaPontes *pontes = encontrar_pontes_lista(grafo);
    if (pontes == NULL) {
        printf("\nFalha ao calcular pontes.\n");
        return 0;
    }
    AcessoGrafo acesso = criar_acesso_lista(grafo);
    exportar_pontes_lista(grafo, pontes, txt_path);
    printf("\nPontes encontradas: %d\n", pontes->quantidade);
    printf("Arquivos gerados (lista):\n  %s\n", txt_path);
    exportar_top_pontes_dot(&acesso, pontes, "lista");
    liberar_pontes(pontes);
    return 1;
}

int exportar_pontes_padrao_matriz(GrafoMatriz *grafo) {
    if (grafo == NULL) return 0;
    char txt_path[] = "output/matriz/pontes/pontes.txt";
    ListaPontes *pontes = encontrar_pontes_matriz(grafo);
    if (pontes == NULL) {
        printf("\nFalha ao calcular pontes.\n");
        return 0;
    }
    AcessoGrafo acesso = criar_acesso_matriz(grafo);
    exportar_pontes_matriz(grafo, pontes, txt_path);
    printf("\nPontes encontradas: %d\n", pontes->quantidade);
    printf("Arquivos gerados (matriz):\n  %s\n", txt_path);
    exportar_top_pontes_dot(&acesso, pontes, "matriz");
    liberar_pontes(pontes);
    return 1;
}

int exportar_biconexos_padrao_lista(GrafoLista *grafo) {
    if (grafo == NULL) return 0;
    char txt_path[] = "output/lista/biconexos/biconexos.txt";
    ResultadoBiconexo *biconexo = encontrar_biconexos_lista(grafo);
    if (biconexo == NULL) {
        printf("\nFalha ao calcular componentes biconexos.\n");
        return 0;
    }
    AcessoGrafo acesso = criar_acesso_lista(grafo);
    exportar_componentes_biconexos_lista(grafo, biconexo, txt_path);
    printf("\nComponentes biconexos encontrados: %d\n", biconexo->qtd_componentes);
    printf("Arquivos gerados (lista):\n  %s\n", txt_path);
    exportar_top_biconexos_dot(&acesso, biconexo, "lista");
    liberar_resultado_biconexo(&biconexo);
    return 1;
}

int exportar_biconexos_padrao_matriz(GrafoMatriz *grafo) {
    if (grafo == NULL) return 0;
    char txt_path[] = "output/matriz/biconexos/biconexos.txt";
    ResultadoBiconexo *biconexo = encontrar_biconexos(grafo);
    if (biconexo == NULL) {
        printf("\nFalha ao calcular componentes biconexos.\n");
        return 0;
    }
    AcessoGrafo acesso = criar_acesso_matriz(grafo);
    exportar_componentes_biconexos_matriz(grafo, biconexo, txt_path);
    printf("\nComponentes biconexos encontrados: %d\n", biconexo->qtd_componentes);
    printf("Arquivos gerados (matriz):\n  %s\n", txt_path);
    exportar_top_biconexos_dot(&acesso, biconexo, "matriz");
    liberar_resultado_biconexo(&biconexo);
    return 1;
}

/* ====================== Exportacao consolidada padrao ====================== */

void exportar_topologia_lista(GrafoLista *grafo) {
    char arquivo_biconexo[] = "output/lista/biconexos/biconexos.txt";
    char arquivo_articulacoes[] = "output/lista/articulacoes/articulacoes.txt";
    char arquivo_pontes[] = "output/lista/pontes/pontes.txt";
    ResultadoBiconexo *biconexo = encontrar_biconexos_lista(grafo);
    ListaPontes *pontes = encontrar_pontes_lista(grafo);

    if (biconexo == NULL || pontes == NULL) {
        printf("\nFalha ao calcular a topologia da malha.\n");
    } else {
        AcessoGrafo acesso = criar_acesso_lista(grafo);
        exportar_componentes_biconexos_lista(grafo, biconexo, arquivo_biconexo);
        exportar_vertices_articulacao_lista(grafo, biconexo, arquivo_articulacoes);
        exportar_pontes_lista(grafo, pontes, arquivo_pontes);

        printf("\nComponentes biconexos: %d", biconexo->qtd_componentes);
        printf("\nVertices de articulacao: %d", biconexo->qtd_articulacoes);
        printf("\nPontes: %d\n", pontes->quantidade);
        printf("\nArquivos gerados (lista):\n");
        printf("  %s\n", arquivo_articulacoes);
        exportar_top_articulacoes_dot(&acesso, biconexo, "lista");
        printf("  %s\n", arquivo_pontes);
        exportar_top_pontes_dot(&acesso, pontes, "lista");
        printf("  %s\n", arquivo_biconexo);
        exportar_top_biconexos_dot(&acesso, biconexo, "lista");
    }

    liberar_resultado_biconexo(&biconexo);
    liberar_pontes(pontes);
}

void exportar_topologia_matriz(GrafoMatriz *grafo) {
    char arquivo_biconexo[] = "output/matriz/biconexos/biconexos.txt";
    char arquivo_articulacoes[] = "output/matriz/articulacoes/articulacoes.txt";
    char arquivo_pontes[] = "output/matriz/pontes/pontes.txt";
    ResultadoBiconexo *biconexo = encontrar_biconexos(grafo);
    ListaPontes *pontes = encontrar_pontes_matriz(grafo);

    if (biconexo == NULL || pontes == NULL) {
        printf("\nFalha ao calcular a topologia da malha.\n");
    } else {
        AcessoGrafo acesso = criar_acesso_matriz(grafo);
        exportar_componentes_biconexos_matriz(grafo, biconexo, arquivo_biconexo);
        exportar_vertices_articulacao_matriz(grafo, biconexo, arquivo_articulacoes);
        exportar_pontes_matriz(grafo, pontes, arquivo_pontes);

        printf("\nComponentes biconexos: %d", biconexo->qtd_componentes);
        printf("\nVertices de articulacao: %d", biconexo->qtd_articulacoes);
        printf("\nPontes: %d\n", pontes->quantidade);
        printf("\nArquivos gerados (matriz):\n");
        printf("  %s\n", arquivo_articulacoes);
        exportar_top_articulacoes_dot(&acesso, biconexo, "matriz");
        printf("  %s\n", arquivo_pontes);
        exportar_top_pontes_dot(&acesso, pontes, "matriz");
        printf("  %s\n", arquivo_biconexo);
        exportar_top_biconexos_dot(&acesso, biconexo, "matriz");
    }

    liberar_resultado_biconexo(&biconexo);
    liberar_pontes(pontes);
}

/* ====================== Exportacoes especificas sob demanda ====================== */

static int exportar_articulacao_especifica(const AcessoGrafo *acesso,
                                           ResultadoBiconexo *biconexo,
                                           const char *subpasta,
                                           const char *codigo, int raio) {
    if (biconexo == NULL || codigo == NULL || codigo[0] == '\0') return 0;
    if (raio < 1) raio = TOPOLOGIA_RAIO_PADRAO;

    int idx = buscar_indice_estacao(acesso, codigo);
    if (idx < 0) {
        printf("\nEstacao '%s' nao encontrada na malha.\n", codigo);
        return 0;
    }

    if (!biconexo->articulacoes[idx]) {
        printf("\nA estacao '%s' existe, mas NAO e um vertice de articulacao.\n", codigo);
        if (biconexo->qtd_articulacoes > 0) {
            int mostrados = 0;
            printf("Exemplos de vertices de articulacao validos:");
            for (int i = 0; i < acesso->qtd_vertices && mostrados < 5; i++) {
                if (biconexo->articulacoes[i]) {
                    printf(" %s", acesso->obter_dados_estacao(acesso->grafo, i)->code);
                    mostrados++;
                }
            }
            printf("\n");
        }
        return 0;
    }

    char caminho[TAMANHO_CAMINHO];
    snprintf(caminho, sizeof(caminho), "output/%s/articulacoes/articulacao_%s.dot", subpasta, codigo);
    if (!gerar_dot_articulacao(acesso, idx, raio, caminho)) {
        printf("\nFalha ao exportar arquivo .dot da articulacao '%s'.\n", codigo);
        return 0;
    }

    printf("\nVertice de articulacao '%s' exportado (raio %d):\n  %s\n", codigo, raio, caminho);
    return 1;
}

int exportar_articulacao_especifica_lista(GrafoLista *grafo, const char *codigo, int raio) {
    if (grafo == NULL) return 0;
    ResultadoBiconexo *biconexo = encontrar_biconexos_lista(grafo);
    if (biconexo == NULL) return 0;
    AcessoGrafo acesso = criar_acesso_lista(grafo);
    int ok = exportar_articulacao_especifica(&acesso, biconexo, "lista", codigo, raio);
    liberar_resultado_biconexo(&biconexo);
    return ok;
}

int exportar_articulacao_especifica_matriz(GrafoMatriz *grafo, const char *codigo, int raio) {
    if (grafo == NULL) return 0;
    ResultadoBiconexo *biconexo = encontrar_biconexos(grafo);
    if (biconexo == NULL) return 0;
    AcessoGrafo acesso = criar_acesso_matriz(grafo);
    int ok = exportar_articulacao_especifica(&acesso, biconexo, "matriz", codigo, raio);
    liberar_resultado_biconexo(&biconexo);
    return ok;
}

static int exportar_ponte_especifica(const AcessoGrafo *acesso,
                                     ListaPontes *pontes,
                                     const char *subpasta,
                                     const char *codigo_u, const char *codigo_v,
                                     int raio) {
    if (pontes == NULL || codigo_u == NULL || codigo_v == NULL) return 0;
    if (raio < 1) raio = TOPOLOGIA_RAIO_PADRAO;

    int u = buscar_indice_estacao(acesso, codigo_u);
    int v = buscar_indice_estacao(acesso, codigo_v);
    if (u < 0 || v < 0) {
        printf("\nEstacao '%s' ou '%s' nao encontrada na malha.\n", codigo_u, codigo_v);
        return 0;
    }

    int encontrada = 0;
    for (int i = 0; i < pontes->quantidade; i++) {
        Ponte p = pontes->itens[i];
        if ((p.u == u && p.v == v) || (p.u == v && p.v == u)) {
            encontrada = 1;
            break;
        }
    }

    if (!encontrada) {
        printf("\nA aresta (%s -- %s) NAO e uma ponte na malha.\n", codigo_u, codigo_v);
        if (pontes->quantidade > 0) {
            int exemplos = pontes->quantidade < 5 ? pontes->quantidade : 5;
            printf("Exemplos de pontes validas:\n");
            for (int i = 0; i < exemplos; i++) {
                printf("  %s -- %s\n",
                       acesso->obter_dados_estacao(acesso->grafo, pontes->itens[i].u)->code,
                       acesso->obter_dados_estacao(acesso->grafo, pontes->itens[i].v)->code);
            }
        }
        return 0;
    }

    char caminho[TAMANHO_CAMINHO];
    snprintf(caminho, sizeof(caminho), "output/%s/pontes/ponte_%s_%s.dot",
             subpasta, codigo_u, codigo_v);
    if (!gerar_dot_ponte(acesso, u, v, raio, caminho)) {
        printf("\nFalha ao exportar arquivo .dot da ponte %s -- %s.\n", codigo_u, codigo_v);
        return 0;
    }

    printf("\nPonte (%s -- %s) exportada (raio %d):\n  %s\n", codigo_u, codigo_v, raio, caminho);
    return 1;
}

int exportar_ponte_especifica_lista(GrafoLista *grafo, const char *codigo_u, const char *codigo_v, int raio) {
    if (grafo == NULL) return 0;
    ListaPontes *pontes = encontrar_pontes_lista(grafo);
    if (pontes == NULL) return 0;
    AcessoGrafo acesso = criar_acesso_lista(grafo);
    int ok = exportar_ponte_especifica(&acesso, pontes, "lista", codigo_u, codigo_v, raio);
    liberar_pontes(pontes);
    return ok;
}

int exportar_ponte_especifica_matriz(GrafoMatriz *grafo, const char *codigo_u, const char *codigo_v, int raio) {
    if (grafo == NULL) return 0;
    ListaPontes *pontes = encontrar_pontes_matriz(grafo);
    if (pontes == NULL) return 0;
    AcessoGrafo acesso = criar_acesso_matriz(grafo);
    int ok = exportar_ponte_especifica(&acesso, pontes, "matriz", codigo_u, codigo_v, raio);
    liberar_pontes(pontes);
    return ok;
}

static int exportar_biconexo_especifico(const AcessoGrafo *acesso,
                                        ResultadoBiconexo *biconexo,
                                        const char *subpasta,
                                        int id_componente) {
    if (biconexo == NULL) return 0;
    if (id_componente < 1 || id_componente > biconexo->qtd_componentes) {
        printf("\nComponente biconexo invalido. Informe um numero entre 1 e %d.\n",
               biconexo->qtd_componentes);
        return 0;
    }

    int idx = id_componente - 1;
    char caminho[TAMANHO_CAMINHO];
    snprintf(caminho, sizeof(caminho), "output/%s/biconexos/biconexo_%d.dot",
             subpasta, id_componente);
    if (!gerar_dot_biconexo(acesso, biconexo, idx, caminho)) {
        printf("\nFalha ao exportar componente biconexo #%d.\n", id_componente);
        return 0;
    }

    printf("\nComponente biconexo #%d (%d arestas) exportado:\n  %s\n",
           id_componente, biconexo->componentes[idx].qtd_arestas, caminho);
    return 1;
}

int exportar_biconexo_especifico_lista(GrafoLista *grafo, int id_componente) {
    if (grafo == NULL) return 0;
    ResultadoBiconexo *biconexo = encontrar_biconexos_lista(grafo);
    if (biconexo == NULL) return 0;
    AcessoGrafo acesso = criar_acesso_lista(grafo);
    int ok = exportar_biconexo_especifico(&acesso, biconexo, "lista", id_componente);
    liberar_resultado_biconexo(&biconexo);
    return ok;
}

int exportar_biconexo_especifico_matriz(GrafoMatriz *grafo, int id_componente) {
    if (grafo == NULL) return 0;
    ResultadoBiconexo *biconexo = encontrar_biconexos(grafo);
    if (biconexo == NULL) return 0;
    AcessoGrafo acesso = criar_acesso_matriz(grafo);
    int ok = exportar_biconexo_especifico(&acesso, biconexo, "matriz", id_componente);
    liberar_resultado_biconexo(&biconexo);
    return ok;
}

static int exportar_biconexo_por_estacao(const AcessoGrafo *acesso,
                                         ResultadoBiconexo *biconexo,
                                         const char *subpasta,
                                         const char *codigo) {
    if (biconexo == NULL || codigo == NULL || codigo[0] == '\0') return 0;

    int idx_est = buscar_indice_estacao(acesso, codigo);
    if (idx_est < 0) {
        printf("\nEstacao '%s' nao encontrada na malha.\n", codigo);
        return 0;
    }

    int gerados = 0;
    for (int c = 0; c < biconexo->qtd_componentes; c++) {
        const ComponenteBiconexo *comp = &biconexo->componentes[c];
        int contem = 0;
        for (int e = 0; e < comp->qtd_arestas; e++) {
            if (comp->arestas[e].u == idx_est || comp->arestas[e].v == idx_est) {
                contem = 1;
                break;
            }
        }
        if (contem) {
            char caminho[TAMANHO_CAMINHO];
            snprintf(caminho, sizeof(caminho), "output/%s/biconexos/biconexo_%s_%d.dot",
                     subpasta, codigo, c + 1);
            if (gerar_dot_biconexo(acesso, biconexo, c, caminho)) {
                if (gerados == 0) {
                    printf("\nComponentes biconexos contendo a estacao '%s':\n", codigo);
                }
                printf("  %s (componente #%d, %d arestas)\n", caminho, c + 1, comp->qtd_arestas);
                gerados++;
            }
        }
    }

    if (gerados == 0) {
        printf("\nA estacao '%s' nao participa de nenhum componente biconexo (estacao isolada).\n", codigo);
        return 0;
    }
    return 1;
}

int exportar_biconexo_por_estacao_lista(GrafoLista *grafo, const char *codigo) {
    if (grafo == NULL) return 0;
    ResultadoBiconexo *biconexo = encontrar_biconexos_lista(grafo);
    if (biconexo == NULL) return 0;
    AcessoGrafo acesso = criar_acesso_lista(grafo);
    int ok = exportar_biconexo_por_estacao(&acesso, biconexo, "lista", codigo);
    liberar_resultado_biconexo(&biconexo);
    return ok;
}

int exportar_biconexo_por_estacao_matriz(GrafoMatriz *grafo, const char *codigo) {
    if (grafo == NULL) return 0;
    ResultadoBiconexo *biconexo = encontrar_biconexos(grafo);
    if (biconexo == NULL) return 0;
    AcessoGrafo acesso = criar_acesso_matriz(grafo);
    int ok = exportar_biconexo_por_estacao(&acesso, biconexo, "matriz", codigo);
    liberar_resultado_biconexo(&biconexo);
    return ok;
}
