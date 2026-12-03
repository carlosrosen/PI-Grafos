#include "../../include/grafo_lista.h"
#include "../../include/aux_functions.h"
#include "../../include/exportacao_dot.h"
#include "../../include/medicao.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BUFFER_SIZE 4096

/* Estrutura auxiliar para retornar dinamicamente
um vetor genérico e o seu tamanho*/
typedef struct response_object_length{
    void **object;
    unsigned int length;
} ResponseObjectLength;

// Protótipos das funções privadas auxiliares deste módulo
void Liberar_Nos(No** nos, unsigned int no_length);

/*Lê o CSV de estações, inicializa os nós principais 
e retorna o vetor de estações com o total lido.*/ 
ResponseObjectLength* inicializa_stations(char* path_stations);

/* Lê o CSV de conexões, insere os vizinhos na 
lista de adjacência de cada nó e retorna o vetor de arestas.*/
ResponseObjectLength* Inicializar_edges(No** stations, int stations_length, char* path_edges);

/* Busca a estação no vetor pelo seu código identificador
e retorna o nó correspondente (ou NULL se não encontrar).*/

No* get_station(No** stations, int stations_length, char *code);


/* Inicializa e constrói a lista de adjacência
do grafo a partir dos caminhos dos arquivos CSV*/
GrafoLista* inicializar_grafo_lista(char* path_stations, char* path_edges){
    double inicio = medicao_agora_ms();

    // Aloca memória para a estrutura principal do grafo
    GrafoLista* grafo = (GrafoLista *)malloc(sizeof(GrafoLista));
    if(grafo == NULL){
        fprintf(stderr, "Falha ao alocar memória para o grafo\n");
        exit(EXIT_FAILURE);
    }
    
    // Carrega todas as estações (nós do grafo) a partir do CSV de estações
    ResponseObjectLength *response = inicializa_stations(path_stations);
    No **stations = (No**)response->object;
    unsigned int stations_length = response->length;
    free(response); // Libera o invólucro de resposta
    
    // Conecta as estações criando as arestas a partir do CSV de conexões
    response = Inicializar_edges(stations, stations_length, path_edges);
    
    Aresta **array_arestas = (Aresta**)response->object;
    unsigned int arestas_length = response->length;
    free(response); // Libera o invólucro de resposta
    
    // Atribui os dados carregados para a estrutura do GrafoLista
    grafo->lista = stations;
    grafo->arestas = array_arestas;
    grafo->qtd_no = stations_length;
    grafo->qtd_arestas = arestas_length;

    double tempo = medicao_agora_ms() - inicio;
    size_t memoria = medicao_memoria_lista(grafo);
    medicao_registrar("Carregamento do grafo", "lista", "estrutura", tempo, memoria);
    return grafo;
}


// Exibe a lista de adjacência diretamente no console
void exibir_lista(GrafoLista* grafo){
    if(!grafo) return;
    puts("");
    for(unsigned int i = 0; i < grafo->qtd_no; i++){
        No* no = grafo->lista[i];
        printf("code: %s, lat: %f, long: %f, nome: %s\n", no->dados->code, no->dados->latitude, no->dados->longitude, no->dados->nome);
        
        // Percorre a lista encadeada do nó i imprimindo os vizinhos
        while(no != NULL){
            if(no->proximo != NULL) printf("[ %d | %s ] -> ", no->vertice, no->dados->code);
            else printf("[ %d | %s ]\n", no->vertice, no->dados->code);
            no = no->proximo;
        }
    }
    puts("");
}


// Escreve a lista de adjacência em formato texto em um arquivo em disco
void imprimir_lista(GrafoLista *grafo, char* output_path){
    if(!grafo) return;
    FILE* fp = abrir_arquivo_saida(output_path);
    if(!fp){
        fprintf(stderr, "Erro ao abrir o arquivo %s\n", output_path);
        return;
    }
    fprintf(fp,"Quantidade de Nós: %d | Quantidade de arestas: %d\n\n",grafo->qtd_no, grafo->qtd_arestas);
    for(unsigned int i = 0; i < grafo->qtd_no; i++){
        No* no = grafo->lista[i];
        fprintf(fp,"code: %s, lat: %f, long: %f, nome: %s\n",no->dados->code, no->dados->latitude, no->dados->longitude, no->dados->nome);
        // A cabeça da lista é o próprio vértice os demais são vizinhos com o peso da aresta
        fprintf(fp,"\t[ %d | %s ]",no->vertice, no->dados->code);
        while(no->proximo != NULL){
            no = no->proximo;
            fprintf(fp," -> [ %d | %s | %.2f ]",no->vertice, no->dados->code, no->peso);
        }
        fprintf(fp,"\n");
    }
    fclose(fp);
}


