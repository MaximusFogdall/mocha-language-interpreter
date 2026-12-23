#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "types.h"
#include <string.h>
#include "arithmetic_tokenizer.h"

struct Variable {
    Token value;
    int next;
    char name[50];
};

struct Variable **variables = NULL;
int *variables_amts = NULL;
int function_level = 0;
int stack_level = 1;
Token **stack = NULL;

Token* compute (Token* left_token, Token* right_token, char operator);
void kill(int code);

struct Variable *variable_lookup (char *name, struct Variable *variables) {
    int function_index = function_level - 1;
    int amt = variables_amts[function_index];
    for (int i = 0; i < amt; i++) {
        if (strcmp(name, variables[i].name) == 0) {
            return variables + i;
        }
    }
    printf("Runtime Error: Variable %s is not defined\n", name);
    kill(1);
    return NULL;
}

void connect(char *name, Token value) {
    int function_index = function_level - 1;

    struct Variable *new_variable = NULL;
    variables_amts[function_index]++;

    struct Variable *temp = realloc(variables[function_index], sizeof(struct Variable) * variables_amts[function_index]);
    if (temp != NULL) {
        variables[function_index] = temp;
    }
    new_variable = &variables[function_index][variables_amts[function_index] - 1];
    new_variable->next = 0;

    memcpy(new_variable, &value, sizeof(Token));
    memset(new_variable->name, 0, 50);
    strncpy(new_variable->name, name, 50);

    for (int i = (variables_amts[function_index] - 2); i >= 0; i--) {
        if (strcmp(name, variables[function_index][i].name) == 0) {
            variables[function_index][i].next = (int) (new_variable - &variables[function_index][i]);
            break;
        }
    }
}

void swap(char *name, long long int index_1, long long int index_2) {
    int function_index = function_level - 1;
    int amt = variables_amts[function_index];
    Token *value_1 = NULL;
    Token *value_2 = NULL;
    int j = 0;
    for (int i = 0; i < amt; i++) {
        if (strcmp(name, variables[function_index][i].name) == 0) {
            if (j == index_1) {
                value_1 = &variables[function_index][i].value;
            }
            if (j == index_2) {
                value_2 = &variables[function_index][i].value;
            }
            j++;
        }
    }
    if (value_1 != NULL && value_2 != NULL) {
        Token temp = *value_2;
        memcpy(value_2, value_1, sizeof(Token));
        memcpy(value_1, &temp, sizeof(Token));
    }
}

Token *index_lookup(char *name, long long int index) {
    int function_index = function_level - 1;
    int amt = variables_amts[function_index];
    Token *value = NULL;
    int j = 0;
    for (int i = 0; i < amt; i++) {
        if (strcmp(name, variables[function_index][i].name) == 0) {
            if (j == index) {
                value = &variables[function_index][i].value;
                return value;
            }
            j++;
        }
    }

    Token zero;
    zero.type = 0;
    zero.token.int_data.value = 0;
    value = &zero;
    return value;
}


void assign(char *name, Token predicate) {
    int function_index = function_level - 1;
    int amt = variables_amts[function_index];
    int variable_found = 0;
    int variable_index = 0;
    for (int i = 0; i < amt; i++) {
        if (strcmp(name, variables[function_index][i].name) == 0) {
            variable_found = 1;
            variable_index = i;
            break;
        }
    }

    struct Variable *new_variable = NULL;

    if (variable_found == 0) {
        variables_amts[function_index]++;
        struct Variable *temp = realloc(variables[function_index], sizeof(struct Variable) * variables_amts[function_index]);
        if (temp != NULL) {
            variables[function_index] = temp;
        }
        new_variable = &variables[function_index][variables_amts[function_index] - 1];
        new_variable->next = 0;
    } else {
        new_variable = &variables[function_index][variable_index];
    }

    memcpy(new_variable, &predicate, sizeof(Token));
    memset(new_variable->name, 0, 50);
    strncpy(new_variable->name, name, 50);
}

