/*
 * lexer.l - Lexical Specification for the Minipy Interpreter
 *
 * This file is part of the Minipy project, which uses the Flex tool
 * (https://github.com/westes/flex) to generate the lexer from this specification.
 * Flex is distributed under a permissive license that allows commercial and
 * non-commercial usage.
 *
 */

/*
 * High-Level Description:
 * - This file defines rules for tokenizing Python-like syntax, including
 *   indentation handling, operators, identifiers, literals, and keywords.
 * - Indentation logic is handled manually by tracking a stack of indentation
 *   levels (indent_stack) and generating INDENT/DEDENT tokens as needed.
 * - The paren_nesting variable keeps track of parentheses, brackets, and braces,
 *   to allow line continuations without emitting unwanted NEWLINE tokens.
 * - At end-of-file, any remaining indentation levels are popped, emitting
 *   DEDENT tokens.
 */

/* Flex Declarations and Headers */
%{
#include "parser.h"
#include <stdlib.h>
#include <stdio.h>

/*
 * Indentation stack for tracking current indent levels.
 * stack_top stores the top index of the indent_stack array.
 */
#define MAX_INDENTATION_LEVELS 100
int indent_stack[MAX_INDENTATION_LEVELS];
int stack_top = 0;

/*
 * pending_indent_token:
 *   a positive number means we need to emit INDENT that many times;
 *   a negative number means we need to emit DEDENT that many times.
 */
int pending_indent_token = 0;
int calculate_indentation();
int handle_indentation();

/*
 * paren_nesting:
 *   counts how many unmatched '(' , '[', or '{' we currently have,
 *   so we can ignore newlines inside them (Python's implicit line continuation).
 */
int paren_nesting = 0;

%}

/*
 * Flex Options:
 *  - noyywrap: disable default wrapper so we don’t need a separate yywrap() function
 *  - yylineno: track line numbers
 */
%option noyywrap
%option yylineno

/*
 * YY_USER_ACTION is called before each token is returned.
 * If we have any pending indent/dedent tokens, we handle them first.
 */
%{
#define YY_USER_ACTION \
    if (pending_indent_token != 0) \
    { \
        yyless(0); \
        return handle_indentation(); \
    }
%}

/*
 * ==========================
 *      TOKEN RULES
 * ==========================
 */
%%

    /*
     * Comment handling:
     * Lines beginning with '#' or inline comments after code.
     * For inline comments (where paren_nesting == 0), we emit a NEWLINE
     * (simulating Python's behavior for a line break).
     */
^[ \t]*"#".*\n          { /* Ignore entire line if it's only a comment */ }
"#".*\n                 {
                            if (!paren_nesting) return NEWLINE;
                            /* If inside paren/braces, ignore the newline */
                        }

    /*
     * Operators:
     * We capture their string form and store in yylval.op for the parser.
     */
"**"      { yylval.op = strdup(yytext); return EXPONENT; }
"*"       { yylval.op = strdup(yytext); return MULTIPLY; }
"/"       { yylval.op = strdup(yytext); return DIVIDE; }
"//"      { yylval.op = strdup(yytext); return FDIVIDE; }
"%"       { yylval.op = strdup(yytext); return MOD; }

"+"       { yylval.op = strdup(yytext); return PLUS; }
"-"       { yylval.op = strdup(yytext); return MINUS; }

"=="      { yylval.op = strdup(yytext); return EQ; }
"!="      { yylval.op = strdup(yytext); return NEQ; }
"<="      { yylval.op = strdup(yytext); return LE; }
">="      { yylval.op = strdup(yytext); return GE; }
"<"       { yylval.op = strdup(yytext); return LT; }
">"       { yylval.op = strdup(yytext); return GT; }

"not"     { yylval.op = strdup(yytext); return NOT; }
"and"     { yylval.op = strdup(yytext); return AND; }
"or"      { yylval.op = strdup(yytext); return OR; }
"is"      { yylval.op = strdup(yytext); return IS; }

"<<"     { yylval.op = strdup(yytext); return LSHIFT; }
">>"     { yylval.op = strdup(yytext); return RSHIFT; }
"&"      { yylval.op = strdup(yytext); return BAND; }
"|"      { yylval.op = strdup(yytext); return BOR; }
"^"      { yylval.op = strdup(yytext); return BXOR; }
"~"      { yylval.op = strdup(yytext); return BNOT; }

"="       { return EQUALS; }
":"       { return COLON; }

    /* Augmented Assignment Operators */
