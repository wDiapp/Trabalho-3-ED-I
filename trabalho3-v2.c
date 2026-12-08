#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define TAM_PALAVRA 50

typedef struct{
    int *posicoes;
    int qtdOcorrencias;
    int capacidade;
    char palavra[TAM_PALAVRA];
} itemV;

//======================================================//

char *texto = NULL;
int tamTexto = 0;
itemV *vocabulario = NULL;
int totalVocabulario = 0;
int capVocab = 0;
int itemAtual = -1;
int proxOcorr = 0;

//======================================================//

void exibeMenu();
void limpaBuffer();
void limpaTela();
void pausa();
char *lerArquivo(char nome[], int *tamanho);
void liberaTudo();
char tiraAcento(unsigned char c);
char leLetra(char s[], int *i);
void normalizaPalavra(char entrada[], char saida[]);
void tokenizacao();
void insereVocab(char palavra[], int pos);
void mergeS(int esq, int dir);
void merge(int esq, int meio, int dir);
int buscaSequencial(char palavra[], int *comparacoes);
int buscaBinaria(char palavra[], int *comparacoes);
void imprimeTrecho(int de, int ate);
void exibeContexto(int pos);
void processaTexto();
void exibeIndice();
void procuraPalavra();
void proximaOcorrencia();

//======================================================//

int main()
{
    int opcao = -1;
    int leuOpcao;

    do
    {
        limpaTela();
        exibeMenu();
        leuOpcao = scanf("%d", &opcao);

        if(leuOpcao == EOF)
            opcao = 0;
        else if(leuOpcao != 1)
            opcao = -1;

        switch(opcao)
        {
            case 1:
                processaTexto();
                break;
            case 2:
                exibeIndice();
                break;
            case 3:
                procuraPalavra();
                break;
            case 4:
                proximaOcorrencia();
                break;
            case 0:
                break;
            default:
                printf("Opcao invalida\n");
        }

        if(opcao != 0)
            pausa();
    }
    while(opcao != 0);

    liberaTudo();
    return 0;
}

//======================================================//

void exibeMenu()
{
    printf("==================MENU==================\n");
    printf("1. Processar texto\n");
    printf("2. Arquivo invertido\n");
    printf("3. Procurar palavra (primeira ocorrencia)\n");
    printf("4. Procurar proxima ocorrencia\n");
    printf("0. Sair\n");
    printf("Opcao: ");
}

void limpaBuffer()
{
    int c;
    while((c = getchar()) != '\n' && c != EOF);
}

void limpaTela()
{
    system("clear");
}

void pausa()
{
    printf("\nPressione ENTER para continuar");
    limpaBuffer();
    getchar();
}

char *lerArquivo(char nome[], int *tamanho)
{
    FILE *f = fopen(nome, "rb");
    if(f == NULL)
        return NULL;

    fseek(f, 0, SEEK_END);
    long tam = ftell(f);
    rewind(f);

    char *buf = malloc(tam + 1);
    if(buf == NULL)
    {
        fclose(f);
        return NULL;
    }

    size_t lidos = fread(buf, 1, tam, f);
    buf[lidos] = '\0';
    fclose(f);

    *tamanho = (int)lidos;
    return buf;
}

void liberaTudo()
{
    for(int i = 0; i < totalVocabulario; i++)
        free(vocabulario[i].posicoes);

    free(vocabulario);
    free(texto);

    vocabulario = NULL;
    texto = NULL;
    totalVocabulario = 0;
    capVocab = 0;
    tamTexto = 0;
    itemAtual = -1;
    proxOcorr = 0;
}

char tiraAcento(unsigned char c)
{
    if(c <= 0x9F)
        c = c + 0x20;

    if(c >= 0xA0 && c <= 0xA5)
        return 'a';
    if(c == 0xA7)
        return 'c';
    if(c >= 0xA8 && c <= 0xAB)
        return 'e';
    if(c >= 0xAC && c <= 0xAF)
        return 'i';
    if(c >= 0xB2 && c <= 0xB6)
        return 'o';
    if(c >= 0xB9 && c <= 0xBC)
        return 'u';

    return 0;
}

char leLetra(char s[], int *i)
{
    unsigned char c = s[*i];

    if(c == 0xC3 && s[*i + 1] != '\0')
    {
        (*i)++;
        return tiraAcento((unsigned char)s[*i]);
    }

    if(isalnum(c))
        return tolower(c);

    return 0;
}