// Exporta a estrutura do grafo no formato Graphviz (.dot) usando apenas o codigo das estacoes
void imprimir_lista_dot(GrafoLista *grafo, char* output_path){
    if(!grafo) return;
    FILE* fp = abrir_arquivo_saida(output_path);
    if(!fp) return;
    dot_iniciar_grafo(fp, "GrafoLista", 0);
    fprintf(fp, "  graph [overlap=prism, sep=\"+12\", K=2.0, repulsiveforce=2.0];\n");
    // Define todos os vértices pelo código da estação
    for(unsigned int i = 0; i < grafo->qtd_no; i++){
        dot_escrever_vertice_padrao(fp, grafo->lista[i]->dados->code);
    }
    fprintf(fp, "\n");
    // Define todas as arestas sem duplicação (grafo não-direcionado)
    for(unsigned int i = 0; i < grafo->qtd_arestas; i++){
        No *src = grafo->arestas[i]->source;
        No *dst = grafo->arestas[i]->target;
        if(src->vertice < dst->vertice){
            dot_escrever_aresta(fp, src->dados->code, dst->dados->code, 0, NULL, NULL, NULL);
        }
    }
    dot_finalizar_grafo(fp);
    fclose(fp);
}


// Libera a memória alocada para os nós e listas encadeadas das estações
void Liberar_Nos(No** nos, unsigned int no_length){
    if(nos == NULL) return;
    for(unsigned int i = 0; i < no_length; i++){
        No* atual = nos[i];
        
        // Libera os dados da estação (armazenados na cabeça da lista)
        if(atual != NULL && atual->dados != NULL){
            free(atual->dados->nome);
            free(atual->dados->code);
            free(atual->dados);
        }

        // Percorre e desaloca cada nó adjacente da lista encadeada
        while(atual != NULL){
            No* temp = atual;
            atual = atual->proximo;
            free(temp);
        }
    }
    free(nos);
}


// Libera a memória alocada para o vetor de arestas do grafo
void Liberar_Arestas(Aresta** arestas, unsigned int qtd_arestas){
    if(arestas == NULL) return;
    for(unsigned int i = 0; i < qtd_arestas; i++){
        if(arestas[i] != NULL){
            if(arestas[i]->dados != NULL) free(arestas[i]->dados);
            free(arestas[i]);
        }
    }
    free(arestas);
}


// Função principal para desalocar a estrutura completa de GrafoLista
void Liberar_Grafo(GrafoLista *grafo){
    if(grafo == NULL) return;
    Liberar_Nos(grafo->lista, grafo->qtd_no);
    Liberar_Arestas(grafo->arestas, grafo->qtd_arestas);
    free(grafo);
}


