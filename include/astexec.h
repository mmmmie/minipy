#ifndef ASTEXEC_H
#define ASTEXEC_H
/*
 * astexec.h - Execution Engine
 *
 * Acknowledgment:
 *     The design and structure of some parts of the code were inspired by the Stack Overflow
 *     answer to "How do I implement if statement in Flex/Bison?"
 *     (https://stackoverflow.com/questions/2644597/how-do-i-implement-if-statement-in-flex-bison).
 *     While the code has been significantly extended and customized to suit the project’s
 *     requirements, the general framework and ideas for AST construction and dispatch were
 *     adapted from this source.
 */

struct AstElement;
struct ExecEnviron;

/* creates the execution engine */
struct ExecEnviron* createEnv();

/* removes the ExecEnviron */
void freeEnv(struct ExecEnviron* e);

/* executes an AST */
void execAst(struct ExecEnviron* e, struct AstElement* a);

#endif
