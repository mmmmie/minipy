#include "astexec.h"
#include "astgen.h"
#include "symbol_table.h"
#include "object.h"
#include "builtins.h"

#include <stdlib.h>
#include <assert.h>
#include <stdio.h>
#include <math.h>
#include <string.h>

/*
 * astexec.c - Execution Engine
 *
 * Acknowledgment:
 *     The design and structure of some parts of the code — particularly the dispatching logic
 *     used here — were inspired by the Stack Overflow answer to
 *     "How do I implement if statement in Flex/Bison?"
 *     (https://stackoverflow.com/questions/2644597/how-do-i-implement-if-statement-in-flex-bison).
 *     While the code has been significantly extended and customized to suit the project’s
 *     requirements, the general framework and ideas for AST construction and dispatch were
 *     adapted from this source.
 */

/*
 * ExecEnviron:
 *   Represents a single execution environment with:
 *   - A symbol table (variables, functions).
 *   - A 'returned' flag to handle 'return' statements in function calls.
 *   - A 'returnVal' pointer to store the returned object.
 */
struct ExecEnviron
{
    SymbolTable symbol_table;
    int returned;
    Object* returnVal;
};

/* Global references for convenience */
static struct ExecEnviron* GLOBAL_ENV = NULL;
static struct Object* None = NULL;

/*
 * BuiltinEntry:
 *   Each builtin function is associated with a name and a pointer
 *   to the corresponding C function that executes it.
 */
typedef Object* (*BuiltinFunc)(struct Object** args, int argc);

typedef struct
{
    const char* name;
    BuiltinFunc func;
} BuiltinEntry;

/*
 * A table of built-in functions recognized by the interpreter.
 * e.g. range, print, len, etc.
 */
BuiltinEntry builtins[] =
{
    { "range",  execRangeBuiltin },
    { "print",  execPrintBuiltin },
    { "str",    execStrBuiltin },
    { "type",   execTypeBuiltin },
    { "len",    execLenBuiltin },
    { "input",  execInputBuiltin },
    { "round",  execRoundBuiltin },
    { NULL,     NULL }
};

/* =====================================================================
 * Execution Dispatch Declarations
 *   - We'll define "exec..." functions for each AST node kind (expressions)
 *   - And a few for statements. Then arrays map "kind" to correct function.
 * ===================================================================== */

/* Forward Declarations for expression/statement exec functions. */
static Object* execVar      (struct ExecEnviron* e, struct AstElement* a);
static Object* execInt      (struct ExecEnviron* e, struct AstElement* a);
static Object* execBool     (struct ExecEnviron* e, struct AstElement* a);
static Object* execFloat    (struct ExecEnviron* e, struct AstElement* a);
static Object* execString   (struct ExecEnviron* e, struct AstElement* a);
static Object* execNone     (struct ExecEnviron* e, struct AstElement* a);

static Object* execUnaExp   (struct ExecEnviron* e, struct AstElement* a);
static Object* execBinExp   (struct ExecEnviron* e, struct AstElement* a);

static Object* execArray    (struct ExecEnviron* e, struct AstElement* a);
static Object* execTuple    (struct ExecEnviron* e, struct AstElement* a);
static Object* execDict     (struct ExecEnviron* e, struct AstElement* a);
static Object* execListGet  (struct ExecEnviron* e, struct AstElement* a);
static Object* execAppend   (struct ExecEnviron* e, struct AstElement* a);

static void    execAssign   (struct ExecEnviron* e, struct AstElement* a);
static void    execAugAssign(struct ExecEnviron* e, struct AstElement* a);

static void    execIf       (struct ExecEnviron* e, struct AstElement* a);
static void    execWhile    (struct ExecEnviron* e, struct AstElement* a);
static void    execFor      (struct ExecEnviron* e, struct AstElement* a);

static void    execFunction (struct ExecEnviron* e, struct AstElement* a);
static Object* execCall     (struct ExecEnviron* e, struct AstElement* a);
static Object* execReturn   (struct ExecEnviron* e, struct AstElement* a);

static void    execStmts    (struct ExecEnviron* e, struct AstElement* a);

/*
 * expExecs: A lookup array for expression-producing AST nodes.
 * stmtExecs: A lookup array for statement AST nodes.
 * If an AST kind can be both (e.g. a single expression can stand alone as a statement),
 * we handle that scenario in dispatchStatement by checking if there's an expression executor first.
 */
