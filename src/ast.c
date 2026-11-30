/*
 * ast.c - Construção, impressão e liberação da AST.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"

No *no_novo(TipoNo t, int linha, int coluna) {
    No *n = calloc(1, sizeof(No));
    if (!n) { perror("calloc"); exit(3); }
    n->tipo = t;
    n->linha = linha;
    n->coluna = coluna;
    n->tipo_expr = TIPO_ERRO;
    return n;
}

No *no_programa(No *lista) {
    No *n = no_novo(N_PROGRAMA, 1, 1);
    n->f[0] = lista;
    return n;
}

No *no_decl(char *nome, Tipo t, No *valor, int l, int c) {
    No *n = no_novo(N_DECL, l, c);
    n->nome = nome; n->tipo_decl = t; n->f[0] = valor;
    return n;
}

No *no_atrib(char *nome, No *valor, int l, int c) {
    No *n = no_novo(N_ATRIB, l, c);
    n->nome = nome; n->f[0] = valor;
    return n;
}

No *no_if(No *cond, No *bloco, No *senao, int l, int c) {
    No *n = no_novo(N_IF, l, c);
    n->f[0] = cond; n->f[1] = bloco; n->f[2] = senao;
    return n;
}

No *no_while(No *cond, No *bloco, int l, int c) {
    No *n = no_novo(N_WHILE, l, c);
    n->f[0] = cond; n->f[1] = bloco;
    return n;
}

No *no_for(char *nome, No *ini, No *fim, No *bloco, int l, int c) {
    No *n = no_novo(N_FOR, l, c);
    n->nome = nome; n->f[0] = ini; n->f[1] = fim; n->f[2] = bloco;
    return n;
}

No *no_repeat(No *vezes, No *bloco, int l, int c) {
    No *n = no_novo(N_REPEAT, l, c);
    n->f[0] = vezes; n->f[1] = bloco;
    return n;
}

No *no_print(No *lista, int l, int c) {
    No *n = no_novo(N_PRINT, l, c);
    n->f[0] = lista;
    return n;
}

No *no_bloco(No *lista, int l, int c) {
    No *n = no_novo(N_BLOCO, l, c);
    n->f[0] = lista;
    return n;
}

No *no_input(char *msg, int l, int c) {
    No *n = no_novo(N_INPUT, l, c);
    n->texto = msg;
    return n;
}

No *no_bin(Operador op, No *a, No *b, int l, int c) {
    No *n = no_novo(N_BIN, l, c);
    n->op = op; n->f[0] = a; n->f[1] = b;
    return n;
}

No *no_un(Operador op, No *a, int l, int c) {
    No *n = no_novo(N_UN, l, c);
    n->op = op; n->f[0] = a;
    return n;
}

No *no_between(No *x, No *ini, No *fim, int l, int c) {
    No *n = no_novo(N_BETWEEN, l, c);
    n->f[0] = x; n->f[1] = ini; n->f[2] = fim;
    return n;
}

No *no_int(long v, int l, int c)      { No *n = no_novo(N_INT, l, c);    n->ival = v;  return n; }
No *no_double(double v, int l, int c) { No *n = no_novo(N_DOUBLE, l, c); n->dval = v;  return n; }
No *no_string(char *s, int l, int c)  { No *n = no_novo(N_STRING, l, c); n->texto = s; return n; }
No *no_bool(int v, int l, int c)      { No *n = no_novo(N_BOOL, l, c);   n->bval = v;  return n; }
No *no_var(char *nome, int l, int c)  { No *n = no_novo(N_VAR, l, c);    n->nome = nome; return n; }

No *no_anexar(No *lista, No *item) {
    if (!item) return lista;          /* comando descartado na recuperação de erro */
    if (!lista) return item;
    No *p = lista;
    while (p->prox) p = p->prox;
    p->prox = item;
    return lista;
}

const char *op_texto(Operador op) {
    static const char *t[] = { "+", "-", "*", "/", "%", "==", "!=", "<", "<=", ">", ">=",
                               "and", "or", "not", "-" };
    return t[op];
}

/* ---------- impressão da árvore (opção --ast) ---------- */