void raise(Token* src, Token* dest) {
    Token *new_token = malloc(sizeof(Token));
    memcpy(new_token, src, sizeof(Token));
    dest->raised_value = new_token;
}

Token *function_lookup (char *name, int amt, Token *functions) {
    for (int i = 0; i < amt; i++) {
        if (strcmp(name, functions[i].token.function_data.name) == 0) {
            return functions + i;
        }
    }
    printf("Runtime Error: Function %s is not defined\n", name);
    kill(1);
    return NULL;
}

void print_list(char *name, int use_ascii) {
    int function_index = function_level - 1;
    int amt = variables_amts[function_index];
    for (int i = 0; i < amt; i++) {
        if (strcmp(name, variables[function_index][i].name) == 0) {
            Token *item = &variables[function_index][i].value;
            if (!use_ascii) {
                if (item->type == 0) {
                    printf("%lld ", item->token.int_data.value);
                } else if (item->type == 1) {
                    printf("%lf ", item->token.float_data.value);
                } else if (item->type == 4) {
                    printf("%c ", item->token.truth_data.value);
                }
            } else {
                if (item->type == 0) {
                    printf("%c", item->token.int_data.value);
                } else if (item->type == 1) {
                    printf("%c", item->token.float_data.value);
                } else if (item->type == 4) {
                    printf("%c", item->token.truth_data.value);
                }
            }
        }
    }
    printf("\n");
}

void stack_push(Token *ptr) {
    stack_level++;
    Token **temp = realloc(stack, sizeof(Token *) * stack_level);
    if (temp != NULL) {
        stack = temp;
    }
    stack[stack_level - 1] = ptr;
}

