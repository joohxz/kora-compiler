/*
 * interp.c - Interpretador por percurso da árvore (tree-walking interpreter).
 *
 * Só é executado quando não houve nenhum erro léxico, sintático ou
 * semântico. Como os tipos já foram verificados, aqui só são tratados
 * os erros que dependem dos valores reais: divisão por zero e entrada
 * inválida no input.
 *
 * Os valores das variáveis ficam na própria tabela de símbolos
 * (campo 'valor'), que é reconstruída durante a execução: cada bloco
 * abre um escopo e o fecha ao terminar.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <unistd.h>
#include "interp.h"
#include "symtab.h"
#include "errors.h"

static Valor avaliar(No *n);
static void executar_cmd(No *n);

/* ---------- utilitários de valores ---------- */

static Valor v_int(long i)    { Valor v = {0}; v.tipo = TIPO_INT;    v.i = i; return v; }
static Valor v_double(double d){ Valor v = {0}; v.tipo = TIPO_DOUBLE; v.d = d; return v; }
static Valor v_bool(int b)    { Valor v = {0}; v.tipo = TIPO_BOOL;   v.b = b; return v; }
static Valor v_string(char *s){ Valor v = {0}; v.tipo = TIPO_STRING; v.s = s; return v; }  /* assume posse de s */

static double como_double(Valor v) { return v.tipo == TIPO_DOUBLE ? v.d : (double)v.i; }

static void liberar_valor(Valor *v) {
    if (v->tipo == TIPO_STRING) { free(v->s); v->s = NULL; }
}

static Valor copiar_valor(Valor v) {
    if (v.tipo == TIPO_STRING) v.s = strdup(v.s);
    return v;
}

/* Converte o valor para o tipo da variável (única conversão: int -> double). */
static Valor converter(Valor v, Tipo destino) {
    if (destino == TIPO_DOUBLE && v.tipo == TIPO_INT) return v_double((double)v.i);
    return v;
}

/* Formata um valor como texto (usado por print e pelos textos com {nome}). */
static void formatar(Valor v, char *buf, size_t tam) {
    switch (v.tipo) {
        case TIPO_INT:    snprintf(buf, tam, "%ld", v.i); break;
        case TIPO_DOUBLE:
            if (v.d == (long)v.d && v.d < 1e15 && v.d > -1e15) snprintf(buf, tam, "%.1f", v.d);
            else snprintf(buf, tam, "%.10g", v.d);
            break;
        case TIPO_BOOL:   snprintf(buf, tam, "%s", v.b ? "true" : "false"); break;
        case TIPO_STRING: snprintf(buf, tam, "%s", v.s); break;
        default:          snprintf(buf, tam, "?"); break;
    }
}

/* Substitui {nome} pelo valor da variável: "Olá, {nome}!" -> "Olá, Ana!" */
static char *interpolar(const char *txt) {
    size_t cap = strlen(txt) + 64, len = 0;
    char *r = malloc(cap);
    const char *p = txt;
    while (*p) {
        int trocou = 0;
        if (*p == '{' && (isalpha((unsigned char)p[1]) || p[1] == '_')) {
            const char *q = p + 1;
            while (isalnum((unsigned char)*q) || *q == '_') q++;
            if (*q == '}') {
                char nome[64];
                int n = (int)(q - p - 1) < 63 ? (int)(q - p - 1) : 63;
                memcpy(nome, p + 1, n); nome[n] = '\0';
                Simbolo *s = ts_buscar(nome);
                if (s) {
                    char val[512];
                    formatar(s->valor, val, sizeof val);
                    size_t vl = strlen(val);
                    while (len + vl + 1 > cap) { cap *= 2; r = realloc(r, cap); }
                    memcpy(r + len, val, vl); len += vl;
                    p = q + 1;
                    trocou = 1;
                }
            }
        }
        if (!trocou) {
            if (len + 2 > cap) { cap *= 2; r = realloc(r, cap); }
            r[len++] = *p++;
        }
    }
    r[len] = '\0';
    return r;
}

