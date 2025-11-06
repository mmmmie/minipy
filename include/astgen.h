#ifndef ASTGEN_H
#define ASTGEN_H

/*
 * astgen.h - AST Data Structures and Creation Functions
 *
 * Acknowledgment:
 *     The design and structure of some parts of the code — particularly the AstElement
 *     data structure used here — were inspired by the Stack Overflow
 *     answer to "How do I implement if statement in Flex/Bison?"
 *     (https://stackoverflow.com/questions/2644597/how-do-i-implement-if-statement-in-flex-bison).
 *     While the code has been significantly extended and customized to suit the project’s
 *     requirements, the general framework and ideas for AST construction and dispatch were
 *     adapted from this source.
 */

/*
 * The AstElement struct and related functions form the core of how we build
 * and manage Abstract Syntax Trees for the Minipy interpreter.
 */
typedef enum
{
    /* Literal types */
    ekId, ekNumber, ekBoolean, ekFloat, ekString, ekNone,
    /* Unary and binary operations */
    ekUnaExpression, ekBinExpression,
    /* Data structures */
    ekArray, ekTuple, ekDictPair, ekDict, ekListGet, ekAppend,
    /* Function and method calls */
    ekParameterList, ekFunction, ekCall, ekReturn,
    /* Assignments */
    ekAssignment, ekAugAssignment,
    /* Control flow */
    ekIf, ekElifs, ekWhile, ekFor,
    /* Statements */
    ekStatements,
    /* Marker for the last element in a list */
    ekLastElement
} Kind;

struct AstElement
{
    Kind kind;
    union
    {
        /* Basic literals or named items */
        char* name;
        int val;
        double fVal;
        char* strVal;
        /* Unary expression data */
        struct
        {
            struct AstElement* operand;
            char* op;
        } unaExpression;
        /* Binary expression data */
        struct
        {
            struct AstElement *left, *right;
            char* op;
        } binExpression;
        /* Lists, tuples, or dictionary elements */
        struct
        {
            int size;
            struct AstElement* index;
            struct AstElement** elements;
        } list;
        struct
        {
            struct AstElement* index;
            struct AstElement* list;
        } listGet;
        struct
        {
            struct AstElement* list;
            struct AstElement* toAppend;
        } append;
        /* Key-value pairs for dictionaries */
        struct
        {
            struct AstElement* key;
            struct AstElement* value;
        } pair;
        /* Parameter lists for function definitions or calls */
        struct
        {
            int count;
            struct AstElement** params;
        } parameterList;
        /* Function definitions and calls */
        struct
        {
            char* name;
            struct AstElement* params;
            struct AstElement* statements;
        } function;
        struct
        {
            char* name;
            struct AstElement* params;
        } call;
        /* Return statements */
        struct
        {
            struct AstElement* exp;
        } returnStmt;
        /* Assignments and Augmented Assignments */
        struct
        {
            struct AstElement* target;
            struct AstElement* right;
        } assignment;
        struct
        {
            struct AstElement* target;
            char* op;
            struct AstElement* right;
        } augAssignment;
        /* If statements, optional elif/else blocks */
        struct
        {
            struct AstElement* cond;
            struct AstElement* statements;
            struct AstElement* elifStatements;
            struct AstElement* elseStatements;
        } ifStmt;
        struct
        {
            int count;
            struct AstElement** elifs;
        } elifStmts;
        /* While loops */
        struct
        {
            struct AstElement* cond;
            struct AstElement* statements;
        } whileStmt;
        /* For loops */
        struct
        {
            char* var;
            struct AstElement* iter;
            struct AstElement* statements;
        } forStmt;
        /* Compound statements */
        struct
        {
            int count;
            struct AstElement** statements;
        } statements;
    } data;
};

/* Function Prototypes */

/* Parameter list creation and management */
struct AstElement* makeParameterList();
void addParameter(struct AstElement* list, struct AstElement* param);

/* Functions */
struct AstElement* makeFunction(char* name, struct AstElement* parameter_list, struct AstElement* exec);

/* Assignments */
struct AstElement* makeAssignment(struct AstElement* target, struct AstElement* val);
struct AstElement* makeAugAssignment(struct AstElement* target, char* op, struct AstElement* right);

/* Expression Constructors */
struct AstElement* makeExpByName(char* name);
struct AstElement* makeExpByNum(int val);
struct AstElement* makeExpByBool(int val);
struct AstElement* makeExpByFloat(double fVal);
struct AstElement* makeExpByString(char* str);
struct AstElement* makeNone();
struct AstElement* makeUnaExp(char* op, struct AstElement* operand);
struct AstElement* makeBinExp(struct AstElement* left, struct AstElement* right, char* op);

/* Collections and Access */
struct AstElement* makeList(struct AstElement* list);
struct AstElement* makeAppend(struct AstElement* list, struct AstElement* toAppend);
struct AstElement* makeArray();
void addArray(struct AstElement* list, struct AstElement* element);
struct AstElement* makeTuple();
void addTuple(struct AstElement* list, struct AstElement* element);
struct AstElement* makeDictPair(struct AstElement* key, struct AstElement* value);
struct AstElement* makeDictPairs();
void addDict(struct AstElement* list, struct AstElement* pair);
struct AstElement* makeListGet(struct AstElement* list, struct AstElement* index);

/* Control Flow */
struct AstElement* makeIf(struct AstElement* cond, struct AstElement* exec, struct AstElement* elifs, struct AstElement* elseExec);
struct AstElement* appendElif(struct AstElement* elifs, struct AstElement* cond, struct AstElement* exec);
struct AstElement* makeWhile(struct AstElement* cond, struct AstElement* exec);
struct AstElement* makeFor(char* var, struct AstElement* iter, struct AstElement* exec);

/* Function Calls and Return */
struct AstElement* makeCall(char* name, struct AstElement* params);
struct AstElement* makeReturn(struct AstElement* exp);

/* Statements */
struct AstElement* makeStmts(struct AstElement* dest, struct AstElement* toAppend);

/* Utility */
char* kindToString(int kind);

#endif /* ASTGEN_H */