static Object* (*expExecs[])(struct ExecEnviron*, struct AstElement*) =
{
    execVar,       /* ekId             */
    execInt,       /* ekNumber         */
    execBool,      /* ekBoolean        */
    execFloat,     /* ekFloat          */
    execString,    /* ekString         */
    execNone,      /* ekNone           */
    execUnaExp,    /* ekUnaExpression  */
    execBinExp,    /* ekBinExpression  */
    execArray,     /* ekArray          */
    execTuple,     /* ekTuple          */
    NULL,          /* ekDictPair       */
    execDict,      /* ekDict           */
    execListGet,   /* ekListGet        */
    execAppend,    /* ekAppend         */
    NULL,          /* ekParameterList  */
    NULL,          /* ekFunction       */
    execCall,      /* ekCall           */
    execReturn,    /* ekReturn         */
    NULL,          /* ekAssignment     */
    NULL,          /* ekAugAssign      */
    NULL,          /* ekIf             */
    NULL,          /* ekElifs          */
    NULL,          /* ekWhile          */
    NULL,          /* ekFor            */
    NULL           /* ekStatements     */
};

static void (*stmtExecs[])(struct ExecEnviron*, struct AstElement*) =
{
    NULL,          /* ekId             */
    NULL,          /* ekNumber         */
    NULL,          /* ekBoolean        */
    NULL,          /* ekFloat          */
    NULL,          /* ekString         */
    NULL,          /* ekNone           */
    NULL,          /* ekUnaExpression  */
    NULL,          /* ekBinExpression  */
    NULL,          /* ekArray          */
    NULL,          /* ekTuple          */
    NULL,          /* ekDictPair       */
    NULL,          /* ekDict           */
    NULL,          /* ekListGet        */
    NULL,          /* ekAppend         */
    NULL,          /* ekParameterList  */
    execFunction,  /* ekFunction       */
    NULL,          /* ekCall           */
    NULL,          /* ekReturn         */
    execAssign,    /* ekAssignment     */
    execAugAssign, /* ekAugAssign      */
    execIf,        /* ekIf             */
    NULL,          /* ekElifs          */
    execWhile,     /* ekWhile          */
    execFor,       /* ekFor            */
    execStmts      /* ekStatements     */
};

/* ============================================================================
 *  Dispatch Functions
 * ============================================================================
 */

/*
 * dispatchExpression:
 *   Routes execution of an expression AST node to the corresponding function
 *   in expExecs[].
 */
static Object* dispatchExpression(struct ExecEnviron* e, struct AstElement* a)
{
    assert(a);
    assert(expExecs[a->kind] && "No expression exec function found for this kind");
    return expExecs[a->kind](e, a);
}

/*
 * dispatchStatement:
 *   Routes a statement AST node to stmtExecs[] or, if it can also be an expression,
 *   dispatches via expExecs.
 */
static void dispatchStatement(struct ExecEnviron* e, struct AstElement* a)
{
    assert(a);
    /* If there's an expression function for this kind, treat it as an expression statement. */
    if (expExecs[a->kind])
    {
        Object* result = expExecs[a->kind](e, a);
        (void)result; // We discard the result if it's just a statement
    }
    else
    {
        assert(stmtExecs[a->kind] && "No statement exec function found for this kind");
        stmtExecs[a->kind](e, a);
    }
}

/* ============================================================================
 *  Environment Management
 * ============================================================================
 */

/*
 * createEnv:
 *   Allocates and initializes a new ExecEnviron, complete with its own symbol table.
 */
struct ExecEnviron* createEnv()
{
    /* Double-check arrays match the ekLastElement boundary. */
    assert(ekLastElement == (sizeof(expExecs) / sizeof(*expExecs)));
    assert(ekLastElement == (sizeof(stmtExecs) / sizeof(*stmtExecs)));

    struct ExecEnviron* env = calloc(1, sizeof(struct ExecEnviron));
    if (!env)
    {
        fprintf(stderr, "Memory allocation failed for ExecEnviron\n");
        exit(EXIT_FAILURE);
    }
    initSymbolTable(&(env->symbol_table));
    env->returnVal = None; /* By default, returns 'None' if 'return' not used. */
    return env;
}

/*
 * freeEnv:
 *   Cleans up the symbol table and frees the ExecEnviron itself.
 */
