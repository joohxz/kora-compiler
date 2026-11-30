/*
 * tipos.h - Tipos de dados da linguagem Kora e representação de valores.
 *
 * Kora possui quatro tipos básicos: int, double, string e bool.
 * TIPO_ERRO é usado internamente pela análise semântica para evitar
 * mensagens de erro em cascata (uma expressão com erro não gera um
 * segundo erro na expressão que a contém).
 */
#ifndef TIPOS_H
#define TIPOS_H

typedef enum {
    TIPO_INT,
    TIPO_DOUBLE,
    TIPO_STRING,
    TIPO_BOOL,
    TIPO_ERRO
} Tipo;

/* Valor em tempo de execução (usado pelo interpretador). */
typedef struct {
    Tipo   tipo;
    long   i;      /* TIPO_INT    */
    double d;      /* TIPO_DOUBLE */
    int    b;      /* TIPO_BOOL   */
    char  *s;      /* TIPO_STRING (memória pertence a quem guarda o valor) */
} Valor;

/* Devolve o nome do tipo como aparece no código-fonte ("int", "double"...). */
const char *tipo_nome(Tipo t);

#endif
