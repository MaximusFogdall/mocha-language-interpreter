#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "types.h"

void shift(Token **arr, int target, int size) {
    for (int i = target; i < size - 1; i++) {
        arr[i] = arr[i + 1];
    }
}

void clear_whitespace(char* start) {
    int c = 0;
    int i = 0;
    
    while (start[i] != '\0') {
        if (!isspace(start[i])) {
            start[c] = start[i];
            c++;
        }
        i++;
    }
    start[c] = '\0';
}

int tokens;
Token* create_token(Token* arr) {
    tokens++;
    Token *temp = realloc(arr, sizeof(Token) * (tokens));

    if (temp == NULL) {
        return arr; 
    }

    arr = temp;

    arr[tokens - 1].raised_value = NULL;

    return arr;
}

char* twin_bracket(char* start) {
    int balance = 0;
    int c = 0;

    while (1) {
        if (start[c] == '(') {
            balance++;
        }
        if (start[c] == ')') {
            balance--;
        }
        if (start[c] == '\0') {
            return NULL;
        }
        if (start[c] == ')' && balance == 0) {
            break;
        }

        c++;
    }

    return start + c;
}

Token *tokenize_expression(char *expression) {
    int c = 0;
    int balance = 0;
    int tiers = 0;
    int chars = 0;

    char valid_operators[] = ":+-*/%^&|<>=";


    char input[1024];

    input[chars] = '(';
    chars++;

    while (expression[c] != '\0') {
        input[chars] = expression[c];
        chars++;

        if (expression[c] == '(' && expression[c + 1] == ')') {
                printf("Syntax Error: Cannot pass empty input into expression tokenizer\n");
                exit(1);
                return NULL;
            } else if (expression[c] == ')' && expression[c + 1] == '(') {
                input[chars] = '*';
                chars++;
            } else if (expression[c] == ')' && (isdigit(expression[c + 1]) || isalpha(expression[c + 1]) || expression[c + 1] == '.' || expression[c + 1] == '_' || expression[c + 1] == '$')) {
                input[chars] = '*';
                chars++;
            } else if (expression[c] == '-' && (expression[c + 1] == '(' || isalpha(expression[c + 1]) || expression[c + 1] == '_' || expression[c + 1] == '$')) {
                input[chars] = '1';
                chars++;
                input[chars] = '*';
                chars++;
            } else if (expression[c + 1] == '(' && (isdigit(expression[c]) || isalpha(expression[c]) || expression[c] == '.' || expression[c] == '_')) {
                input[chars] = '*';
                chars++;
            }
        c++;
    }

    input[chars] = ')';
    chars++;
    input[chars] = '\0';
    chars++;

    if (chars == 3) {
        printf("Syntax Error: Cannot pass empty input into expression tokenizer\n");
        exit(1);
    }


    c = 0;
    tiers = 0;
    while (input[c] != '\0') {
        if (input[c] == '(') {
            balance++; tiers++;
        }
        if (input[c] == ')') {
            balance--;;
        }
        c++;
    }

    if (balance != 0) {
        printf("Syntax Error: Parenthesis imbalance\n");
        exit(1);
        return NULL;
    }

    char hierarchy[tiers][c];
    memset(hierarchy, 0, sizeof(hierarchy)); 

    c = 0;
    tiers = 0;
    while (input[c] != '\0') {
        if (input[c] == '(') {
            strncpy(hierarchy[tiers], &input[c + 1], (twin_bracket(&input[c]) - &input[c]) - 1);
            tiers++;
        }
        c++;
    }

    Token *arithmetic_tokens[tiers];
    Token *operator_tokens[tiers];
    Token *node_stack[tiers];
    int stack_ptr = 0;

    for (int i = tiers - 1; i >= 0; i--) {
        int j = 0;

        tokens = 0;
        int operators = 0;

        arithmetic_tokens[i] = malloc(sizeof(Token));
        operator_tokens[i] = malloc(sizeof(Token));

        while (hierarchy[i][j] != '\0') {
            char *ptr;
            if (isdigit(hierarchy[i][j]) || hierarchy[i][j] == '-' || hierarchy[i][j] == '.') {
                double double_num = strtod(&(*(hierarchy[i] + j)), &ptr);
                long long int_num = strtoll(&(*(hierarchy[i] + j)), &ptr, 10);
                if (double_num == int_num) {
                    strtod(&hierarchy[i][j], &ptr);

                    Token* new_token = create_token(arithmetic_tokens[i]);
                    arithmetic_tokens[i] = new_token;
                    
                    arithmetic_tokens[i][tokens - 1].type = 0;
                    arithmetic_tokens[i][tokens - 1].token.int_data.value = int_num;

                } else {
                    strtod(&hierarchy[i][j], &ptr);

                    Token* new_token = create_token(arithmetic_tokens[i]);
                    arithmetic_tokens[i] = new_token;

                    arithmetic_tokens[i][tokens - 1].type = 1;
                    arithmetic_tokens[i][tokens - 1].token.float_data.value = double_num;
                }
                int difference = ptr - (hierarchy[i] + j);
                j = j + difference;

                if (difference == 0) { 
                    printf("Syntax Error: Error parsing arithmetic expression %s\n", expression);
                    exit(1);
                    return NULL;
                }
            } else if (hierarchy[i][j] == '(') {
                Token* new_token = create_token(arithmetic_tokens[i]);
                arithmetic_tokens[i] = new_token;

                arithmetic_tokens[i][tokens - 1].type = 3;
                arithmetic_tokens[i][tokens - 1].token.group_data.ptr = node_stack[stack_ptr - 1];
                stack_ptr--;

                int difference = (twin_bracket(hierarchy[i] + j) - (hierarchy[i] + j));
                j = j + difference + 1;
            } else if (hierarchy[i][j] == 'T' || hierarchy[i][j] == 'F') {
                Token* new_token = create_token(arithmetic_tokens[i]);
                arithmetic_tokens[i] = new_token;

                arithmetic_tokens[i][tokens - 1].type = 4;
                arithmetic_tokens[i][tokens - 1].token.truth_data.value = hierarchy[i][j];

                j++;
            } else if ((isalpha(hierarchy[i][j]) && islower(hierarchy[i][j])) || hierarchy[i][j] == '_') {
                int variable_start = j;

                while (isalnum(hierarchy[i][j]) || hierarchy[i][j] == '_') {
                    j++;
                }

                Token* new_token = create_token(arithmetic_tokens[i]);
                arithmetic_tokens[i] = new_token;

                arithmetic_tokens[i][tokens - 1].type = 7;
                memset(arithmetic_tokens[i][tokens - 1].token.variable_reference_data.name, 0, 50);
                strncpy(arithmetic_tokens[i][tokens - 1].token.variable_reference_data.name, &hierarchy[i][variable_start], j - variable_start);
            } else if (hierarchy[i][j] == '$') {
                int variable_start = j + 1;
                j++;

                while (isalnum(hierarchy[i][j]) || hierarchy[i][j] == '_') {
                    j++;
                }

                Token* new_token = create_token(arithmetic_tokens[i]);
                arithmetic_tokens[i] = new_token;

                arithmetic_tokens[i][tokens - 1].type = 8;
                memset(arithmetic_tokens[i][tokens - 1].token.function_reference_data.name, 0, 50);
                strncpy(arithmetic_tokens[i][tokens - 1].token.function_reference_data.name, &hierarchy[i][variable_start], j - variable_start);
            } else {
                printf("Syntax Error: Error parsing arithmetic expression %s\n", expression);
                exit(1);
                return NULL;
            }

            int operator_found = 0;
            for (int o = 0; o < sizeof(valid_operators) - 1; o++) {
                if (hierarchy[i][j] == valid_operators[o]) {
                    operators++;
                    operator_found = 1;
                    Token *temp = realloc(operator_tokens[i], sizeof(Token) * (operators));

                    if (temp != NULL) {
                        operator_tokens[i] = temp;
                        operator_tokens[i][operators - 1].raised_value = NULL;

                        operator_tokens[i][operators - 1].type = 2;
                        operator_tokens[i][operators - 1].token.operator_data.type = hierarchy[i][j];
                        operator_tokens[i][operators - 1].token.operator_data.raised_value = NULL;

                        j++;

                        if (hierarchy[i][j] == '\0') {
                            printf("Syntax Error: Error parsing arithmetic expression %s\n", expression);
                            exit(1);
                            return NULL;
                        }

                        break;
                    }
                }
            }

            if (!operator_found && hierarchy[i][j] != '\0') {
                printf("Syntax Error: Error parsing arithmetic expression %s\n", expression);
                exit(1);
                return NULL;
            }
        }

        Token *operants_ptr[tokens];
        for (int k = 0; k < tokens; k++) {
            if (arithmetic_tokens[i][k].type != 3) {
                operants_ptr[k] = &arithmetic_tokens[i][k];
            } else {
                operants_ptr[k] = arithmetic_tokens[i][k].token.group_data.ptr;
            }
        }

        Token *operators_ptr[operators];
        for (int k = 0; k < operators; k++) {
            operators_ptr[k] = &operator_tokens[i][k];
        }

        char ordered_operators[6][3] = {":  ", "^  ", "*/%", "+- ", "><=", "&| "};
        
        for (int o = 0; o < 6; o++) {
            for (int k = 0; k < operators; k++) {
                if (operators_ptr[k]->token.operator_data.type == ordered_operators[o][0] ||
                    operators_ptr[k]->token.operator_data.type == ordered_operators[o][1] ||
                    operators_ptr[k]->token.operator_data.type == ordered_operators[o][2]
                ) {
                    operators_ptr[k]->token.operator_data.left = operants_ptr[k];
                    operators_ptr[k]->token.operator_data.right = operants_ptr[k + 1];
                    operants_ptr[k] = operators_ptr[k];


                    shift(operants_ptr, k + 1, operators + 1);
                    shift(operators_ptr, k, operators);
                    operators--;
                    k--;
                }
            }
        }

        node_stack[stack_ptr] = operants_ptr[0];
        stack_ptr++;
    }

    return node_stack[0];
}
