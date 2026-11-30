/*
 * kora.y - Especificação do ANALISADOR SINTÁTICO da linguagem Kora (BISON).
 *
 * O BISON gera um analisador ascendente LALR(1). A cada token necessário,
 * o parser chama yylex() (gerado pelo FLEX a partir de kora.l). As ações
 * semânticas de cada regra constroem a Árvore Sintática Abstrata (AST).
 *
 * Decisões que evitam ambiguidade:
 *   - blocos { } obrigatórios em if/else/while/for/repeat: elimina o
 *     conflito do "else pendente" (dangling else);
 *   - expressões lógicas e relacionais em níveis separados (expr, e_and,
 *     e_not, e_rel) e aritméticas com %left/%right: precedência igual à
 *     da matemática e nenhuma ambiguidade com o "and" do between.
 *
 * Recuperação de erros: a produção  comando : error ';'  descarta os
 * tokens até o próximo ';' e retoma a análise (modo pânico), permitindo
 * reportar vários erros sintáticos em uma única execução.
 */

%code requires {
#include "ast.h"
}

%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "errors.h"

int  yylex(void);
void yyerror(const char *msg);

No *raiz = NULL;   /* raiz da AST, usada por main.c */
%}

%locations
%define parse.error verbose

%union {
    long    inteiro;
    double  real;
    char   *str;
    No     *no;
    Tipo    tipo;
}

/* Os textos entre aspas aparecem nas mensagens de erro do BISON. */
%token END 0 "fim do arquivo"
%token <str>     T_ID          "identificador"
%token <inteiro> T_LIT_INT     "número inteiro"
%token <real>    T_LIT_DOUBLE  "número decimal"
%token <str>     T_LIT_STRING  "texto"
%token T_LET "let" T_INT "int" T_DOUBLE "double" T_STRING "string" T_BOOL "bool"
%token T_IF "if" T_ELSE "else" T_WHILE "while" T_FOR "for" T_IN "in" T_RANGE "range"
%token T_REPEAT "repeat" T_BETWEEN "between" T_AND "and" T_OR "or" T_NOT "not"
%token T_PRINT "print" T_INPUT "input" T_TRUE "true" T_FALSE "false"
%token T_IGUAL "==" T_DIF "!=" T_MENORIG "<=" T_MAIORIG ">="

/* Precedência das expressões aritméticas (de baixo para cima = maior). */
%left  '+' '-'
%left  '*' '/' '%'
%precedence UMENOS

%type <no>   lista_cmd comando declaracao valor atribuicao condicional repeticao
%type <no>   saida bloco lista_expr expr e_and e_not e_rel arit
%type <tipo> tipo

/* Libera a memória de tokens descartados durante a recuperação de erro. */
%destructor { free($$); } <str>
%destructor { ast_liberar($$); } <no>

%start programa

%%

programa
    : lista_cmd                              { raiz = no_programa($1); }
    ;

lista_cmd
    : %empty                                 { $$ = NULL; }
    | lista_cmd comando                      { $$ = no_anexar($1, $2); }
    ;

comando
    : declaracao
    | atribuicao
    | condicional
    | repeticao
    | saida
    | bloco
    | error ';'                              { $$ = NULL; yyerrok; }
    ;

/* let nome: tipo;   ou   let nome: tipo = valor; */
declaracao
    : T_LET T_ID ':' tipo ';'                { $$ = no_decl($2, $4, NULL, @2.first_line, @2.first_column); }
    | T_LET T_ID ':' tipo '=' valor ';'      { $$ = no_decl($2, $4, $6,   @2.first_line, @2.first_column); }
    ;

tipo
    : T_INT                                  { $$ = TIPO_INT; }
    | T_DOUBLE                               { $$ = TIPO_DOUBLE; }
    | T_STRING                               { $$ = TIPO_STRING; }
    | T_BOOL                                 { $$ = TIPO_BOOL; }
    ;

/* Lado direito de uma declaração/atribuição: expressão ou leitura do teclado. */
valor
    : expr
    | T_INPUT '(' ')'                        { $$ = no_input(NULL, @1.first_line, @1.first_column); }
    | T_INPUT '(' T_LIT_STRING ')'           { $$ = no_input($3,   @1.first_line, @1.first_column); }
    ;

atribuicao
    : T_ID '=' valor ';'                     { $$ = no_atrib($1, $3, @1.first_line, @1.first_column); }
    ;

/* if / else / else if  (chaves obrigatórias: sem else pendente) */
condicional
    : T_IF expr bloco                        { $$ = no_if($2, $3, NULL, @1.first_line, @1.first_column); }
    | T_IF expr bloco T_ELSE bloco           { $$ = no_if($2, $3, $5,   @1.first_line, @1.first_column); }
    | T_IF expr bloco T_ELSE condicional     { $$ = no_if($2, $3, $5,   @1.first_line, @1.first_column); }
    ;

repeticao
    : T_WHILE expr bloco                     { $$ = no_while($2, $3, @1.first_line, @1.first_column); }
    | T_FOR T_ID T_IN T_RANGE '(' expr ',' expr ')' bloco
                                             { $$ = no_for($2, $6, $8, $10, @1.first_line, @1.first_column); }
    | T_REPEAT expr bloco                    { $$ = no_repeat($2, $3, @1.first_line, @1.first_column); }
    ;