static void recuo(FILE *o, int nivel) { for (int i = 0; i < nivel; i++) fputs("  ", o); }

static void imprimir(No *n, FILE *o, int nivel);

static void imprimir_lista(No *n, FILE *o, int nivel) {
    for (; n; n = n->prox) imprimir(n, o, nivel);
}

static void imprimir(No *n, FILE *o, int nivel) {
    if (!n) return;
    recuo(o, nivel);
    switch (n->tipo) {
        case N_PROGRAMA: fprintf(o, "PROGRAMA\n"); imprimir_lista(n->f[0], o, nivel + 1); return;
        case N_DECL:
            fprintf(o, "DECLARACAO %s: %s  (linha %d)\n", n->nome, tipo_nome(n->tipo_decl), n->linha);
            imprimir(n->f[0], o, nivel + 1); return;
        case N_ATRIB:  fprintf(o, "ATRIBUICAO %s  (linha %d)\n", n->nome, n->linha); imprimir(n->f[0], o, nivel + 1); return;
        case N_IF:
            fprintf(o, "IF  (linha %d)\n", n->linha);
            recuo(o, nivel + 1); fprintf(o, "condicao:\n"); imprimir(n->f[0], o, nivel + 2);
            recuo(o, nivel + 1); fprintf(o, "entao:\n");    imprimir(n->f[1], o, nivel + 2);
            if (n->f[2]) { recuo(o, nivel + 1); fprintf(o, "senao:\n"); imprimir(n->f[2], o, nivel + 2); }
            return;
        case N_WHILE:
            fprintf(o, "WHILE  (linha %d)\n", n->linha);
            imprimir(n->f[0], o, nivel + 1); imprimir(n->f[1], o, nivel + 1); return;
        case N_FOR:
            fprintf(o, "FOR %s in range  (linha %d)\n", n->nome, n->linha);
            imprimir(n->f[0], o, nivel + 1); imprimir(n->f[1], o, nivel + 1); imprimir(n->f[2], o, nivel + 1); return;
        case N_REPEAT:
            fprintf(o, "REPEAT  (linha %d)\n", n->linha);
            imprimir(n->f[0], o, nivel + 1); imprimir(n->f[1], o, nivel + 1); return;
        case N_PRINT:  fprintf(o, "PRINT  (linha %d)\n", n->linha); imprimir_lista(n->f[0], o, nivel + 1); return;
        case N_BLOCO:  fprintf(o, "BLOCO\n"); imprimir_lista(n->f[0], o, nivel + 1); return;
        case N_INPUT:  fprintf(o, "INPUT \"%s\"\n", n->texto ? n->texto : ""); return;
        case N_BIN:
            fprintf(o, "OP %s\n", op_texto(n->op));
            imprimir(n->f[0], o, nivel + 1); imprimir(n->f[1], o, nivel + 1); return;
        case N_UN:     fprintf(o, "OP %s (unário)\n", op_texto(n->op)); imprimir(n->f[0], o, nivel + 1); return;
        case N_BETWEEN:
            fprintf(o, "BETWEEN\n");
            imprimir(n->f[0], o, nivel + 1); imprimir(n->f[1], o, nivel + 1); imprimir(n->f[2], o, nivel + 1); return;
        case N_INT:    fprintf(o, "INT %ld\n", n->ival); return;
        case N_DOUBLE: fprintf(o, "DOUBLE %g\n", n->dval); return;
        case N_STRING: fprintf(o, "STRING \"%s\"\n", n->texto); return;
        case N_BOOL:   fprintf(o, "BOOL %s\n", n->bval ? "true" : "false"); return;
        case N_VAR:    fprintf(o, "VAR %s\n", n->nome); return;
    }
}

void ast_imprimir(No *n, FILE *o) {
    fprintf(o, "\nÁRVORE SINTÁTICA ABSTRATA (AST)\n");
    imprimir(n, o, 0);
}

void ast_liberar(No *n) {
    while (n) {
        No *prox = n->prox;
        for (int i = 0; i < 3; i++) ast_liberar(n->f[i]);
        free(n->nome);
        free(n->texto);
        free(n);
        n = prox;
    }
}
