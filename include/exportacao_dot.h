#ifndef EXPORTACAO_DOT_H
#define EXPORTACAO_DOT_H

#include <stdio.h>

/* Retorna "lista" quando eh_lista != 0, ou "matriz" caso contrario. */
const char *subpasta_representacao(int eh_lista);

/* Cria diretorios recursivamente (equivalente a mkdir -p).
 * Retorna 1 em sucesso e 0 em falha. */
int garantir_diretorio(const char *caminho);

/* Garante que o diretorio pai de um caminho de arquivo exista.
 * Retorna 1 em sucesso e 0 em falha. */
int garantir_diretorio_arquivo(const char *caminho_arquivo);

/* Abre um arquivo para escrita garantindo antes que seus diretorios pai existam. */
FILE *abrir_arquivo_saida(const char *caminho_arquivo);

/* Escreve cabecalho padronizado de um arquivo .dot (graph ou digraph). */
void dot_iniciar_grafo(FILE *fp, const char *nome, int direcionado);

/* Fecha o bloco do grafo .dot. */
void dot_finalizar_grafo(FILE *fp);

/* Declara vertice simples usando apenas o codigo da estacao. */
void dot_escrever_vertice_padrao(FILE *fp, const char *codigo);

/* Declara vertice com destaque de cor (ex.: articulacao em vermelho, origem/destino). */
void dot_escrever_vertice_destaque(FILE *fp, const char *codigo,
                                   const char *fillcolor, const char *color,
                                   const char *fontcolor);

/* Declara vertice retangular com rotulo explicito (ex.: NETWORK (CRH) na AGM). */
void dot_escrever_vertice_box(FILE *fp, const char *id, const char *label,
                              const char *fillcolor);

/* Escreve aresta nao-direcionada (--) ou direcionada (->) com estilo, cor e rotulo opcionais. */
void dot_escrever_aresta(FILE *fp, const char *origem, const char *destino,
                         int direcionado, const char *estilo, const char *cor,
                         const char *label);

#endif
