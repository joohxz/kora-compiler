/*
 * errors.h - Registro e emissão padronizada de erros e avisos.
 *
 * Todas as mensagens seguem o formato:
 *     arquivo.kr:linha:coluna: erro <tipo>: descrição
 * e são escritas na saída de erro padrão (stderr).
 */
#ifndef ERRORS_H
#define ERRORS_H

void erros_iniciar(const char *arquivo);

void erro_lexico(int linha, int coluna, const char *fmt, ...);
void erro_sintatico(int linha, int coluna, const char *fmt, ...);
void erro_semantico(int linha, int coluna, const char *fmt, ...);
void aviso(int linha, int coluna, const char *fmt, ...);

/* Erro em tempo de execução: imprime a mensagem e encerra com código 2. */
void erro_execucao(int linha, const char *fmt, ...);

int total_erros(void);
int total_erros_lexicos(void);
int total_erros_sintaticos(void);
int total_erros_semanticos(void);
int total_avisos(void);

/* Imprime "Compilação falhou: N erro(s), M aviso(s)." em stderr. */
void imprimir_resumo_falha(void);

#endif
