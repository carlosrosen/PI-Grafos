#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "agm.h"
#include "dijkstra.h"
#include "exportacao_dot.h"
#include "grafo_lista.h"
#include "grafo_matriz.h"
#include "subgrafo.h"
#include "topologia.h"

#define TAMANHO_LINHA 256
#define TAMANHO_CODIGO 16
#define TAMANHO_NOME_ARQUIVO 64

typedef enum {
    LISTA,
    MATRIZ
} Representacao;

typedef struct {
    Representacao representacao;
    GrafoLista *lista;
    GrafoMatriz *matriz;
} EstadoGrafos;

static const char *nome_representacao(Representacao representacao){
    return representacao == MATRIZ ? "Matriz de adjacencia" : "Lista de adjacencia";
}

static const char *pasta_representacao(Representacao representacao){
    return subpasta_representacao(representacao == LISTA);
}

static void limpar_tela(void){
#ifdef _WIN32
    system("cls");
#else
    printf("\033[2J\033[H");
    fflush(stdout);
#endif
}

static void limpar_entrada(void){
    int caractere;
    while ((caractere = getchar()) != '\n' && caractere != EOF){}
}

static int ler_opcao(int minimo, int maximo){
    char linha[TAMANHO_LINHA];
    char *fim;
    long valor;

    while (1){
        printf("\nEscolha uma opcao: ");
        fflush(stdout);

        if (fgets(linha, sizeof linha, stdin) == NULL){
            printf("\nEntrada encerrada.\n");
            return -1;
        }

        if (strchr(linha, '\n') == NULL && !feof(stdin)){
            limpar_entrada();
        } else{
            valor = strtol(linha, &fim, 10);

            if (fim != linha){
                while (*fim == ' ' || *fim == '\t' ||
                       *fim == '\r' || *fim == '\n'){
                    fim++;
                }

                if (*fim == '\0' && valor >= minimo && valor <= maximo){
                    return (int)valor;
                }
            }
        }

        printf("Opcao invalida. Digite um numero entre %d e %d.\n", minimo, maximo);
    }
}

/* Retorna -1 no EOF, 0 para linha vazia ou longa demais e 1 em caso de sucesso. */
static int ler_texto(const char *mensagem, char *destino, size_t tamanho){
    char linha[TAMANHO_LINHA];

    printf("%s", mensagem);
    fflush(stdout);

    if (fgets(linha, sizeof linha, stdin) == NULL){
        return -1;
    }

    if (strchr(linha, '\n') == NULL && !feof(stdin)){
        limpar_entrada();
    }

    linha[strcspn(linha, "\r\n")] = '\0';

    if (linha[0] == '\0' || strlen(linha) >= tamanho){
        return 0;
    }

    strcpy(destino, linha);
    return 1;
}

/* Le um inteiro com valor padrao opcional se o usuario apenas pressionar ENTER.
 * Retorna -1 em EOF, 0 se invalido e 1 em sucesso. */
static int ler_inteiro(const char *mensagem, int *valor_out, int permite_padrao, int padrao){
    char linha[TAMANHO_LINHA];
    char *fim;
    long valor;

    printf("%s", mensagem);
    fflush(stdout);

    if (fgets(linha, sizeof linha, stdin) == NULL){
        return -1;
    }

    if (strchr(linha, '\n') == NULL && !feof(stdin)){
        limpar_entrada();
    }

    linha[strcspn(linha, "\r\n")] = '\0';
    if (linha[0] == '\0'){
        if (permite_padrao){
            *valor_out = padrao;
            return 1;
        }
        return 0;
    }

    valor = strtol(linha, &fim, 10);
    if (fim == linha) return 0;
    while (*fim == ' ' || *fim == '\t') fim++;
    if (*fim != '\0') return 0;

    *valor_out = (int)valor;
    return 1;
}

static void pausar(void){
    printf("\nPressione ENTER para continuar...");
    fflush(stdout);
    limpar_entrada();
}

static void trocar_representacao(Representacao *representacao){
    *representacao = *representacao == LISTA ? MATRIZ : LISTA;
}

