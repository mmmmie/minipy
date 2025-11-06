#ifndef BUILTINS_H
#define BUILTINS_H

#include "object.h"

/*
 * builtins.h - Declarations for Built-in Functions and Helpers
 *
 * These functions implement the standard library features such as range, print, str,
 * or other basic operations that a Python-like environment typically provides.
 * Each function conforms to the Object*(Object** args, int count) signature.
 */

/*
 * Builtin functions:
 *   - Each takes an array of Objects (args) and the number of arguments (count),
 *     returning a new Object as the result.
 */
Object* execRangeBuiltin(Object** args, int count);
Object* execPrintBuiltin(Object** args, int count);
Object* execStrBuiltin(Object** args, int count);
Object* execTypeBuiltin(Object** args, int count);
Object* execLenBuiltin(Object** args, int count);
Object* execInputBuiltin(Object** args, int count);
Object* execRoundBuiltin(Object** args, int count);

/*
 * Helper functions:
 *   - print_python_float: formats a double in a Python-like way.
 *   - objectToString:    returns a string representation of an Object*.
 */
char* print_python_float(double value);
char* objectToString(Object* obj);

#endif