/* Lê uma linha do teclado e converte para o tipo pedido. */
static Valor ler_entrada(No *n, Tipo destino) {
    if (n->texto) {
        char *msg = interpolar(n->texto);
        fputs(msg, stdout);
        free(msg);
    }
    fflush(stdout);

    char linha[1024];
    if (!fgets(linha, sizeof linha, stdin))
        erro_execucao(n->linha, "fim da entrada: nenhum valor foi digitado para o input");
    linha[strcspn(linha, "\r\n")] = '\0';
    /* Se a entrada vem de um arquivo (testes automatizados), mostra o valor
     * lido, para que o log fique igual ao que se vê no terminal. */
    if (!isatty(fileno(stdin))) printf("%s\n", linha);

    char *fim;
    switch (destino) {
        case TIPO_INT: {
            errno = 0;
            long v = strtol(linha, &fim, 10);
            while (isspace((unsigned char)*fim)) fim++;
            if (fim == linha || *fim || errno)
                erro_execucao(n->linha, "entrada inválida: '%s' não é um número inteiro", linha);
            return v_int(v);
        }
        case TIPO_DOUBLE: {
            for (char *c = linha; *c; c++) if (*c == ',') *c = '.';   /* aceita 7,5 e 7.5 */
            errno = 0;
            double v = strtod(linha, &fim);
            while (isspace((unsigned char)*fim)) fim++;
            if (fim == linha || *fim || errno)
                erro_execucao(n->linha, "entrada inválida: '%s' não é um número", linha);
            return v_double(v);
        }
        case TIPO_BOOL:
            if (strcmp(linha, "true") == 0)  return v_bool(1);
            if (strcmp(linha, "false") == 0) return v_bool(0);
            erro_execucao(n->linha, "entrada inválida: '%s' não é true nem false", linha);
            break;
        default:
            return v_string(strdup(linha));
    }
    return v_int(0);
}

/* ---------- avaliação de expressões ---------- */

static Valor avaliar_bin(No *n) {
    /* curto-circuito para and/or */
    if (n->op == OP_AND || n->op == OP_OR) {
        Valor a = avaliar(n->f[0]);
        if (n->op == OP_AND && !a.b) return v_bool(0);
        if (n->op == OP_OR  &&  a.b) return v_bool(1);
        return v_bool(avaliar(n->f[1]).b);
    }

    Valor a = avaliar(n->f[0]);
    Valor b = avaliar(n->f[1]);
    Valor r = v_int(0);

    if (a.tipo == TIPO_STRING || b.tipo == TIPO_STRING) {
        int cmp = strcmp(a.s, b.s);
        if (n->op == OP_SOMA) {
            char *s = malloc(strlen(a.s) + strlen(b.s) + 1);
            strcpy(s, a.s); strcat(s, b.s);
            r = v_string(s);
        } else if (n->op == OP_IGUAL) r = v_bool(cmp == 0);
        else if (n->op == OP_DIF)     r = v_bool(cmp != 0);
        liberar_valor(&a); liberar_valor(&b);
        return r;
    }
    if (a.tipo == TIPO_BOOL) {   /* == e != entre bools */
        return v_bool(n->op == OP_IGUAL ? a.b == b.b : a.b != b.b);
    }

    int inteiros = (a.tipo == TIPO_INT && b.tipo == TIPO_INT);
    double x = como_double(a), y = como_double(b);
    switch (n->op) {
        case OP_SOMA: r = inteiros ? v_int(a.i + b.i) : v_double(x + y); break;
        case OP_SUB:  r = inteiros ? v_int(a.i - b.i) : v_double(x - y); break;
        case OP_MULT: r = inteiros ? v_int(a.i * b.i) : v_double(x * y); break;
        case OP_DIV:
            if (y == 0) erro_execucao(n->linha, "divisão por zero");
            r = inteiros ? v_int(a.i / b.i) : v_double(x / y);
            break;
        case OP_MOD:
            if (b.i == 0) erro_execucao(n->linha, "resto de divisão por zero (operador %%)");
            r = v_int(a.i % b.i);
            break;
        case OP_MENOR:   r = v_bool(x <  y); break;
        case OP_MENORIG: r = v_bool(x <= y); break;
        case OP_MAIOR:   r = v_bool(x >  y); break;
        case OP_MAIORIG: r = v_bool(x >= y); break;
        case OP_IGUAL:   r = v_bool(x == y); break;
        case OP_DIF:     r = v_bool(x != y); break;
        default: break;
    }
    return r;
}