int execute(Token* main, int amt) {
    variables = malloc(sizeof(struct Variable *));
    stack = malloc(sizeof(Token *));
    stack[0] = main;

    while (stack_level > 0) {
        Token *current = stack[stack_level - 1];

        if (current->type == 6) {
            Token *expression = current->token.a_data.expression;
            int raised_expression = 0;
            if (expression->raised_value != NULL) { expression = expression->raised_value; raised_expression = 1; }
            if (expression->type == 0 || expression->type == 1 || expression->type == 4) {
                stack_level--;
                assign(current->token.a_data.name, *expression);
                if (raised_expression) { free(((Token *) current->token.a_data.expression)->raised_value); }
                ((Token *) current->token.a_data.expression)->raised_value = NULL;
            } else {
                stack_push(current->token.a_data.expression);
                continue;
            }
        } else if (current->type == 5) {
            stack_level--;
            function_level++;
            struct Variable **temp1 = realloc(variables, sizeof(struct Variable *) * function_level);
            if (temp1 != NULL) {
                variables = temp1;
            }

            int *temp2 = realloc(variables_amts, sizeof(int) * function_level);
            if (temp2 != NULL) {
                variables_amts = temp2;
            }

            int function_index = function_level - 1;
            if (function_level == 1) {
                variables_amts[function_index] = 0;
                variables[function_index] = malloc(sizeof(struct Variable) * variables_amts[function_index]);
            } else {
                variables_amts[function_index] = variables_amts[function_index - 1];
                variables[function_index] = malloc(sizeof(struct Variable) * variables_amts[function_index]);
                memcpy(variables[function_index], variables[function_index - 1], sizeof(struct Variable) * variables_amts[function_index]);
            }
        } else if (current->type == 2) {
            Token *left = current->token.operator_data.left;
            Token *right = current->token.operator_data.right;

            int raised_left = 0;
            int raised_right = 0;
            if (left->raised_value != NULL) { left = left->raised_value; raised_left = 1;}
            if (right->raised_value != NULL) { right = right->raised_value; raised_right = 1;}

            if (current->token.operator_data.type != ':') {
                if ((left->type == 0 || left->type == 1 || left->type == 4) &&
                    (right->type == 0 || right->type == 1 || right->type == 4)) {
                    stack_level--;
                    current->raised_value = compute(left, right, current->token.operator_data.type);
                    
                    if (raised_left) { free((((Token *) current->token.operator_data.left)->raised_value)); }
                    ((Token *) current->token.operator_data.left)->raised_value = NULL;
                    if (raised_right) { free((((Token *) current->token.operator_data.right)->raised_value)); }
                    ((Token *) current->token.operator_data.right)->raised_value = NULL;
                    continue;
                } else if (left->type != 0 && left->type != 1 && left->type != 4) {
                    stack_push(current->token.operator_data.left);
                    continue;
                } else if (right->type != 0 && right->type != 1 && right->type != 4) {
                    stack_push(current->token.operator_data.right);
                    continue;
                }
            } else if (current->token.operator_data.type == ':') {
                if (left->type == 7 && (right->type == 0 || right->type == 1)) {
                    stack_level--;
                    current->raised_value = compute(left, right, current->token.operator_data.type);
                    if (raised_right) { free((((Token *) current->token.operator_data.right)->raised_value)); }
                    ((Token *) current->token.operator_data.right)->raised_value = NULL;
                    continue;
                } else if (left->type == 7 && (right->type != 0 && right->type != 1 && right->type != 4)) {
                    stack_push(current->token.operator_data.right);
                    continue;
                } else if (left->type != 7 || right->type == 4) {
                    printf("Runtime Error: Invalid operation : on given variable types\n");
                    kill(1);
                }
            }
        } else if (current->type == 8) {
            Token *expression = current->raised_value;
            if (expression != NULL) {
                stack_level--;
                continue;
            } else {
                Token *call = function_lookup(current->token.function_reference_data.name, amt, main);
                stack_push(call);
                continue;
            }
        } else if (current->type == 9) {
            Token* expression = current->token.r_data.expression;
            int raised_expression = 0;
            if (expression->raised_value != NULL) { expression = expression->raised_value; raised_expression = 1; }
            if (expression->type == 0 || expression->type == 1 || expression->type == 4) {
                if (function_level > 1) {
                    stack_level--;
                    free(variables[function_level - 1]);
                    raise(expression, stack[stack_level - 1]);
                    if (raised_expression) { free(((Token *) current->token.r_data.expression)->raised_value); }
                    ((Token *) current->token.r_data.expression)->raised_value = NULL;
                } else {
                    break;
                }
                function_level--;
                continue;
            } else {
                stack_push(current->token.r_data.expression);
                continue;
            }
        } else if (current->type == 7) {
            struct Variable *call = variable_lookup(current->token.variable_reference_data.name, 
            variables[function_level - 1]);
            raise(&(call->value), stack[stack_level - 1]);
            stack_level--;
            continue;
        } else if (current->type == 12) {
            Token *expression = current->token.if_data.expression;
            int raised_expression = 0;
            if (expression->raised_value != NULL) { expression = expression->raised_value; raised_expression = 1; }
            if (expression->type == 4) {
                if (expression->token.truth_data.value == 'T') {
                    stack[stack_level - 1] = current->next_instruction;
                }
                if (expression->token.truth_data.value == 'F') {
                   stack[stack_level - 1] = ((Token *) current->token.if_data.exit)->next_instruction;
                   if (stack[stack_level - 1] == NULL) {
                        break;
                    }
                }
                if (raised_expression) { free(((Token *) current->token.if_data.expression)->raised_value); }
                ((Token *) current->token.if_data.expression)->raised_value = NULL;
                continue;
            } else if (expression->type == 1 || expression->type == 0) {
                printf("Runtime Error: Condition statement expected a truth value, got a number instead\n");
                kill(1);
            } else {
                stack_push(current->token.if_data.expression);
                continue;
            }
        } else if (current->type == 13) {
            Token *expression = current->token.wh_data.expression;
            int raised_expression = 0;
            if (expression->raised_value != NULL) { expression = expression->raised_value; raised_expression = 1; }
            if (expression->type == 4) {
                if (expression->token.truth_data.value == 'T') {
                    stack[stack_level - 1] = current->next_instruction;
                }
                if (expression->token.truth_data.value == 'F') {
                    stack[stack_level - 1] = ((Token *) current->token.wh_data.exit)->next_instruction;
                    if (stack[stack_level - 1] == NULL) {
                        break;
                    }
                }
                if (raised_expression) { free(((Token *) current->token.wh_data.expression)->raised_value); }
                ((Token *) current->token.wh_data.expression)->raised_value = NULL;
                continue;
            } else if (expression->type == 1 || expression->type == 0) {
                printf("Runtime Error: Condition statement expected a truth value, got a number instead\n");
                kill(1);
            } else {
                stack_push(current->token.wh_data.expression);
                continue;
            }
        } else if (current->type == 18) {
            Token *connected_type = current->token.end_data.condition;
            if (connected_type->type == 13) {
                stack[stack_level - 1] = current->token.end_data.condition;
                continue;
            } else {
                stack_level--;
            }
        } else if (current->type == 14) {
            Token *expression = current->token.pr_data.expression;
            int raised_expression = 0;
            if (expression->raised_value != NULL) { expression = expression->raised_value; raised_expression = 1; }
            if (expression->type == 0 || expression->type == 1 || expression->type == 4) {
                stack_level--;
                if (expression->type == 0) {
                    printf("%lld\n", expression->token.int_data.value);
                } else if (expression->type == 1) {
                    printf("%lf\n", expression->token.float_data.value);
                } else if (expression->type == 4) {
                    printf("%c\n", expression->token.truth_data.value);
                }
                if (raised_expression) { free(((Token *) current->token.pr_data.expression)->raised_value); }
                ((Token *) current->token.pr_data.expression)->raised_value = NULL;
            } else {
                stack_push(current->token.pr_data.expression);
                continue;
            }
        } else if (current->type == 10) {
            Token *expression = current->token.con_data.expression;
            int raised_expression = 0;
            if (expression->raised_value != NULL) { expression = expression->raised_value; raised_expression = 1; }
            if (expression->type == 0 || expression->type == 1 || expression->type == 4) {
                stack_level--;
                connect(current->token.con_data.name, *expression);
                if (raised_expression) { free(((Token *) current->token.con_data.expression)->raised_value); }
                ((Token *) current->token.con_data.expression)->raised_value = NULL;
            } else {
                stack_push(current->token.con_data.expression);
                continue;
            }
        } else if (current->type == 15) {
            stack_level--;
            print_list(current->token.ls_data.name, current->token.ls_data.ascii);
        } else if (current->type == 11) {
            Token *index_1 = current->token.swp_data.index_1;
            Token *index_2 = current->token.swp_data.index_2;
            int raised_index_1 = 0;
            int raised_index_2 = 0;
            if (index_1->raised_value != NULL) { index_1 = index_1->raised_value; raised_index_1 = 1; }
            if (index_2->raised_value != NULL) { index_2 = index_2->raised_value; raised_index_2 = 1; }
            if ((index_1->type == 0 || index_1->type == 1) && (index_2->type == 0 || index_2->type == 1)) {
                stack_level--;

                long long int index_num_1; long long int index_num_2;
                if (index_1->type == 0) { index_num_1 = index_1->token.int_data.value; }
                if (index_2->type == 0) { index_num_2 = index_2->token.int_data.value; }
                if (index_1->type == 1) { index_num_1 = (long long int) index_1->token.float_data.value; }
                if (index_2->type == 1) { index_num_2 = (long long int) index_2->token.float_data.value; }

                swap(current->token.swp_data.name, index_num_1, index_num_2);
                if (raised_index_1) { free(((Token *) current->token.swp_data.index_1)->raised_value); }
                if (raised_index_2) { free(((Token *) current->token.swp_data.index_2)->raised_value); }
                ((Token *) current->token.swp_data.index_1)->raised_value = NULL;
                ((Token *) current->token.swp_data.index_2)->raised_value = NULL;
            } else if (index_1->type == 4 || index_2->type == 4) {
                printf("Runtime Error: Swap statement expeceted a number, got a truth value instead\n");
                kill(1);
            } else if (index_1->type != 0 && index_1->type != 1) {
                stack_push(current->token.swp_data.index_1);
                continue;
            } else if (index_2->type != 0 && index_2->type != 1) {
                stack_push(current->token.swp_data.index_2);
                continue;
            }
        } else if (current->type == 17) {
            kill(0);
        } else if (current->type == 19) {
            if (current->token.rd_data.expression == NULL) {
                printf("%s: ", current->token.rd_data.name);

                char runtime_input[1024] = {0};
                if (fgets(runtime_input, sizeof(runtime_input), stdin) != NULL) {
                    clear_whitespace(runtime_input);
                    current->token.rd_data.expression = tokenize_expression(runtime_input);
                }
            }
            if (current->token.rd_data.expression != NULL) {
                Token *expression = current->token.rd_data.expression;
                int raised_expression = 0;
                if (expression->raised_value != NULL) { expression = expression->raised_value; raised_expression = 1; }
                if (expression->type == 0 || expression->type == 1 || expression->type == 4) {
                    stack_level--;
                    assign(current->token.rd_data.name, *expression);
                    if (raised_expression) { free(((Token *) current->token.rd_data.expression)->raised_value); }
                    free(current->token.rd_data.expression);
                    current->token.rd_data.expression = NULL;
                } else {
                    stack_push(current->token.rd_data.expression);
                    continue;
                }
            }
        }
        
        if (current->next_instruction != NULL) {
            stack_push(current->next_instruction);
        } else {
            break;
        }
    }

    kill(0);
}

