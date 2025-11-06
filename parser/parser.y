/*
 * parser.y - Bison Grammar for the Minipy Interpreter
 *
 * This file is part of the Minipy project, which uses GNU Bison to parse
 * a Python-like language. Bison is distributed under the GNU General Public License.
 *
 * If you distribute this code, please ensure that it meets any relevant
 * licensing requirements and that attribution to Bison is clear.
 *
 * High-Level Purpose:
 *   - Define grammar rules to parse Python-like syntax: expressions, statements,
 *     control structures, function definitions, etc.
 *   - Generate an AST (via make* functions) for the interpreter to execute.
 *   - Manage shift/reduce or reduce/reduce conflicts using precedence declarations.
 */

%define parse.error verbose
%parse-param { void *astDest }

/*
 * C Declarations / Headers:
 *   - Includes for required libraries,
 *   - Bison's union definition,
 *   - Extern declarations for Flex's yylex, and so on.
 */
%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "symbol_table.h"
#include "astgen.h"
#include "astexec.h"

#define YYDEBUG 1

extern FILE *yyin;
extern int yylineno;
extern char *yytext;

void yyerror(void *astDest, const char *s);
int yylex(); // Flex-generated function
%}

/*
 * Semantic value union (Bison's %union):
 *   - Different data types: integer, float, operator string, identifier string, etc.
 *   - 'ast' is a pointer to the AstElement structure used to represent parsed nodes.
 */
%union {
    int num;
    double fnum;
    char* op;
    char* id;
    char* str;
    struct AstElement* ast;
}

/*
 * Token Declarations:
 *   - The <num>, <fnum>, etc. match fields in the %union.
 *   - For instance, NUMBER => 'int num' in the union.
 */
%token <num> NUMBER BOOLEAN
%token <fnum> FLOAT

%token <op> AUGOP
%token <op> EXPONENT MULTIPLY DIVIDE FDIVIDE MOD
%token <op> PLUS MINUS
%token <op> EQ NEQ LE GE LT GT
%token <op> NOT AND OR IS
%token <op> LSHIFT RSHIFT BAND BOR BXOR BNOT

%token <id> IDENTIFIER NONE
%token <str> STRING

%token INT EQUALS COLON SEMICOLON INDENT DEDENT NEWLINE IF ELIF ELSE WHILE FOR IN DEF RETURN DOT

/*
 * Nonterminal Declarations:
 *   - Associate them with the <ast> field in the union.
 *   - Ensures Bison returns or manipulates pointers to our AST nodes.
 */
%type <ast> array_elements tuple_elements dict_elements dict_pair onlyAppend
%type <ast> stmt ifStmt optional_elifs optional_else whileStmt forStmt
%type <ast> assignment target expression
%type <ast> stmt_block stmt_list parameter_list function_definition returnStmt

/*
 * Precedence and Associativity Declarations:
 *   - Solve conflicts (shift/reduce, etc.) and order of parsing for operators.
 */
%left OR
%left AND
%right NOT
%nonassoc EQ NEQ LE GE LT GT IS
%left BOR
%left BXOR
%left BAND
%left LSHIFT RSHIFT
%left PLUS MINUS
%left MULTIPLY DIVIDE FDIVIDE MOD
%precedence NEG POS BNOT
%right EXPONENT
%left '['
%right '='
%nonassoc '(' ')'
%nonassoc NEWLINE

%%
/*
 * Grammar Rules:
 *   - Each rule can build an AST node or combine existing sub-ASTs
 *     using the make* or append* functions from astgen.c
 */

/* program:
 *   The root of the parse. We store the resulting AST in *astDest
 *   so that external code can execute or inspect it.
 */
program:
    stmt_list { (*(struct AstElement**)astDest) = $1; }
    ;

/*
 * stmt_block:
 *   Represents an INDENTed block followed by statements, then a DEDENT.
 */
stmt_block: INDENT stmt_list DEDENT { $$=$2; };

/*
 * stmt_list:
 *   One or more statements combined via 'makeStmts' for sequential execution.
 */
stmt_list:
    stmt { $$=makeStmts(NULL, $1); }
    | stmt_list stmt { $$=makeStmts($1, $2); }
    ;

/*
 * stmt:
 *   A statement can be an assignment, an if, a while, etc., or even just an expression.
 *   NEWLINE ensures that single expressions or statements can be recognized per line.
 */