"+="|"-="|"*="|"/="|"%="|"**=" {
    yylval.op = strdup(yytext);
    return AUGOP;
}

    /* Parentheses and Braces:
     * Increase/decrease nesting level to handle line continuations.
     */
"("                     { paren_nesting++; return '('; }
")"                     { paren_nesting--; return ')'; }
"["                     { paren_nesting++; return '['; }
"]"                     { paren_nesting--; return ']'; }
"{"                     { paren_nesting++; return '{'; }
"}"                     { paren_nesting--; return '}';}
","                     { return ',';}

    /*
     * Indentation Handling:
     * Lines that start with spaces/tabs followed by code triggers indentation logic.
     */
^[ \t]*\n               { /* Blank line; ignore */ }
^[ \t]*[^ \t\n]+        {
                            int indents = calculate_indentation();
                            pending_indent_token += indents;
                            int token = handle_indentation();
                            if (token != 0) return token;
                        }

    /* Python Keywords */
"if"       { return IF; }
"elif"     { return ELIF; }
"else"     { return ELSE; }
"while"    { return WHILE; }
"for"      { return FOR; }
"in"       { return IN; }
"def"      { return DEF; }
"return"   { return RETURN; }
"."        { return DOT; }
"None"     { return NONE; }
"True"|"False" {
    yylval.num = strcmp("False", yytext) ? 1 : 0;
    return BOOLEAN;
}

    /* Numbers */
[0-9]+  {
    yylval.num = atoi(yytext);
    return NUMBER;
}
[0-9]+\.[0-9]*([eE][-+]?[0-9]+)?  {
    yylval.fnum = atof(yytext);
    return FLOAT;
}

    /* Identifiers */
[a-zA-Z_][a-zA-Z_0-9]*  {
    yylval.id = strdup(yytext);
    return IDENTIFIER;
}

    /* String literals (single or double quoted) */
\"[^\"]*\"|\'[^\']*\' {
    yytext[yyleng-1] = '\0';
    yylval.str = strdup(yytext + 1);
    return STRING;
}

    /* Newlines and Whitespace */
\n {
    if (!paren_nesting) return NEWLINE;
    /* Otherwise, ignore newline inside parentheses/brackets/braces */
}
[ \t]+ { /* Just eat whitespace */ }

    /* End of File */
<<EOF>> {
    /* At EOF, emit DEDENT for all remaining indentation levels */
    while (stack_top >= 0 && indent_stack[stack_top--] > 0) {
        return DEDENT;
    }
    return 0;
}

    /* Any other single character */
. { return yytext[0]; }
%%

/*
 * handle_indentation():
 *   Returns INDENT or DEDENT if pending_indent_token indicates
 *   we have unhandled indentation. Otherwise returns 0 if none.
 */
int handle_indentation()
{
    if (pending_indent_token > 0) {
        pending_indent_token--;
        return INDENT;
    }
    if (pending_indent_token < 0) {
        pending_indent_token++;
        return DEDENT;
    }
    return 0;
}

/*
 * calculate_indentation():
 *   Counts spaces and tabs at start of line to determine current indentation level.
 *   Uses 4 spaces for each tab. If this differs from the last recorded level,
 *   push/pop the indent_stack and return how many INDENT or DEDENT tokens to emit.
 */
int calculate_indentation()
{
    int current_indent = 0;
    for (int i = 0; yytext[i] != '\0'; i++) {
        if (yytext[i] == ' ') current_indent++;
        else if (yytext[i] == '\t') current_indent += 4;
    }

    /*
     * If parentheses are open or the indentation hasn't changed
     * from the top of the stack, skip generating INDENT/DEDENT tokens.
     */
    if (paren_nesting || indent_stack[stack_top] == current_indent) {
        yyless(current_indent);
        return 0;
    }

    int indent_level = indent_stack[stack_top];
    /* If new indentation is deeper, push and return +1 for INDENT. */
    if (current_indent > indent_level) {
        indent_stack[++stack_top] = current_indent;
        yyless(current_indent);
        return 1;
    }
    /* If new indentation is shallower, pop until it matches. */
    else if (current_indent < indent_level) {
        int dedents = 0;
        yyless(current_indent);
        while (current_indent != indent_stack[stack_top]) {
            if (stack_top == 0) return -99; /* or handle error */
            stack_top--;
            dedents++;
        }
        return -1 * dedents;
    }

    /* If none of the above, return 0 by default. */
    return 0;
}
