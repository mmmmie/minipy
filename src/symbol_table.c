#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "symbol_table.h"

/*
 * symbol_table.c - Implementation of Symbol Table
 *
 * This file contains functions to initialize, free, and manipulate a
 * simple symbol table for storing variable bindings (Object*) and function
 * definitions (AstElement*). It supports building new tables from existing
 * ones, which can be useful for scoping in an interpreter.
 */

/*
 * checkAlloc:
 *   Simple wrapper around malloc that exits on failure.
 */
static void* checkAlloc(size_t size)
{
    void* ptr = malloc(size);
    if (!ptr)
    {
        fprintf(stderr, "Error: Out of memory.\n");
        exit(EXIT_FAILURE);
    }
    return ptr;
}

/*
 * initSymbolTable:
 *   Initializes a SymbolTable with a default capacity of 10 entries.
 */
void initSymbolTable(SymbolTable* table)
{
    table->count = 0;
    table->capacity = 10; // Initial capacity
    table->entries = checkAlloc(sizeof(SymbolEntry) * table->capacity);
}

/*
 * freeSymbolTable:
 *   Frees all names and decrefs any stored Objects. Function references
 *   are not decrefed as they are AST nodes (usually globally managed).
 */
void freeSymbolTable(SymbolTable* table)
{
    for (int i = 0; i < table->count; i++)
    {
        free(table->entries[i].name);
        if (table->entries[i].symbol.type == SYMBOL_VARIABLE)
        {
            Object* obj = table->entries[i].symbol.value.variable;
            if (obj) decref(obj);
        }
    }
    free(table->entries);
}

/*
 * buildSymbolTableFrom:
 *   Creates a new, empty symbol table (dest), then copies each entry from src.
 *   If it's a variable, we incref its Object; if it's a function, we just copy
 *   the pointer to the AstElement.
 */
void buildSymbolTableFrom(SymbolTable* dest, SymbolTable* src)
{
    initSymbolTable(dest);

    if (!src || src->count == 0)
        return;

    dest->capacity = src->count;
    dest->count = src->count;
    dest->entries = malloc(sizeof(SymbolEntry) * dest->capacity);

    for (int i = 0; i < src->count; i++)
    {
        SymbolEntry se = src->entries[i];
        dest->entries[i].name = strdup(src->entries[i].name);
        dest->entries[i].symbol = src->entries[i].symbol;
        if (se.symbol.type == SYMBOL_FUNCTION) continue;
        incref(se.symbol.value.variable);
    }
}

/*
 * resizeSymbolTable:
 *   Doubles the capacity when the current count meets or exceeds capacity.
 */
static void resizeSymbolTable(SymbolTable* table)
{
    if (table->count >= table->capacity)
    {
        table->capacity *= 2;
        table->entries = realloc(table->entries, sizeof(SymbolEntry) * table->capacity);
        if (!table->entries)
        {
            fprintf(stderr, "Error: Out of memory during table resize.\n");
            exit(EXIT_FAILURE);
        }
    }
}

/*
 * lookupOrCreateEntry:
 *   Searches for an entry by name; if not found, creates a new entry
 *   with a default symbol type of SYMBOL_VARIABLE.
 */
static SymbolEntry* lookupOrCreateEntry(SymbolTable* table, const char* name)
{
    /* Try to find existing */
    for (int i = 0; i < table->count; i++)
    {
        if (strcmp(table->entries[i].name, name) == 0)
        {
            return &table->entries[i];
        }
    }
    /* Create new entry */
    resizeSymbolTable(table);
    table->entries[table->count].name = strdup(name);
    table->entries[table->count].symbol.type = SYMBOL_VARIABLE;
    table->entries[table->count].symbol.value.variable = NULL;
    table->count++;
    return &table->entries[table->count - 1];
}

/*
 * addVariable:
 *   Inserts or updates an Object* in the table under the given name.
 *   If the name didn't exist, we create a new entry.
 */
void addVariable(SymbolTable* table, const char* name, Object* newObject)
{
    SymbolEntry* entry = lookupOrCreateEntry(table, name);
    entry->symbol.type = SYMBOL_VARIABLE;
    entry->symbol.value.variable = newObject;
}

/*
 * getVariable:
 *   Returns the Object* for a named variable, or NULL if not found.
 */
Object* getVariable(SymbolTable* table, const char* name)
{
    for (int i = 0; i < table->count; i++)
    {
        if (strcmp(table->entries[i].name, name) == 0)
        {
            Symbol* symbol = &table->entries[i].symbol;
            if (symbol->type != SYMBOL_VARIABLE)
            {
                fprintf(stderr, "Error: '%s' is not a variable.\n", name);
                exit(EXIT_FAILURE);
            }
            return symbol->value.variable;
        }
    }
    return NULL;
}

/*
 * addFunction:
 *   Associates a function AST node with the given name, or overwrites
 *   if it already existed as a variable or function.
 */
void addFunction(SymbolTable* table, const char* name, struct AstElement* function)
{
    SymbolEntry* entry = lookupOrCreateEntry(table, name);
    entry->symbol.type = SYMBOL_FUNCTION;
    entry->symbol.value.function = function;
}

/*
 * getFunction:
 *   Looks up a function in the symbol table, or exits with an error if not found.
 */
struct AstElement* getFunction(SymbolTable* table, const char* name)
{
    for (int i = 0; i < table->count; i++)
    {
        if (strcmp(table->entries[i].name, name) == 0)
        {
            Symbol* symbol = &table->entries[i].symbol;
            if (symbol->type != SYMBOL_FUNCTION)
            {
                fprintf(stderr, "Error: '%s' is not a function.\n", name);
                exit(EXIT_FAILURE);
            }
            return symbol->value.function;
        }
    }
    fprintf(stderr, "Error: Function '%s' not defined.\n", name);
    exit(EXIT_FAILURE);
}