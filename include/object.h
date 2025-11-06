#ifndef OBJECT_H
#define OBJECT_H

#include <stddef.h>

/*
 * object.h - Core Object Definition and Constructors
 *
 * This header describes the fundamental Object structure used throughout
 * the interpreter. Each runtime value (int, float, string, etc.) is an
 * Object* that points to a heap-allocated instance of this struct.
 */

typedef struct Object Object;

/*
 * ObjectType:
 *   Enumerates the different built-in types (bool, int, float, string, etc.)
 *   that an Object can represent.
 */
typedef enum
{
    OBJ_BOOL,
    OBJ_INT,
    OBJ_FLOAT,
    OBJ_STRING,
    OBJ_SLICE,
    OBJ_ARRAY,
    OBJ_TUPLE,
    OBJ_DICT,
    OBJ_PAIR,
    OBJ_RANGE,
    OBJ_NONE
} ObjectType;

/*
 * List:
 *   A helper struct for OBJ_ARRAY, OBJ_TUPLE, and OBJ_DICT internal storage,
 *   keeping track of the number of elements and a pointer to their array.
 */
typedef struct
{
    Object** elements;  // array of Objects
    int size;
} List;

/*
 * Pair:
 *   Key-value pairs (used in dictionaries).
 */
typedef struct
{
    Object* key;
    Object* value;
} Pair;

/*
 * Range:
 *   Stores start, stop, and step for range objects (like Python's range).
 */
typedef struct
{
    long start;
    long stop;
    long step;
} Range;

/*
 * The main Object structure:
 *   - Every runtime value is an Object* pointing here.
 *   - Includes a refcnt for reference counting, and isMutable for controlling
 *     whether the object can be reassigned/modified.
 */
typedef struct Object
{
    ObjectType type;
    int refcnt;
    int isMutable;
    union
    {
        int   intValue;
        double floatValue;
        char* strValue;
        List  list;
        Pair  pair;
        Range range;
    } data;
} Object;

/*
 * Function Declarations:
 *   - Reference counting: incref/decref + objAssign
 *   - Utility checks like isTrue, isSame, isBigger
 *   - Constructors for each object type
 *   - typeToString: returns a string describing the object's type
 */

/* Reference Counting */
void incref(Object* obj);
void decref(Object* obj);
void objAssign(Object** dest, Object* src);

/* Utility Checks */
int isTrue(Object* obj);
int isSame(Object* l, Object* r);
int isBigger(Object* l, Object* r);

/* Constructors */
Object* newObject();
Object* newBoolObject(int value);
Object* newIntObject(int value);
Object* newFloatObject(double value);
Object* newStringObject(char* str);
Object* newArrayObject(void);
Object* newTupleObject(void);
Object* newDictObject(void);
Object* newPairObject(void);
Object* newRangeObject(long start, long stop, long step);

/* Type Stringifier */
char* typeToString(int type);

#endif
