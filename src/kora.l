/*
 * kora.l - Especificação do ANALISADOR LÉXICO da linguagem Kora (FLEX).
 *
 * Responsabilidades:
 *   - agrupar os caracteres do código-fonte em tokens;
 *   - descartar espaços, quebras de linha e comentários (# ... e // ...);
 *   - registrar linha e coluna de cada token (yylloc), usadas nas mensagens;
 *   - reportar erros léxicos e continuar a análise (o caractere inválido
 *     é descartado).
 *
 * Regras de desempate do FLEX:
 *   1) vence o padrão que reconhece o lexema MAIS LONGO ("<=" e não "<" + "=");
 *   2) em empate de tamanho, vence a regra escrita PRIMEIRO. Por isso as
 *      palavras reservadas aparecem antes da regra de identificadores.
 */

%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "errors.h"
#include "kora.tab.h"

#define TAM_MAX_ID 31

static int linha = 1;
static int coluna = 1;

/* Executada antes de cada ação: guarda a posição do token e avança a coluna. */
#define YY_USER_ACTION                                   \
    yylloc.first_line   = yylloc.last_line = linha;      \
    yylloc.first_column = coluna;                        \
    coluna += yyleng;                                    \
    yylloc.last_column  = coluna - 1;

static char *processar_string(const char *txt, int tam);
%}

%option noyywrap
%option nounput
%option noinput

DIGITO      [0-9]
LETRA       [a-zA-Z_]
ID          {LETRA}({LETRA}|{DIGITO})*

%%

[ \t\r]+                { /* espaços e tabulações: ignorados */ }
\n                      { linha++; coluna = 1; }
"#"[^\n]*               { /* comentário de linha estilo Python */ }
"//"[^\n]*              { /* comentário de linha estilo JavaScript */ }

 /* ---------- palavras reservadas (antes de {ID}) ---------- */
"let"                   { return T_LET; }
"int"                   { return T_INT; }
"double"                { return T_DOUBLE; }
"string"                { return T_STRING; }
"bool"                  { return T_BOOL; }
"if"                    { return T_IF; }
"else"                  { return T_ELSE; }
"while"                 { return T_WHILE; }
"for"                   { return T_FOR; }
"in"                    { return T_IN; }
"range"                 { return T_RANGE; }
"repeat"                { return T_REPEAT; }
"between"               { return T_BETWEEN; }
"and"                   { return T_AND; }
"or"                    { return T_OR; }
"not"                   { return T_NOT; }
"print"                 { return T_PRINT; }
"input"                 { return T_INPUT; }
"true"                  { return T_TRUE; }
"false"                 { return T_FALSE; }

 /* ---------- identificadores ---------- */
{ID}                    {
                            if (yyleng > TAM_MAX_ID)
                                erro_lexico(linha, yylloc.first_column,
                                    "identificador '%s' excede o limite de %d caracteres",
                                    yytext, TAM_MAX_ID);
                            yylval.str = strdup(yytext);
                            return T_ID;
                        }

 /* ---------- números ---------- */
{DIGITO}+"."{DIGITO}+   { yylval.real = strtod(yytext, NULL); return T_LIT_DOUBLE; }
{DIGITO}+"."            {
                            erro_lexico(linha, yylloc.first_column,
                                "número mal formado '%s' (faltam dígitos após o ponto)", yytext);
                            yylval.real = strtod(yytext, NULL);
                            return T_LIT_DOUBLE;
                        }
{DIGITO}+{ID}           {
                            erro_lexico(linha, yylloc.first_column,
                                "identificador inválido '%s' (não pode começar com dígito)", yytext);
                            yylval.str = strdup(yytext);
                            return T_ID;
                        }
{DIGITO}+               { yylval.inteiro = strtol(yytext, NULL, 10); return T_LIT_INT; }

 /* ---------- textos (strings) ---------- */
\"([^"\\\n]|\\.)*\"     { yylval.str = processar_string(yytext + 1, yyleng - 2); return T_LIT_STRING; }
\"([^"\\\n]|\\.)*       {
                            erro_lexico(linha, yylloc.first_column,
                                "texto (string) não foi fechado com aspas");
                            yylval.str = processar_string(yytext + 1, yyleng - 1);
                            return T_LIT_STRING;
                        }

 /* ---------- operadores e delimitadores ---------- */
"=="                    { return T_IGUAL; }
"!="                    { return T_DIF; }
"<="                    { return T_MENORIG; }
">="                    { return T_MAIORIG; }
[-+*/%=<>(){}:;,]       { return yytext[0]; }

 /* ---------- erros léxicos ---------- */
[\200-\377]+            {
                            erro_lexico(linha, yylloc.first_column,
                                "caractere inválido '%s' (acentos só são permitidos dentro de textos)", yytext);
                        }
.                       {
                            erro_lexico(linha, yylloc.first_column,
                                "caractere inválido '%s'", yytext);
                        }

%%

/* Converte as sequências de escape \n \t \" \\ e devolve uma cópia do texto. */
static char *processar_string(const char *txt, int tam) {
    char *r = malloc(tam + 1);
    int j = 0;
    for (int i = 0; i < tam; i++) {
        if (txt[i] == '\\' && i + 1 < tam) {
            i++;
            switch (txt[i]) {
                case 'n':  r[j++] = '\n'; break;
                case 't':  r[j++] = '\t'; break;
                case '"':  r[j++] = '"';  break;
                case '\\': r[j++] = '\\'; break;
                default:
                    erro_lexico(linha, yylloc.first_column,
                        "sequência de escape inválida '\\%c' dentro do texto", txt[i]);
                    r[j++] = txt[i];
            }
        } else {
            r[j++] = txt[i];
        }
    }
    r[j] = '\0';
    return r;
}