static void liberar_grafos(EstadoGrafos *estado){
    if (estado->lista != NULL){
        Liberar_Grafo(estado->lista);
        estado->lista = NULL;
    }
    if (estado->matriz != NULL){
        liberar_grafo_matriz(&estado->matriz);
        estado->matriz = NULL;
    }
}

static int inicializar_grafos(EstadoGrafos *estado){
    estado->lista = inicializar_grafo_lista("./dataset/stations.csv", "./dataset/edges.csv");
    estado->matriz = inicializar_grafo_matriz("./dataset/stations.csv", "./dataset/edges.csv");
    if (estado->lista == NULL || estado->matriz == NULL){
        liberar_grafos(estado);
        return 0;
    }
    return 1;
}

/* ====================== Acoes por modulo ====================== */

static void exportar_estrutura_ativa(EstadoGrafos *estado){
    if (estado->representacao == LISTA){
        exportar_estrutura_lista(estado->lista);
    } else{
        exportar_estrutura_matriz(estado->matriz);
    }
}

static int exportar_estrutura_personalizada(EstadoGrafos *estado){
    char nome[TAMANHO_NOME_ARQUIVO];
    char txt_path[256];
    char dot_path[256];
    int status = ler_texto("Nome base dos arquivos (ex.: malha_completa): ", nome, sizeof nome);
    if (status < 0) return -1;
    if (status == 0){
        printf("Nome invalido.\n");
        return 0;
    }

    const char *rep = pasta_representacao(estado->representacao);
    snprintf(txt_path, sizeof txt_path, "output/%s/estrutura/%s.txt", rep, nome);
    snprintf(dot_path, sizeof dot_path, "output/%s/estrutura/%s.dot", rep, nome);

    if (estado->representacao == LISTA){
        imprimir_lista(estado->lista, txt_path);
        imprimir_lista_dot(estado->lista, dot_path);
    } else{
        imprimir_matriz(estado->matriz, txt_path);
        imprimir_matriz_dot(estado->matriz, dot_path);
    }

    printf("\nEstrutura (%s) exportada para:\n  %s\n  %s\n", rep, txt_path, dot_path);
    return 1;
}

static int executar_subgrafo_por_estacao(EstadoGrafos *estado){
    char codigo[TAMANHO_CODIGO];
    int raio = 2;
    int status = ler_texto("\nCodigo da estacao central (ex.: AAP): ", codigo, sizeof codigo);
    if (status < 0) return -1;
    if (status == 0){
        printf("Codigo invalido.\n");
        return 0;
    }

    status = ler_inteiro("Raio BFS [ENTER para padrao 2]: ", &raio, 1, 2);
    if (status < 0) return -1;
    if (status == 0 || raio < 0){
        printf("Raio invalido. Informe um inteiro >= 0.\n");
        return 0;
    }

    if (estado->representacao == LISTA){
        return exportar_subgrafo_por_estacao_lista(estado->lista, codigo, raio);
    }
    return exportar_subgrafo_por_estacao_matriz(estado->matriz, codigo, raio);
}

static int executar_subgrafo_por_codigos(EstadoGrafos *estado){
    char lista_codigos[TAMANHO_LINHA];
    int status = ler_texto("\nCodigos das estacoes (separados por virgula ou espaco): ",
                           lista_codigos, sizeof lista_codigos);
    if (status < 0) return -1;
    if (status == 0){
        printf("Lista de codigos vazia ou longa demais.\n");
        return 0;
    }

    if (estado->representacao == LISTA){
        return exportar_subgrafo_por_codigos_lista(estado->lista, lista_codigos);
    }
    return exportar_subgrafo_por_codigos_matriz(estado->matriz, lista_codigos);
}

static int executar_subgrafo_por_intervalo(EstadoGrafos *estado){
    int inicio = 0, fim = 0;
    int total = estado->representacao == LISTA ? (int)estado->lista->qtd_no
                                               : estado->matriz->qtd_estacoes;
    printf("\nTotal de vertices disponiveis: 1 a %d\n", total);

    int status = ler_inteiro("Indice inicial (1-based): ", &inicio, 0, 1);
    if (status < 0) return -1;
    if (status == 0){
        printf("Indice inicial invalido.\n");
        return 0;
    }

    status = ler_inteiro("Indice final (1-based): ", &fim, 0, total);
    if (status < 0) return -1;
    if (status == 0){
        printf("Indice final invalido.\n");
        return 0;
    }

    if (estado->representacao == LISTA){
        return exportar_subgrafo_por_intervalo_lista(estado->lista, inicio, fim);
    }
    return exportar_subgrafo_por_intervalo_matriz(estado->matriz, inicio, fim);
}

