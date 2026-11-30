#ifndef SUBGRAFO_H
#define SUBGRAFO_H

#include "grafo_lista.h"
#include "grafo_matriz.h"

/* Constroi subgrafo induzido contendo apenas os vertices cujo indice 0-based
 * aparece em `indices` (tamanho `qtd_indices`), preservando dados das estacoes
 * e arestas selecionadas. Liberar com Liberar_Grafo / liberar_grafo_matriz. */
GrafoLista *construir_subgrafo_lista(GrafoLista *grafo, const int *indices, int qtd_indices);
GrafoMatriz *construir_subgrafo_matriz(GrafoMatriz *grafo, const int *indices, int qtd_indices);

/* Selecao por estacao central (codigo) + raio de busca em largura (BFS).
 * Retorna 1 em sucesso e 0 em selecao invalida/vazia ou falha. */
int exportar_subgrafo_por_estacao_lista(GrafoLista *grafo, const char *codigo_central, int raio);
int exportar_subgrafo_por_estacao_matriz(GrafoMatriz *grafo, const char *codigo_central, int raio);

/* Selecao por lista de codigos separados por virgula, ponto-e-virgula ou espaco.
 * Retorna 1 em sucesso e 0 em selecao invalida/vazia ou falha. */
int exportar_subgrafo_por_codigos_lista(GrafoLista *grafo, const char *codigos_texto);
int exportar_subgrafo_por_codigos_matriz(GrafoMatriz *grafo, const char *codigos_texto);

/* Selecao por intervalo inclusivo de vertices (1-based: [inicio, fim]).
 * Retorna 1 em sucesso e 0 em intervalo invalido ou falha. */
int exportar_subgrafo_por_intervalo_lista(GrafoLista *grafo, int inicio, int fim);
int exportar_subgrafo_por_intervalo_matriz(GrafoMatriz *grafo, int inicio, int fim);

/* Exporta um subgrafo padrao de demonstracao (estacao AAP, raio 2). */
int exportar_subgrafo_padrao_lista(GrafoLista *grafo);
int exportar_subgrafo_padrao_matriz(GrafoMatriz *grafo);

#endif
