#include "astgen.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

/*
 * astgen.c - AST Node Creation and Utility Functions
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
 * checkAlloc:
 *   A small helper to wrap calloc. Exits the program if allocation fails.
 */
static void* checkAlloc(size_t sz)
{
    void* result = calloc(1, sz);
    if (!result)
    {
        fprintf(stderr, "alloc failed\n");
        exit(1);
    }
    return result;
}

/* ============================================================================
 *  Parameter List Management
 * ============================================================================
 */

/*
 * makeParameterList:
 *   Creates a new AST node of kind ekParameterList with no parameters.
 */
struct AstElement* makeParameterList()
{
    struct AstElement* result = checkAlloc(sizeof(*result));
    result->kind = ekParameterList;
    result->data.parameterList.count = 0;
    result->data.parameterList.params = NULL;
    return result;
}

/*
 * addParameter:
 *   Appends a parameter (another AST) to an ekParameterList node.
 */
void addParameter(struct AstElement* list, struct AstElement* param)
{
    if (list->kind != ekParameterList)
    {
        fprintf(stderr, "Error: Trying to add a parameter to a non-parameter list node.\n");
        return;
    }

    list->data.parameterList.count++;
    list->data.parameterList.params = realloc(
        list->data.parameterList.params,
        list->data.parameterList.count * sizeof(*list->data.parameterList.params)
    );

    list->data.parameterList.params[list->data.parameterList.count - 1] = param;
}

/* ============================================================================
 *  Function Definition
 * ============================================================================
 */

/*
 * makeFunction:
 *   Constructs a function node (ekFunction) with a name, parameter list, and body.
 */
struct AstElement* makeFunction(char* name, struct AstElement* parameter_list, struct AstElement* exec)
{
    struct AstElement* result = checkAlloc(sizeof(*result));
    result->kind = ekFunction;
    result->data.function.name = name;
    result->data.function.params = parameter_list;
    result->data.function.statements = exec;
    return result;
}

/* ============================================================================
 *  Assignments
 * ============================================================================
 */

/*
 * makeAssignment:
 *   Creates an assignment node (ekAssignment) linking a target node to a value node.
 */
struct AstElement* makeAssignment(struct AstElement* target, struct AstElement* val)
{
    struct AstElement* result = checkAlloc(sizeof(*result));
    result->kind = ekAssignment;
    result->data.assignment.target = target;
    result->data.assignment.right = val;
    return result;
}

/*
 * makeAugAssignment:
 *   Creates an augmented assignment node (e.g. +=, -=).
 */
struct AstElement* makeAugAssignment(struct AstElement* target, char* op, struct AstElement* right)
{
    struct AstElement* result = checkAlloc(sizeof(*result));
    result->kind = ekAugAssignment;
    result->data.augAssignment.target = target;
    result->data.augAssignment.op = op;
    result->data.augAssignment.right = right;
    return result;
}

/* ============================================================================
 *  Basic Expressions
 * ============================================================================
 */

/*
 * makeExpByName:
 *   Creates an identifier node (ekId).
 */
struct AstElement* makeExpByName(char* name)
{
    struct AstElement* result = checkAlloc(sizeof(*result));
    result->kind = ekId;
    result->data.name = name;
    return result;
}

/*
 * makeExpByNum:
 *   Creates a numeric literal node (ekNumber).
 */
struct AstElement* makeExpByNum(int val)
{
    struct AstElement* result = checkAlloc(sizeof(*result));
    result->kind = ekNumber;
    result->data.val = val;
    return result;
}

/*
 * makeExpByBool:
 *   Creates a boolean literal node (ekBoolean).
 */
struct AstElement* makeExpByBool(int val)
{
    struct AstElement* result = checkAlloc(sizeof(*result));
    result->kind = ekBoolean;
    result->data.val = val;
    return result;
}

/*
 * makeExpByFloat:
 *   Creates a float literal node (ekFloat).
 */
struct AstElement* makeExpByFloat(double fVal)
{
    struct AstElement* result = checkAlloc(sizeof(*result));
    result->kind = ekFloat;
    result->data.fVal = fVal;
    return result;
}

/*
 * makeExpByString:
 *   Creates a string literal node (ekString).
 */
struct AstElement* makeExpByString(char* str)
{
    struct AstElement* result = checkAlloc(sizeof(*result));
    result->kind = ekString;
    result->data.strVal = strdup(str);
    return result;
}

/*
 * makeNone:
 *   Represents Python's None as ekNone.
 */
struct AstElement* makeNone()
{
    struct AstElement* result = checkAlloc(sizeof(*result));
    result->kind = ekNone;
    return result;
}

/*
 * makeUnaExp:
 *   Creates a unary expression node (ekUnaExpression), e.g., -x or not x.
 */
struct AstElement* makeUnaExp(char* op, struct AstElement* operand)
{
    struct AstElement* result = checkAlloc(sizeof(*result));
    result->kind = ekUnaExpression;
    result->data.unaExpression.operand = operand;
    result->data.unaExpression.op = op;
    return result;
}

/*
 * makeBinExp:
 *   Creates a binary expression node (ekBinExpression), e.g., x + y.
 */