static int executar_subgrafo_personalizado(EstadoGrafos *estado){
    printf("\nCriterio de selecao do subgrafo:\n");
    printf("[1] Por estacao/codigo central e raio (BFS)\n");
    printf("[2] Por lista de codigos de estacoes\n");
    printf("[3] Por intervalo de vertices\n");
    printf("[0] Cancelar\n");

    int op = ler_opcao(0, 3);
    if (op < 0) return -1;
    if (op == 1) return executar_subgrafo_por_estacao(estado);
    if (op == 2) return executar_subgrafo_por_codigos(estado);
    if (op == 3) return executar_subgrafo_por_intervalo(estado);
    return 0;
}

static int executar_articulacao_especifica(EstadoGrafos *estado){
    char codigo[TAMANHO_CODIGO];
    int raio = 2;
    int status = ler_texto("\nCodigo da estacao (vertice de articulacao): ", codigo, sizeof codigo);
    if (status < 0) return -1;
    if (status == 0){
        printf("Codigo invalido.\n");
        return 0;
    }

    status = ler_inteiro("Raio BFS da vizinhanca [ENTER para padrao 2]: ", &raio, 1, 2);
    if (status < 0) return -1;
    if (status == 0 || raio < 1){
        printf("Raio invalido. Informe um inteiro >= 1.\n");
        return 0;
    }

    if (estado->representacao == LISTA){
        return exportar_articulacao_especifica_lista(estado->lista, codigo, raio);
    }
    return exportar_articulacao_especifica_matriz(estado->matriz, codigo, raio);
}

static int executar_ponte_especifica(EstadoGrafos *estado){
    char codigo_u[TAMANHO_CODIGO];
    char codigo_v[TAMANHO_CODIGO];
    int raio = 2;

    int status = ler_texto("\nCodigo da primeira estacao da ponte: ", codigo_u, sizeof codigo_u);
    if (status < 0) return -1;
    if (status == 0){
        printf("Codigo invalido.\n");
        return 0;
    }

    status = ler_texto("Codigo da segunda estacao da ponte: ", codigo_v, sizeof codigo_v);
    if (status < 0) return -1;
    if (status == 0){
        printf("Codigo invalido.\n");
        return 0;
    }

    status = ler_inteiro("Raio BFS em cada lado da ponte [ENTER para padrao 2]: ", &raio, 1, 2);
    if (status < 0) return -1;
    if (status == 0 || raio < 1){
        printf("Raio invalido. Informe um inteiro >= 1.\n");
        return 0;
    }

    if (estado->representacao == LISTA){
        return exportar_ponte_especifica_lista(estado->lista, codigo_u, codigo_v, raio);
    }
    return exportar_ponte_especifica_matriz(estado->matriz, codigo_u, codigo_v, raio);
}

static int executar_biconexo_especifico(EstadoGrafos *estado){
    printf("\nSelecionar componente biconexo por:\n");
    printf("[1] Numero do componente (indice 1-based)\n");
    printf("[2] Codigo de uma estacao pertencente\n");
    printf("[0] Cancelar\n");

    int op = ler_opcao(0, 2);
    if (op < 0) return -1;
    if (op == 0) return 0;

    if (op == 1){
        int id = 0;
        int status = ler_inteiro("\nNumero do componente biconexo: ", &id, 0, 1);
        if (status < 0) return -1;
        if (status == 0){
            printf("Numero invalido.\n");
            return 0;
        }
        if (estado->representacao == LISTA){
            return exportar_biconexo_especifico_lista(estado->lista, id);
        }
        return exportar_biconexo_especifico_matriz(estado->matriz, id);
    }

    char codigo[TAMANHO_CODIGO];
    int status = ler_texto("\nCodigo da estacao: ", codigo, sizeof codigo);
    if (status < 0) return -1;
    if (status == 0){
        printf("Codigo invalido.\n");
        return 0;
    }
    if (estado->representacao == LISTA){
        return exportar_biconexo_por_estacao_lista(estado->lista, codigo);
    }
    return exportar_biconexo_por_estacao_matriz(estado->matriz, codigo);
}

