#include "object.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/*
 * object.c - Implementations of the Core Object Functions
 *
 * This file defines the constructors for different object types (int, float, string, etc.),
 * and handles reference counting logic. Each object is allocated on the heap and tracked
 * using 'refcnt'. Once an object's refcnt falls to zero, freeObject() deallocates it.
 */

/*
 * checked_malloc:
 *   Allocates memory and exits on failure. Minimizes repetitive error handling.
 */
static void* checked_malloc(size_t size) {
    void* ptr = malloc(size);
    if (!ptr) {
        fprintf(stderr, "Out of memory\n");
        exit(EXIT_FAILURE);
    }
    return ptr;
}

/* Forward declaration */
void freeObject(Object* obj);

/* ============================================================================
 *  Reference Counting
 * ============================================================================
 */

/*
 * incref:
 *   Increments the reference count of an object by 1.
 */
void incref(Object* obj)
{
    if (!obj) return;

    int oldRef = obj->refcnt;
    obj->refcnt++;
}

/*
 * decref:
 *   Decrements the reference count of an object by 1. If it reaches 0 or below,
 *   the object is freed.
 */
void decref(Object* obj)
{
    if (!obj) return;

    int oldRef = obj->refcnt;
    obj->refcnt--;
    if (obj->refcnt <= 0)
    {
        freeObject(obj);
    }
}

/*
 * objAssign:
 *   Assigns src to *dest, performing the necessary incref on src and decref on *dest.
 *   Also checks if *dest is immutable before changing it.
 */
void objAssign(Object** dest, Object* src)
{
    if (*dest == src) return;
    if (*dest)
    {
        if (!((*dest)->isMutable))
        {
            fprintf(stderr, "TypeError: Cannot assign to an imutable object.\n");
            exit(1);
        }
        decref(*dest);
    }
    if (src)
    {
        incref(src);
    }
    *dest = src;
}

/*
 * freeObject:
 *   Actually deallocates an object's memory when its refcnt reaches 0.
 *   Also decrefs all contained elements (for arrays, tuples, etc.).
 */
void freeObject(Object* obj)
{
    switch (obj->type)
    {
        case OBJ_NONE:
            return;
        case OBJ_STRING:
            free(obj->data.strValue);
            break;
        case OBJ_ARRAY:
        case OBJ_TUPLE:
        {
            List* list = &obj->data.list;
            for (int i = 0; i < list->size; i++)
            {
                if (list->elements[i])
                {
                    decref(list->elements[i]);
                }
            }
            free(list->elements);
            break;
        }
        default:
            break;
    }
    free(obj);
}

/* ============================================================================
 *  Object Operations
 * ============================================================================
 */

/*
 * isTrue:
 *   Determines truthiness of an object in Python-like fashion:
 *   - None, 0, 0.0, '', [] => false
 *   - everything else => true
 */
int isTrue(Object* obj)
{
    if (!obj || obj->type == OBJ_NONE) return 0;
    switch(obj->type)
    {
        case OBJ_BOOL:
            return obj->data.intValue != 0;
        case OBJ_INT:
            return obj->data.intValue != 0;
        case OBJ_FLOAT:
            return obj->data.floatValue != 0.0;
        case OBJ_STRING:
            return (obj->data.strValue && strlen(obj->data.strValue) > 0);
        case OBJ_ARRAY:
        case OBJ_TUPLE:
            return (obj->data.list.size > 0);
        default:
            return 1; /* For other types, default to true */
    }
}

/*
 * isSame:
 *   Checks if two objects are "equal" in a Python sense:
 *   - For ints, floats, bools, compares values
 *   - For strings, compares contents
 *   - For arrays/tuples, compares elementwise
 *   - For range, compares start/stop/step
 */
int isSame(Object* l, Object* r)
{
    if (l == r) return 1;
    if (!l || !r) return 0;
    if (l->type != r->type) return 0;

    switch(l->type)
    {
        case OBJ_INT:
        case OBJ_BOOL:
            return l->data.intValue == r->data.intValue;
        case OBJ_FLOAT:
            return l->data.floatValue == r->data.floatValue;
        case OBJ_STRING:
            if (!l->data.strValue || !r->data.strValue) return 0;
            return strcmp(l->data.strValue, r->data.strValue) == 0;
        case OBJ_ARRAY:
        case OBJ_TUPLE:
        {
            List* ll = &l->data.list;
            List* rr = &r->data.list;
            if (ll->size != rr->size) return 0;
            for (int i = 0; i < ll->size; i++)
            {
                if (!isSame(ll->elements[i], rr->elements[i])) return 0;
            }
            return 1;
        }
        case OBJ_RANGE:
            return (l->data.range.start == r->data.range.start &&
                    l->data.range.stop  == r->data.range.stop &&
                    l->data.range.step  == r->data.range.step);
        case OBJ_NONE:
            return 1;
        default:
            return (l == r);
    }
}

/*
 * isBigger:
 *   Implements Python-like ">" comparison for certain types:
 *   - int/float => numeric compare
 *   - string => lexicographical compare
 *   - array/tuple => compare elementwise until difference found
 */
