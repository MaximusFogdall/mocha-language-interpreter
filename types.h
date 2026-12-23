#ifndef TYPES_H
#define TYPES_H

struct Operator { char type; void *left; void *right; void *raised_value; };
struct FloatingPoint { double value; };
struct Integer { long long value; };
struct Group { int tier; void* ptr; };
struct Truth { char value; };
struct VariableReference { char name[50]; int index; };
struct FunctionReference { char name[50]; };
struct Function { char name[50]; void *next_instruction; };

struct Assignment { char name[50]; void *expression; };
struct If { void *expression; void *exit; };
struct While { void *expression; void *exit; };
struct Return { void *expression; };
struct Connection { char name[50]; void *expression; };
struct Swap { char name[50]; void *index_1; void *index_2; };
struct Print { void *expression; };
struct Listing { char name[50]; int ascii; };
struct Halt { int code; };
struct Exit { void *condition; };
struct Read { char name[50]; void *expression; };

typedef union {
    struct Operator operator_data; //2
    struct Group group_data; //3
    struct FloatingPoint float_data; //1
    struct Integer int_data; //0
    struct VariableReference variable_reference_data; //7
    struct Truth truth_data; //4
    struct FunctionReference function_reference_data; //8
    struct Function function_data; //5

    //instructions
    struct Assignment a_data; //6
    struct If if_data; //12
    struct While wh_data; //13
    struct Return r_data; //9
    struct Connection con_data; //10
    struct Swap swp_data; //11
    struct Print pr_data; //14
    struct Listing ls_data; //15
    struct Halt ex_data; //17
    struct Exit end_data; //18
    struct Read rd_data; //19
} TokenData;

typedef struct {
    TokenData token;
    int type;
    void *next_instruction;
    void *raised_value;
} Token;

#endif