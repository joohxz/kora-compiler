/*
 * semantic.c - Análise semântica da linguagem Kora.
 *
 * Verifica, consultando a tabela de símbolos:
 *   - uso de variável não declarada;
 *   - declaração duplicada no mesmo escopo;
 *   - compatibilidade de tipos em atribuições e expressões;
 *   - condições de if/while do tipo bool; repeat e range com int;
 *   - variáveis usadas dentro de textos com {nome}.
 * Emite avisos para variável nunca usada e uso antes de receber valor.
 *
 * Regras de tipos:
 *   + - * /     int/double  -> double se algum operando for double, senão int
 *   +           string + string -> string (concatenação)
 *   %           int, int -> int
 *   < <= > >=   int/double -> bool
 *   == !=       mesmo tipo (ou int com double) -> bool
 *   and or not  bool -> bool
 *   between     três valores int/double -> bool
 *   atribuição  mesmo tipo, ou int -> double (única conversão implícita)
 */
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "semantic.h"
#include "symtab.h"
#include "errors.h"

static Tipo verificar_expr(No *n);
static void verificar_cmd(No *n);

static int numerico(Tipo t) { return t == TIPO_INT || t == TIPO_DOUBLE; }

/* Pode-se guardar um valor do tipo 'origem' numa variável do tipo 'destino'? */
static int atribuivel(Tipo destino, Tipo origem) {
    return origem == TIPO_ERRO || destino == origem ||
           (destino == TIPO_DOUBLE && origem == TIPO_INT);
}

/* Chamada ao sair de cada escopo: avisa sobre variáveis nunca usadas. */
static void avisar_nao_usada(Simbolo *s) {
    if (!s->usada)
        aviso(s->linha, s->coluna, "variável '%s' declarada e nunca usada", s->nome);
}

/* Marca a variável como usada e devolve seu símbolo (ou NULL + erro). */
static Simbolo *usar_variavel(const char *nome, int linha, int coluna, const char *contexto) {
    Simbolo *s = ts_buscar(nome);
    if (!s) {
        erro_semantico(linha, coluna, "variável '%s' não declarada%s", nome, contexto);
        return NULL;
    }
    s->usada = 1;
    if (!s->inicializada) {
        aviso(linha, coluna, "variável '%s' usada antes de receber um valor", nome);
        s->inicializada = 1;   /* avisa apenas uma vez */
    }
    return s;
}

/* Verifica as variáveis citadas dentro de um texto: "Olá, {nome}!" */
static void verificar_interpolacao(No *n) {
    const char *p = n->texto;
    while ((p = strchr(p, '{')) != NULL) {
        const char *q = p + 1;
        if (isalpha((unsigned char)*q) || *q == '_') {
            const char *ini = q;
            while (isalnum((unsigned char)*q) || *q == '_') q++;
            if (*q == '}') {
                char nome[64];
                int len = (int)(q - ini) < 63 ? (int)(q - ini) : 63;
                memcpy(nome, ini, len);
                nome[len] = '\0';
                usar_variavel(nome, n->linha, n->coluna, " (usada dentro do texto)");
            }
        }
        p++;
    }
}

static void exigir_tipo(No *expr, Tipo esperado, const char *onde) {
    Tipo t = verificar_expr(expr);
    if (t != TIPO_ERRO && t != esperado)
        erro_semantico(expr->linha, expr->coluna, "%s deve ser do tipo %s, mas é %s",
                       onde, tipo_nome(esperado), tipo_nome(t));
}

static Tipo verificar_expr(No *n) {
    Tipo a, b, c, r = TIPO_ERRO;
    switch (n->tipo) {
        case N_INT:    r = TIPO_INT;    break;
        case N_DOUBLE: r = TIPO_DOUBLE; break;
        case N_BOOL:   r = TIPO_BOOL;   break;
        case N_STRING: verificar_interpolacao(n); r = TIPO_STRING; break;
        case N_VAR: {
            Simbolo *s = usar_variavel(n->nome, n->linha, n->coluna, "");
            r = s ? s->tipo : TIPO_ERRO;
            break;
        }
        case N_UN:
            a = verificar_expr(n->f[0]);
            if (a == TIPO_ERRO) break;
            if (n->op == OP_NOT) {
                if (a == TIPO_BOOL) r = TIPO_BOOL;
                else erro_semantico(n->linha, n->coluna, "operador 'not' exige bool, mas recebeu %s", tipo_nome(a));
            } else {
                if (numerico(a)) r = a;
                else erro_semantico(n->linha, n->coluna, "operador '-' (negativo) exige número, mas recebeu %s", tipo_nome(a));
            }
            break;
        case N_BETWEEN:
            a = verificar_expr(n->f[0]);
            b = verificar_expr(n->f[1]);
            c = verificar_expr(n->f[2]);
            if (a == TIPO_ERRO || b == TIPO_ERRO || c == TIPO_ERRO) break;
            if (numerico(a) && numerico(b) && numerico(c)) r = TIPO_BOOL;
            else erro_semantico(n->linha, n->coluna, "'between' exige valores numéricos (recebeu %s, %s e %s)",
                                tipo_nome(a), tipo_nome(b), tipo_nome(c));
            break;
        case N_BIN:
            a = verificar_expr(n->f[0]);
            b = verificar_expr(n->f[1]);
            if (a == TIPO_ERRO || b == TIPO_ERRO) break;
            switch (n->op) {
                case OP_SOMA:
                    if (a == TIPO_STRING && b == TIPO_STRING) { r = TIPO_STRING; break; }
                    /* fallthrough */
                case OP_SUB: case OP_MULT: case OP_DIV:
                    if (numerico(a) && numerico(b))
                        r = (a == TIPO_DOUBLE || b == TIPO_DOUBLE) ? TIPO_DOUBLE : TIPO_INT;
                    break;
                case OP_MOD:
                    if (a == TIPO_INT && b == TIPO_INT) r = TIPO_INT;
                    break;
                case OP_MENOR: case OP_MENORIG: case OP_MAIOR: case OP_MAIORIG:
                    if (numerico(a) && numerico(b)) r = TIPO_BOOL;
                    break;
                case OP_IGUAL: case OP_DIF:
                    if (a == b || (numerico(a) && numerico(b))) r = TIPO_BOOL;
                    break;
                case OP_AND: case OP_OR:
                    if (a == TIPO_BOOL && b == TIPO_BOOL) r = TIPO_BOOL;
                    break;
                default: break;
            }
            if (r == TIPO_ERRO)
                erro_semantico(n->linha, n->coluna, "operador '%s' não pode ser aplicado a %s e %s",
                               op_texto(n->op), tipo_nome(a), tipo_nome(b));
            break;
        case N_INPUT:
            /* input só é aceito como valor de declaração/atribuição (garantido pela gramática) */
            r = TIPO_ERRO;
            break;
        default:
            break;
    }
    n->tipo_expr = r;
    return r;
}

