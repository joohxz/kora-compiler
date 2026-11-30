/*
 * symtab.c - Implementação da tabela de símbolos (pilha de tabelas hash).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "symtab.h"

/* Um escopo = uma tabela hash + ponteiro para o escopo anterior (pilha). */
typedef struct Escopo {
    Simbolo *tabela[TS_TAMANHO];
    int nivel;
    struct Escopo *anterior;
} Escopo;

/* Histórico de todas as declarações, usado apenas para a opção --tabela. */
struct RegistroHist {
    char *nome;
    Tipo  tipo;
    int   nivel, linha, coluna;
    int   inicializada, usada;
    struct RegistroHist *prox;
};

static Escopo *topo = NULL;
static int guardar_hist = 0;
static RegistroHist *hist_ini = NULL, *hist_fim = NULL;

const char *tipo_nome(Tipo t) {
    switch (t) {
        case TIPO_INT:    return "int";
        case TIPO_DOUBLE: return "double";
        case TIPO_STRING: return "string";
        case TIPO_BOOL:   return "bool";
        default:          return "<erro>";
    }
}

/* Função de dispersão djb2 (Daniel J. Bernstein). */
static unsigned hash(const char *s) {
    unsigned long h = 5381;
    int c;
    while ((c = (unsigned char)*s++))
        h = h * 33 + c;
    return (unsigned)(h % TS_TAMANHO);
}

void ts_iniciar(int guardar_historico) {
    ts_liberar();
    guardar_hist = guardar_historico;
    ts_entrar_escopo();          /* escopo global (nível 0) */
}

void ts_entrar_escopo(void) {
    Escopo *e = calloc(1, sizeof(Escopo));
    if (!e) { perror("calloc"); exit(3); }
    e->nivel = topo ? topo->nivel + 1 : 0;
    e->anterior = topo;
    topo = e;
}

void ts_sair_escopo(void (*ao_remover)(Simbolo *)) {
    if (!topo) return;
    for (int i = 0; i < TS_TAMANHO; i++) {
        Simbolo *s = topo->tabela[i];
        while (s) {
            Simbolo *prox = s->prox;
            if (ao_remover) ao_remover(s);
            if (s->hist) {                       /* atualiza o histórico com o estado final */
                s->hist->inicializada = s->inicializada;
                s->hist->usada = s->usada;
            }
            if (s->valor.tipo == TIPO_STRING) free(s->valor.s);
            free(s->nome);
            free(s);
            s = prox;
        }
    }
    Escopo *ant = topo->anterior;
    free(topo);
    topo = ant;
}

Simbolo *ts_buscar_escopo_atual(const char *nome) {
    if (!topo) return NULL;
    for (Simbolo *s = topo->tabela[hash(nome)]; s; s = s->prox)
        if (strcmp(s->nome, nome) == 0) return s;
    return NULL;
}

Simbolo *ts_buscar(const char *nome) {
    unsigned h = hash(nome);
    for (Escopo *e = topo; e; e = e->anterior)
        for (Simbolo *s = e->tabela[h]; s; s = s->prox)
            if (strcmp(s->nome, nome) == 0) return s;
    return NULL;
}

Simbolo *ts_inserir(const char *nome, Tipo tipo, int linha, int coluna) {
    if (ts_buscar_escopo_atual(nome)) return NULL;   /* já declarado neste escopo */
    Simbolo *s = calloc(1, sizeof(Simbolo));
    if (!s) { perror("calloc"); exit(3); }
    s->nome = strdup(nome);
    s->tipo = tipo;
    s->nivel = topo->nivel;
    s->linha = linha;
    s->coluna = coluna;
    s->valor.tipo = TIPO_ERRO;   /* sem valor ainda */
    unsigned h = hash(nome);
    s->prox = topo->tabela[h];   /* insere no início da lista da posição h */
    topo->tabela[h] = s;

    if (guardar_hist) {
        RegistroHist *r = calloc(1, sizeof(RegistroHist));
        r->nome = strdup(nome);
        r->tipo = tipo;
        r->nivel = s->nivel;
        r->linha = linha;
        r->coluna = coluna;
        if (hist_fim) hist_fim->prox = r; else hist_ini = r;
        hist_fim = r;
        s->hist = r;
    }
    return s;
}

int ts_nivel(void) { return topo ? topo->nivel : -1; }

void ts_liberar(void) {
    while (topo) ts_sair_escopo(NULL);
}

/* Imprime 'txt' alinhado à esquerda em 'largura' colunas, contando
 * caracteres UTF-8 (e não bytes), para que "não" fique alinhado. */
static void celula(FILE *out, const char *txt, int largura) {
    int n = 0;
    for (const unsigned char *p = (const unsigned char *)txt; *p; p++)
        if ((*p & 0xC0) != 0x80) n++;
    fprintf(out, " %s", txt);
    for (int i = n; i < largura; i++) fputc(' ', out);
    fputs(" |", out);
}

void ts_imprimir_historico(FILE *out) {
    fprintf(out, "\nTABELA DE SÍMBOLOS (%d posições por escopo, hash djb2)\n", TS_TAMANHO);
    fprintf(out, "+----------------------+---------+--------+-------------+--------------+-------+\n");
    fprintf(out, "| Nome                 | Tipo    | Escopo | Declaração  | Inicializada | Usada |\n");
    fprintf(out, "+----------------------+---------+--------+-------------+--------------+-------+\n");
    for (RegistroHist *r = hist_ini; r; r = r->prox) {
        char pos[32];
        snprintf(pos, sizeof pos, "linha %d", r->linha);
        char niv[16];
        snprintf(niv, sizeof niv, "%d", r->nivel);
        fputc('|', out);
        celula(out, r->nome, 20);
        celula(out, tipo_nome(r->tipo), 7);
        celula(out, niv, 6);
        celula(out, pos, 11);
        celula(out, r->inicializada ? "sim" : "não", 12);
        celula(out, r->usada ? "sim" : "não", 5);
        fputc('\n', out);
    }
    fprintf(out, "+----------------------+---------+--------+-------------+--------------+-------+\n");
    fprintf(out, "Escopo 0 = global; cada bloco { } aumenta o nível em 1.\n");
}