stmt:
    assignment { $$=$1; }
    | ifStmt { $$=$1; }
    | whileStmt { $$=$1; }
    | forStmt { $$=$1; }
    | expression NEWLINE { $$=$1; }
    | NEWLINE {}
    | function_definition { $$=$1; }
    | returnStmt { $$=$1; }
    | onlyAppend NEWLINE { $$=$1; }
    ;

/*
 * parameter_list:
 *   Collects function parameters in an array-like structure for the AST.
 */
parameter_list:
      /* Empty */ { $$ = makeParameterList(); }
    | expression { $$ = makeParameterList(); addParameter($$, $1); }
    | parameter_list ',' expression { addParameter($1, $3); $$=$1; }
    ;

/*
 * function_definition:
 *   'def <name>(param_list): stmt_block'
 *   Builds a function AST node with its body.
 */
function_definition:
    DEF IDENTIFIER '(' parameter_list ')' COLON NEWLINE stmt_block
        { $$=makeFunction($2, $4, $8); }
    ;

/*
 * returnStmt:
 *   'return expression' or just 'return'
 */
returnStmt:
    RETURN expression NEWLINE { $$=makeReturn($2); }
    | RETURN NEWLINE { $$=makeReturn(NULL); }
    ;

/*
 * assignment:
 *   target = expression
 *   or target += expression
 */
assignment:
    target EQUALS expression NEWLINE { $$=makeAssignment($1, $3); }
    | target AUGOP expression NEWLINE { $$=makeAugAssignment($1, $2, $3); }
    ;

/*
 * target:
 *   LHS of an assignment (identifier or subscript).
 */
target:
    IDENTIFIER { $$=makeExpByName($1); }
    | expression '[' expression ']' { $$=makeListGet($1, $3); }
    ;

/*
 * ifStmt:
 *   if expr : block (elifs...) (else...)
 */
ifStmt:
    IF expression COLON NEWLINE stmt_block optional_elifs optional_else
    { $$ = makeIf($2, $5, $6, $7); }
    ;

/*
 * optional_elifs:
 *   zero or more 'elif' blocks
 */
optional_elifs:
    /* empty */ { $$ = NULL; }
    | optional_elifs ELIF expression COLON NEWLINE stmt_block
      { $$ = appendElif($1, $3, $6); }
    ;

/*
 * optional_else:
 *   zero or one 'else' block
 */
optional_else:
    /* empty */ { $$ = NULL; }
    | ELSE COLON NEWLINE stmt_block { $$ = $4; }
    ;

/* whileStmt: 'while expr : block' */
whileStmt:
    WHILE expression COLON NEWLINE stmt_block { $$=makeWhile($2, $5); };

/* forStmt: 'for ID in expr : block' */
forStmt:
    FOR IDENTIFIER IN expression COLON NEWLINE stmt_block { $$=makeFor($2, $4, $7); };

/*
 * expression:
 *   The heart of the grammar, includes arithmetic, logical, and
 *   function call expressions. Builds nodes via makeBinExp or makeUnaExp.
 */