static int executar_rota_personalizada(EstadoGrafos *estado){
    char codigo_origem[TAMANHO_CODIGO];
    char codigo_destino[TAMANHO_CODIGO];
    int status;

    status = ler_texto("\nCodigo da estacao de origem (ex.: AAP): ",
                       codigo_origem, sizeof codigo_origem);
    if (status < 0) return -1;
    if (status == 0){
        printf("Codigo de origem invalido.\n");
        return 0;
    }

    status = ler_texto("Codigo da estacao de destino (ex.: ABD): ",
                       codigo_destino, sizeof codigo_destino);
    if (status < 0) return -1;
    if (status == 0){
        printf("Codigo de destino invalido.\n");
        return 0;
    }

    if (estado->representacao == LISTA){
        status = imprimir_rota_por_codigo_lista(estado->lista, codigo_origem, codigo_destino);
    } else{
        status = imprimir_rota_por_codigo_matriz(estado->matriz, codigo_origem, codigo_destino);
    }

    if (status == 0){
        printf("\nEstacao de origem ou destino nao encontrada.\n");
        return 0;
    }
    if (status < 0){
        printf("\nFalha ao calcular a rota.\n");
        return 0;
    }
    return 1;
}

static int executar_expansao_agm(EstadoGrafos *estado, const char *nome_base){
    ResultadoAGM resultado;
    int lista = estado->representacao == LISTA;
    const char *nome_rep = lista ? "lista de adjacencia" : "matriz de adjacencia";
    const char *subpasta = pasta_representacao(estado->representacao);
    const char *bairros = "./dataset/expansion_neighborhoods.csv";
    const char *tuneis = "./dataset/expansion_tunnels.csv";
    const char *base = (nome_base != NULL && nome_base[0] != '\0') ? nome_base : "agm";
    char txt_path[256];
    char dot_path[256];

    int sucesso = lista ? executar_agm_lista(bairros, tuneis, &resultado)
                        : executar_agm_matriz(bairros, tuneis, &resultado);
    if (!sucesso){
        printf("\nFalha ao carregar ou processar o grafo de expansao.\n");
        return 0;
    }

    snprintf(txt_path, sizeof txt_path, "output/%s/agm/%s.txt", subpasta, base);
    snprintf(dot_path, sizeof dot_path, "output/%s/agm/%s.dot", subpasta, base);

    exibir_resultado_agm(&resultado, nome_rep);
    if (exportar_agm(&resultado, txt_path, dot_path, nome_rep)){
        printf("\nArquivos gerados (%s):\n  %s\n  %s\n", subpasta, txt_path, dot_path);
        return 1;
    }

    printf("Aviso: nao foi possivel exportar o grafo da AGM.\n");
    return 0;
}

/* ====================== Exportar Tudo ====================== */

static void exportar_tudo_padrao(EstadoGrafos *estado){
    const char *rep = pasta_representacao(estado->representacao);
    printf("\n============== EXPORTANDO TODOS OS MODULOS (PADRAO - %s) ==============\n",
           nome_representacao(estado->representacao));

    printf("\n--- [1/7] Estrutura do grafo ---");
    exportar_estrutura_ativa(estado);

    printf("\n--- [2/7] Subgrafo de demonstracao ---");
    if (estado->representacao == LISTA){
        exportar_subgrafo_padrao_lista(estado->lista);
    } else{
        exportar_subgrafo_padrao_matriz(estado->matriz);
    }

    printf("\n--- [3/7] Vertices de articulacao ---");
    if (estado->representacao == LISTA){
        exportar_articulacoes_padrao_lista(estado->lista);
    } else{
        exportar_articulacoes_padrao_matriz(estado->matriz);
    }

    printf("\n--- [4/7] Pontes ---");
    if (estado->representacao == LISTA){
        exportar_pontes_padrao_lista(estado->lista);
    } else{
        exportar_pontes_padrao_matriz(estado->matriz);
    }

    printf("\n--- [5/7] Componentes biconexos ---");
    if (estado->representacao == LISTA){
        exportar_biconexos_padrao_lista(estado->lista);
    } else{
        exportar_biconexos_padrao_matriz(estado->matriz);
    }

    printf("\n--- [6/7] Dijkstra (melhor caminho padrao: AAP -> ABD) ---");
    if (estado->representacao == LISTA){
        exportar_dijkstra_padrao_lista(estado->lista);
    } else{
        exportar_dijkstra_padrao_matriz(estado->matriz);
    }

    printf("\n--- [7/7] AGM (expansao da malha) ---");
    executar_expansao_agm(estado, "agm");

    printf("\n====================================================================\n");
    printf("Exportacao completa concluida em: output/%s/\n", rep);
}

