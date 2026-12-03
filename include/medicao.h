#ifndef MEDICAO_H
#define MEDICAO_H

#include <stddef.h>

#include "grafo_lista.h"
#include "grafo_matriz.h"

// Retorna um instante de tempo (em milissegundos) de um relogio monotonico
double medicao_agora_ms(void);

// Estimativa, em bytes, da memoria alocada pela representacao do grafo. 
size_t medicao_memoria_lista(const GrafoLista *grafo);
size_t medicao_memoria_matriz(const GrafoMatriz *grafo);

// Imprime no console e grava em output/
void medicao_registrar(const char *algoritmo, const char *representacao, const char *modulo, double tempo_ms, size_t memoria_bytes);

#endif
