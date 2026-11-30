/*
 * errors.c - Implementação do módulo de erros.
 *
 * O compilador não para no primeiro erro: cada fase registra o problema
 * aqui, incrementa o contador correspondente e continua a análise.
 * Ao final, o programa principal consulta os contadores para decidir
 * se o programa pode ser executado.
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include "errors.h"

static const char *arquivo_atual = "?";
static int n_lexicos = 0, n_sintaticos = 0, n_semanticos = 0, n_avisos = 0;

void erros_iniciar(const char *arquivo) {
    arquivo_atual = arquivo;
    n_lexicos = n_sintaticos = n_semanticos = n_avisos = 0;
}

/* Função comum: imprime o prefixo "arquivo:linha:coluna: <rotulo>: " e a mensagem. */
static void emitir(const char *rotulo, int linha, int coluna, const char *fmt, va_list ap) {
    fflush(stdout);  /* mantém a ordem entre a saída normal e as mensagens de erro */
    if (coluna > 0)
        fprintf(stderr, "%s:%d:%d: %s: ", arquivo_atual, linha, coluna, rotulo);
    else
        fprintf(stderr, "%s:%d: %s: ", arquivo_atual, linha, rotulo);
    vfprintf(stderr, fmt, ap);
    fputc('\n', stderr);
}

void erro_lexico(int linha, int coluna, const char *fmt, ...) {
    va_list ap; va_start(ap, fmt);
    emitir("erro léxico", linha, coluna, fmt, ap);
    va_end(ap);
    n_lexicos++;
}

void erro_sintatico(int linha, int coluna, const char *fmt, ...) {
    va_list ap; va_start(ap, fmt);
    emitir("erro sintático", linha, coluna, fmt, ap);
    va_end(ap);
    n_sintaticos++;
}

void erro_semantico(int linha, int coluna, const char *fmt, ...) {
    va_list ap; va_start(ap, fmt);
    emitir("erro semântico", linha, coluna, fmt, ap);
    va_end(ap);
    n_semanticos++;
}

void aviso(int linha, int coluna, const char *fmt, ...) {
    va_list ap; va_start(ap, fmt);
    emitir("aviso", linha, coluna, fmt, ap);
    va_end(ap);
    n_avisos++;
}

void erro_execucao(int linha, const char *fmt, ...) {
    va_list ap; va_start(ap, fmt);
    emitir("erro de execução", linha, 0, fmt, ap);
    va_end(ap);
    exit(2);
}

int total_erros(void)            { return n_lexicos + n_sintaticos + n_semanticos; }
int total_erros_lexicos(void)    { return n_lexicos; }
int total_erros_sintaticos(void) { return n_sintaticos; }
int total_erros_semanticos(void) { return n_semanticos; }
int total_avisos(void)           { return n_avisos; }

void imprimir_resumo_falha(void) {
    fflush(stdout);
    fprintf(stderr, "\nCompilação falhou: %d erro(s) [léxicos: %d, sintáticos: %d, semânticos: %d], %d aviso(s).\n",
            total_erros(), n_lexicos, n_sintaticos, n_semanticos, n_avisos);
}