void freeEnv(struct ExecEnviron* e)
{
    freeSymbolTable(&(e->symbol_table));
    free(e);
}

/*
 * execAst:
 *   Executes a top-level AST by setting GLOBAL_ENV, creating a global 'None' object,
 *   and dispatching the top-level statement.
 */
void execAst(struct ExecEnviron* e, struct AstElement* a)
{
    GLOBAL_ENV = e;
    None = newObject();
    None->type = OBJ_NONE;
    None->isMutable = 0;

    dispatchStatement(e, a);
}

/* ============================================================================
 *  Expression Exec Functions
 * ============================================================================
 */

/*
 * execInt:
 *   Executes an integer literal node, returning an OBJ_INT.
 */
static Object* execInt(struct ExecEnviron* e, struct AstElement* a)
{
    assert(a);
    assert(ekNumber == a->kind);
    return newIntObject(a->data.val);
}

/*
 * execBool:
 *   Executes a boolean literal node, returning an OBJ_BOOL.
 */
static Object* execBool(struct ExecEnviron* e, struct AstElement* a)
{
    assert(a);
    assert(ekBoolean == a->kind);
    return newBoolObject(a->data.val);
}

/*
 * execFloat:
 *   Executes a float literal node, returning an OBJ_FLOAT.
 */
static Object* execFloat(struct ExecEnviron* e, struct AstElement* a)
{
    assert(a);
    assert(ekFloat == a->kind);
    return newFloatObject(a->data.fVal);
}

/*
 * execVar:
 *   Looks up a variable in the symbol table. Raises NameError if not found.
 */
static Object* execVar(struct ExecEnviron* e, struct AstElement* a)
{
    assert(a);
    assert(ekId == a->kind);
    assert(e);
    Object* result = getVariable(&(e->symbol_table), a->data.name);
    if (!result)
    {
        fprintf(stderr, "NameError: name '%s' is not defined\n", a->data.name);
        exit(1);
    }
    return result;
}

/*
 * execString:
 *   Creates a new OBJ_STRING from the AST node's string value.
 */
static Object* execString(struct ExecEnviron* e, struct AstElement* a)
{
    assert(a);
    assert(ekString == a->kind);
    return newStringObject(a->data.strVal);
}

/*
 * execNone:
 *   Returns the global 'None' object for ekNone nodes.
 */
static Object* execNone(struct ExecEnviron* e, struct AstElement* a)
{
    assert(a);
    assert(ekNone == a->kind);
    return None;
}

/*
 * execUnaExp:
 *   Evaluates unary expressions like +x, -x, not x, ~x.
 */
static Object* execUnaExp(struct ExecEnviron* e, struct AstElement* a)
{
    assert(ekUnaExpression == a->kind);

    Object* operand = dispatchExpression(e, a->data.unaExpression.operand);
    incref(operand); // temporarily incref the operand

    /*
     * Distinguish int vs. float by reading operand->type.
     * Convert both to double for uniform handling.
     */
    const double value = operand->type == OBJ_FLOAT ? operand->data.floatValue : operand->data.intValue;

    Object* result = newObject();
    result->type = operand->type;
    char* op = a->data.unaExpression.op;

    if (strcmp(op, "+") == 0)
        result->data.floatValue = +value;
    else if (strcmp(op, "-") == 0)
        result->data.floatValue = -value;
    else if (strcmp(op, "not") == 0)
    {
        result->data.intValue = !isTrue(operand);
        result->type = OBJ_BOOL;
    }
    else if (strcmp(op, "~") == 0)
    {
        if (operand->type == OBJ_FLOAT)
        {
            fprintf(stderr, "TypeError: bad operand type for unary ~: 'float'");
            exit(1);
        }
        /* If it is an int, do a bitwise NOT. */
        result->data.floatValue = ~(int)value;
    }
    else
    {
        fprintf(stderr, "OOPS: Unknown operator:%s\n", op);
        exit(1);
    }

    if (result->type == OBJ_BOOL)
        return result;
    if (result->type == OBJ_INT)
        result->data.intValue = (int)result->data.floatValue;

    decref(operand);
    return result;
}

/*
 * arithOp:
 *   Performs arithmetic operations on two objects (e.g., +, -, *, /, **, %).
 *   Also handles string concatenation for '+' if either operand is OBJ_STRING.
 */
