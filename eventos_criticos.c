#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>  
#include <locale.h>    // Para setlocale
#ifdef _WIN32
#include <windows.h>   // Para system("chcp")
#endif

// CONSTANTES E ENUMS
#define MAX_REGIAO  64   // tamanho máximo da string de região 
#define MAX_TIPO    32   // tamanho máximo da string de tipo

// Tipos de evento disponíveis
typedef enum {
    ACIDENTE_TRANSITO = 1,
    FALHA_SEMAFORO,
    INTERRUPCAO_ENERGIA,
    ALAGAMENTO,
    INCENDIO
} TipoEvento;

// Status do evento
typedef enum {
    ATIVO = 1,
    RESOLVIDO
} StatusEvento;

//  ESTRUTURAS
//Data e hora do registro
typedef struct {
    int dia;
    int mes;
    int ano;
    int hora;
    int minuto;
    int segundo;
} DataHora;

// Nó da Árvore AVL — representa um evento crítico
typedef struct NoAVL {
    int          id;                      // chave primária                
    TipoEvento   tipo;                   // tipo do evento                
    int          severidade;            // 1 (baixo) a 5 (crítico)       
    DataHora     timestamp;            // data/hora do registro         
    char         regiao[MAX_REGIAO];  // região da cidade         
    StatusEvento status;             // ATIVO ou RESOLVIDO            
    int          altura;            // altura do nó na árvore        
    struct NoAVL *esq;             // filho esquerdo                
    struct NoAVL *dir;            // filho direito                 
} NoAVL;

// Árvore AVL com metadados globais
typedef struct {
    NoAVL *raiz;
    int    totalRotacoes;   // contador acumulado de rotações
} ArvoreAVL;

// VARIÁVEIS GLOBAIS
static int proximoId = 1;  // gerador de IDs auto-incremento


// UTILITÁRIOS — AVL

// Retorna a altura de um nó (0 = NULL)
static int altura(NoAVL *n) {
    return n ? n->altura : 0;
}

// Retorna o maior entre dois inteiros
static int maximo(int a, int b) {
    return a > b ? a : b;
}

// Recalcula a altura de um nó com base nos filhos
static void atualizarAltura(NoAVL *n) {
    if (n)
        n->altura = 1 + maximo(altura(n->esq), altura(n->dir));
}

// Fator de balanceamento: h(esq) - h(dir)
static int fatorBalanceamento(NoAVL *n) {
    return n ? altura(n->esq) - altura(n->dir) : 0;
}

// ROTAÇÕES AVL

// Rotação simples à direita (caso LL)
static NoAVL *rotacaoDireita(NoAVL *y, ArvoreAVL *arvore) {
    NoAVL *x  = y->esq;
    NoAVL *t2 = x->dir;

    // realiza a rotação
    x->dir = y;
    y->esq = t2;

    // atualiza alturas (y primeiro, pois ficou abaixo)
    atualizarAltura(y);
    atualizarAltura(x);

    arvore->totalRotacoes++;
    return x;  // nova raiz do subárvore 
}

// Rotação simples à esquerda (caso RR) 
static NoAVL *rotacaoEsquerda(NoAVL *x, ArvoreAVL *arvore) {
    NoAVL *y  = x->dir;
    NoAVL *t2 = y->esq;

    y->esq = x;
    x->dir = t2;

    atualizarAltura(x);
    atualizarAltura(y);

    arvore->totalRotacoes++;
    return y;
}

