
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <limits.h>
#include <ctype.h>

#define MAX_PECAS 100
#define MAX_LOTES 1000

typedef struct {
    int codigo;
    char descricao[50];
} Peca;

typedef struct {
    int codigoPeca;
    int quantidade;
} Lote;

Peca pecas[MAX_PECAS];
Lote lotes[MAX_LOTES];

int totalPecas = 0;
int totalLotes = 0;

/* Leitura segura de numeros inteiros */
int lerInteiro(const char *mensagem, int *valor) {
    char linha[100];
    char *fim;
    long numero;

    printf("%s", mensagem);

    if (fgets(linha, sizeof(linha), stdin) == NULL)
        return 0;

    errno = 0;
    numero = strtol(linha, &fim, 10);

    if (fim == linha || errno == ERANGE ||
        numero < INT_MIN || numero > INT_MAX)
        return 0;

    while (isspace((unsigned char)*fim))
        fim++;

    if (*fim != '\0')
        return 0;

    *valor = (int)numero;
    return 1;
}

/* Leitura segura de textos */
int lerTexto(const char *mensagem, char *texto, int tamanho) {
    printf("%s", mensagem);

    if (fgets(texto, tamanho, stdin) == NULL)
        return 0;

    if (strchr(texto, '\n') == NULL) {
        int caractere;

        while ((caractere = getchar()) != '\n' &&
               caractere != EOF) {}
    }

    texto[strcspn(texto, "\r\n")] = '\0';

    if (texto[0] == '\0')
        return 0;

    return 1;
}

/* Localiza uma peca pelo codigo */
int localizarPeca(int codigo) {
    for (int i = 0; i < totalPecas; i++) {
        if (pecas[i].codigo == codigo)
            return i;
    }

    return -1;
}

/* Salva os dados com verificacao de erros */
int salvarEstoque() {
    FILE *arquivo = fopen("estoque.tmp", "w");

    if (arquivo == NULL) {
        printf("ERRO: Nao foi possivel criar o arquivo temporario!\n");
        return 0;
    }

    if (fprintf(arquivo, "%d\n", totalPecas) < 0)
        goto erro;

    for (int i = 0; i < totalPecas; i++) {
        if (fprintf(arquivo, "%d;%s\n",
                    pecas[i].codigo,
                    pecas[i].descricao) < 0)
            goto erro;
    }

    if (fprintf(arquivo, "%d\n", totalLotes) < 0)
        goto erro;

    for (int i = 0; i < totalLotes; i++) {
        if (fprintf(arquivo, "%d;%d\n",
                    lotes[i].codigoPeca,
                    lotes[i].quantidade) < 0)
            goto erro;
    }

    if (fclose(arquivo) != 0) {
        remove("estoque.tmp");
        printf("ERRO ao finalizar a gravacao!\n");
        return 0;
    }

    if (rename("estoque.tmp", "estoque.txt") != 0) {
        remove("estoque.tmp");
        printf("ERRO ao atualizar o arquivo de estoque!\n");
        return 0;
    }

    return 1;

erro:
    fclose(arquivo);
    remove("estoque.tmp");
    printf("ERRO durante a gravacao do estoque!\n");
    return 0;
}

/* Recupera os dados armazenados */
void carregarEstoque() {
    FILE *arquivo = fopen("estoque.txt", "r");
    int quantidadePecas;
    int quantidadeLotes;

    if (arquivo == NULL)
        return;

    if (fscanf(arquivo, "%d", &quantidadePecas) != 1 ||
        quantidadePecas < 0 || quantidadePecas > MAX_PECAS)
        goto erro;

    for (int i = 0; i < quantidadePecas; i++) {
        if (fscanf(arquivo, "%d;%49[^\n]\n",
                   &pecas[i].codigo,
                   pecas[i].descricao) != 2)
            goto erro;

        if (pecas[i].codigo <= 0 ||
            localizarPeca(pecas[i].codigo) != -1)
            goto erro;

        totalPecas++;
    }

    if (fscanf(arquivo, "%d", &quantidadeLotes) != 1 ||
        quantidadeLotes < 0 || quantidadeLotes > MAX_LOTES)
        goto erro;

    for (int i = 0; i < quantidadeLotes; i++) {
        if (fscanf(arquivo, "%d;%d",
                   &lotes[i].codigoPeca,
                   &lotes[i].quantidade) != 2)
            goto erro;

        if (localizarPeca(lotes[i].codigoPeca) == -1 ||
            lotes[i].quantidade < 0)
            goto erro;

        totalLotes++;
    }

    fclose(arquivo);

    printf("Dados anteriores recuperados com sucesso!\n");
    return;

erro:
    fclose(arquivo);
    totalPecas = 0;
    totalLotes = 0;
    printf("ERRO: Arquivo de estoque invalido ou incompleto!\n");
}