static int arithOp(Object* lObj, Object* rObj, char* op, Object* result)
{
    /*
     * String concatenation: if either operand is a string, do a string concat.
     */
    if (strcmp(op, "+") == 0 && (lObj->type == OBJ_STRING || rObj->type == OBJ_STRING))
    {
        const char* lstr = (lObj->type == OBJ_STRING) ? lObj->data.strValue : objectToString(lObj);
        const char* rstr = (rObj->type == OBJ_STRING) ? rObj->data.strValue : objectToString(rObj);

        size_t len = strlen(lstr) + strlen(rstr) + 1;
        char* concat = (char*)malloc(len);
        if (!concat)
        {
            fprintf(stderr, "MemoryError: failed to allocate memory for string concatenation\n");
            exit(1);
        }

        strcpy(concat, lstr);
        strcat(concat, rstr);

        result->type = OBJ_STRING;
        result->data.strValue = concat;

        decref(lObj);
        decref(rObj);
        return 1;
    }

    /*
     * If either operand is a float, the result is a float.
     * Convert both to double for the calculation.
     */
    int isFloat = (lObj->type == OBJ_FLOAT || rObj->type == OBJ_FLOAT);
    double l = (lObj->type == OBJ_FLOAT) ? lObj->data.floatValue : lObj->data.intValue;
    double r = (rObj->type == OBJ_FLOAT) ? rObj->data.floatValue : rObj->data.intValue;

    if (strcmp(op, "+") == 0)
        result->data.floatValue = l + r;
    else if (strcmp(op, "-") == 0)
        result->data.floatValue = l - r;
    else if (strcmp(op, "*") == 0)
        result->data.floatValue = l * r;
    else if (strcmp(op, "/") == 0 || strcmp(op, "//") == 0)
    {
       if (r == 0)
       {
           fprintf(stderr, "ZeroDivisionError: division by zero\n");
           exit(1);
       }
       /* Division always yields a float. */
       isFloat = 1;
       result->data.floatValue = l / r;
       if (strcmp(op, "//") == 0)
           isFloat = 0;
    }
    else if (strcmp(op, "%") == 0)
    {
       if (!isFloat)
           result->data.floatValue = (int)l % (int)r;
       else
       {
           double t = l;
           while (t >= r) t -= r;
           result->data.floatValue = t;
       }
    }
    else if (strcmp(op, "**") == 0)
        result->data.floatValue = pow(l, r);
    else
        return 0; /* Not a recognized arithmetic op */

    result->type = isFloat ? OBJ_FLOAT : OBJ_INT;
    if (!isFloat)
        result->data.intValue = (int)result->data.floatValue;

    decref(lObj);
    decref(rObj);
    return 1; /* Operation handled */
}

/*
 * logicOp:
 *   Handles 'and'/'or' logic in a Pythonic way (return one of the operands).
 */
static Object* logicOp(Object* l, Object* r, char* op, Object* result)
{
    /*
     * In Python, 'and' returns the first falsy operand or the second if all truthy.
     * 'or' returns the first truthy operand or the second if the first is falsy.
     */
    if (strcmp(op, "and") == 0)
    {
        if (!isTrue(l))
        {
            result = l;
            decref(r);
            result->refcnt = 0;
            return result;
        }
        else
        {
            result = r;
            decref(l);
            result->refcnt = 0;
            return result;
        }
    }
    else if (strcmp(op, "or") == 0)
    {
        if (isTrue(l))
        {
            result = l;
            decref(r);
            result->refcnt = 0;
            return result;
        }
        else
        {
            result = r;
            decref(l);
            result->refcnt = 0;
            return result;
        }
    }
    /* For clarity, we might add else to handle fallback, but in practice it's never used. */
}

/*
 * execBinExp:
 *   Evaluates a binary expression: arithmetic, bitwise ops, comparisons, etc.
 */