// Aplica o rebalanceamento adequado após inserção ou remoção
static NoAVL *rebalancear(NoAVL *no, ArvoreAVL *arvore) {
    atualizarAltura(no);
    int fb = fatorBalanceamento(no);

    // Caso LL
    if (fb > 1 && fatorBalanceamento(no->esq) >= 0)
        return rotacaoDireita(no, arvore);

    // Caso LR
    if (fb > 1 && fatorBalanceamento(no->esq) < 0) {
        no->esq = rotacaoEsquerda(no->esq, arvore);
        return rotacaoDireita(no, arvore);
    }

    // Caso RR
    if (fb < -1 && fatorBalanceamento(no->dir) <= 0)
        return rotacaoEsquerda(no, arvore);

    // Caso RL
    if (fb < -1 && fatorBalanceamento(no->dir) > 0) {
        no->dir = rotacaoDireita(no->dir, arvore);
        return rotacaoEsquerda(no, arvore);
    }

    return no;  // já balanceado
}

 // CRIAÇÃO DE NÓ

static NoAVL *criarNo(int id, TipoEvento tipo, int severidade,
                      DataHora ts, const char *regiao) {
    NoAVL *n = (NoAVL *)malloc(sizeof(NoAVL));
    if (!n) {
        fprintf(stderr, "Erro: falha na alocação de memória.\n");
        exit(EXIT_FAILURE);
    }
    n->id         = id;
    n->tipo       = tipo;
    n->severidade = severidade;
    n->timestamp  = ts;
    strncpy(n->regiao, regiao, MAX_REGIAO - 1);
    n->regiao[MAX_REGIAO - 1] = '\0';
    n->status     = ATIVO;
    n->altura     = 1;
    n->esq        = NULL;
    n->dir        = NULL;
    return n;
}

 // INSERÇÃO AVL

static NoAVL *inserirAVL(NoAVL *raiz, NoAVL *novo, ArvoreAVL *arvore) {
    // Inserção BST normal
    if (!raiz) return novo;

    if (novo->id < raiz->id)
        raiz->esq = inserirAVL(raiz->esq, novo, arvore);
    else if (novo->id > raiz->id)
        raiz->dir = inserirAVL(raiz->dir, novo, arvore);
    else {
        // ID duplicado — libera e avisa
        free(novo);
        printf("[AVISO] Evento com ID %d já existe.\n", raiz->id);
        return raiz;
    }

    return rebalancear(raiz, arvore);
}

// REMOÇÃO AVL

// Retorna o nó com o menor ID na subárvore (sucessor em-ordem) 
static NoAVL *menorNo(NoAVL *n) {
    while (n->esq) n = n->esq;
    return n;
}

static NoAVL *removerAVL(NoAVL *raiz, int id, ArvoreAVL *arvore, int *sucesso) {
    if (!raiz) {
        *sucesso = 0;
        return NULL;
    }

    if (id < raiz->id)
        raiz->esq = removerAVL(raiz->esq, id, arvore, sucesso);
    else if (id > raiz->id)
        raiz->dir = removerAVL(raiz->dir, id, arvore, sucesso);
    else {
        //  Nó encontrado 
        if (raiz->status == ATIVO) {
            printf("[ERRO] O evento %d está ATIVO. Apenas eventos "
                   "RESOLVIDOS podem ser removidos.\n", id);
            *sucesso = 0;
            return raiz;
        }
        *sucesso = 1;

        if (!raiz->esq || !raiz->dir) {
            // 0 ou 1 filho
            NoAVL *temp = raiz->esq ? raiz->esq : raiz->dir;
            free(raiz);
            return temp;
        } else {
            // 2 filhos: substitui pelo sucessor em-ordem
            NoAVL *suc = menorNo(raiz->dir);
            raiz->id         = suc->id;
            raiz->tipo       = suc->tipo;
            raiz->severidade = suc->severidade;
            raiz->timestamp  = suc->timestamp;
            strncpy(raiz->regiao, suc->regiao, MAX_REGIAO - 1);
            raiz->status     = suc->status;
            raiz->dir = removerAVL(raiz->dir, suc->id, arvore, sucesso);
        }
    }

    return rebalancear(raiz, arvore);
}

// BUSCA POR ID

static NoAVL *buscarPorId(NoAVL *raiz, int id) {
    if (!raiz || raiz->id == id) return raiz;
    if (id < raiz->id) return buscarPorId(raiz->esq, id);
    return buscarPorId(raiz->dir, id);
}

 // FUNÇÕES AUXILIARES DE EXIBIÇÃO