static int exportar_tudo_personalizado(EstadoGrafos *estado){
    const char *modulos[7] = {
        "Estrutura do grafo",
        "Subgrafo de demonstracao",
        "Vertices de articulacao",
        "Pontes",
        "Componentes biconexos",
        "Dijkstra (melhor caminho)",
        "AGM (expansao da malha)"
    };
    const char *status_modulo[7];
    int exportados = 0;
    int pulados = 0;

    for (int i = 0; i < 7; i++){
        printf("\n================ [%d/7] %s ================\n", i + 1, modulos[i]);
        printf("Representacao ativa: %s\n", nome_representacao(estado->representacao));
        printf("[1] Exportar com valores padrao\n");
        printf("[2] Exportar com valores personalizados\n");
        printf("[3] Ir para o proximo (pular este modulo)\n");
        printf("[0] Sair da exportacao e voltar ao menu anterior\n");

        int escolha = ler_opcao(0, 3);
        if (escolha < 0) return -1;

        if (escolha == 0){
            return 0;
        }

        if (escolha == 3){
            status_modulo[i] = "Pulado";
            pulados++;
            continue;
        }

        int ok = 1;
        if (escolha == 1){
            switch (i){
                case 0:
                    exportar_estrutura_ativa(estado);
                    break;
                case 1:
                    ok = estado->representacao == LISTA
                             ? exportar_subgrafo_padrao_lista(estado->lista)
                             : exportar_subgrafo_padrao_matriz(estado->matriz);
                    break;
                case 2:
                    ok = estado->representacao == LISTA
                             ? exportar_articulacoes_padrao_lista(estado->lista)
                             : exportar_articulacoes_padrao_matriz(estado->matriz);
                    break;
                case 3:
                    ok = estado->representacao == LISTA
                             ? exportar_pontes_padrao_lista(estado->lista)
                             : exportar_pontes_padrao_matriz(estado->matriz);
                    break;
                case 4:
                    ok = estado->representacao == LISTA
                             ? exportar_biconexos_padrao_lista(estado->lista)
                             : exportar_biconexos_padrao_matriz(estado->matriz);
                    break;
                case 5:
                    ok = estado->representacao == LISTA
                             ? exportar_dijkstra_padrao_lista(estado->lista)
                             : exportar_dijkstra_padrao_matriz(estado->matriz);
                    break;
                case 6:
                    ok = executar_expansao_agm(estado, "agm");
                    break;
            }
            status_modulo[i] = ok ? "Exportado (padrao)" : "Falha/Invalido";
            if (ok) exportados++;
        } else{
            switch (i){
                case 0:
                    ok = exportar_estrutura_personalizada(estado);
                    break;
                case 1:
                    ok = executar_subgrafo_personalizado(estado);
                    break;
                case 2:
                    ok = executar_articulacao_especifica(estado);
                    break;
                case 3:
                    ok = executar_ponte_especifica(estado);
                    break;
                case 4:
                    ok = executar_biconexo_especifico(estado);
                    break;
                case 5:
                    ok = executar_rota_personalizada(estado);
                    break;
                case 6: {
                    char nome[TAMANHO_NOME_ARQUIVO];
                    int s = ler_texto("\nNome base dos arquivos da AGM (ex.: agm_custom): ",
                                      nome, sizeof nome);
                    if (s < 0) return -1;
                    if (s == 0){
                        printf("Nome invalido.\n");
                        ok = 0;
                    } else{
                        ok = executar_expansao_agm(estado, nome);
                    }
                    break;
                }
            }
            if (ok < 0) return -1;
            if (!ok){
                printf("\nParametros invalidos ou acao cancelada. Retornando ao menu do modulo %d.\n", i + 1);
                i--;
                continue;
            }
            status_modulo[i] = "Exportado (personalizado)";
            exportados++;
        }
    }

    printf("\n============== RESUMO DA EXPORTACAO ==============\n");
    for (int i = 0; i < 7; i++){
        printf("  [%d] %-28s : %s\n", i + 1, modulos[i], status_modulo[i]);
    }
    printf("Total exportados: %d | Pulados: %d | Pasta: output/%s/\n",
           exportados, pulados, pasta_representacao(estado->representacao));
    return 1;
}