static Object* execBinExp(struct ExecEnviron* e, struct AstElement* a)
{
    assert(ekBinExpression == a->kind);

    Object* l = dispatchExpression(e, a->data.binExpression.left);
    Object* r = dispatchExpression(e, a->data.binExpression.right);

    incref(l);
    incref(r);

    Object* result = newObject();
    result->type = OBJ_INT;
    char* op = a->data.binExpression.op;

    /* Try arithmetic operations first */
    if (arithOp(l, r, op, result))
        return result;

    /* Next, handle bitwise ops if both are int */
    while (OBJ_INT == l->type && OBJ_INT == r->type)
    {
        if      (strcmp(op, "&") == 0)  result->data.intValue = l->data.intValue & r->data.intValue;
        else if (strcmp(op, "|") == 0)  result->data.intValue = l->data.intValue | r->data.intValue;
        else if (strcmp(op, "^") == 0)  result->data.intValue = l->data.intValue ^ r->data.intValue;
        else if (strcmp(op, "<<") == 0) result->data.intValue = l->data.intValue << r->data.intValue;
        else if (strcmp(op, ">>") == 0) result->data.intValue = l->data.intValue >> r->data.intValue;
        else break;
        decref(l);
        decref(r);
        return result;
    }

    /* Otherwise, handle boolean comparisons. */
    result->type = OBJ_BOOL;

    if      (strcmp(op, "==") == 0) result->data.intValue = isSame(l, r);
    else if (strcmp(op, "!=") == 0) result->data.intValue = !isSame(l, r);
    else if (strcmp(op, "is") == 0) result->data.intValue  = (l == r);
    else if (strcmp(op, "or") == 0 || strcmp(op, "and") == 0)
        return logicOp(l, r, op, result);
    else if (strcmp(op, "<")  == 0) result->data.intValue = isBigger(r, l);
    else if (strcmp(op, ">")  == 0) result->data.intValue = isBigger(l, r);
    else if (strcmp(op, "<=") == 0) result->data.intValue = !isBigger(l, r);
    else if (strcmp(op, ">=") == 0) result->data.intValue = !isBigger(r, l);
    else
    {
        fprintf(stderr, "OOPS: Unsupported operator '%s' for type %s and %s\n",
                a->data.binExpression.op, typeToString(l->type), typeToString(r->type));
        exit(1);
    }

    decref(l);
    decref(r);
    return result;
}

/*
 * execArray:
 *   Executes an array literal node, evaluating each element into an Object* array.
 */
static Object* execArray(struct ExecEnviron* e, struct AstElement* a)
{
    assert(a);
    assert(ekArray == a->kind);
    assert(e);

    Object* result = newArrayObject();
    int size = a->data.list.size;
    result->data.list.elements = calloc(size, sizeof(Object*));
    result->data.list.size = size;

    for (int i = 0; i < size; i++)
    {
        Object* elem = NULL;
        objAssign(&elem, dispatchExpression(e, a->data.list.elements[i]));
        result->data.list.elements[i] = elem;
    }
    return result;
}

/*
 * execTuple:
 *   Executes a tuple node, storing each element in an immutable array.
 */
static Object* execTuple(struct ExecEnviron* e, struct AstElement* a)
{
    assert(a);
    assert(ekTuple == a->kind);
    assert(e);

    Object* result = newTupleObject();
    int size = a->data.list.size;
    result->data.list.elements = calloc(size, sizeof(Object*));
    result->data.list.size = size;

    for (int i = 0; i < size; i++)
    {
        Object* elem = NULL;
        objAssign(&elem, dispatchExpression(e, a->data.list.elements[i]));
        elem->isMutable = 0;
        result->data.list.elements[i] = elem;
    }
    return result;
}

/*
 * execDict:
 *   Executes a dictionary node, building key-value pair objects (OBJ_DICT).
 */
static Object* execDict(struct ExecEnviron* e, struct AstElement* a)
{
    assert(a);
    assert(ekDict == a->kind);
    assert(e);

    Object* result = newDictObject();
    int size = a->data.list.size;
    result->data.list.elements = calloc(size, sizeof(Object*));
    result->data.list.size = size;

    for (int i = 0; i < size; i++)
    {
        struct AstElement* pairElem = a->data.list.elements[i];
        assert(ekDictPair == pairElem->kind);

        Object* key = NULL;
        Object* value = NULL;
        objAssign(&key, dispatchExpression(e, pairElem->data.pair.key));
        objAssign(&value, dispatchExpression(e, pairElem->data.pair.value));

        Object* pair = newPairObject();
        pair->data.pair.key = key;
        pair->data.pair.value = value;

        result->data.list.elements[i] = pair;
        incref(pair);
    }
    return result;
}

/*
 * execListGet:
 *   Evaluates subscript notation x[y] for strings, arrays, tuples, or dicts.
 */