static const char *nomeTipo(TipoEvento t) {
    switch (t) {
        case ACIDENTE_TRANSITO:   return "Acidente de Transito";
        case FALHA_SEMAFORO:      return "Falha em Semaforo";
        case INTERRUPCAO_ENERGIA: return "Interrupcao de Energia";
        case ALAGAMENTO:          return "Alagamento";
        case INCENDIO:            return "Incendio";
        default:                  return "Desconhecido";
    }
}

static const char *nomeStatus(StatusEvento s) {
    return s == ATIVO ? "ATIVO" : "RESOLVIDO";
}

static void exibirEvento(const NoAVL *n) {
    printf("  ┌─────────────────────────────────────────────────\n");
    printf("  │ ID        : %d\n", n->id);
    printf("  │ Tipo      : %s\n", nomeTipo(n->tipo));
    printf("  │ Severidade: %d\n", n->severidade);
    printf("  │ Data/Hora : %02d/%02d/%04d %02d:%02d:%02d\n",
           n->timestamp.dia, n->timestamp.mes, n->timestamp.ano,
           n->timestamp.hora, n->timestamp.minuto, n->timestamp.segundo);
    printf("  │ Regiao    : %s\n", n->regiao);
    printf("  │ Status    : %s\n", nomeStatus(n->status));
    printf("  └─────────────────────────────────────────────────\n");
}

 //CONSULTAS AVANÇADAS

// 1. Listar eventos ativos por intervalo de severidade 
static void listarPorSeveridade(NoAVL *raiz, int smin, int smax) {
    if (!raiz) return;
    listarPorSeveridade(raiz->esq, smin, smax);
    if (raiz->status == ATIVO &&
        raiz->severidade >= smin && raiz->severidade <= smax)
        exibirEvento(raiz);
    listarPorSeveridade(raiz->dir, smin, smax);
}

// Função auxiliar para comparação case-insensitive portável
static int strcasecmp_portable(const char *s1, const char *s2) {
    while (*s1 && *s2) {
        int c1 = tolower((unsigned char)*s1);
        int c2 = tolower((unsigned char)*s2);
        if (c1 != c2) return c1 - c2;
        s1++; s2++;
    }
    return tolower((unsigned char)*s1) - tolower((unsigned char)*s2);
}

// 2. Relatório por região (em-ordem → ordenado por ID) 
static void listarPorRegiao(NoAVL *raiz, const char *regiao, int *total) {
    if (!raiz) return;
    listarPorRegiao(raiz->esq, regiao, total);
    
    // ✅ Apenas eventos ATIVOS da região especificada
    if (raiz->status == ATIVO && 
        strcasecmp_portable(raiz->regiao, regiao) == 0) {
        exibirEvento(raiz);
        (*total)++;  // ✅ Agora dentro do bloco condicional
    }
    listarPorRegiao(raiz->dir, regiao, total);
}

// 3. Busca por intervalo de ID
static void listarPorIntervaloId(NoAVL *raiz, int idMin, int idMax) {
    if (!raiz) return;
    // Poda: se raiz->id < idMin, subárvore esquerda irrelevante
    if (raiz->id > idMin)
        listarPorIntervaloId(raiz->esq, idMin, idMax);
    if (raiz->id >= idMin && raiz->id <= idMax)
        exibirEvento(raiz);
    if (raiz->id < idMax)
        listarPorIntervaloId(raiz->dir, idMin, idMax);
}

 // MÉTRICAS

// Conta total de nós 
static int contarNos(NoAVL *raiz) {
    if (!raiz) return 0;
    return 1 + contarNos(raiz->esq) + contarNos(raiz->dir);
}

// Conta eventos ativos 
static int contarAtivos(NoAVL *raiz) {
    if (!raiz) return 0;
    return (raiz->status == ATIVO ? 1 : 0)
           + contarAtivos(raiz->esq)
           + contarAtivos(raiz->dir);
}