/* ====================== Menus ====================== */

static void exibir_menu_principal(Representacao representacao){
    /* Mantem visivel o log de carregamento exibido antes do primeiro menu. */
    static int primeira_exibicao = 1;
    if (primeira_exibicao){
        primeira_exibicao = 0;
    } else{
        limpar_tela();
    }

    printf("\n============== ANALISE DA MALHA FERROVIARIA DO REINO UNIDO ==============\n");
    printf("Representacao atual: %s (pasta: output/%s/)\n\n",
           nome_representacao(representacao), pasta_representacao(representacao));
    printf("[1] Exportar estrutura do grafo\n");
    printf("[2] Trocar representacao de grafo\n");
    printf("[3] Exportar subgrafo de demonstracao\n");
    printf("[4] Parte 1 - Topologia da malha\n");
    printf("[5] Parte 2 - Otimizacao e expansao\n");
    printf("[6] Exportar tudo (padrao ou personalizado por modulo)\n");
    printf("[0] Sair\n");
}

static void exibir_menu_subgrafo(Representacao representacao){
    limpar_tela();
    printf("\n============== EXPORTAR SUBGRAFO DE DEMONSTRACAO ==============\n");
    printf("Representacao atual: %s (pasta: output/%s/subgrafo/)\n\n",
           nome_representacao(representacao), pasta_representacao(representacao));
    printf("[1] Exportar subgrafo padrao (estacao AAP, raio 2)\n");
    printf("[2] Selecionar por estacao/codigo central e raio (BFS)\n");
    printf("[3] Selecionar por lista de codigos de estacoes\n");
    printf("[4] Selecionar por intervalo de vertices\n");
    printf("[0] Voltar ao menu principal\n");
}

static void exibir_menu_topologia(Representacao representacao){
    limpar_tela();
    printf("\n============== PARTE 1 - TOPOLOGIA DA MALHA ==============\n");
    printf("Representacao atual: %s (pasta: output/%s/)\n\n",
           nome_representacao(representacao), pasta_representacao(representacao));
    printf("[1] Trocar representacao de grafo\n");
    printf("[2] Exportar topologia padrao (articulacoes, pontes e biconexos)\n");
    printf("[3] Exportar vertice de articulacao especifico (.dot)\n");
    printf("[4] Exportar ponte especifica (.dot)\n");
    printf("[5] Exportar componente biconexo especifico (.dot)\n");
    printf("[0] Voltar ao menu principal\n");
}

static void exibir_menu_otimizacao(Representacao representacao){
    limpar_tela();
    printf("\n============== PARTE 2 - OTIMIZACAO E EXPANSAO ==============\n");
    printf("Representacao atual: %s (pasta: output/%s/)\n\n",
           nome_representacao(representacao), pasta_representacao(representacao));
    printf("[1] Trocar representacao de grafo\n");
    printf("[2] Roteiro de melhor caminho entre estacoes (Dijkstra + .dot)\n");
    printf("[3] Planejar expansao da malha com AGM (+ .dot)\n");
    printf("[0] Voltar ao menu principal\n");
}

static void exibir_menu_exportar_tudo(Representacao representacao){
    limpar_tela();
    printf("\n============== EXPORTAR TUDO ==============\n");
    printf("Representacao atual: %s (pasta: output/%s/)\n\n",
           nome_representacao(representacao), pasta_representacao(representacao));
    printf("[1] Exportar todos os modulos com parametros padrao\n");
    printf("[2] Exportar com parametros personalizados (escolher modulo a modulo)\n");
    printf("[0] Voltar ao menu principal\n");
}

