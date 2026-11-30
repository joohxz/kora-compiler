/*
 * ast.h - Árvore Sintática Abstrata (AST) da linguagem Kora.
 *
 * O analisador sintático (kora.y) constrói a AST nas ações das regras.
 * Em seguida, a análise semântica e o interpretador percorrem a árvore.
 *
 * Comandos em sequência são encadeados pelo campo 'prox'.
 */
#ifndef AST_H
#define AST_H

#include <stdio.h>
#include "tipos.h"

typedef enum {
    /* comandos */
    N_PROGRAMA,   /* f[0] = lista de comandos                                 */
    N_DECL,       /* let nome: tipo [= valor];  tipo_decl, f[0] = valor (ou NULL)*/
    N_ATRIB,      /* nome = valor;              f[0] = valor                   */
    N_IF,         /* f[0] = condição, f[1] = bloco, f[2] = else (bloco/if/NULL)*/
    N_WHILE,      /* f[0] = condição, f[1] = bloco                            */
    N_FOR,        /* for nome in range(f[0], f[1]) f[2]                        */
    N_REPEAT,     /* repeat f[0] f[1]                                         */
    N_PRINT,      /* f[0] = lista de expressões (encadeadas por prox)         */
    N_BLOCO,      /* f[0] = lista de comandos                                 */
    /* expressões */
    N_INPUT,      /* input("mensagem")          texto = mensagem (ou NULL)     */
    N_BIN,        /* f[0] op f[1]                                             */
    N_UN,         /* op f[0]                                                  */
    N_BETWEEN,    /* f[0] between f[1] and f[2]                               */
    N_INT, N_DOUBLE, N_STRING, N_BOOL,
    N_VAR         /* nome                                                     */
} TipoNo;

/* Operadores (campo 'op'). */
typedef enum {
    OP_SOMA, OP_SUB, OP_MULT, OP_DIV, OP_MOD,
    OP_IGUAL, OP_DIF, OP_MENOR, OP_MENORIG, OP_MAIOR, OP_MAIORIG,
    OP_AND, OP_OR, OP_NOT, OP_NEG
} Operador;

typedef struct No {
    TipoNo tipo;
    int    linha, coluna;   /* posição no código-fonte (vinda do FLEX)       */
    Operador op;            /* N_BIN e N_UN                                  */
    Tipo   tipo_decl;       /* N_DECL: tipo declarado                        */
    Tipo   tipo_expr;       /* tipo da expressão, preenchido na semântica    */
    char  *nome;            /* N_DECL, N_ATRIB, N_FOR, N_VAR                 */
    long   ival;            /* N_INT                                         */
    double dval;            /* N_DOUBLE                                      */
    int    bval;            /* N_BOOL                                        */
    char  *texto;           /* N_STRING, N_INPUT                             */
    struct No *f[3];        /* filhos                                        */
    struct No *prox;        /* próximo comando/expressão da lista            */
} No;

/* Construtores (usados nas ações do BISON). */
No *no_novo(TipoNo t, int linha, int coluna);
No *no_programa(No *lista);
No *no_decl(char *nome, Tipo t, No *valor, int linha, int coluna);
No *no_atrib(char *nome, No *valor, int linha, int coluna);
No *no_if(No *cond, No *bloco, No *senao, int linha, int coluna);
No *no_while(No *cond, No *bloco, int linha, int coluna);
No *no_for(char *nome, No *ini, No *fim, No *bloco, int linha, int coluna);
No *no_repeat(No *vezes, No *bloco, int linha, int coluna);
No *no_print(No *lista, int linha, int coluna);
No *no_bloco(No *lista, int linha, int coluna);
No *no_input(char *msg, int linha, int coluna);
No *no_bin(Operador op, No *a, No *b, int linha, int coluna);
No *no_un(Operador op, No *a, int linha, int coluna);
No *no_between(No *x, No *ini, No *fim, int linha, int coluna);
No *no_int(long v, int linha, int coluna);
No *no_double(double v, int linha, int coluna);
No *no_string(char *s, int linha, int coluna);
No *no_bool(int v, int linha, int coluna);
No *no_var(char *nome, int linha, int coluna);

/* Acrescenta 'item' ao fim da lista encadeada por 'prox'. */
No *no_anexar(No *lista, No *item);

const char *op_texto(Operador op);
void ast_imprimir(No *n, FILE *saida);   /* opção --ast */
void ast_liberar(No *n);

#endif