// Soma dos |fatores de balanceamento| (para cálculo da média)
static void somaFB(NoAVL *raiz, double *soma, int *qtd) {
    if (!raiz) return;
    double fb = (double)fatorBalanceamento(raiz);
    *soma += (fb < 0 ? -fb : fb);
    (*qtd)++;
    somaFB(raiz->esq, soma, qtd);
    somaFB(raiz->dir, soma, qtd);
}

static void exibirMetricas(const ArvoreAVL *arvore) {
    int    total  = contarNos(arvore->raiz);
    int    ativos = contarAtivos(arvore->raiz);
    int    alt    = altura(arvore->raiz);
    double soma   = 0.0;
    int    qtd    = 0;
    somaFB(arvore->raiz, &soma, &qtd);
    double mediaFB = qtd > 0 ? soma / qtd : 0.0;

    printf("\n  ========== METRICAS DA ARVORE AVL ==========\n");
    printf("  Altura total          : %d\n", alt);
    printf("  Total de nos          : %d\n", total);
    printf("  Eventos ativos        : %d\n", ativos);
    printf("  Eventos resolvidos    : %d\n", total - ativos);
    printf("  FB medio (|FB| medio) : %.2f\n", mediaFB);
    printf("  Total de rotacoes     : %d\n", arvore->totalRotacoes);
    printf("  ============================================\n\n");
}

 // PERCURSO EM-ORDEM (listagem completa)


static void emOrdem(NoAVL *raiz) {
    if (!raiz) return;
    emOrdem(raiz->esq);
    exibirEvento(raiz);
    emOrdem(raiz->dir);
}

 // LIBERAÇÃO DE MEMÓRIA


static void liberarArvore(NoAVL *raiz) {
    if (!raiz) return;
    liberarArvore(raiz->esq);
    liberarArvore(raiz->dir);
    free(raiz);
}


 // LEITURA DE ENTRADAS COM VALIDAÇÃO
// Lê um inteiro dentro do intervalo [min, max]
static int lerInteiro(const char *prompt, int min, int max) {
    int valor;
    char lixo;
    while (1) {
        printf("%s", prompt);
        if (scanf("%d%c", &valor, &lixo) == 2 && lixo == '\n' &&
            valor >= min && valor <= max) {
            return valor;
        }
        /* Limpa buffer */
        while (getchar() != '\n');
        printf("  [!] Entrada invalida. Informe um numero entre %d e %d.\n",
               min, max);
    }
}

// Lê uma string não-vazia
static void lerString(const char *prompt, char *dest, int maxLen) {
    while (1) {
        printf("%s", prompt);
        if (fgets(dest, maxLen, stdin)) {
            size_t len = strlen(dest);
            if (len > 0 && dest[len - 1] == '\n') dest[len - 1] = '\0';
            if (strlen(dest) > 0) return;
        }
        printf("  [!] Entrada invalida. Digite um texto nao vazio.\n");
    }
}

// Lê a data e hora interativamente com validação básica 
static DataHora lerDataHora(void) {
    DataHora dt;
    printf("  --- Data e Hora do Evento ---\n");
    dt.dia     = lerInteiro("  Dia    (1-31)  : ", 1, 31);
    dt.mes     = lerInteiro("  Mes    (1-12)  : ", 1, 12);
    dt.ano     = lerInteiro("  Ano   (2000-2100): ", 2000, 2100);
    dt.hora    = lerInteiro("  Hora   (0-23)  : ", 0, 23);
    dt.minuto  = lerInteiro("  Minuto (0-59)  : ", 0, 59);
    dt.segundo = lerInteiro("  Segundo(0-59)  : ", 0, 59);
    return dt;
}


 // CADASTRO DE EVENTO

