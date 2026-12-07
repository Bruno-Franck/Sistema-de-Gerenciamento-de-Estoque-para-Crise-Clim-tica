#include <stdio.h>              // Entrada e saída padrão (printf, scanf, FILE, fopen, fscanf, fprintf)
#include <stdlib.h>             // Alocação dinâmica de memória (malloc, free) e funções gerais

typedef enum {                  // Define uma enumeração para o nível de criticidade de cada item
    ESTOQUE_OK = 1,             // Quantidade acima ou igual ao estoque mínimo de segurança
    ESTOQUE_BAIXO = 2,          // Quantidade abaixo do mínimo, mas ainda disponível
    ESTOQUE_ESGOTANDO = 3       // Quantidade crítica (menos de 30% do mínimo) ou zerada
} NivelCritico;

typedef struct {                // Define a estrutura que representa um insumo de emergência
    int codigo;                 // Código numérico identificador do item
    char nome[50];              // Nome do suprimento (sem espaços para facilitar leitura simples)
    int quantidade;             // Quantidade atual disponível no abrigo/depósito
    int minimo_seguranca;       // Estoque mínimo recomendado para emergências climáticas
    int consumo_por_familia;    // Quantidade necessária para atender 1 família por dia
    NivelCritico status;        // Estado atual de criticidade conforme o enum
} ItemEmergencia;

const char* texto_status(NivelCritico st) { // Converte o valor do enum em texto legível
    switch (st) {                           // Avalia qual constante do enum foi passada
        case ESTOQUE_OK:        return "OK";
        case ESTOQUE_BAIXO:     return "BAIXO";
        case ESTOQUE_ESGOTANDO: return "ESGOTANDO";
        default:                return "INDEFINIDO";
    }
}

// Função com passagem por referência (ponteiros) para baixar estoque e calcular famílias atendidas
void registrar_consumo(ItemEmergencia *item, int familias, int *familias_atendidas, NivelCritico *alerta_out) {
    if (item->consumo_por_familia <= 0) {   // Evita divisão por zero caso o consumo seja inválido
        *familias_atendidas = 0;            // Define zero famílias atendidas por referência
    } else {                                // Caso o consumo por família seja válido
        int max_possiveis = item->quantidade / item->consumo_por_familia; // Calcula limite atendível
        if (familias <= max_possiveis) {    // Se há estoque suficiente para todas as famílias
            *familias_atendidas = familias; // Registra que todas foram atendidas
            item->quantidade -= familias * item->consumo_por_familia; // Desconta do estoque atual
        } else {                            // Se o estoque só cobre parte das famílias
            *familias_atendidas = max_possiveis; // Atende até o limite disponível
            item->quantidade -= max_possiveis * item->consumo_por_familia; // Zera o saldo utilizável
        }
    }

    if (item->quantidade <= (int)(item->minimo_seguranca * 0.3)) { // Menos de 30% do mínimo
        *alerta_out = ESTOQUE_ESGOTANDO;    // Atualiza o alerta para esgotando via ponteiro
    } else if (item->quantidade < item->minimo_seguranca) { // Abaixo do estoque mínimo
        *alerta_out = ESTOQUE_BAIXO;        // Atualiza o alerta para baixo via ponteiro
    } else {                                // Quantidade igual ou superior ao mínimo
        *alerta_out = ESTOQUE_OK;           // Atualiza o alerta para OK via ponteiro
    }

    item->status = *alerta_out;             // Atualiza o campo status dentro da própria struct
}

int carregar_estoque(const char *nome_arq, ItemEmergencia **lista_out, int *qtd_out) {
    FILE *fp = fopen(nome_arq, "r");        // Abre o arquivo de entrada em modo leitura de texto
    if (fp == NULL) {                       // Verifica se o arquivo não existe ou falhou ao abrir
        return 0;                           // Retorna 0 indicando falha
    }

    int total = 0;                          // Variável para armazenar quantos itens há no arquivo
    if (fscanf(fp, "%d", &total) != 1 || total <= 0) { // Lê o total de itens na primeira linha
        fclose(fp);                         // Fecha o arquivo antes de retornar
        return 0;                           // Retorna 0 se o cabeçalho for inválido
    }

    // Aloca dinamicamente memória para armazenar todos os itens lidos do arquivo
    ItemEmergencia *vetor = (ItemEmergencia *)malloc((size_t)total * sizeof(ItemEmergencia));
    if (vetor == NULL) {                    // Verifica se houve erro na alocação de memória
        fclose(fp);                         // Fecha o arquivo
        return 0;                           // Retorna 0 em caso de falha de memória
    }

    for (int i = 0; i < total; i++) {       // Loop para ler os dados de cada item
        if (fscanf(fp, "%d %49s %d %d %d",
                   &vetor[i].codigo,
                   vetor[i].nome,
                   &vetor[i].quantidade,
                   &vetor[i].minimo_seguranca,
                   &vetor[i].consumo_por_familia) != 5) { // Lê os 5 campos da linha
            free(vetor);                    // Libera a memória alocada se houver erro de leitura
            fclose(fp);                     // Fecha o arquivo
            return 0;                       // Retorna 0 indicando formato inválido
        }
        vetor[i].status = ESTOQUE_OK;       // Inicializa o status padrão antes da avaliação
    }

    fclose(fp);                             // Fecha o arquivo de leitura
    *lista_out = vetor;                     // Devolve o endereço do vetor alocado por referência
    *qtd_out = total;                       // Devolve a quantidade de itens por referência
    return 1;                               // Retorna 1 indicando sucesso na leitura
}

