/*
 * symtab.h - Tabela de símbolos da linguagem Kora.
 *
 * Estrutura: PILHA DE ESCOPOS, em que cada escopo é uma TABELA HASH
 * (211 posições, função djb2, colisões tratadas por encadeamento).
 *
 *   - ts_entrar_escopo() empilha um escopo novo (ao abrir um bloco "{").
 *   - ts_sair_escopo()   desempilha o escopo atual (ao fechar o bloco "}").
 *   - ts_buscar()        procura do escopo mais interno até o global.
 *
 * A mesma estrutura é usada pela análise semântica (tipos e escopo) e
 * pelo interpretador (que guarda o valor de cada variável no campo 'valor').
 */
#ifndef SYMTAB_H
#define SYMTAB_H

#include <stdio.h>
#include "tipos.h"

#define TS_TAMANHO 211

typedef struct RegistroHist RegistroHist;

typedef struct Simbolo {
    char  *nome;          /* identificador como escrito no código          */
    Tipo   tipo;          /* int, double, string ou bool                   */
    int    nivel;         /* 0 = escopo global, +1 a cada bloco aninhado   */
    int    linha, coluna; /* posição da declaração                         */
    int    inicializada;  /* já recebeu valor?                             */
    int    usada;         /* foi referenciada em alguma expressão?        */
    Valor  valor;         /* valor em tempo de execução (interpretador)    */
    RegistroHist *hist;   /* registro correspondente no histórico          */
    struct Simbolo *prox; /* próximo símbolo na mesma posição da hash      */
} Simbolo;

void     ts_iniciar(int guardar_historico);
void     ts_entrar_escopo(void);
/* 'ao_remover' (pode ser NULL) é chamada para cada símbolo do escopo antes de removê-lo. */
void     ts_sair_escopo(void (*ao_remover)(Simbolo *));
Simbolo *ts_inserir(const char *nome, Tipo tipo, int linha, int coluna);
Simbolo *ts_buscar(const char *nome);
Simbolo *ts_buscar_escopo_atual(const char *nome);
int      ts_nivel(void);
void     ts_liberar(void);

/* Imprime todos os símbolos declarados durante a análise (opção --tabela). */
void     ts_imprimir_historico(FILE *saida);

#endif
