#include "exportacao_dot.h"

#include <errno.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#define CRIAR_DIR(caminho) _mkdir(caminho)
#else
#include <sys/stat.h>
#include <sys/types.h>
#define CRIAR_DIR(caminho) mkdir((caminho), 0777)
#endif

#define TAMANHO_CAMINHO_MAX 512

const char *subpasta_representacao(int eh_lista) {
    return eh_lista ? "lista" : "matriz";
}

int garantir_diretorio(const char *caminho) {
    char buffer[TAMANHO_CAMINHO_MAX];
    size_t len;

    if (caminho == NULL || caminho[0] == '\0') return 1;

    len = strlen(caminho);
    if (len >= sizeof(buffer)) return 0;

    memcpy(buffer, caminho, len + 1);

    /* Remove barras finais redundantes */
    while (len > 1 && (buffer[len - 1] == '/' || buffer[len - 1] == '\\')) {
        buffer[--len] = '\0';
    }

    for (size_t i = 1; i < len; i++) {
        if (buffer[i] == '/' || buffer[i] == '\\') {
            char separador = buffer[i];
            buffer[i] = '\0';
            if (buffer[0] != '\0' && strcmp(buffer, ".") != 0 && strcmp(buffer, "..") != 0) {
                if (CRIAR_DIR(buffer) != 0 && errno != EEXIST) {
                    return 0;
                }
            }
            buffer[i] = separador;
        }
    }

    if (strcmp(buffer, ".") == 0 || strcmp(buffer, "..") == 0) {
        return 1;
    }

    return CRIAR_DIR(buffer) == 0 || errno == EEXIST;
}

int garantir_diretorio_arquivo(const char *caminho_arquivo) {
    char diretorio[TAMANHO_CAMINHO_MAX];
    const char *ultima_barra;
    size_t len;

    if (caminho_arquivo == NULL || caminho_arquivo[0] == '\0') return 0;

    ultima_barra = strrchr(caminho_arquivo, '/');
#ifdef _WIN32
    {
        const char *ultima_invertida = strrchr(caminho_arquivo, '\\');
        if (ultima_invertida != NULL && (ultima_barra == NULL || ultima_invertida > ultima_barra)) {
            ultima_barra = ultima_invertida;
        }
    }
#endif

    if (ultima_barra == NULL) return 1;

    len = (size_t)(ultima_barra - caminho_arquivo);
    if (len == 0) return 1;
    if (len >= sizeof(diretorio)) return 0;

    memcpy(diretorio, caminho_arquivo, len);
    diretorio[len] = '\0';
    return garantir_diretorio(diretorio);
}

FILE *abrir_arquivo_saida(const char *caminho_arquivo) {
    if (!garantir_diretorio_arquivo(caminho_arquivo)) return NULL;
    return fopen(caminho_arquivo, "w");
}

void dot_iniciar_grafo(FILE *fp, const char *nome, int direcionado) {
    if (fp == NULL) return;
    fprintf(fp, "%s %s {\n", direcionado ? "digraph" : "graph",
            (nome != NULL && nome[0] != '\0') ? nome : "G");
    fprintf(fp, "  node [shape=circle, style=filled, fillcolor=white, color=black];\n");
    fprintf(fp, "  edge [color=black];\n");
}

void dot_finalizar_grafo(FILE *fp) {
    if (fp == NULL) return;
    fprintf(fp, "}\n");
}

void dot_escrever_vertice_padrao(FILE *fp, const char *codigo) {
    if (fp == NULL || codigo == NULL) return;
    fprintf(fp, "  \"%s\" [shape=circle, style=filled, fillcolor=white, color=black];\n", codigo);
}

void dot_escrever_vertice_destaque(FILE *fp, const char *codigo,
                                   const char *fillcolor, const char *color,
                                   const char *fontcolor) {
    if (fp == NULL || codigo == NULL) return;
    fprintf(fp, "  \"%s\" [shape=circle, style=filled, fillcolor=\"%s\", color=\"%s\"",
            codigo,
            fillcolor != NULL ? fillcolor : "red",
            color != NULL ? color : "darkred");
    if (fontcolor != NULL && fontcolor[0] != '\0') {
        fprintf(fp, ", fontcolor=\"%s\"", fontcolor);
    }
    fprintf(fp, "];\n");
}

void dot_escrever_vertice_box(FILE *fp, const char *id, const char *label,
                              const char *fillcolor) {
    if (fp == NULL || id == NULL) return;
    fprintf(fp, "  \"%s\" [label=\"%s\", shape=box, style=filled, fillcolor=\"%s\", color=black];\n",
            id,
            label != NULL ? label : id,
            fillcolor != NULL ? fillcolor : "lightgray");
}

void dot_escrever_aresta(FILE *fp, const char *origem, const char *destino,
                         int direcionado, const char *estilo, const char *cor,
                         const char *label) {
    int tem_attr = 0;

    if (fp == NULL || origem == NULL || destino == NULL) return;

    fprintf(fp, "  \"%s\" %s \"%s\"", origem, direcionado ? "->" : "--", destino);

    if ((estilo != NULL && estilo[0] != '\0') ||
        (cor != NULL && cor[0] != '\0') ||
        (label != NULL && label[0] != '\0')) {
        fprintf(fp, " [");
        if (estilo != NULL && estilo[0] != '\0') {
            fprintf(fp, "style=%s", estilo);
            tem_attr = 1;
        }
        if (cor != NULL && cor[0] != '\0') {
            fprintf(fp, "%scolor=\"%s\"", tem_attr ? ", " : "", cor);
            tem_attr = 1;
        }
        if (label != NULL && label[0] != '\0') {
            fprintf(fp, "%slabel=\"%s\"", tem_attr ? ", " : "", label);
        }
        fprintf(fp, "]");
    }

    fprintf(fp, ";\n");
}