static Object* execListGet(struct ExecEnviron* e, struct AstElement* a)
{
    assert(a);
    assert(ekListGet == a->kind);
    assert(e);

    Object* list = dispatchExpression(e, a->data.listGet.list);
    Object* index = dispatchExpression(e, a->data.listGet.index);
    incref(index); // temporarily incref the index
    int i = index->data.intValue;

    if (list->type != OBJ_STRING && list->type != OBJ_ARRAY &&
        list->type != OBJ_TUPLE && list->type != OBJ_DICT)
    {
        fprintf(stderr, "TypeError: \"%s\" object is not subscriptable\n", typeToString(list->type));
        exit(1);
    }

    if (list->type == OBJ_DICT)
    {
        for (int i = 0; i < list->data.list.size; i++)
        {
            if (isSame(index, list->data.list.elements[i]->data.pair.key))
            {
                decref(index);
                return list->data.list.elements[i]->data.pair.value;
            }
        }
        fprintf(stderr, "KeyError:\n");
    }

    if (list->type == OBJ_STRING)
    {
       const char* s = list->data.strValue;
       int len = strlen(s);
       if (i < 0 || i >= len)
       {
            fprintf(stderr, "IndexError: string index out of range\n");
            exit(1);
       }
       char* resultStr = (char*)malloc(2);
       if (!resultStr)
       {
           fprintf(stderr, "MemoryError: failed to allocate memory for string index result\n");
           exit(1);
       }

       resultStr[0] = s[i];
       resultStr[1] = '\0';

       Object* result = newStringObject(resultStr);
       return result;
    }

    if (i < 0 || i >= list->data.list.size)
    {
        fprintf(stderr, "IndexError: list index out of range\n");
        exit(1);
    }

    assert(OBJ_INT == index->type);
    decref(index);
    return list->data.list.elements[i];
}

/*
 * execAppend:
 *   For x.append(y), ensures x is an array, and appends y.
 */
static Object* execAppend(struct ExecEnviron* e, struct AstElement* a)
{
    assert(a);
    assert(ekAppend == a->kind);
    assert(e);

    Object* list = dispatchExpression(e, a->data.append.list);
    Object* append = dispatchExpression(e, a->data.append.toAppend);
    if (OBJ_ARRAY != list->type)
    {
        fprintf(stderr, "TypeError: \"%s\" object is not appendable\n", typeToString(list->type));
        exit(1);
    }

    int size = list->data.list.size;
    list->data.list.elements = realloc(list->data.list.elements, (size + 1) * sizeof(Object*));
    if (!list->data.list.elements)
    {
        fprintf(stderr, "MemoryError: failed to allocate memory for append\n");
        exit(1);
    }

    incref(append);
    list->data.list.elements[size] = append;
    list->data.list.size += 1;
    return None;
}

/*
 * execAssign:
 *   Executes a plain assignment statement (target = expression).
 */
static void execAssign(struct ExecEnviron* e, struct AstElement* a)
{
    assert(a);
    assert(ekAssignment == a->kind);
    assert(e);
    struct AstElement* target = a->data.assignment.target;
    struct AstElement* r = a->data.assignment.right;

    Object* result = dispatchExpression(e, r);
    if (ekId == target->kind)
    {
        Object* l = getVariable(&(e->symbol_table), target->data.name);
        if (!l || !l->isMutable)
            l = newObject();
        objAssign(&l, result);
        addVariable(&(e->symbol_table), target->data.name, l);
    }
    else if (ekListGet == target->kind)
    {
        Object* list = dispatchExpression(e, target->data.listGet.list);
        int index = dispatchExpression(e, target->data.listGet.index)->data.intValue;
        if (!list->data.list.elements[index]->isMutable)
        {
            fprintf(stderr, "TypeError: Cannot assign to an imutable object.\n");
            exit(1);
        }
        objAssign(&(list->data.list.elements[index]), result);
    }
}

/*
 * execAugAssign:
 *   Executes augmented assignments (x += y, x -= y, etc.).
 */
