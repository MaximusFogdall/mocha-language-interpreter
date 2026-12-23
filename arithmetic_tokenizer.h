#ifndef ARITHMETIC_TOKENIZER_H
#define ARITHMETIC_TOKENIZER_H
#include "types.h"

void shift(Token **arr, int target, int size);
char* twin_bracket(char* start);
Token *tokenize_expression(char *expression);
Token *create_token(Token *token, int tokens);
void clear_whitespace(char *start);

#endif