void normalizaPalavra(char entrada[], char saida[])
{
    int pos = 0;

    for(int i = 0; entrada[i] != '\0'; i++)
    {
        char letra = leLetra(entrada, &i);

        if(letra != 0 && pos < TAM_PALAVRA - 1)
            saida[pos++] = letra;
    }

    saida[pos] = '\0';
}

void tokenizacao()
{
    char palavra[TAM_PALAVRA];
    int pos = 0;
    int inicio = 0;

    for(int i = 0; i <= tamTexto; i++)
    {
        int atual = i;
        char letra = leLetra(texto, &i);

        if(letra != 0)
        {
            if(pos == 0)
                inicio = atual;
            if(pos < TAM_PALAVRA - 1)
                palavra[pos++] = letra;
        }
        else if(pos > 0)
        {
            palavra[pos] = '\0';
            insereVocab(palavra, inicio);
            pos = 0;
        }
    }
}

void insereVocab(char palavra[], int pos)
{
    int comp;
    int idx = buscaSequencial(palavra, &comp);

    if(idx == -1)
    {
        if(totalVocabulario == capVocab)
        {
            capVocab = capVocab * 2;
            vocabulario = realloc(vocabulario, capVocab * sizeof(itemV));
        }

        idx = totalVocabulario;
        strcpy(vocabulario[idx].palavra, palavra);
        vocabulario[idx].capacidade = 4;
        vocabulario[idx].qtdOcorrencias = 0;
        vocabulario[idx].posicoes = malloc(vocabulario[idx].capacidade * sizeof(int));
        totalVocabulario++;
    }

    if(vocabulario[idx].qtdOcorrencias == vocabulario[idx].capacidade)
    {
        vocabulario[idx].capacidade = vocabulario[idx].capacidade * 2;
        vocabulario[idx].posicoes = realloc(vocabulario[idx].posicoes, vocabulario[idx].capacidade * sizeof(int));
    }

    vocabulario[idx].posicoes[vocabulario[idx].qtdOcorrencias] = pos;
    vocabulario[idx].qtdOcorrencias++;
}

void mergeS(int esq, int dir)
{
    if(esq < dir)
    {
        int meio = esq + (dir - esq) / 2;
        mergeS(esq, meio);
        mergeS(meio + 1, dir);
        merge(esq, meio, dir);
    }
}

void merge(int esq, int meio, int dir)
{
    int tE = meio - esq + 1;
    int tD = dir - meio;

    itemV *vE = malloc(tE * sizeof(itemV));
    itemV *vD = malloc(tD * sizeof(itemV));

    for(int i = 0; i < tE; i++)
        vE[i] = vocabulario[esq + i];

    for(int j = 0; j < tD; j++)
        vD[j] = vocabulario[meio + 1 + j];

    int i = 0, j = 0, k = esq;

    while(i < tE && j < tD)
    {
        if(strcmp(vE[i].palavra, vD[j].palavra) <= 0)
            vocabulario[k++] = vE[i++];
        else
            vocabulario[k++] = vD[j++];
    }

    while(i < tE)
        vocabulario[k++] = vE[i++];

    while(j < tD)
        vocabulario[k++] = vD[j++];

    free(vE);
    free(vD);
}

int buscaSequencial(char palavra[], int *comparacoes)
{
    *comparacoes = 0;

    for(int i = 0; i < totalVocabulario; i++)
    {
        (*comparacoes)++;
        if(strcmp(palavra, vocabulario[i].palavra) == 0)
            return i;
    }

    return -1;
}

int buscaBinaria(char palavra[], int *comparacoes)
{
    int esq = 0;
    int dir = totalVocabulario - 1;
    int meio, comp;

    *comparacoes = 0;

    while(esq <= dir)
    {
        meio = esq + (dir - esq) / 2;

        (*comparacoes)++;
        comp = strcmp(palavra, vocabulario[meio].palavra);

        if(comp == 0)
            return meio;
        else if(comp < 0)
            dir = meio - 1;
        else
            esq = meio + 1;
    }

    return -1;
}

void imprimeTrecho(int de, int ate)
{
    for(int i = de; i < ate; i++)
    {
        if(texto[i] == '\n')
            putchar(' ');
        else
            putchar(texto[i]);
    }
}

