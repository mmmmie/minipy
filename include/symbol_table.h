#ifndef SYMBOL_TABLE_H
#define SYMBOL_TABLE_H

#include "astgen.h" /* For functions */
#include "object.h"

/*
 * symbol_table.h - Symbol Table Definition and API
 *
 * This header defines a simple symbol table for storing variables and
 * function definitions (AST nodes). Each entry tracks a name, a symbol type
 * (variable or function), and either an Object* or an AST pointer.
 */

/*
 * SymbolType:
 *   Indicates whether a symbol entry holds a variable or a function.
 */
typedef enum
{
    SYMBOL_VARIABLE,
    SYMBOL_FUNCTION
} SymbolType;

/*
 * Symbol:
 *   Union of either a variable (Object*) or a function (AstElement*).
 */
typedef struct
{
    SymbolType type;
    union
    {
        Object* variable;
        struct AstElement* function;
    } value;
} Symbol;

/*
 * SymbolEntry:
 *   Associates a symbol's name with the actual symbol data (variable or function).
 */
typedef struct
{
    char* name;
    Symbol symbol;
} SymbolEntry;

/*
 * SymbolTable:
 *   A dynamic array of SymbolEntry objects with a count and capacity.
 */
typedef struct {
    int count;
    int capacity;
    SymbolEntry* entries;
} SymbolTable;

/* Initialize an empty symbol table and free it afterward */
void initSymbolTable(SymbolTable* table);
void freeSymbolTable(SymbolTable* table);

/*
 * buildSymbolTableFrom:
 *   Copies the contents of 'src' into 'dest' for new scopes or runtime environments.
 */
void buildSymbolTableFrom(SymbolTable* dest, SymbolTable* src);

/* Variable-related functions */
void addVariable(SymbolTable* table, const char* name, Object* value);
Object* getVariable(SymbolTable* table, const char* name);

/* Function-related functions */
void addFunction(SymbolTable* table, const char* name, struct AstElement* statements);
struct AstElement* getFunction(SymbolTable* table, const char* name);

/*
 * printSymbolTable:
 *   Debug function to list the table's contents (variables, functions, and refcounts).
 */
void printSymbolTable(SymbolTable* table);

#endif
