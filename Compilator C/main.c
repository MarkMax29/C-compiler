#include <stdio.h>
#include <stdlib.h>
#include "lexer.h"
#include "utils.h"
#include "parser.h"
#include "ad.h"
#include "vm.h"

int main(int argc,char **argv)
{
    if(argc!=2)
    {
        err("argumente in linie de comanda invalide");
        exit(-1);
    }
    
    char *srcfile=loadFile(argv[1]);
    Token *tokens=tokenize(srcfile);
    showTokens(tokens);
    pushDomain();
    vmInit();
    parse(tokens);

    printf("Program corect sintactic\n");
    showDomain(symTable, "global");

    Symbol *symbolMain = findSymbolInDomain(symTable, "main");
    if(!symbolMain) 
        err("missing main function");

    Instr *entryCode = NULL;
    addInstr(&entryCode, OP_CALL)->arg.instr = symbolMain->fn.instr;
    addInstr(&entryCode, OP_HALT);
    run(entryCode);

    dropDomain();
    return 0;
}