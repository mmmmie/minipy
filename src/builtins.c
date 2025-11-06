#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "builtins.h"

/*
 * builtins.c - Implementations for Built-in Functions and Helpers
 *
* These functions implement the standard library features such as range, print, str,
 * or other basic operations that a Python-like environment typically provides.
 * Each function conforms to the Object*(Object** args, int count) signature.
 */

/*
 * execRangeBuiltin:
 *   Implements a Python-like range() function that supports 1-3 arguments:
 *   - range(stop)         -> start=0, step=1
 *   - range(start, stop)  -> step=1
 *   - range(start, stop, step)
 */
Object* execRangeBuiltin(Object** args, int count)
{
    if (count < 1 || count > 3)
    {
        fprintf(stderr, "TypeError: range expected 1 to 3 arguments, got %d\n", count);
        exit(1);
    }
    long start = 0, step = 1;
    long stop;

    if (count == 1)
    {
        stop = args[0]->data.intValue;
    }
    else if (count == 2)
    {
        start = args[0]->data.intValue;
        stop = args[1]->data.intValue;
    }
    else
    {
        start = args[0]->data.intValue;
        stop = args[1]->data.intValue;
        step = args[2]->data.intValue;
        if (step == 0)
        {
            fprintf(stderr, "ValueError: range() arg 3 must not be zero\n");
            exit(1);
        }
    }

    Object* result = newRangeObject(start, stop, step);
    return result;
}

/*
 * print_python_float:
 *   Formats a double in a style similar to Python.
 *   - Uses scientific notation for extremely small numbers
 *   - Otherwise uses a short decimal format
 *   - Ensures .0 for whole numbers
 */
char* print_python_float(double value)
{
    char* buffer = malloc(64);

    if (fabs(value) < 1e-06 && value != 0.0)
    {
        /* If the number is very small but non-zero, print in exponent form. */
        snprintf(buffer, 64, "%.15e", value);
    }
    else
    {
        /* Otherwise, use %.15g for typical float representation. */
        snprintf(buffer, 64, "%.15g", value);
    }

    /*
     * If there's no '.' or 'e', ensure we have '.0' at the end
     * to match typical Python float style for whole numbers.
     */
    if (!strchr(buffer, '.') && !strchr(buffer, 'e'))
    {
        strcat(buffer, ".0");
    }
    return buffer;
}

/*
 * print_list:
 *   Helper function for objectToString to handle arrays, tuples, or dicts.
 *   Constructs a representation like "[1, 2]" or "{'key': 'value'}".
 */
char* print_list(Object* result)
{
    List list = result->data.list;
    size_t buffer_size = 3;
    char* message = malloc(buffer_size);

    if (result->type == OBJ_ARRAY) strcpy(message, "[");
    else if (result->type == OBJ_TUPLE) strcpy(message, "(");
    else if (result->type == OBJ_DICT) strcpy(message, "{");

    for (int i = 0; i < list.size; i++)
    {
        Object* elem = list.elements[i];
        char* res_str = objectToString(elem);

        if (i > 0)
        {
            buffer_size += 2;
            message = realloc(message, buffer_size);
            strcat(message, ", ");
        }
        if (elem->type == OBJ_STRING)
        {
            buffer_size += strlen(res_str) + 2;
            message = realloc(message, buffer_size);

            strcat(message, "'");
            strcat(message, res_str);
            strcat(message, "'");
        }
        else
        {
            buffer_size += strlen(res_str);
            message = realloc(message, buffer_size);
            strcat(message, res_str);
        }
        /* Freed after usage? Not here, because res_str is returned from objectToString.
         * The caller might do so if needed.
         */
    }

    if (result->type == OBJ_ARRAY) strcat(message, "]");
    else if (result->type == OBJ_TUPLE) strcat(message, ")");
    else if (result->type == OBJ_DICT) strcat(message, "}");

    return message;
}

/*
 * print_pair:
 *   Handles OBJ_PAIR types, returning a string like "'key': 42" or "key: 'hello'".
 */
char* print_pair(Object* result)
{
    Object* key = result->data.pair.key;
    Object* value = result->data.pair.value;

    char* key_str = objectToString(key);
    char* value_str = objectToString(value);

    size_t buffer_size = strlen(key_str) + strlen(value_str) + 7;
    char* buffer = malloc(buffer_size);

    /* Wrap strings in single quotes, otherwise print as is. */
    if (key->type == OBJ_STRING && value->type == OBJ_STRING)
    {
        snprintf(buffer, buffer_size, "'%s': '%s'", key_str, value_str);
    }
    else if (key->type == OBJ_STRING)
    {
        snprintf(buffer, buffer_size, "'%s': %s", key_str, value_str);
    }
    else if (value->type == OBJ_STRING)
    {
        snprintf(buffer, buffer_size, "%s: '%s'", key_str, value_str);
    }
    else
    {
        snprintf(buffer, buffer_size, "%s: %s", key_str, value_str);
    }

    free(key_str);
    free(value_str);

    return buffer;
}

/*
 * objectToString:
 *   Converts an Object* to a string. For arrays, tuples, or dicts,
 *   delegates to print_list(). For pairs, uses print_pair().
 */