int isBigger(Object* l, Object* r)
{
    if (!l || !r)
    {
        fprintf(stderr, "Error: Cannot compare NULL objects.\n");
        exit(1);
    }

    if (l->type != r->type)
    {
        /* int vs float is allowed */
        if ((l->type == OBJ_INT && r->type == OBJ_FLOAT) ||
            (l->type == OBJ_FLOAT && r->type == OBJ_INT))
        {
            double ld = (l->type == OBJ_FLOAT) ? l->data.floatValue : l->data.intValue;
            double rd = (r->type == OBJ_FLOAT) ? r->data.floatValue : r->data.intValue;
            return ld > rd;
        }
        fprintf(stderr, "TypeError: cannot compare objects of different types.\n");
        exit(1);
    }

    switch(l->type)
    {
        case OBJ_INT:
        case OBJ_BOOL:
            return l->data.intValue > r->data.intValue;
        case OBJ_FLOAT:
            return l->data.floatValue > r->data.floatValue;
        case OBJ_STRING:
        {
            int cmp = strcmp(l->data.strValue, r->data.strValue);
            return cmp > 0;
        }
        case OBJ_ARRAY:
        case OBJ_TUPLE:
        {
            /* Lexicographical comparison. If all elements so far are same,
             * the longer list is bigger if they differ in length.
             */
            List* ll = &l->data.list;
            List* rr = &r->data.list;
            int minSize = (ll->size < rr->size) ? ll->size : rr->size;
            for (int i = 0; i < minSize; i++)
            {
                Object* le = ll->elements[i];
                Object* re = rr->elements[i];
                if (isSame(le, re)) continue;
                if (isBigger(le, re)) return 1;
                else return 0;
            }
            return ll->size > rr->size;
        }
        default:
            fprintf(stderr, "TypeError: Unsupported type for comparison.\n");
            exit(1);
    }
}

/* ============================================================================
 *  Constructors
 * ============================================================================
 */

/*
 * newObject:
 *   Allocates and returns a generic Object with default fields.
 */
Object* newObject()
{
    Object* obj = (Object*)checked_malloc(sizeof(Object));
    obj->type = -1;
    obj->isMutable = 1;
    obj->refcnt = 0;
    return obj;
}

/*
 * newBoolObject:
 *   Creates an OBJ_BOOL with intValue = (0 or 1).
 */
Object* newBoolObject(int value)
{
    Object* obj = newObject();
    obj->type = OBJ_BOOL;
    obj->data.intValue = value;
    return obj;
}

/*
 * newIntObject:
 *   Creates an OBJ_INT with the given integer value.
 */
Object* newIntObject(int value)
{
    Object* obj = newObject();
    obj->type = OBJ_INT;
    obj->data.intValue = value;
    return obj;
}

/*
 * newFloatObject:
 *   Creates an OBJ_FLOAT with the given double value.
 */
Object* newFloatObject(double value)
{
    Object* obj = newObject();
    obj->type = OBJ_FLOAT;
    obj->data.floatValue = value;
    return obj;
}

/*
 * newStringObject:
 *   Creates an OBJ_STRING by copying the input string into a new buffer.
 */
Object* newStringObject(char* str)
{
    Object* obj = newObject();
    obj->type = OBJ_STRING;

    size_t len = strlen(str);
    obj->data.strValue = (char*)checked_malloc(len + 1);
    strcpy(obj->data.strValue, str);

    return obj;
}

/*
 * newArrayObject:
 *   Creates an OBJ_ARRAY with no elements initially.
 */
Object* newArrayObject(void)
{
    Object* obj = newObject();
    obj->type = OBJ_ARRAY;
    obj->data.list.size = 0;
    obj->data.list.elements = NULL;
    return obj;
}

/*
 * newTupleObject:
 *   Creates an OBJ_TUPLE with no elements initially.
 */
Object* newTupleObject(void)
{
    Object* obj = newObject();
    obj->type = OBJ_TUPLE;
    obj->data.list.size = 0;
    obj->data.list.elements = NULL;
    return obj;
}

/*
 * newDictObject:
 *   Creates an OBJ_DICT with no key-value pairs initially.
 */
Object* newDictObject(void)
{
    Object* obj = newObject();
    obj->type = OBJ_DICT;
    obj->data.list.size = 0;
    obj->data.list.elements = NULL;
    return obj;
}

/*
 * newPairObject:
 *   Creates an OBJ_PAIR, used for dictionary entries.
 */
Object* newPairObject(void)
{
    Object* obj = newObject();
    obj->type = OBJ_PAIR;
    obj->data.pair.key = NULL;
    obj->data.pair.value = NULL;
    return obj;
}

/*
 * newRangeObject:
 *   Creates an OBJ_RANGE with start, stop, and step.
 */
Object* newRangeObject(long start, long stop, long step)
{
    Object* obj = newObject();
    obj->type = OBJ_RANGE;
    obj->data.range.start = start;
    obj->data.range.stop  = stop;
    obj->data.range.step  = step;
    return obj;
}

/* ============================================================================
 *  Helpers
 * ============================================================================
 */

/*
 * typeToString:
 *   Returns a string describing the object type (e.g. "int", "float").
 */
char* typeToString(int type)
{
    switch (type)
    {
        case OBJ_BOOL:   return "bool";
        case OBJ_INT:    return "int";
        case OBJ_FLOAT:  return "float";
        case OBJ_STRING: return "str";
        case OBJ_ARRAY:  return "list";
        case OBJ_TUPLE:  return "tuple";
        case OBJ_DICT:   return "dict";
        case OBJ_PAIR:   return "pair";
        case OBJ_NONE:   return "NoneType";
        default:         return "unknown";
    }
}