saida
    : T_PRINT '(' ')' ';'                    { $$ = no_print(NULL, @1.first_line, @1.first_column); }
    | T_PRINT '(' lista_expr ')' ';'         { $$ = no_print($3,   @1.first_line, @1.first_column); }
    ;

lista_expr
    : expr                                   { $$ = $1; }
    | lista_expr ',' expr                    { $$ = no_anexar($1, $3); }
    ;

bloco
    : '{' lista_cmd '}'                      { $$ = no_bloco($2, @1.first_line, @1.first_column); }
    ;

/* ---------- expressões (da menor para a maior precedência) ---------- */

expr
    : expr T_OR e_and                        { $$ = no_bin(OP_OR, $1, $3, @2.first_line, @2.first_column); }
    | e_and
    ;

e_and
    : e_and T_AND e_not                      { $$ = no_bin(OP_AND, $1, $3, @2.first_line, @2.first_column); }
    | e_not
    ;

e_not
    : T_NOT e_not                            { $$ = no_un(OP_NOT, $2, @1.first_line, @1.first_column); }
    | e_rel
    ;

e_rel
    : arit
    | arit T_IGUAL   arit                    { $$ = no_bin(OP_IGUAL,   $1, $3, @2.first_line, @2.first_column); }
    | arit T_DIF     arit                    { $$ = no_bin(OP_DIF,     $1, $3, @2.first_line, @2.first_column); }
    | arit '<'       arit                    { $$ = no_bin(OP_MENOR,   $1, $3, @2.first_line, @2.first_column); }
    | arit T_MENORIG arit                    { $$ = no_bin(OP_MENORIG, $1, $3, @2.first_line, @2.first_column); }
    | arit '>'       arit                    { $$ = no_bin(OP_MAIOR,   $1, $3, @2.first_line, @2.first_column); }
    | arit T_MAIORIG arit                    { $$ = no_bin(OP_MAIORIG, $1, $3, @2.first_line, @2.first_column); }
    | arit T_BETWEEN arit T_AND arit         { $$ = no_between($1, $3, $5, @2.first_line, @2.first_column); }
    ;

arit
    : arit '+' arit                          { $$ = no_bin(OP_SOMA, $1, $3, @2.first_line, @2.first_column); }
    | arit '-' arit                          { $$ = no_bin(OP_SUB,  $1, $3, @2.first_line, @2.first_column); }
    | arit '*' arit                          { $$ = no_bin(OP_MULT, $1, $3, @2.first_line, @2.first_column); }
    | arit '/' arit                          { $$ = no_bin(OP_DIV,  $1, $3, @2.first_line, @2.first_column); }
    | arit '%' arit                          { $$ = no_bin(OP_MOD,  $1, $3, @2.first_line, @2.first_column); }
    | '-' arit %prec UMENOS                  { $$ = no_un(OP_NEG, $2, @1.first_line, @1.first_column); }
    | '(' expr ')'                           { $$ = $2; }
    | T_LIT_INT                              { $$ = no_int($1,    @1.first_line, @1.first_column); }
    | T_LIT_DOUBLE                           { $$ = no_double($1, @1.first_line, @1.first_column); }
    | T_LIT_STRING                           { $$ = no_string($1, @1.first_line, @1.first_column); }
    | T_TRUE                                 { $$ = no_bool(1,    @1.first_line, @1.first_column); }
    | T_FALSE                                { $$ = no_bool(0,    @1.first_line, @1.first_column); }
    | T_ID                                   { $$ = no_var($1,    @1.first_line, @1.first_column); }
    ;

%%

/*
 * Chamada pelo BISON ao detectar um erro sintático. A mensagem original
 * (em inglês) tem o formato:
 *     syntax error, unexpected X, expecting A or B
 * e é traduzida para:
 *     encontrado X, mas era esperado A ou B
 */
void yyerror(const char *msg) {
    char buf[512];
    const char *p = strstr(msg, "unexpected ");
    if (p) {
        p += strlen("unexpected ");
        const char *esp = strstr(p, ", expecting ");
        size_t n = esp ? (size_t)(esp - p) : strlen(p);
        int k = snprintf(buf, sizeof buf, "encontrado %.*s", (int)n, p);
        if (esp) {
            esp += strlen(", expecting ");
            k += snprintf(buf + k, sizeof buf - k, ", mas era esperado ");
            /* troca " or " por " ou " */
            while (*esp && k < (int)sizeof buf - 5) {
                if (strncmp(esp, " or ", 4) == 0) { memcpy(buf + k, " ou ", 4); k += 4; esp += 4; }
                else buf[k++] = *esp++;
            }
            buf[k] = '\0';
        }
        else if (strncmp(p, "fim do arquivo", 14) == 0)
            snprintf(buf + k, sizeof buf - k, " (verifique se todas as chaves '{' foram fechadas)");
        else
            snprintf(buf + k, sizeof buf - k, " (comando ou expressão incompleta)");
    } else {
        snprintf(buf, sizeof buf, "%s", msg);
    }
    erro_sintatico(yylloc.first_line, yylloc.first_column, "%s", buf);
}