char* objectToString(Object* result)
{
    char* message;

    if (OBJ_BOOL == result->type)
    {
        message = malloc(6);
        strcpy(message, result->data.intValue == 0 ? "False" : "True");
    }
    else if (OBJ_INT == result->type)
    {
        message = malloc(20);
        snprintf(message, 20, "%d", result->data.intValue);
    }
    else if (OBJ_FLOAT == result->type)
    {
        message = print_python_float(result->data.floatValue);
    }
    else if (OBJ_STRING == result->type)
    {
        message = strdup(result->data.strValue);
    }
    else if (OBJ_ARRAY == result->type || OBJ_TUPLE == result->type || OBJ_DICT == result->type)
    {
        message = print_list(result);
    }
    else if (OBJ_PAIR == result->type)
    {
        message = print_pair(result);
    }
    else if (OBJ_NONE == result->type)
    {
        message = malloc(5);
        strcpy(message, "None");
    }
    else
    {
        fprintf(stderr, "Error: Unsupported value type for printing: %d\n", result->type);
        exit(1);
    }

    return message;
}

/*
 * execStrBuiltin:
 *   str(x) -> returns the string representation of x.
 */
Object* execStrBuiltin(Object** args, int count)
{
    if (count != 1)
    {
        fprintf(stderr, "Error: encoding and errors are not implemented\n");
        exit(1);
    }
    Object* result = newStringObject(objectToString(args[0]));
    return result;
}

/*
 * execPrintBuiltin:
 *   print(*args) -> displays string representation of each argument,
 *   separated by spaces, then a newline.
 */
Object* execPrintBuiltin(Object** args, int count)
{
    for (int i = 0; i < count; i++)
    {
        char* message = objectToString(args[i]);
        printf("%s", message);
        free(message);
        if (i != count - 1) printf(" ");
    }
    printf("\n");
    return NULL;
}

/*
 * execTypeBuiltin:
 *   type(x) -> returns a string object describing x's type, e.g. "<class 'int'>"
 */
Object* execTypeBuiltin(Object** args, int count)
{
    if (count != 1)
    {
        fprintf(stderr, "TypeError: type() takes 1 or 3 arguments\n");
        exit(1);
    }
    char* type = typeToString(args[0]->type);
    size_t size = strlen("<class ''>") + strlen(type) + 1;
    char* result = malloc(size);
    snprintf(result, size, "<class '%s'>", type);
    return newStringObject(result);
}

/*
 * execLenBuiltin:
 *   len(x) -> returns the length of a string, array, or tuple.
 */
Object* execLenBuiltin(Object** args, int count)
{
    if (count != 1)
    {
        fprintf(stderr, "TypeError: len() takkes exactly one argument (%d given)\n", count);
        exit(1);
    }
    Object* obj = args[0];
    if (OBJ_STRING == obj->type)
    {
        return newIntObject(strlen(obj->data.strValue));
    }
    else if (OBJ_ARRAY == obj->type || OBJ_TUPLE == obj->type)
    {
        return newIntObject(obj->data.list.size);
    }
    else
    {
        fprintf(stderr, "TypeError: object of type '%s' has no len()", typeToString(obj->type));
        exit(1);
    }
}

/*
 * execInputBuiltin:
 *   input([prompt]) -> reads a line from stdin, returning a string object.
 *   If prompt is given, it is printed first.
 */
Object* execInputBuiltin(Object** args, int count)
{
    char prompt[1024] = "";

    if (count > 1)
    {
        fprintf(stderr, "TypeError: input() takes at most 1 argument\n");
        exit(1);
    }

    /* If a prompt is provided, ensure it's a string and copy it. */
    if (count == 1)
    {
        Object* prompt_obj = execStrBuiltin(args, count);
        strncpy(prompt, prompt_obj->data.strValue, sizeof(prompt) - 1);
        decref(prompt_obj);
        prompt[sizeof(prompt)-1] = '\0';
    }

    /* Print the prompt and read user input. */
    printf("%s", prompt);
    fflush(stdout);

    char buffer[4096];
    if (fgets(buffer, sizeof(buffer), stdin) == NULL)
    {
        /* Return an empty string if EOF or error occurs. */
        return newStringObject("");
    }

    /* Strip trailing newline if present. */
    size_t len = strlen(buffer);
    if (len > 0 && buffer[len - 1] == '\n')
    {
        buffer[len - 1] = '\0';
    }

    return newStringObject(buffer);
}

/*
 * execRoundBuiltin:
 *   round(x, n) -> Rounds float x to n decimal places, returning a float.
 */
Object* execRoundBuiltin(Object** args, int count)
{
    if (count != 2)
    {
       fprintf(stderr, "TypeError: round() takes exactly 2 arguments (%d given)", count);
       exit(1);
    }

    Object* val = args[0];
    Object* places = args[1];
    if (val->type != OBJ_FLOAT)
    {
        fprintf(stderr, "TypeError: round(): first argument must be a float");
        exit(1);
    }
    if (places->type != OBJ_INT)
    {
        fprintf(stderr, "TypeError: round(): second argument must be an int");
        exit(1);
    }

    double fval = val->data.floatValue;
    int decimals = places->data.intValue;

    /* factor = 10^decimals */
    double factor = pow(10.0, decimals);
    double result = round(fval * factor) / factor;

    return newFloatObject(result);
}