static void cadastrarEvento(ArvoreAVL *arvore) {
    printf("\n  ===== CADASTRAR NOVO EVENTO =====\n");
    printf("  Tipos disponiveis:\n");
    printf("  1 - Acidente de Transito\n");
    printf("  2 - Falha em Semaforo\n");
    printf("  3 - Interrupcao de Energia\n");
    printf("  4 - Alagamento\n");
    printf("  5 - Incendio\n");

    TipoEvento tipo       = (TipoEvento)lerInteiro("  Tipo (1-5)        : ", 1, 5);
    int        severidade = lerInteiro(             "  Severidade (1-5)  : ", 1, 5);
    DataHora   ts         = lerDataHora();
    char       regiao[MAX_REGIAO];
    lerString("  Regiao da cidade  : ", regiao, MAX_REGIAO);

    int id = proximoId++;
    NoAVL *novo = criarNo(id, tipo, severidade, ts, regiao);
    arvore->raiz = inserirAVL(arvore->raiz, novo, arvore);
    printf("  [OK] Evento registrado com ID %d.\n\n", id);
}


 // BUSCA E EXIBIÇÃO

static void buscarEvento(ArvoreAVL *arvore) {
    printf("\n  ===== BUSCAR EVENTO POR ID =====\n");
    int id = lerInteiro("  ID do evento: ", 1, 999999);
    NoAVL *no = buscarPorId(arvore->raiz, id);
    if (!no)
        printf("  [!] Evento com ID %d nao encontrado.\n\n", id);
    else
        exibirEvento(no);
}

 // ATUALIZAÇÃO DE STATUS


static void atualizarStatus(ArvoreAVL *arvore) {
    printf("\n  ===== ATUALIZAR STATUS DE EVENTO =====\n");
    int id = lerInteiro("  ID do evento: ", 1, 999999);
    NoAVL *no = buscarPorId(arvore->raiz, id);
    if (!no) {
        printf("  [!] Evento %d nao encontrado.\n\n", id);
        return;
    }
    if (no->status == RESOLVIDO) {
        printf("  [!] Evento %d ja esta RESOLVIDO.\n\n", id);
        return;
    }
    no->status = RESOLVIDO;
    printf("  [OK] Evento %d marcado como RESOLVIDO.\n\n", id);
}

// ATUALIZAÇÃO DE SEVERIDADE
static void atualizarSeveridade(ArvoreAVL *arvore) {
    printf("\n  ===== ATUALIZAR SEVERIDADE =====\n");
    int id = lerInteiro("  ID do evento: ", 1, 999999);
    NoAVL *no = buscarPorId(arvore->raiz, id);
    if (!no) {
        printf("  [!] Evento %d nao encontrado.\n\n", id);
        return;
    }
    if (no->status == RESOLVIDO) {
        printf("  [!] Nao e possivel alterar severidade de evento RESOLVIDO.\n\n");
        return;
    }
    int nova = lerInteiro("  Nova severidade (1-5): ", 1, 5);
    no->severidade = nova;
    printf("  [OK] Severidade do evento %d atualizada para %d.\n\n", id, nova);
}

// REMOÇÃO DE EVENTO
static void removerEvento(ArvoreAVL *arvore) {
    printf("\n  ===== REMOVER EVENTO =====\n");
    int id = lerInteiro("  ID do evento a remover: ", 1, 999999);
    int sucesso = 0;
    arvore->raiz = removerAVL(arvore->raiz, id, arvore, &sucesso);
    if (sucesso)
        printf("  [OK] Evento %d removido com sucesso.\n\n", id);
    else if (buscarPorId(arvore->raiz, id) == NULL)
        printf("  [!] Evento %d nao encontrado.\n\n", id);
}


 //  SUBMENU DE CONSULTAS