static Valor avaliar(No *n) {
    switch (n->tipo) {
        case N_INT:    return v_int(n->ival);
        case N_DOUBLE: return v_double(n->dval);
        case N_BOOL:   return v_bool(n->bval);
        case N_STRING: return v_string(interpolar(n->texto));
        case N_VAR:    return copiar_valor(ts_buscar(n->nome)->valor);
        case N_UN: {
            Valor a = avaliar(n->f[0]);
            if (n->op == OP_NOT) return v_bool(!a.b);
            return a.tipo == TIPO_INT ? v_int(-a.i) : v_double(-a.d);
        }
        case N_BETWEEN: {
            double x = como_double(avaliar(n->f[0]));
            double lo = como_double(avaliar(n->f[1]));
            double hi = como_double(avaliar(n->f[2]));
            return v_bool(x >= lo && x <= hi);
        }
        case N_BIN: return avaliar_bin(n);
        default:    return v_int(0);
    }
}

/* ---------- execução de comandos ---------- */

static void guardar(Simbolo *s, Valor v) {
    liberar_valor(&s->valor);
    s->valor = converter(v, s->tipo);
    s->inicializada = 1;
}

static Valor avaliar_valor(No *valor, Tipo destino) {
    if (valor->tipo == N_INPUT) return ler_entrada(valor, destino);
    return avaliar(valor);
}

static void executar_lista(No *n) {
    for (; n; n = n->prox) executar_cmd(n);
}

static Valor valor_padrao(Tipo t) {
    switch (t) {
        case TIPO_DOUBLE: return v_double(0);
        case TIPO_STRING: return v_string(strdup(""));
        case TIPO_BOOL:   return v_bool(0);
        default:          return v_int(0);
    }
}

static void executar_cmd(No *n) {
    switch (n->tipo) {
        case N_DECL: {
            Valor v = n->f[0] ? avaliar_valor(n->f[0], n->tipo_decl) : valor_padrao(n->tipo_decl);
            Simbolo *s = ts_inserir(n->nome, n->tipo_decl, n->linha, n->coluna);
            guardar(s, v);
            break;
        }
        case N_ATRIB: {
            Simbolo *s = ts_buscar(n->nome);
            guardar(s, avaliar_valor(n->f[0], s->tipo));
            break;
        }
        case N_IF:
            if (avaliar(n->f[0]).b) executar_cmd(n->f[1]);
            else if (n->f[2])       executar_cmd(n->f[2]);
            break;
        case N_WHILE:
            while (avaliar(n->f[0]).b) executar_cmd(n->f[1]);
            break;
        case N_REPEAT: {
            long vezes = avaliar(n->f[0]).i;
            for (long k = 0; k < vezes; k++) executar_cmd(n->f[1]);
            break;
        }
        case N_FOR: {
            long ini = avaliar(n->f[0]).i;
            long fim = avaliar(n->f[1]).i;      /* como no Python: o fim não entra */
            ts_entrar_escopo();
            Simbolo *s = ts_inserir(n->nome, TIPO_INT, n->linha, n->coluna);
            for (long i = ini; i < fim; i++) {
                s->valor = v_int(i);
                executar_cmd(n->f[2]);
            }
            ts_sair_escopo(NULL);
            break;
        }
        case N_PRINT: {
            /* Avalia todas as expressões antes de imprimir: se houver erro de
             * execução (ex.: divisão por zero), nada da linha é impresso. */
            size_t cap = 256, len = 0;
            char *linha = malloc(cap);
            linha[0] = '\0';
            for (No *e = n->f[0]; e; e = e->prox) {
                Valor v = avaliar(e);
                char buf[4096];
                formatar(v, buf, sizeof buf);
                size_t bl = strlen(buf);
                while (len + bl + 1 > cap) { cap *= 2; linha = realloc(linha, cap); }
                memcpy(linha + len, buf, bl + 1);
                len += bl;
                liberar_valor(&v);
            }
            puts(linha);
            free(linha);
            break;
        }
        case N_BLOCO:
            ts_entrar_escopo();
            executar_lista(n->f[0]);
            ts_sair_escopo(NULL);
            break;
        default:
            break;
    }
}

void executar(No *raiz) {
    ts_iniciar(0);
    executar_lista(raiz->f[0]);
    ts_liberar();
    fflush(stdout);
}