struct AstElement* makeBinExp(struct AstElement* left, struct AstElement* right, char* op)
{
    struct AstElement* result = checkAlloc(sizeof(*result));
    result->kind = ekBinExpression;
    result->data.binExpression.left = left;
    result->data.binExpression.right = right;
    result->data.binExpression.op = op;
    return result;
}

/* ============================================================================
 *  Collections and Access
 * ============================================================================
 */

/*
 * makeList:
 *   Transfers array elements from 'list' into a new ekArray/ekList node.
 */
struct AstElement* makeList(struct AstElement* list)
{
    struct AstElement* result = checkAlloc(sizeof(*result));
    result->kind = list->kind;
    result->data.list.size = list->data.list.size;
    result->data.list.elements = list->data.list.elements;
    return result;
}

/*
 * makeAppend:
 *   Creates an ekAppend node for something like x.append(...)
 */
struct AstElement* makeAppend(struct AstElement* list, struct AstElement* toAppend)
{
    struct AstElement* result = checkAlloc(sizeof(*result));
    result->kind = ekAppend;
    result->data.append.list = list;
    result->data.append.toAppend = toAppend;
    return result;
}

/*
 * makeArray:
 *   Creates an empty ekArray node for array-like data.
 */
struct AstElement* makeArray()
{
    struct AstElement* result = checkAlloc(sizeof(*result));
    result->kind = ekArray;
    result->data.list.size = 0;
    result->data.list.elements = NULL;
    return result;
}

/*
 * addArray:
 *   Appends an element to an ekArray node.
 */
void addArray(struct AstElement* list, struct AstElement* element)
{
    if (list->kind != ekArray)
    {
        fprintf(stderr, "Error: Trying to add an element to a non-array node.\n");
        exit(1);
    }
    if (!element) return;

    list->data.list.size++;
    list->data.list.elements = realloc(
        list->data.list.elements,
        list->data.list.size * sizeof(*list->data.list.elements)
    );
    list->data.list.elements[list->data.list.size - 1] = element;
}

/*
 * makeTuple:
 *   Creates a tuple node (ekTuple) with two initial elements.
 */
struct AstElement* makeTuple(struct AstElement* first, struct AstElement* second)
{
    struct AstElement* result = checkAlloc(sizeof(*result));
    result->kind = ekTuple;
    result->data.list.size = 2;
    result->data.list.elements = checkAlloc(2 * sizeof(*result->data.list.elements));
    result->data.list.elements[0] = first;
    result->data.list.elements[1] = second;
    return result;
}

/*
 * addTuple:
 *   Appends an element to a tuple node (ekTuple).
 */
void addTuple(struct AstElement* list, struct AstElement* element)
{
    if (list->kind != ekTuple)
    {
        fprintf(stderr, "Error: Trying to add an element to a non-tuple node.\n");
        exit(1);
    }
    if (!element) return;

    list->data.list.size++;
    list->data.list.elements = realloc(
        list->data.list.elements,
        list->data.list.size * sizeof(*list->data.list.elements)
    );
    list->data.list.elements[list->data.list.size - 1] = element;
}

/*
 * makeListGet:
 *   Creates an ekListGet node for x[y] indexing.
 */
struct AstElement* makeListGet(struct AstElement* list, struct AstElement* index)
{
    struct AstElement* result = checkAlloc(sizeof(*result));
    result->kind = ekListGet;
    result->data.listGet.list = list;
    result->data.listGet.index = index;
    return result;
}

/*
 * makeDictPair:
 *   A single key-value pair node (ekDictPair).
 */
struct AstElement* makeDictPair(struct AstElement* key, struct AstElement* value)
{
    struct AstElement* result = checkAlloc(sizeof(*result));
    result->kind = ekDictPair;
    result->data.pair.key = key;
    result->data.pair.value = value;
    return result;
}

/*
 * makeDictPairs:
 *   Creates an empty dictionary node (ekDict) to hold multiple pairs.
 */
struct AstElement* makeDictPairs()
{
    struct AstElement* result = checkAlloc(sizeof(*result));
    result->kind = ekDict;
    result->data.list.size = 0;
    result->data.list.elements = NULL;
    return result;
}

/*
 * addDict:
 *   Appends a key-value pair to an ekDict node.
 */
void addDict(struct AstElement* list, struct AstElement* pair)
{
    if (list->kind != ekDict)
    {
        fprintf(stderr, "Error: Trying to add an element to a non-dict node.\n");
        exit(1);
    }
    if (!pair) return;

    list->data.list.size++;
    list->data.list.elements = realloc(
        list->data.list.elements,
        list->data.list.size * sizeof(*list->data.list.elements)
    );
    list->data.list.elements[list->data.list.size - 1] = pair;
}

/* ============================================================================
 *  Control Flow Nodes
 * ============================================================================
 */

/*
 * makeIf:
 *   Builds an if-statement node (ekIf) with optional elifs/else blocks.
 */