// Lê o CSV de estações e cria o vetor de cabeças das listas de adjacência
ResponseObjectLength* inicializa_stations(char* path_stations){
    FILE* stations = open_file_read_mode(path_stations);

    char buffer[BUFFER_SIZE];
    int count_lines = 0;
    int all_stations_length = 1000;
    No** all_stations = (No**)malloc(sizeof(No*) * all_stations_length);

    while(fgets(buffer, BUFFER_SIZE, stations) != NULL){
        count_lines++;
        if(count_lines == 1) continue; // Pula a linha do cabeçalho do CSV

        double longitude, latitude, transfer_time;
        char *nome = (char*)calloc(50, sizeof(char));
        if(nome == NULL){ perror("Erro ao alocar memória para {nome} da estação"); exit(EXIT_FAILURE); }
        char *code = (char*)calloc(4, sizeof(char));
        if(code == NULL){ perror("Erro ao alocar memória para {code} da estação"); exit(EXIT_FAILURE); }

        // Faz o parse dos campos da linha do arquivo CSV
        sscanf(buffer, "%[^,],%lf,%lf,%[^,],%lf\n", code, &latitude, &longitude, nome, &transfer_time);

        // Preenche os metadados da estação e constrói o nó inicial
        No* station = (No*)malloc(sizeof(No));
        DadosEstacao *dados = (DadosEstacao*)malloc(sizeof(DadosEstacao));
        dados->code = code;
        dados->latitude = latitude;
        dados->longitude = longitude;
        dados->nome = nome;
        dados->tempo_transferencia = transfer_time;
        dados->id = count_lines - 1;

        station->vertice = count_lines - 1;
        station->peso = 0; // a cabeça da lista não representa aresta
        station->dados = dados;
        station->proximo = NULL;

        // Dobra o tamanho do vetor dinâmico de estações se a capacidade for atingida
        if(count_lines + 1 >= all_stations_length){
            all_stations_length *= 2;
            all_stations = realloc(all_stations, sizeof(No*) * all_stations_length);
            if(all_stations == NULL){
                perror("Falha ao realocar memória para all_stations.");
                exit(EXIT_FAILURE);
            }
        }
        all_stations[count_lines - 2] = station;
    }
    
    ResponseObjectLength *response = (ResponseObjectLength*)malloc(sizeof(ResponseObjectLength));

    response->object = (void**)all_stations;
    response->length = count_lines - 1;

    fclose(stations);
    return response;
}