void salvar_relatorio(const char *nome_arq, const ItemEmergencia *lista, int total) {
    FILE *out = fopen(nome_arq, "w");       // Abre ou cria o arquivo de relatório em modo escrita
    if (out == NULL) {                      // Verifica se houve falha ao criar o arquivo
        printf("Erro ao criar arquivo de relatorio.\n");
        return;                             // Sai da função sem interromper o programa
    }

    fprintf(out, "RELATORIO DE ESTOQUE - EMERGENCIA CLIMATICA\n"); // Escreve o título no arquivo
    fprintf(out, "Cod | Item                 | Qtd  | Min  | Status\n"); // Cabeçalho da tabela
    for (int i = 0; i < total; i++) {       // Percorre todos os itens cadastrados
        fprintf(out, "%3d | %-20s | %4d | %4d | %s\n",
                lista[i].codigo,
                lista[i].nome,
                lista[i].quantidade,
                lista[i].minimo_seguranca,
                texto_status(lista[i].status)); // Grava cada linha formatada no arquivo texto
    }

    fclose(out);                            // Fecha o arquivo e garante a gravação em disco
}

int main(void) {                            // Função principal do programa
    const char *arq_entrada = "estoque_emergencia.txt"; // Nome do arquivo base de suprimentos
    ItemEmergencia *estoque = NULL;         // Ponteiro que receberá o vetor alocado dinamicamente
    int total_itens = 0;                    // Quantidade de tipos de itens no estoque

    if (!carregar_estoque(arq_entrada, &estoque, &total_itens)) { // Tenta abrir o arquivo existente
        FILE *cria = fopen(arq_entrada, "w"); // Se não existir, cria um arquivo inicial de exemplo
        if (cria != NULL) {                 // Verifica se o arquivo foi criado com sucesso
            fprintf(cria, "4\n");           // Escreve que existem 4 tipos de suprimentos
            fprintf(cria, "101 Agua_Potavel_L 500 300 10\n");      // Código, nome, qtd, mínimo, consumo/família
            fprintf(cria, "102 Cesta_Basica 80 50 1\n");           // Item 2
            fprintf(cria, "103 Kit_Primeiros_Socorros 25 30 1\n"); // Item 3
            fprintf(cria, "104 Cobertor_Termico 120 100 3\n");     // Item 4
            fclose(cria);                   // Fecha o arquivo criado
        }
        printf("Arquivo '%s' criado com dados iniciais.\n", arq_entrada);
        if (!carregar_estoque(arq_entrada, &estoque, &total_itens)) { // Carrega os dados recém-criados
            printf("Falha critica ao carregar estoque.\n");
            return 1;                       // Encerra o programa com código de erro
        }
    }

    int familias = 0;                       // Variável para o número de famílias desabrigadas a atender
    printf("=== Controle de Estoques para Emergencias Climaticas ===\n");
    printf("Informe o numero de familias a atender hoje: ");
    if (scanf("%d", &familias) != 1 || familias < 0) { // Lê e valida a entrada do usuário
        printf("Entrada invalida.\n");
        free(estoque);                      // Libera a memória antes de encerrar
        return 1;                           // Encerra com código de erro
    }

    printf("\n--- Situacao Apos Atendimento de %d Familia(s) ---\n", familias);
    for (int i = 0; i < total_itens; i++) { // Processa o atendimento para cada item do estoque
        int atendidas = 0;                  // Variável modificada por referência na função
        NivelCritico status_atual;          // Variável modificada por referência na função

        registrar_consumo(&estoque[i], familias, &atendidas, &status_atual); // Atualiza estoque e status

        printf("[%d] %-22s | Atendidas: %2d fam. | Restante: %4d | Status: %s\n",
               estoque[i].codigo,
               estoque[i].nome,
               atendidas,
               estoque[i].quantidade,
               texto_status(status_atual)); // Exibe o resultado no terminal
    }

    salvar_relatorio("relatorio_emergencia.txt", estoque, total_itens); // Gera o relatório final em .txt
    printf("\nRelatorio atualizado salvo em 'relatorio_emergencia.txt'.\n");

    free(estoque);                          // Libera a memória alocada dinamicamente com malloc
    estoque = NULL;                         // Evita ponteiro pendente (dangling pointer)

    return 0;                               // Indica término bem-sucedido do programa
}