void exibeContexto(int pos)
{
    int ini = pos;
    int fimPalavra = pos;
    int fim;

    while(isalnum((unsigned char)texto[fimPalavra]) || (unsigned char)texto[fimPalavra] >= 128)
        fimPalavra++;

    fim = fimPalavra;

    for(int k = 0; k < 3; k++)
    {
        while(ini > 0 && isspace((unsigned char)texto[ini - 1]))
            ini--;
        while(ini > 0 && !isspace((unsigned char)texto[ini - 1]))
            ini--;

        while(texto[fim] != '\0' && isspace((unsigned char)texto[fim]))
            fim++;
        while(texto[fim] != '\0' && !isspace((unsigned char)texto[fim]))
            fim++;
    }

    printf("Contexto: ...");
    imprimeTrecho(ini, pos);
    printf("[");
    imprimeTrecho(pos, fimPalavra);
    printf("]");
    imprimeTrecho(fimPalavra, fim);
    printf("...\n");
}

void processaTexto()
{
    char nome[256];
    int tam = 0;

    printf("Nome do arquivo: ");
    if(scanf("%255s", nome) != 1)
        return;

    char *novoTexto = lerArquivo(nome, &tam);
    if(novoTexto == NULL)
    {
        printf("Nao foi possivel abrir o arquivo '%s'.\n", nome);
        return;
    }

    liberaTudo();

    texto = novoTexto;
    tamTexto = tam;

    capVocab = 16;
    vocabulario = malloc(capVocab * sizeof(itemV));
    if(vocabulario == NULL)
    {
        printf("Erro de memoria.\n");
        liberaTudo();
        return;
    }

    tokenizacao();

    if(totalVocabulario > 0)
        mergeS(0, totalVocabulario - 1);

    printf("Texto processado com sucesso (%d palavras no vocabulario).\n", totalVocabulario);
}

void exibeIndice()
{
    if(totalVocabulario == 0)
    {
        printf("Nenhum texto processado.\n");
        return;
    }

    for(int i = 0; i < totalVocabulario; i++)
    {
        printf("%s (%d): ", vocabulario[i].palavra, vocabulario[i].qtdOcorrencias);
        for(int j = 0; j < vocabulario[i].qtdOcorrencias; j++)
            printf("%d ", vocabulario[i].posicoes[j]);
        printf("\n");
    }
}

void procuraPalavra()
{
    char entrada[256];
    char palavra[TAM_PALAVRA];
    int metodo, comp, idx;

    if(totalVocabulario == 0)
    {
        printf("Nenhum texto processado.\n");
        return;
    }

    printf("Palavra: ");
    if(scanf("%255s", entrada) != 1)
        return;

    normalizaPalavra(entrada, palavra);
    if(palavra[0] == '\0')
    {
        printf("Digite uma palavra valida.\n");
        return;
    }

    printf("Metodo (1 = sequencial, 2 = binaria): ");
    if(scanf("%d", &metodo) != 1)
    {
        printf("Metodo invalido.\n");
        return;
    }

    if(metodo == 1)
        idx = buscaSequencial(palavra, &comp);
    else if(metodo == 2)
        idx = buscaBinaria(palavra, &comp);
    else
    {
        printf("Metodo invalido.\n");
        return;
    }

    if(idx < 0)
    {
        printf("A palavra '%s' nao foi encontrada no texto (%d comparacoes).\n", palavra, comp);
        itemAtual = -1;
        return;
    }

    int pos = vocabulario[idx].posicoes[0];

    printf("Comparacoes: %d\n", comp);
    printf("Total de ocorrencias: %d\n", vocabulario[idx].qtdOcorrencias);
    printf("Primeira ocorrencia: posicao (byte) %d\n", pos);
    exibeContexto(pos);

    itemAtual = idx;
    proxOcorr = 1;
}

void proximaOcorrencia()
{
    if(itemAtual < 0)
    {
        printf("Faca uma busca antes (opcao 3).\n");
        return;
    }

    if(proxOcorr >= vocabulario[itemAtual].qtdOcorrencias)
    {
        printf("Fim da lista de ocorrencias de '%s'.\n", vocabulario[itemAtual].palavra);
        return;
    }

    int pos = vocabulario[itemAtual].posicoes[proxOcorr];

    printf("Ocorrencia %d de %d: posicao (byte) %d\n", proxOcorr + 1, vocabulario[itemAtual].qtdOcorrencias, pos);
    exibeContexto(pos);

    proxOcorr++;
}
