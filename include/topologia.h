#ifndef TOPOLOGIA_H
#define TOPOLOGIA_H

#include "grafo_lista.h"
#include "grafo_matriz.h"

/* Exportacao padrao completa da Fase I (.txt + top-5 .dot em output/<rep>/<modulo>/). */
void exportar_topologia_lista(GrafoLista *grafo);
void exportar_topologia_matriz(GrafoMatriz *grafo);

/* Exportacoes padrao por modulo individual (usadas tambem pelo "Exportar tudo"). */
int exportar_articulacoes_padrao_lista(GrafoLista *grafo);
int exportar_articulacoes_padrao_matriz(GrafoMatriz *grafo);

int exportar_pontes_padrao_lista(GrafoLista *grafo);
int exportar_pontes_padrao_matriz(GrafoMatriz *grafo);

int exportar_biconexos_padrao_lista(GrafoLista *grafo);
int exportar_biconexos_padrao_matriz(GrafoMatriz *grafo);

/* Exportacoes sob demanda (modo especifico). Retornam 1 em sucesso e 0 em entrada invalida/falha. */
int exportar_articulacao_especifica_lista(GrafoLista *grafo, const char *codigo, int raio);
int exportar_articulacao_especifica_matriz(GrafoMatriz *grafo, const char *codigo, int raio);

int exportar_ponte_especifica_lista(GrafoLista *grafo, const char *codigo_u, const char *codigo_v, int raio);
int exportar_ponte_especifica_matriz(GrafoMatriz *grafo, const char *codigo_u, const char *codigo_v, int raio);

int exportar_biconexo_especifico_lista(GrafoLista *grafo, int id_componente);
int exportar_biconexo_especifico_matriz(GrafoMatriz *grafo, int id_componente);

int exportar_biconexo_por_estacao_lista(GrafoLista *grafo, const char *codigo);
int exportar_biconexo_por_estacao_matriz(GrafoMatriz *grafo, const char *codigo);

#endif