static void execAugAssign(struct ExecEnviron* e, struct AstElement* a)
{
    assert(a);
    assert(ekAugAssignment == a->kind);
    assert(e);
    struct AstElement* target = a->data.augAssignment.target;
    Object* rObj = dispatchExpression(e, a->data.augAssignment.right);
    Object* result = newObject();
    incref(rObj);

    /* Trim the last '=' from the operator */
    char* op = strdup(a->data.augAssignment.op);
    op[strlen(op) - 1] = '\0';

    if (ekId == target->kind)
    {
        Object* lObj = dispatchExpression(e, target);
        incref(lObj);
        if (!arithOp(lObj, rObj, op, result))
        {
            fprintf(stderr, "Not implemented augmented assignment: %s=\n", op);
            exit(1);
        }
        objAssign(&lObj, result);
        addVariable(&(e->symbol_table), target->data.name, lObj);
    }
    else if (ekListGet == target->kind)
    {
        Object* list = dispatchExpression(e, target->data.listGet.list);
        int index = dispatchExpression(e, target->data.listGet.index)->data.intValue;
        if (!list->data.list.elements[index]->isMutable)
        {
            fprintf(stderr, "TypeError: Cannot assign to an imutable object.\n");
            exit(1);
        }

        Object* lObj = list->data.list.elements[index];
        incref(lObj);
        if (!arithOp(lObj, rObj, op, result))
        {
            fprintf(stderr, "Not implemented augmented assignment: %s=\n", op);
            exit(1);
        }
        objAssign(&(list->data.list.elements[index]), result);
    }
}

/*
 * execIf:
 *   Evaluates an if statement, including optional elif and else blocks.
 */
static void execIf(struct ExecEnviron* e, struct AstElement* a)
{
    assert(a);
    assert(ekIf == a->kind);
    struct AstElement* const c = a->data.ifStmt.cond;
    struct AstElement* const s = a->data.ifStmt.statements;
    struct AstElement* const elifs = a->data.ifStmt.elifStatements;
    struct AstElement* const elses = a->data.ifStmt.elseStatements;
    assert(c);
    assert(s);

    Object* cond = dispatchExpression(e, c);
    incref(cond); // temporarily incref

    if(isTrue(cond))
    {
        dispatchStatement(e, s);
        return;
    }
    else if (elifs)
    {
        assert(ekElifs == elifs->kind);
        for (int i = 0; i < elifs->data.elifStmts.count; i++)
        {
            struct AstElement* elif = elifs->data.elifStmts.elifs[i];
            struct AstElement* elifCond = elif->data.ifStmt.cond;
            struct AstElement* elifStmts = elif->data.ifStmt.statements;
            assert(elifCond);
            assert(elifStmts);

            Object* elifCondResult = dispatchExpression(e, elifCond);
            if (isTrue(elifCondResult))
            {
                dispatchStatement(e, elifStmts);
                return;
            }
        }
    }
    if (elses)
    {
        assert(ekStatements == elses->kind);
        dispatchStatement(e, elses);
    }
    decref(cond);
}

/*
 * execWhile:
 *   Implements a while loop: while condition is true, execute body.
 */
static void execWhile(struct ExecEnviron* e, struct AstElement* a)
{
    assert(a);
    assert(ekWhile == a->kind);
    struct AstElement* const c = a->data.whileStmt.cond;
    struct AstElement* const s = a->data.whileStmt.statements;
    assert(c);
    assert(s);

    while (isTrue(dispatchExpression(e, c)))
    {
        dispatchStatement(e, s);
    }
}

/*
 * execFor:
 *   Handles for loops. If the iterable is a range, integer iteration is used.
 *   If it's an array/tuple, we iterate over elements.
 */
static void execFor(struct ExecEnviron* e, struct AstElement* a)
{
    assert(a);
    assert(ekFor == a->kind);
    char* var = a->data.forStmt.var;
    struct AstElement* iter = a->data.forStmt.iter;
    assert(var);
    assert(iter);

    Object* iterVal = dispatchExpression(e, iter);
    incref(iterVal); // temporary incref

    if (iterVal->type == OBJ_RANGE)
    {
        long start = iterVal->data.range.start;
        long stop = iterVal->data.range.stop;
        long step = iterVal->data.range.step;

        if (step > 0)
        {
            for (long i = start; i < stop; i += step)
            {
                Object* o = newIntObject((int)i);
                incref(o);
                addVariable(&(e->symbol_table), var, o);
                dispatchStatement(e, a->data.forStmt.statements);
            }
        }
        else
        {
            for (long i = start; i > stop; i += step)
            {
                Object* o = newIntObject((int)i);
                incref(o);
                addVariable(&(e->symbol_table), var, o);
                dispatchStatement(e, a->data.forStmt.statements);
            }
        }
    }
    if (iterVal->type == OBJ_ARRAY || iterVal->type == OBJ_TUPLE)
    {
        for (int i = 0; i < iterVal->data.list.size; i++)
        {
            addVariable(&(e->symbol_table), var, iterVal->data.list.elements[i]);
            incref(iterVal->data.list.elements[i]);
            dispatchStatement(e, a->data.forStmt.statements);
        }
    }
    decref(iterVal);
}