static int menu_subgrafo(EstadoGrafos *estado){
    int opcao;

    do{
        exibir_menu_subgrafo(estado->representacao);
        opcao = ler_opcao(0, 4);
        if (opcao < 0) return -1;

        int status = 0;
        switch (opcao){
            case 1:
                if (estado->representacao == LISTA){
                    exportar_subgrafo_padrao_lista(estado->lista);
                } else{
                    exportar_subgrafo_padrao_matriz(estado->matriz);
                }
                pausar();
                break;
            case 2:
                status = executar_subgrafo_por_estacao(estado);
                if (status < 0) return -1;
                pausar();
                break;
            case 3:
                status = executar_subgrafo_por_codigos(estado);
                if (status < 0) return -1;
                pausar();
                break;
            case 4:
                status = executar_subgrafo_por_intervalo(estado);
                if (status < 0) return -1;
                pausar();
                break;
        }
    } while (opcao != 0);

    return 0;
}

static int menu_topologia(EstadoGrafos *estado){
    int opcao;

    do{
        exibir_menu_topologia(estado->representacao);
        opcao = ler_opcao(0, 5);
        if (opcao < 0) return -1;

        int status = 0;
        switch (opcao){
            case 1:
                trocar_representacao(&estado->representacao);
                break;
            case 2:
                if (estado->representacao == LISTA){
                    exportar_topologia_lista(estado->lista);
                } else{
                    exportar_topologia_matriz(estado->matriz);
                }
                pausar();
                break;
            case 3:
                status = executar_articulacao_especifica(estado);
                if (status < 0) return -1;
                pausar();
                break;
            case 4:
                status = executar_ponte_especifica(estado);
                if (status < 0) return -1;
                pausar();
                break;
            case 5:
                status = executar_biconexo_especifico(estado);
                if (status < 0) return -1;
                pausar();
                break;
        }
    } while (opcao != 0);

    return 0;
}

static int menu_otimizacao(EstadoGrafos *estado){
    int opcao;

    do{
        exibir_menu_otimizacao(estado->representacao);
        opcao = ler_opcao(0, 3);
        if (opcao < 0) return -1;

        switch (opcao){
            case 1:
                trocar_representacao(&estado->representacao);
                break;
            case 2:
                if (executar_rota_personalizada(estado) < 0) return -1;
                pausar();
                break;
            case 3:
                executar_expansao_agm(estado, "agm");
                pausar();
                break;
        }
    } while (opcao != 0);

    return 0;
}

static int menu_exportar_tudo(EstadoGrafos *estado){
    int opcao;

    do{
        exibir_menu_exportar_tudo(estado->representacao);
        opcao = ler_opcao(0, 2);
        if (opcao < 0) return -1;

        switch (opcao){
            case 1:
                exportar_tudo_padrao(estado);
                pausar();
                break;
            case 2: {
                int status = exportar_tudo_personalizado(estado);
                if (status < 0) return -1;
                if (status > 0) pausar();
                break;
            }
        }
    } while (opcao != 0);

    return 0;
}

int main(void){
    EstadoGrafos estado = {LISTA, NULL, NULL};
    int opcao;

    printf("Carregando malha ferroviaria...\n");
    fflush(stdout);

    if (!inicializar_grafos(&estado)){
        printf("Falha ao inicializar os grafos.\n");
        return 1;
    }

    do{
        exibir_menu_principal(estado.representacao);
        opcao = ler_opcao(0, 6);

        if (opcao < 0){
            break;
        }

        switch (opcao){
            case 1:
                exportar_estrutura_ativa(&estado);
                pausar();
                break;
            case 2:
                trocar_representacao(&estado.representacao);
                break;
            case 3:
                if (menu_subgrafo(&estado) < 0){
                    opcao = 0;
                }
                break;
            case 4:
                if (menu_topologia(&estado) < 0){
                    opcao = 0;
                }
                break;
            case 5:
                if (menu_otimizacao(&estado) < 0){
                    opcao = 0;
                }
                break;
            case 6:
                if (menu_exportar_tudo(&estado) < 0){
                    opcao = 0;
                }
                break;
        }
    } while (opcao != 0);

    liberar_grafos(&estado);
    return 0;
}