struct AstElement* makeIf(struct AstElement* cond, struct AstElement* exec,
                          struct AstElement* elifs, struct AstElement* elseExec)
{
    struct AstElement* result = checkAlloc(sizeof(*result));
    result->kind = ekIf;
    result->data.ifStmt.cond = cond;
    result->data.ifStmt.statements = exec;
    result->data.ifStmt.elifStatements = elifs;
    result->data.ifStmt.elseStatements = elseExec;
    return result;
}

/*
 * appendElif:
 *   Adds a new elif block to an existing list of elif statements (ekElifs).
 */
struct AstElement* appendElif(struct AstElement* elifs, struct AstElement* cond, struct AstElement* exec)
{
    /* If there are no elifs yet, create a new ekElifs node. */
    if (elifs == NULL)
    {
        elifs = checkAlloc(sizeof(*elifs));
        elifs->kind = ekElifs;
        elifs->data.elifStmts.count = 0;
        elifs->data.elifStmts.elifs = NULL;
    }

    if (elifs->kind != ekElifs)
    {
        fprintf(stderr, "Error: Trying to add an elif to a non-elifs node.\n");
        exit(1);
    }

    /* Increment the count, reallocate array, and build the new elif node. */
    elifs->data.elifStmts.count++;
    elifs->data.elifStmts.elifs = realloc(
        elifs->data.elifStmts.elifs,
        elifs->data.elifStmts.count * sizeof(*elifs->data.elifStmts.elifs)
    );

    struct AstElement* elif = checkAlloc(sizeof(*elif));
    elif->kind = ekIf;
    elif->data.ifStmt.cond = cond;
    elif->data.ifStmt.statements = exec;
    elif->data.ifStmt.elifStatements = NULL;
    elif->data.ifStmt.elseStatements = NULL;

    elifs->data.elifStmts.elifs[elifs->data.elifStmts.count - 1] = elif;
    return elifs;
}

/*
 * makeWhile:
 *   Builds a while statement node (ekWhile).
 */
struct AstElement* makeWhile(struct AstElement* cond, struct AstElement* exec)
{
    struct AstElement* result = checkAlloc(sizeof(*result));
    result->kind = ekWhile;
    result->data.whileStmt.cond = cond;
    result->data.whileStmt.statements = exec;
    return result;
}

/*
 * makeFor:
 *   Creates a for-loop node (ekFor) with a variable name, iterator expression, and body.
 */
struct AstElement* makeFor(char* var, struct AstElement* iter, struct AstElement* exec)
{
    struct AstElement* result = checkAlloc(sizeof(*result));
    result->kind = ekFor;
    result->data.forStmt.var = var;
    result->data.forStmt.iter = iter;
    result->data.forStmt.statements = exec;
    return result;
}

/* ============================================================================
 *  Function Calls and Return
 * ============================================================================
 */

/*
 * makeCall:
 *   Represents a function call node (ekCall) with a function name and parameters.
 */
struct AstElement* makeCall(char* name, struct AstElement* params)
{
    struct AstElement* result = checkAlloc(sizeof(*result));
    result->kind = ekCall;
    result->data.call.name = name;
    result->data.call.params = params;
    return result;
}

/*
 * makeReturn:
 *   Represents a return statement node (ekReturn).
 */
struct AstElement* makeReturn(struct AstElement* exp)
{
    struct AstElement* result = checkAlloc(sizeof(*result));
    result->kind = ekReturn;
    result->data.returnStmt.exp = exp;
    return result;
}

/* ============================================================================
 *  Statements
 * ============================================================================
 */

/*
 * makeStmts:
 *   Builds or extends an ekStatements node, storing multiple statements in an array.
 */
struct AstElement* makeStmts(struct AstElement* result, struct AstElement* toAppend)
{
    if (!result)
    {
        result = checkAlloc(sizeof(*result));
        result->kind = ekStatements;
        result->data.statements.count = 0;
        result->data.statements.statements = NULL;
    }

    assert(result->kind == ekStatements);

    result->data.statements.count++;
    result->data.statements.statements = realloc(
        result->data.statements.statements,
        result->data.statements.count * sizeof(*result->data.statements.statements)
    );

    result->data.statements.statements[result->data.statements.count - 1] = toAppend;
    return result;
}

/* ============================================================================
 *  Utility
 * ============================================================================
 */

/*
 * kindToString:
 *   Converts an enum value to a string representation for debugging.
 */
char* kindToString(int kind)
{
    switch (kind)
    {
        case ekId: return "ekId";
        case ekNumber: return "ekNumber";
        case ekString: return "ekString";
        case ekUnaExpression: return "ekUnaExpression";
        case ekBinExpression: return "ekBinExpression";
        case ekArray: return "ekArray";
        case ekTuple: return "ekTuple";
        case ekListGet: return "ekListGet";
        case ekAppend: return "ekAppend";
        case ekParameterList: return "ekParameterList";
        case ekFunction: return "ekFunction";
        case ekAssignment: return "ekAssignment";
        case ekAugAssignment: return "ekAugAssignment";
        case ekIf: return "ekIf";
        case ekWhile: return "ekWhile";
        case ekCall: return "ekCall";
        case ekStatements: return "ekStatements";
        case ekLastElement: return "ekLastElement";
        default: return "Unknown";
    }
}