void kill(int code) {
    for (int i = 0; i < function_level; i++) {
        free(variables[i]);
    }
    free(variables_amts);
    free(variables);
    free(stack);
    exit(code);
}

Token* compute(Token* left_token, Token* right_token, char operator) {
    Token *new_token = malloc(sizeof(Token));

    if ((left_token->type == 0 || left_token->type == 1) && (right_token->type == 0 || right_token->type == 1)) {
        double left_value; double right_value;
            
        if (left_token->type == 0) { left_value = (double) left_token->token.int_data.value; }
        if (right_token->type == 0) { right_value = (double) right_token->token.int_data.value; }
        if (left_token->type == 1) { left_value = left_token->token.float_data.value; }
        if (right_token->type == 1) { right_value = right_token->token.float_data.value; }

        if (operator == '+') {
                    if (left_token->type == 0 && right_token->type == 0) {
                        new_token->type = 0;
                        new_token->token.int_data.value = (long long) left_value + (long long) right_value;
                    } else {
                        new_token->type = 1;
                        new_token->token.float_data.value = left_value + right_value;
                    }
        } else if (operator == '*') {
                    if (left_token->type == 0 && right_token->type == 0) {
                        new_token->type = 0;
                        new_token->token.int_data.value = (long long) left_value * (long long) right_value;
                    } else {
                        new_token->type = 1;
                        new_token->token.float_data.value = left_value * right_value;
                    }
        } else if (operator == '%') {
                    new_token->type = 0;
                    new_token->token.int_data.value = (long long) left_value % (long long) right_value;
        } else if (operator == '^') {
                    if (left_token->type == 0 && right_token->type == 0) {
                        new_token->type = 0;
                        new_token->token.int_data.value = pow((long long) left_value, (long long) right_value);
                    } else {
                        new_token->type = 1;
                        new_token->token.float_data.value = pow(left_value, right_value);
                    }
        } else if (operator == '-') {
                    if (left_token->type == 0 && right_token->type == 0) {
                        new_token->type = 0;
                        new_token->token.int_data.value = (long long) left_value - (long long) right_value;
                    } else {
                        new_token->type = 1;
                        new_token->token.float_data.value = left_value - right_value;
                    }
        } else if (operator == '/') {
                    new_token->type = 1;
                    new_token->token.float_data.value = left_value / right_value;
        } else if (operator == '>') {
                    if (left_value > right_value) {
                        new_token->type = 4;
                        new_token->token.truth_data.value = 'T';
                    } else {
                        new_token->type = 4;
                        new_token->token.truth_data.value = 'F';
                    }
        } else if (operator == '<') {
                    if (left_value < right_value) {
                        new_token->type = 4;
                        new_token->token.truth_data.value = 'T';
                    } else {
                        new_token->type = 4;
                        new_token->token.truth_data.value = 'F';
                    }
        } else if (operator == '=') {
                    if (left_value == right_value) {
                        new_token->type = 4;
                        new_token->token.truth_data.value = 'T';
                    } else {
                        new_token->type = 4;
                        new_token->token.truth_data.value = 'F';
                    }
                } else {
                    printf("Runtime Error: Invalid operation %c on given variable types\n", operator);
                    kill(1);
                }
        } else if (left_token->type == 4 && right_token->type == 4) {
                if (operator == '|') {
                    if (left_token->token.truth_data.value == 'T' || right_token->token.truth_data.value == 'T') {
                        new_token->type = 4;
                        new_token->token.truth_data.value = 'T';
                    } else { new_token->type = 4; new_token->token.truth_data.value = 'F'; }
                } else if (operator == '&') {
                    if (left_token->token.truth_data.value == 'T' && right_token->token.truth_data.value == 'T') {
                        new_token->type = 4;
                        new_token->token.truth_data.value = 'T';
                    } else { new_token->type = 4; new_token->token.truth_data.value = 'F'; }
                } else if (operator == '=') {
                    if (left_token->token.truth_data.value == right_token->token.truth_data.value) {
                        new_token->type = 4;
                        new_token->token.truth_data.value = 'T';
                    } else { new_token->type = 4; new_token->token.truth_data.value = 'F'; }
                } else {
                    printf("Runtime Error: Invalid operation %c on given variable types\n", operator);
                    kill(1);
                }
            } else if (left_token->type == 0 && left_token->token.int_data.value == -1 && right_token->type == 4 && operator == '*') {
                if (right_token->token.truth_data.value == 'T') {
                    new_token->type = 4;
                    new_token->token.truth_data.value = 'F';
                } else if (right_token->token.truth_data.value == 'F') {
                    new_token->type = 4;
                    new_token->token.truth_data.value = 'T';
                } else {
                    printf("Runtime Error: Invalid operation %c on given variable types\n", operator);
                    kill(1);
                }
            } else if (left_token->type == 4 && right_token->type == 0 && right_token->token.int_data.value == -1 && operator == '*') {
                if (left_token->token.truth_data.value == 'T') {
                    new_token->type = 4;
                    new_token->token.truth_data.value = 'F';
                } else if (left_token->token.truth_data.value == 'F') {
                    new_token->type = 4;
                    new_token->token.truth_data.value = 'T';
                } else {
                    printf("Runtime Error: Invalid operation %c on given variable types\n", operator);
                    kill(1);
                }
            } else if (left_token->type == 7) {
                long long right_value;
                if (right_token->type == 0) { right_value = right_token->token.int_data.value; }
                if (right_token->type == 1) { right_value = (long long) right_token->token.float_data.value; }
                if (operator == ':') {
                    Token *lookup = index_lookup(left_token->token.variable_reference_data.name, right_value);
                    memcpy(new_token, lookup, sizeof(Token));
                }
            } else {
                printf("Runtime Error: Invalid operation %c on given variable types\n", operator);
                kill(1);
            }

    return new_token;
}