/*
 * execFunction:
 *   Registers a function in the current environment's symbol table.
 */
static void execFunction(struct ExecEnviron* e, struct AstElement* a)
{
    assert(a);
    assert(ekFunction == a->kind);
    assert(e);
    char* l = a->data.function.name;
    struct AstElement* r = a;

    addFunction(&(e->symbol_table), l, r);
}

/*
 * gatherArgs:
 *   Collects arguments from a function call and stores them in an array.
 */
static void gatherArgs(struct ExecEnviron* e, struct AstElement* callParams, Object*** outArgs, int* outCount)
{
    assert(callParams->kind = ekParameterList);

    int cc = callParams->data.parameterList.count;
    *outArgs = malloc(cc * sizeof(Object*));
    *outCount = cc;

    for (int i = 0; i < cc; i++)
    {
        struct AstElement* r = callParams->data.parameterList.params[i];
        Object* arg = dispatchExpression(e, r);
        incref(arg);
        (*outArgs)[i] = arg;
    }
}

/*
 * execCall:
 *   Invokes a built-in function if name matches,
 *   or else calls a user-defined function by executing its body with local env.
 */
static Object* execCall(struct ExecEnviron* e, struct AstElement* a)
{
    assert(a && a->kind == ekCall);

    Object** args = NULL;
    int cc = 0;
    gatherArgs(e, a->data.call.params, &args, &cc);

    /* Check built-in functions first. */
    BuiltinEntry* entry = builtins;
    while (entry->name != NULL)
    {
        if (strcmp(a->data.function.name, entry->name) == 0)
        {
            Object* ret = entry->func(args, cc);
            return ret ? ret : None;
        }
        entry++;
    }

    /* Otherwise, find a user-defined function in GLOBAL_ENV. */
    struct AstElement* funcDef = getFunction(&GLOBAL_ENV->symbol_table, a->data.function.name);
    if (!funcDef || funcDef->kind != ekFunction)
    {
        fprintf(stderr, "NameError: function '%s' is not defined\n", a->data.function.name);
        exit(1);
    }

    struct AstElement* defParams = funcDef->data.function.params;
    int dc = defParams->data.parameterList.count;
    if (dc != cc)
    {
        fprintf(stderr, "TypeError: '%s' takes %d arguments but %d were given\n",
                a->data.function.name, dc, cc);
        exit(1);
    }

    struct ExecEnviron* fe = createEnv();
    buildSymbolTableFrom(&fe->symbol_table, &GLOBAL_ENV->symbol_table);

    /* Bind function parameters to argument values. */
    for (int i = 0; i < cc; i++)
    {
        char* paramName = defParams->data.parameterList.params[i]->data.name;
        addVariable(&fe->symbol_table, paramName, args[i]);
    }

    /* Execute function body until return. */
    struct AstElement* body = funcDef->data.function.statements;
    assert(body && body->kind == ekStatements);

    Object* returnValue = None;
    for (int i = 0; i < body->data.statements.count; i++)
    {
        dispatchStatement(fe, body->data.statements.statements[i]);
        if (fe->returned)
        {
            fe->returned = 0;
            returnValue = fe->returnVal;
            break;
        }
    }

    incref(returnValue);
    freeEnv(fe);
    free(args);

    return returnValue;
}

/*
 * execReturn:
 *   Marks 'returned' in the environment and stores the return value.
 */
static Object* execReturn(struct ExecEnviron* e, struct AstElement* a)
{
    Object* val = dispatchExpression(e, a->data.returnStmt.exp);
    e->returned = 1;
    e->returnVal = val;
    return val;
}

/*
 * execStmts:
 *   Executes each statement in a series (ekStatements).
 */
static void execStmts(struct ExecEnviron* e, struct AstElement* a)
{
    assert(a);
    assert(ekStatements == a->kind);
    for(int i = 0; i < a->data.statements.count; i++)
    {
        dispatchStatement(e, a->data.statements.statements[i]);
    }
}