static void menuConsultas(ArvoreAVL *arvore) {
    int opcao;
    do {
        printf("\n  ===== CONSULTAS AVANCADAS =====\n");
        printf("  1. Eventos ativos por intervalo de severidade\n");
        printf("  2. Relatorio por regiao\n");
        printf("  3. Busca por intervalo de ID\n");
        printf("  4. Listar todos os eventos (em-ordem)\n");
        printf("  0. Voltar\n");
        opcao = lerInteiro("  Opcao: ", 0, 4);

        switch (opcao) {
            case 1: {
                int smin = lerInteiro("  Severidade minima (1-5): ", 1, 5);
                int smax = lerInteiro("  Severidade maxima (1-5): ", smin, 5);
                printf("\n  --- Eventos ativos com severidade entre %d e %d ---\n",
                       smin, smax);
                listarPorSeveridade(arvore->raiz, smin, smax);
                break;
            }
            case 2: {
                char reg[MAX_REGIAO];
                lerString("  Regiao: ", reg, MAX_REGIAO);
                int total = 0;
                printf("\n  --- Eventos ativos na regiao \"%s\" ---\n", reg);
                listarPorRegiao(arvore->raiz, reg, &total);
                printf("  Total encontrado: %d\n", total);
                break;
            }
            case 3: {
                int idMin = lerInteiro("  ID minimo: ", 1, 999999);
                int idMax = lerInteiro("  ID maximo: ", idMin, 999999);
                printf("\n  --- Eventos com ID entre %d e %d ---\n", idMin, idMax);
                listarPorIntervaloId(arvore->raiz, idMin, idMax);
                break;
            }
            case 4:
                printf("\n  --- Todos os eventos (ordenados por ID) ---\n");
                if (!arvore->raiz)
                    printf("  [!] Arvore vazia.\n");
                else
                    emOrdem(arvore->raiz);
                break;
            case 0:
                break;
        }
    } while (opcao != 0);
}

//  SUBMENU DE ATUALIZAÇÕES
static void menuAtualizacoes(ArvoreAVL *arvore) {
    int opcao;
    do {
        printf("\n  ===== ATUALIZACOES =====\n");
        printf("  1. Alterar status para RESOLVIDO\n");
        printf("  2. Atualizar severidade\n");
        printf("  0. Voltar\n");
        opcao = lerInteiro("  Opcao: ", 0, 2);

        switch (opcao) {
            case 1: atualizarStatus(arvore);     break;
            case 2: atualizarSeveridade(arvore); break;
            case 0: break;
        }
    } while (opcao != 0);
}


 // MENU PRINCIPAL

static void menuPrincipal(ArvoreAVL *arvore) {
    int opcao;
    do {
        printf("\n=====================================================\n");
        printf("    SISTEMA DE EVENTOS CRITICOS — CIDADE INTELIGENTE  \n");
        printf(" =====================================================\n");
        printf("  1. Cadastrar novo evento\n");
        printf("  2. Buscar evento por ID\n");
        printf("  3. Remover evento (apenas RESOLVIDO)\n");
        printf("  4. Consultas avancadas\n");
        printf("  5. Atualizacoes\n");
        printf("  6. Metricas da arvore\n");
        printf("  0. Sair\n");
        opcao = lerInteiro("  Opcao: ", 0, 6);

        switch (opcao) {
            case 1: cadastrarEvento(arvore);     break;
            case 2: buscarEvento(arvore);        break;
            case 3: removerEvento(arvore);       break;
            case 4: menuConsultas(arvore);       break;
            case 5: menuAtualizacoes(arvore);    break;
            case 6: exibirMetricas(arvore);      break;
            case 0:
                printf("\n  Encerrando o sistema. Ate logo!\n\n");
                break;
        }
    } while (opcao != 0);
}

// MAIN
int main(void) {

 #ifdef _WIN32
    // Windows: configura codepage para UTF-8
    system("chcp 65001 > nul");
    setlocale(LC_ALL, "pt_BR.UTF-8");
    #else
    // Linux/macOS
    setlocale(LC_ALL, "pt_BR.UTF-8");
    #endif

    ArvoreAVL arvore;
    arvore.raiz          = NULL;
    arvore.totalRotacoes = 0;

    menuPrincipal(&arvore);
    liberarArvore(arvore.raiz);
    return 0;
}