/* Cadastro de pecas */
void cadastrarPeca() {
    int codigo;
    char descricao[50];

    if (totalPecas >= MAX_PECAS) {
        printf("Limite de pecas atingido!\n");
        return;
    }

    if (!lerInteiro("Codigo da peca: ", &codigo)) {
        printf("Codigo invalido!\n");
        return;
    }

    if (codigo <= 0) {
        printf("O codigo deve ser positivo!\n");
        return;
    }

    if (localizarPeca(codigo) != -1) {
        printf("Codigo ja cadastrado!\n");
        return;
    }

    if (!lerTexto("Descricao da peca: ",
                  descricao, sizeof(descricao))) {
        printf("Descricao invalida!\n");
        return;
    }

    pecas[totalPecas].codigo = codigo;
    strcpy(pecas[totalPecas].descricao, descricao);
    totalPecas++;

    if (!salvarEstoque()) {
        totalPecas--;
        printf("Cadastro cancelado: dados nao foram salvos.\n");
        return;
    }

    printf("Peca cadastrada com sucesso!\n");
}

/* Registro de entrada de materiais */
void registrarEntrada() {
    int codigo;
    int quantidade;

    if (totalLotes >= MAX_LOTES) {
        printf("Limite de lotes atingido!\n");
        return;
    }

    if (!lerInteiro("Codigo da peca: ", &codigo)) {
        printf("Codigo invalido!\n");
        return;
    }

    if (localizarPeca(codigo) == -1) {
        printf("Peca nao encontrada!\n");
        return;
    }

    if (!lerInteiro("Quantidade recebida: ", &quantidade) ||
        quantidade <= 0) {
        printf("Quantidade invalida!\n");
        return;
    }

    lotes[totalLotes].codigoPeca = codigo;
    lotes[totalLotes].quantidade = quantidade;
    totalLotes++;

    if (!salvarEstoque()) {
        totalLotes--;
        printf("Entrada cancelada: dados nao foram salvos.\n");
        return;
    }

    printf("Entrada registrada com sucesso!\n");
}

/* Registro de saida utilizando FIFO */
void registrarSaida() {
    int codigo;
    int quantidade;
    int disponivel = 0;
    int restante;

    Lote lotesBackup[MAX_LOTES];

    if (!lerInteiro("Codigo da peca: ", &codigo)) {
        printf("Codigo invalido!\n");
        return;
    }

    if (localizarPeca(codigo) == -1) {
        printf("Peca nao encontrada!\n");
        return;
    }

    if (!lerInteiro("Quantidade para retirada: ", &quantidade) ||
        quantidade <= 0) {
        printf("Quantidade invalida!\n");
        return;
    }

    for (int i = 0; i < totalLotes; i++) {
        if (lotes[i].codigoPeca == codigo)
            disponivel += lotes[i].quantidade;
    }

    if (quantidade > disponivel) {
        printf("Estoque insuficiente! Disponivel: %d\n",
               disponivel);
        return;
    }

    memcpy(lotesBackup, lotes, sizeof(lotes));

    restante = quantidade;

    /* Consome primeiro os lotes mais antigos */
    for (int i = 0; i < totalLotes && restante > 0; i++) {
        if (lotes[i].codigoPeca == codigo &&
            lotes[i].quantidade > 0) {

            int retirar = lotes[i].quantidade;

            if (retirar > restante)
                retirar = restante;

            lotes[i].quantidade -= retirar;
            restante -= retirar;
        }
    }

    if (!salvarEstoque()) {
        memcpy(lotes, lotesBackup, sizeof(lotes));
        printf("Saida cancelada: dados nao foram salvos.\n");
        return;
    }

    printf("Saida registrada com sucesso!\n");
    printf("Metodo FIFO aplicado!\n");
}

/* Consulta das quantidades disponiveis */
void consultarEstoque() {
    printf("\n===== ESTOQUE DE PECAS =====\n");

    if (totalPecas == 0) {
        printf("Nenhuma peca cadastrada.\n");
        return;
    }

    for (int i = 0; i < totalPecas; i++) {
        int quantidadeTotal = 0;

        for (int j = 0; j < totalLotes; j++) {
            if (lotes[j].codigoPeca == pecas[i].codigo)
                quantidadeTotal += lotes[j].quantidade;
        }

        printf("\nCodigo: %d\n", pecas[i].codigo);
        printf("Descricao: %s\n", pecas[i].descricao);
        printf("Quantidade disponivel: %d\n",
               quantidadeTotal);
    }
}

/* Menu principal */
int main() {
    int opcao;

    carregarEstoque();

    do {
        printf("\n===== SISTEMA DE CONTROLE DE PECAS - CAOA =====\n");
        printf("1 - Cadastrar peca\n");
        printf("2 - Registrar entrada\n");
        printf("3 - Registrar saida (FIFO)\n");
        printf("4 - Consultar estoque\n");
        printf("0 - Sair\n");

        if (!lerInteiro("Escolha uma opcao: ", &opcao)) {
            printf("Opcao invalida! Digite um numero.\n");
            continue;
        }

        switch (opcao) {
            case 1:
                cadastrarPeca();
                break;

            case 2:
                registrarEntrada();
                break;

            case 3:
                registrarSaida();
                break;

            case 4:
                consultarEstoque();
                break;

            case 0:
                if (salvarEstoque())
                    printf("Dados salvos. Sistema encerrado!\n");
                else
                    printf("ATENCAO: Nao foi possivel confirmar o salvamento!\n");
                break;

            default:
                printf("Opcao invalida!\n");
        }

    } while (opcao != 0);

    return 0;
}