/* Verifica o valor atribuído a uma variável do tipo 'destino'. */
static void verificar_valor(No *valor, Tipo destino, const char *nome) {
    if (valor->tipo == N_INPUT) { valor->tipo_expr = destino; return; }   /* input converte para o tipo da variável */
    Tipo t = verificar_expr(valor);
    if (!atribuivel(destino, t))
        erro_semantico(valor->linha, valor->coluna,
            "tipos incompatíveis: não é possível guardar %s na variável '%s' do tipo %s",
            tipo_nome(t), nome, tipo_nome(destino));
}

static void verificar_lista(No *n) {
    for (; n; n = n->prox) verificar_cmd(n);
}

static void verificar_cmd(No *n) {
    switch (n->tipo) {
        case N_DECL: {
            if (n->f[0]) verificar_valor(n->f[0], n->tipo_decl, n->nome);   /* antes de inserir: "let x: int = x;" é erro */
            Simbolo *ant = ts_buscar_escopo_atual(n->nome);
            if (ant) {
                erro_semantico(n->linha, n->coluna, "variável '%s' já foi declarada neste escopo (linha %d)",
                               n->nome, ant->linha);
                break;
            }
            Simbolo *s = ts_inserir(n->nome, n->tipo_decl, n->linha, n->coluna);
            s->inicializada = (n->f[0] != NULL);
            break;
        }
        case N_ATRIB: {
            Simbolo *s = ts_buscar(n->nome);
            if (!s) {
                erro_semantico(n->linha, n->coluna, "variável '%s' não declarada (use 'let %s: tipo' antes)", n->nome, n->nome);
                if (n->f[0] && n->f[0]->tipo != N_INPUT) verificar_expr(n->f[0]);
                break;
            }
            verificar_valor(n->f[0], s->tipo, n->nome);
            s->inicializada = 1;
            break;
        }
        case N_IF:
            exigir_tipo(n->f[0], TIPO_BOOL, "a condição do 'if'");
            verificar_cmd(n->f[1]);
            if (n->f[2]) verificar_cmd(n->f[2]);
            break;
        case N_WHILE:
            exigir_tipo(n->f[0], TIPO_BOOL, "a condição do 'while'");
            verificar_cmd(n->f[1]);
            break;
        case N_REPEAT:
            exigir_tipo(n->f[0], TIPO_INT, "a quantidade de repetições do 'repeat'");
            verificar_cmd(n->f[1]);
            break;
        case N_FOR: {
            exigir_tipo(n->f[0], TIPO_INT, "o início do 'range'");
            exigir_tipo(n->f[1], TIPO_INT, "o fim do 'range'");
            ts_entrar_escopo();                       /* a variável do for só existe no laço */
            Simbolo *s = ts_inserir(n->nome, TIPO_INT, n->linha, n->coluna);
            s->inicializada = 1;
            s->usada = 1;
            verificar_cmd(n->f[2]);
            ts_sair_escopo(avisar_nao_usada);
            break;
        }
        case N_PRINT:
            for (No *e = n->f[0]; e; e = e->prox) verificar_expr(e);
            break;
        case N_BLOCO:
            ts_entrar_escopo();
            verificar_lista(n->f[0]);
            ts_sair_escopo(avisar_nao_usada);
            break;
        default:
            break;
    }
}

int analisar_semantica(No *raiz) {
    int antes = total_erros_semanticos();
    verificar_lista(raiz->f[0]);
    /* avisos de variáveis globais não usadas são emitidos ao fechar o escopo global */
    ts_sair_escopo(avisar_nao_usada);
    return total_erros_semanticos() - antes;
}