// Conecta as estações as suas devidas arestas enquanto as inicializa em formato de array
// Garante grafo NÃO orientado: para cada linha do CSV verifica se source->target e target->source
// já existem. Cria apenas os apontamentos faltantes.
ResponseObjectLength* Inicializar_edges(No** stations,int stations_length, char* path_edges){
    FILE* edges = open_file_read_mode(path_edges);

    char buffer[BUFFER_SIZE];
    unsigned int count_lines = 0;
 
    unsigned int array_arestas_length = 1000;
    unsigned int total_arestas = 0; // contador real de arestas inseridas
    Aresta **array_arestas = (Aresta**)malloc(sizeof(Aresta*) * array_arestas_length);

    while(fgets(buffer, BUFFER_SIZE, edges)){
        count_lines++;
        if(count_lines == 1) continue; // Pula a linha do cabeçalho do CSV

        char source[4] = {'\0', '\0', '\0', '\0'};
        char target[4] = {'\0', '\0', '\0', '\0'};
        double distance = -1.0;
        double travel_time = -1.0;
        
        // Faz o parse das conexões e pesos do CSV
        sscanf(buffer, "%[^,],%[^,],%lf,%lf\n", source, target, &distance, &travel_time);

        No *no_source = NULL, *no_target = NULL;

        no_source = get_station(stations, stations_length, source);
        if(no_source == NULL){printf("\nFalha ao encontrar a estação de código: %s\n",source); exit(EXIT_FAILURE);}

        no_target = get_station(stations, stations_length, target);
        if(no_target == NULL){printf("\nFalha ao encontrar a estação de codigo: %s\n",target); exit(EXIT_FAILURE);}

        // Verificar se já existem arestas source->target e target->source
        int existe_source_target = 0;
        int existe_target_source = 0;
        for(unsigned int i = 0; i < total_arestas; i++){
            if(array_arestas[i]->source->vertice == no_source->vertice &&
               array_arestas[i]->target->vertice == no_target->vertice){
                existe_source_target = 1;
            }
            if(array_arestas[i]->source->vertice == no_target->vertice &&
               array_arestas[i]->target->vertice == no_source->vertice){
                existe_target_source = 1;
            }
            if(existe_source_target && existe_target_source) break;
        }

        // Se ambas já existem, pula para a próxima linha
        if(existe_source_target && existe_target_source){
            continue;
        }

        // Criar aresta source->target se não existe
        if(!existe_source_target){
            Aresta *aresta_st = (Aresta*)malloc(sizeof(Aresta));
            if(aresta_st == NULL){perror("Erro ao alocar memória para {aresta} dos edges"); exit(EXIT_FAILURE);}
            DadosAresta* dados_st = (DadosAresta*)calloc(1,sizeof(DadosAresta));
            dados_st->distancia = distance;
            dados_st->tempo_viagem = travel_time;
            dados_st->peso = calcular_peso_aresta(travel_time, no_target->dados->tempo_transferencia);
            aresta_st->source = no_source;
            aresta_st->target = no_target;
            aresta_st->dados = dados_st;

            // Garantir espaço no array
            if(total_arestas + 2 >= array_arestas_length){
                array_arestas_length *= 2;
                array_arestas = (Aresta**)realloc(array_arestas,sizeof(Aresta*) * array_arestas_length);
                if(array_arestas == NULL){
                    perror("Erro ao realocar mais memória para {array_arestas}");
                    exit(EXIT_FAILURE);
                }
            }
            array_arestas[total_arestas] = aresta_st;
            total_arestas++;

            // Inserir no_target na lista de adjacência de no_source
            No* new_node_st = (No*)malloc(sizeof(No));
            new_node_st->dados = no_target->dados;
            new_node_st->vertice = no_target->vertice;
            new_node_st->peso = dados_st->peso;
            new_node_st->proximo = NULL;
            No* aux_st = stations[no_source->vertice - 1];
            while(aux_st->proximo != NULL){
                aux_st = aux_st->proximo;
            }
            aux_st->proximo = new_node_st;
        }

        // Criar aresta target->source se não existe (garante bidirecionalidade)
        if(!existe_target_source){
            Aresta *aresta_ts = (Aresta*)malloc(sizeof(Aresta));
            if(aresta_ts == NULL){perror("Erro ao alocar memória para {aresta} dos edges"); exit(EXIT_FAILURE);}
            DadosAresta* dados_ts = (DadosAresta*)calloc(1,sizeof(DadosAresta));
            dados_ts->distancia = distance;
            dados_ts->tempo_viagem = travel_time;
            dados_ts->peso = calcular_peso_aresta(travel_time, no_source->dados->tempo_transferencia);
            aresta_ts->source = no_target;
            aresta_ts->target = no_source;
            aresta_ts->dados = dados_ts;

            // Garantir espaço no array
            if(total_arestas + 1 >= array_arestas_length){
                array_arestas_length *= 2;
                array_arestas = (Aresta**)realloc(array_arestas,sizeof(Aresta*) * array_arestas_length);
                if(array_arestas == NULL){
                    perror("Erro ao realocar mais memória para {array_arestas}");
                    exit(EXIT_FAILURE);
                }
            }
            array_arestas[total_arestas] = aresta_ts;
            total_arestas++;

            // Inserir no_source na lista de adjacência de no_target
            No* new_node_ts = (No*)malloc(sizeof(No));
            new_node_ts->dados = no_source->dados;
            new_node_ts->vertice = no_source->vertice;
            new_node_ts->peso = dados_ts->peso;
            new_node_ts->proximo = NULL;
            No* aux_ts = stations[no_target->vertice - 1];
            while(aux_ts->proximo != NULL){
                aux_ts = aux_ts->proximo;
            }
            aux_ts->proximo = new_node_ts;
        }
    }

    fclose(edges);

    ResponseObjectLength *response = (ResponseObjectLength*)malloc(sizeof(ResponseObjectLength));

    response->object = (void**)array_arestas;
    response->length = total_arestas;

    return response;
}


// Realiza a busca linear pelo código da estação para obter o seu nó de origem
No* get_station(No** stations, int stations_length, char *code){
    for(int idx_station = 0; idx_station < stations_length; idx_station++){
        if(!strcmp(stations[idx_station]->dados->code, code)){
            return stations[idx_station];
        }
    }
    return NULL;
}


// exporta a estrutura completa da lista nos formatos texto e dot
void exportar_estrutura_lista(GrafoLista *grafo){
    if(grafo == NULL) return;

    imprimir_lista(grafo, "output/lista/estrutura/lista.txt");
    imprimir_lista_dot(grafo, "output/lista/estrutura/estrutura.dot");

    printf("\nEstrutura da lista exportada para:\n");
    printf("  output/lista/estrutura/lista.txt\n");
    printf("  output/lista/estrutura/estrutura.dot\n");
}