expression:
      expression PLUS expression        { $$=makeBinExp($1, $3, $2); }
    | expression MINUS expression       { $$=makeBinExp($1, $3, $2); }
    | expression MULTIPLY expression    { $$=makeBinExp($1, $3, $2); }
    | expression DIVIDE expression      { $$=makeBinExp($1, $3, $2); }
    | expression FDIVIDE expression     { $$=makeBinExp($1, $3, $2); }
    | expression MOD expression         { $$=makeBinExp($1, $3, $2); }
    | expression EXPONENT expression    { $$=makeBinExp($1, $3, $2); }
    | expression EQ expression          { $$=makeBinExp($1, $3, $2); }
    | expression NEQ expression         { $$=makeBinExp($1, $3, $2); }
    | expression LE expression          { $$=makeBinExp($1, $3, $2); }
    | expression GE expression          { $$=makeBinExp($1, $3, $2); }
    | expression LT expression          { $$=makeBinExp($1, $3, $2); }
    | expression GT expression          { $$=makeBinExp($1, $3, $2); }
    | expression AND expression         { $$=makeBinExp($1, $3, $2); }
    | expression OR expression          { $$=makeBinExp($1, $3, $2); }
    | expression IS expression          { $$=makeBinExp($1, $3, $2); }
    | NOT expression                    { $$ = makeUnaExp($1, $2); }
    | PLUS expression %prec POS         { $$=makeUnaExp($1, $2); }
    | MINUS expression %prec NEG        { $$=makeUnaExp($1, $2); }
    | expression LSHIFT expression      { $$=makeBinExp($1, $3, $2); }
    | expression RSHIFT expression      { $$=makeBinExp($1, $3, $2); }
    | expression BAND expression        { $$=makeBinExp($1, $3, $2); }
    | expression BOR expression         { $$=makeBinExp($1, $3, $2); }
    | expression BXOR expression        { $$=makeBinExp($1, $3, $2); }
    | BNOT expression                   { $$=makeUnaExp($1, $2); }

    /* Non-operator expressions */
    | '(' expression ')'                { $$=$2; }
    | '[' array_elements ']'            { $$=makeList($2); }
    | '(' tuple_elements ')'            { $$=makeList($2); }
    | '{' dict_elements '}'            { $$=makeList($2); }
    | IDENTIFIER '(' parameter_list ')' { $$=makeCall($1, $3); }
    | expression '[' expression ']'     { $$=makeListGet($1, $3); }
    | IDENTIFIER                        { $$=makeExpByName($1); }
    | NUMBER                            { $$=makeExpByNum($1); }
    | BOOLEAN                           { $$=makeExpByBool($1); }
    | FLOAT                             { $$=makeExpByFloat($1); }
    | STRING                            { $$=makeExpByString($1); }
    | NONE                              { $$=makeNone(); }
    ;

/*
 * onlyAppend:
 *   A specialized rule for something like 'x.append(...)'
 */
onlyAppend:
    expression DOT IDENTIFIER '(' expression ')' { $$=makeAppend($1, $5); }

/*
 * array_elements, tuple_elements, dict_elements:
 *   Collect expressions into list or dict data structures.
 */
array_elements:
      /* Empty */ { $$=makeArray(); }
    | expression { $$=makeArray(); addArray($$, $1); }
    | array_elements ',' expression { addArray($1, $3); $$=$1; }
    | array_elements ',' { addArray($1, NULL); $$=$1; }
    ;

tuple_elements:
      expression ',' expression { $$=makeTuple($1, $3); }
    | tuple_elements ',' expression { addTuple($1, $3); $$=$1; }
    | tuple_elements ',' { addTuple($1, NULL); $$=$1; }
    ;

dict_elements:
      /* Empty */ { $$=makeDictPairs(); }
    | dict_pair { $$=makeDictPairs(); addDict($$, $1); }
    | dict_elements ',' dict_pair { addDict($1, $3); $$=$1; }
    | dict_elements ',' { addDict($1, NULL); $$=$1; }
    ;

dict_pair:
    expression COLON expression { $$=makeDictPair($1, $3); }
    ;

%%
/*
 * Bison Epilogue:
 *   - Optional main() function for standalone usage,
 *   - Error-reporting function (yyerror),
 *   - Integration with astexec.c
 */

#include <assert.h>

int main(int argc, char **argv) {
    /*
     * Check for a '-d' debug flag.
     * If found, enable yydebug to see parser actions.
     */
    for (int i = 0; i < argc; i++) {
        if (strcmp(argv[i], "-d") == 0) {
            yydebug=1;
            printf("Debug enabled\n");
        }
    }

    /*
     * If a filename is provided, open it; otherwise, terminate with an error.
     */
    if (argc > 1 && strcmp(argv[1], "-d") != 0)
    {
        FILE *file = fopen(argv[1], "r");
        if (!file) {
            perror("Could not open file");
            return 1;
        }
        yyin = file;
    }
    else {
        fprintf(stderr, "Usage: %s [-d] <filename>\n", argv[0]);
        return 1;
    }

    struct AstElement *a;
    yyparse(&a); /* Start parsing; astDest -> &a */

    if (!a) {
        fprintf(stderr, "Error parsing input\n");
        return 1;
    }

    /* Execute the AST */
    struct ExecEnviron* e = createEnv();
    execAst(e, a);

    freeEnv(e);
    return 0;
}

/*
 * yyerror:
 *   Bison calls this function on syntax errors.
 *   We print an error message with the line number and token text.
 */
void yyerror(void *astDest, const char *s) {
    fprintf(stderr, "Error: %s at line %d with yytext: '%s'\n", s, yylineno, yytext);
    exit(1);
}
