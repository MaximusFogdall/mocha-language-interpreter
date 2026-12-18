#include <stdio.h>
#include <stdlib.h>
#include "arithmetic_tokenizer.h"
#include "traverse.h"
#include <string.h>
#include <ctype.h>

int functions_amt = 0;

void file_reader(char *dir) {
    FILE *file = fopen(dir, "r");
    Token *functions = malloc(sizeof(Token));

    Token **conditions = malloc(sizeof(Token *));
    int conditions_amt = 0;

    int amt_keywords = 13;
    char valid_keywords[13][10] = {
        "a \0", "if \0", "wh \0", "r \0", "con \0", "swp \0", "pr \0", "ls \0", "ascii \0",
        "ex\0", "f \0", ">\0", "rd \0"
    };
    char valid_keyword_lengths[13] = {2, 3, 3, 2, 4, 4, 3, 3, 6, 2, 2, 1, 3};
    char keyword_arguments[13] = {2, 1, 1, 1, 2, 3, 1, 1, 1, 0, 1, 0, 1};

    char delimiters[] = ",";

    int buffer_size = 1024;
    char buffer[buffer_size];
    Token *previous_instruction = NULL;

    while (fgets(buffer, sizeof(buffer), file) != NULL) {
        char *ptr = buffer;
        while (*ptr != '\0' && isspace(*ptr) && *ptr != '\n') {
            ptr++;
        }

        int command_found = -1;
        for (int i = 0; i < amt_keywords; i++) {
            char *command = malloc(sizeof(char*) * valid_keyword_lengths[i] + 1);
            memset(command, 0, sizeof(char*) * valid_keyword_lengths[i]);
            strncpy(command, ptr, valid_keyword_lengths[i]);

            if (strcmp(command, valid_keywords[i]) == 0) {
                ptr = ptr + valid_keyword_lengths[i];
                command_found = i;

                break;
            }

            free(command);
        }

        if (command_found == -1) { continue; }

        clear_whitespace(ptr);
        char *tokens[keyword_arguments[command_found]];
        int tokens_amt = 0;
        char *token = strtok(ptr, delimiters);

        while (token != NULL && tokens_amt < keyword_arguments[command_found]) {
            tokens[tokens_amt] = token;
            tokens_amt++;
            token = strtok(NULL, delimiters);
        }

        if (tokens_amt != keyword_arguments[command_found]) { 
            printf("Syntax Error: Improper number of arguments used in instruction %s\n", buffer);
            exit(1);
            continue;
        }

        //f
        if (command_found == 10) {
            functions_amt++;
            Token *temp = realloc(functions, sizeof(Token) * functions_amt);

            if (temp != NULL) {
                functions = temp;
            }

            functions[functions_amt - 1].type = 5;
            memset(functions[functions_amt - 1].token.function_data.name, 0, 50);
            strncpy(functions[functions_amt - 1].token.function_data.name, tokens[0], 50);
            previous_instruction = &functions[functions_amt - 1];
            previous_instruction->next_instruction = NULL;
            continue;
        }

        if (functions_amt < 1) { continue; }

        Token *new_instruction = malloc(sizeof(Token));

        //r
        if (command_found == 3) {
            new_instruction->type = 9;
            new_instruction->token.r_data.expression = tokenize_expression(tokens[0]);
        }

        //a
        if (command_found == 0) {
            new_instruction->type = 6;
            memset(new_instruction->token.a_data.name, 0, 50);
            strncpy(new_instruction->token.a_data.name, tokens[0], 50);
            new_instruction->token.a_data.expression = tokenize_expression(tokens[1]);
        }

        //rd
        if (command_found == 12) {
            new_instruction->type = 19;
            memset(new_instruction->token.rd_data.name, 0, 50);
            strncpy(new_instruction->token.rd_data.name, tokens[0], 50);
            new_instruction->token.rd_data.expression = NULL;
        }

        //con
        if (command_found == 4) {
            new_instruction->type = 10;
            memset(new_instruction->token.con_data.name, 0, 50);
            strncpy(new_instruction->token.con_data.name, tokens[0], 50);

            new_instruction->token.con_data.expression = tokenize_expression(tokens[1]);
        }

        //swp
        if (command_found == 5) {
            new_instruction->type = 11;
            memset(new_instruction->token.swp_data.name, 0, 50);
            strncpy(new_instruction->token.swp_data.name, tokens[0], 50);

            new_instruction->token.swp_data.index_1 = tokenize_expression(tokens[1]);
            new_instruction->token.swp_data.index_2 = tokenize_expression(tokens[2]);
        }

        //if
        if (command_found == 1) {
            conditions_amt++;
            Token **temp = realloc(conditions, sizeof(Token *) * conditions_amt);

            if (temp != NULL) {
                conditions = temp;
            }

            new_instruction->type = 12;
            conditions[conditions_amt - 1] = new_instruction;

            new_instruction->token.if_data.expression = tokenize_expression(tokens[0]);
        }

        //wh
        if (command_found == 2) {
            conditions_amt++;
            Token **temp = realloc(conditions, sizeof(Token *) * conditions_amt);

            if (temp != NULL) {
                conditions = temp;
            }

            new_instruction->type = 13;
            conditions[conditions_amt - 1] = new_instruction;

            new_instruction->token.wh_data.expression = tokenize_expression(tokens[0]);
        }

        //>
        if (command_found == 11 && conditions_amt > 0) {
            new_instruction->type = 18;
            new_instruction->token.end_data.condition = conditions[conditions_amt - 1];
            
            if (conditions[conditions_amt - 1]->type == 12) {
                conditions[conditions_amt - 1]->token.if_data.exit = new_instruction;
            }

            if (conditions[conditions_amt - 1]->type == 13) {
                conditions[conditions_amt - 1]->token.wh_data.exit = new_instruction;
            }

            conditions_amt--;
        }

        //pr
        if (command_found == 6) {
            new_instruction->type = 14;
            new_instruction->token.pr_data.expression = tokenize_expression(tokens[0]);
        }

        //ls
        if (command_found == 7) {
            new_instruction->type = 15;
            memset(new_instruction->token.ls_data.name, 0, 50);
            strncpy(new_instruction->token.ls_data.name, tokens[0], 50);
            new_instruction->token.ls_data.ascii = 0;
        }

        //ascii
        if (command_found == 8) {
            new_instruction->type = 15;
            memset(new_instruction->token.ls_data.name, 0, 50);
            strncpy(new_instruction->token.ls_data.name, tokens[0], 50);
            new_instruction->token.ls_data.ascii = 1;
        }

        //ex
        if (command_found == 9) {
            new_instruction->type = 17;
        }

        if (command_found != -1) {
            new_instruction->raised_value = NULL;
            new_instruction->next_instruction = NULL;
            previous_instruction->next_instruction = new_instruction;
            previous_instruction = new_instruction;
        }
    }

    if (conditions_amt > 0) {
        printf("Syntax Error: wh or if block is not ended by a > symbol\n");
        exit(1);
    }

    free(conditions);
    fclose(file);
    if (functions_amt > 0) {
        execute(functions, functions_amt);
    }
}

int main(int argc, char *argv[]) {
    if (argc > 1) {
        file_reader(argv[1]);
    }
}