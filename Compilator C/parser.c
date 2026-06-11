#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <stdbool.h>

#include "parser.h"
#include "ad.h"
#include "utils.h"
#include "at.h"
#include "gc.h"
static Symbol *owner = NULL;

Token *iTk;
Token *consumedTk;

static void tkerr(const char *fmt, ...)
{
    fprintf(stderr, "error in line %d: ", iTk->line);
    va_list va;
    va_start(va, fmt);
    vfprintf(stderr, fmt, va);
    va_end(va);
    fprintf(stderr, "\n");
    exit(EXIT_FAILURE);
}

static bool consume(int code)
{
    if (iTk->code == code)
    {
        consumedTk = iTk;
        iTk = iTk->next;
        return true;
    }
    return false;
}

//schimbate:
//fndef,fnParam,stm,exprPrimary,exprAssign,exprMulPrim,exprAddPrim,exprRelPrim
// reguli simple
static bool typeBase(Type *t);
static bool arrayDecl(Type *t);
static bool varDef(void);
static bool structDef(void);
static bool fnParam(void);

// expresii
static bool expr(Ret *r);
static bool exprAssign(Ret *r);
static bool exprOr(Ret *r);
static bool exprOrPrim(Ret *r);
static bool exprAnd(Ret *r);
static bool exprAndPrim(Ret *r);
static bool exprEq(Ret *r);
static bool exprEqPrim(Ret *r);
static bool exprRel(Ret *r);
static bool exprRelPrim(Ret *r);
static bool exprAdd(Ret *r);
static bool exprAddPrim(Ret *r);
static bool exprMul(Ret *r);
static bool exprMulPrim(Ret *r);
static bool exprCast(Ret *r);
static bool exprUnary(Ret *r);
static bool exprPostfix(Ret *r);
static bool exprPostfixPrim(Ret *r);
static bool exprPrimary(Ret *r);

// instrucțiuni și funcții
static bool stmCompound(bool newDomain);
static bool stm(void);
static bool fnDef(void);

// typeBase: TYPE_INT | TYPE_DOUBLE | TYPE_CHAR | STRUCT ID
static bool typeBase(Type *t)
{
    Token *start = iTk;

    t->n = -1;

    if (consume(TYPE_INT))
    {
        t->tb = TB_INT;
        return true;
    }

    if (consume(TYPE_DOUBLE))
    {
        t->tb = TB_DOUBLE;
        return true;
    }

    if (consume(TYPE_CHAR))
    {
        t->tb = TB_CHAR;
        return true;
    }

    if (consume(STRUCT))
    {
        if (consume(ID))
        {
            Token *tkName = consumedTk;

            t->tb = TB_STRUCT;
            t->s = findSymbol(tkName->text);

            if (!t->s || t->s->kind != SK_STRUCT)
            {
                tkerr("structura nedefinita: %s", tkName->text);
            }

            return true;
        }

        tkerr("lipseste numele structurii dupa struct");
    }

    iTk = start;
    return false;
}

// arrayDecl: LBRACKET INT? RBRACKET
static bool arrayDecl(Type *t)
{
    Token *start = iTk;

    if (consume(LBRACKET))
    {
        if (consume(INT))
        {
            Token *tkSize = consumedTk;
            t->n = tkSize->i;
        }
        else
        {
            t->n = 0;
        }

        if (consume(RBRACKET))
        {
            return true;
        }

        tkerr("lipseste ] in declaratia de tablou");
    }

    iTk = start;
    return false;
}

// varDef: typeBase ID arrayDecl? SEMICOLON
static bool varDef(void)
{
    Token *start = iTk;
    Type t;

    if (typeBase(&t))
    {
        if (consume(ID))
        {
            Token *tkName = consumedTk;

            if (arrayDecl(&t))
            {
                if (t.n == 0)
                {
                    tkerr("a vector variable must have a specified dimension");
                }
            }

            if (consume(SEMICOLON))
            {
                Symbol *var = findSymbolInDomain(symTable, tkName->text);

                if (var)
                {
                    tkerr("symbol redefinition: %s", tkName->text);
                }

                var = newSymbol(tkName->text, SK_VAR);
                var->type = t;
                var->owner = owner;

                addSymbolToDomain(symTable, var);

                if (owner)
                {
                    switch (owner->kind)
                    {
                    case SK_FN:
                        var->varIdx = symbolsLen(owner->fn.locals);
                        addSymbolToList(&owner->fn.locals, dupSymbol(var));
                        break;

                    case SK_STRUCT:
                        var->varIdx = typeSize(&owner->type);
                        addSymbolToList(&owner->structMembers, dupSymbol(var));
                        break;

                    default:
                        break;
                    }
                }
                else
                {
                    var->varMem = safeAlloc(typeSize(&t));
                }

                return true;
            }

            tkerr("lipseste ; dupa declaratia variabilei");
        }

        tkerr("lipseste numele variabilei");
    }

    iTk = start;
    return false;
}

// structDef: STRUCT ID LACC varDef* RACC SEMICOLON
static bool structDef(void)
{
    Token *start = iTk;

    if (consume(STRUCT))
    {
        if (consume(ID))
        {
            Token *tkName = consumedTk;

            if (!consume(LACC))
            {
                iTk = start;
                return false;
            }

            Symbol *s = findSymbolInDomain(symTable, tkName->text);

            if (s)
            {
                tkerr("symbol redefinition: %s", tkName->text);
            }

            s = addSymbolToDomain(symTable, newSymbol(tkName->text, SK_STRUCT));

            s->type.tb = TB_STRUCT;
            s->type.s = s;
            s->type.n = -1;

            pushDomain();
            owner = s;

            while (varDef())
            {
            }

            if (!consume(RACC))
            {
                tkerr("lipseste } la finalul structurii");
            }

            if (!consume(SEMICOLON))
            {
                tkerr("lipseste ; dupa definitia structurii");
            }

            owner = NULL;
            dropDomain();

            return true;
        }

        tkerr("lipseste numele structurii");
    }

    iTk = start;
    return false;
}
// fnParam: typeBase ID arrayDecl?
static bool fnParam(void)
{
    Token *start = iTk;
    Type t;

    if (typeBase(&t))
    {
        if (!consume(ID))
        {
            tkerr("lipseste numele parametrului");
        }

        Token *tkName = consumedTk;

        if (arrayDecl(&t))
        {
            if (t.n > 0)
            {
                tkerr("a function parameter array must not have a specified dimension");
            }
        }

        Symbol *s = findSymbolInDomain(symTable, tkName->text);
        if (s)
        {
            tkerr("symbol redefinition: %s", tkName->text);
        }

        s = newSymbol(tkName->text, SK_PARAM);
        s->type = t;
        s->owner = owner;
        s->paramIdx = symbolsLen(owner->fn.params);

        addSymbolToDomain(symTable, s);
        addSymbolToList(&owner->fn.params, dupSymbol(s));

        return true;
    }

    iTk = start;
    return false;
}

// fnDef: ( typeBase | VOID ) ID LPAR ( fnParam ( COMMA fnParam )* )? RPAR stmCompound
static bool fnDef(void)
{
    Token *start = iTk;
    Type t;

    if (typeBase(&t))
    {
    }
    else if (consume(VOID))
    {
        t = (Type){TB_VOID, NULL, -1};
    }
    else
    {
        iTk = start;
        return false;
    }

    if (!consume(ID))
    {
        iTk = start;
        return false;
    }

    Token *tkName = consumedTk;

    if (!consume(LPAR))
    {
        iTk = start;
        return false;
    }

    Symbol *fn = findSymbolInDomain(symTable, tkName->text);
    if (fn)
    {
        tkerr("symbol redefinition: %s", tkName->text);
    }

    fn = addSymbolToDomain(symTable, newSymbol(tkName->text, SK_FN));
    fn->type = t;
    fn->owner = NULL;
    owner = fn;

    pushDomain();

    if (!consume(RPAR))
    {
        if (fnParam())
        {
            while (consume(COMMA))
            {
                if (!fnParam())
                {
                    tkerr("lipseste parametru dupa ,");
                }
            }
        }
        else
        {
            tkerr("lipseste parametru sau ) in antetul functiei");
        }

        if (!consume(RPAR))
        {
            tkerr("lipseste ) dupa parametrii functiei");
        }
    }

    // GENERARE COD:
    // inceputul functiei
    addInstr(&fn->fn.instr, OP_ENTER);

    if (stmCompound(false))
    {
        // completam OP_ENTER cu numarul de variabile locale
        fn->fn.instr->arg.i = symbolsLen(fn->fn.locals);

        // daca functia e void, punem return void automat la final
        if (fn->type.tb == TB_VOID)
        {
            addInstrWithInt(&fn->fn.instr, OP_RET_VOID, symbolsLen(fn->fn.params));
        }

        dropDomain();
        owner = NULL;
        return true;
    }

    tkerr("lipseste corpul functiei");
    return false;
}
// exprPrimary:  ID ( LPAR ( expr ( COMMA expr )* )? RPAR )? | INT | DOUBLE | CHAR | STRING | LPAR expr RPAR
static bool exprPrimary(Ret *r)
{
    Token *start = iTk;

    if (consume(ID))
    {
        Token *tkName = consumedTk;

        Symbol *s = findSymbol(tkName->text);
        if (!s)
        {
            tkerr("undefined id: %s", tkName->text);
        }

        // Cazul 1: apel de functie: ID(...)
        if (consume(LPAR))
        {
            if (s->kind != SK_FN)
            {
                tkerr("only a function can be called");
            }

            Ret rArg;
            Symbol *param = s->fn.params;

            if (expr(&rArg))
            {
                if (!param)
                {
                    tkerr("too many arguments in function call");
                }

                if (!convTo(&rArg.type, &param->type))
                {
                    tkerr("in call, cannot convert the argument type to the parameter type");
                }

                // GENERARE COD:
                // daca argumentul este lval, il transformam in valoare
                addRVal(&owner->fn.instr, rArg.lval, &rArg.type);

                // daca tipul argumentului difera de tipul parametrului,
                // inseram conversie, de exemplu double -> int
                insertConvIfNeeded(
                    lastInstr(owner->fn.instr),
                    &rArg.type,
                    &param->type
                );

                param = param->next;

                while (consume(COMMA))
                {
                    if (!expr(&rArg))
                    {
                        tkerr("lipseste expresie dupa ,");
                    }

                    if (!param)
                    {
                        tkerr("too many arguments in function call");
                    }

                    if (!convTo(&rArg.type, &param->type))
                    {
                        tkerr("in call, cannot convert the argument type to the parameter type");
                    }

                    // GENERARE COD pentru fiecare argument dupa virgula
                    addRVal(&owner->fn.instr, rArg.lval, &rArg.type);

                    insertConvIfNeeded(
                        lastInstr(owner->fn.instr),
                        &rArg.type,
                        &param->type
                    );

                    param = param->next;
                }
            }

            if (consume(RPAR))
            {
                if (param)
                {
                    tkerr("too few arguments in function call");
                }

                // GENERARE COD:
                // daca este functie externa, gen put_i, folosim CALL_EXT
                // daca este functie definita in AtomC, folosim CALL
                if (s->fn.extFnPtr)
                {
                    addInstr(&owner->fn.instr, OP_CALL_EXT)->arg.extFnPtr = s->fn.extFnPtr;
                }
                else
                {
                    addInstr(&owner->fn.instr, OP_CALL)->arg.instr = s->fn.instr;
                }

                *r = (Ret){s->type, false, true};
                return true;
            }

            tkerr("lipseste ) dupa apelul functiei");
        }

        // Cazul 2: ID simplu, adica variabila sau parametru
        if (s->kind == SK_FN)
        {
            tkerr("a function can only be called");
        }

        // GENERARE COD pentru variabile
        if (s->kind == SK_VAR)
        {
            if (s->owner == NULL)
            {
                // variabila globala:
                // punem pe stiva adresa ei absoluta
                addInstr(&owner->fn.instr, OP_ADDR)->arg.p = s->varMem;
            }
            else
            {
                // variabila locala:
                // punem pe stiva adresa ei relativa la FP
                switch (s->type.tb)
                {
                    case TB_INT:
                    case TB_CHAR:
                        addInstrWithInt(&owner->fn.instr, OP_FPADDR_I, s->varIdx + 1);
                        break;

                    case TB_DOUBLE:
                        addInstrWithInt(&owner->fn.instr, OP_FPADDR_F, s->varIdx + 1);
                        break;

                    default:
                        break;
                }
            }
        }

        // GENERARE COD pentru parametri
        if (s->kind == SK_PARAM)
        {
            int idx = s->paramIdx - symbolsLen(s->owner->fn.params) - 1;

            switch (s->type.tb)
            {
                case TB_INT:
                case TB_CHAR:
                    addInstrWithInt(&owner->fn.instr, OP_FPADDR_I, idx);
                    break;

                case TB_DOUBLE:
                    addInstrWithInt(&owner->fn.instr, OP_FPADDR_F, idx);
                    break;

                default:
                    break;
            }
        }

        // ramane lval=true, fiindca ID-ul simplu inseamna adresa
        *r = (Ret){s->type, true, s->type.n >= 0};
        return true;
    }

    // Cazul 3: constanta int
    if (consume(INT))
    {
        Token *ct = consumedTk;

        // GENERARE COD:
        // punem constanta int pe stiva
        addInstrWithInt(&owner->fn.instr, OP_PUSH_I, ct->i);

        *r = (Ret){{TB_INT, NULL, -1}, false, true};
        return true;
    }

    // Cazul 4: constanta double
    if (consume(DOUBLE))
    {
        Token *ct = consumedTk;

        // GENERARE COD:
        // punem constanta double pe stiva
        addInstrWithDouble(&owner->fn.instr, OP_PUSH_F, ct->d);

        *r = (Ret){{TB_DOUBLE, NULL, -1}, false, true};
        return true;
    }

    // Cazul 5: constanta char
    if (consume(CHAR))
    {
        Token *ct = consumedTk;

        // char-ul il punem tot ca int pe stiva
        addInstrWithInt(&owner->fn.instr, OP_PUSH_I, ct->c);

        *r = (Ret){{TB_CHAR, NULL, -1}, false, true};
        return true;
    }

    // Cazul 6: string
    if (consume(STRING))
    {
        // Pentru testgc.c nu avem nevoie sa generam cod pentru string.
        // Pastram doar analiza de tipuri.
        *r = (Ret){{TB_CHAR, NULL, 0}, false, true};
        return true;
    }

    // Cazul 7: expresie intre paranteze
    if (consume(LPAR))
    {
        if (expr(r))
        {
            if (consume(RPAR))
            {
                return true;
            }

            tkerr("lipseste ) dupa expresie");
        }

        // Important:
        // daca dupa '(' nu merge expr(), nu dam eroare,
        // pentru ca poate fi cast si trebuie sa lasam parserul sa revina
        iTk = start;
        return false;
    }

    iTk = start;
    return false;
}

// exprPostfixPrim: LBRACKET expr RBRACKET exprPostfixPrim | DOT ID exprPostfixPrim | epsilon
// recursivitate stanga deci am rescris exprisia originala ca sa nu intru in bucla infinita
static bool exprPostfixPrim(Ret *r)
{
    if (consume(LBRACKET))
    {
        Ret idx;

        if (!expr(&idx))
        {
            tkerr("lipseste expresie intre []");
        }

        if (!consume(RBRACKET))
        {
            tkerr("lipseste ] dupa index");
        }

        if (r->type.n < 0)
        {
            tkerr("only an array can be indexed");
        }

        Type tInt = {TB_INT, NULL, -1};

        if (!convTo(&idx.type, &tInt))
        {
            tkerr("the index is not convertible to int");
        }

        r->type.n = -1;
        r->lval = true;
        r->ct = false;

        if (exprPostfixPrim(r))
        {
            return true;
        }
    }

    if (consume(DOT))
    {
        if (!consume(ID))
        {
            tkerr("lipseste numele campului dupa .");
        }

        Token *tkName = consumedTk;

        if (r->type.tb != TB_STRUCT)
        {
            tkerr("a field can only be selected from a struct");
        }

        Symbol *s = findSymbolInList(r->type.s->structMembers, tkName->text);

        if (!s)
        {
            tkerr("the structure %s does not have a field %s",
                  r->type.s->name,
                  tkName->text);
        }

        *r = (Ret){s->type, true, s->type.n >= 0};

        if (exprPostfixPrim(r))
        {
            return true;
        }
    }

    return true;
}

// exprPostfix: exprPrimary exprPostfixPrim
static bool exprPostfix(Ret *r)
{
    Token *start = iTk;

    if (exprPrimary(r))
    {
        if (exprPostfixPrim(r))
        {
            return true;
        }
    }

    iTk = start;
    return false;
}

// exprUnary: ( SUB | NOT ) exprUnary | exprPostfix
static bool exprUnary(Ret *r)
{
    Token *start = iTk;

    if (consume(SUB))
    {
        if (exprUnary(r))
        {
            if (!canBeScalar(r))
            {
                tkerr("unary - must have a scalar operand");
            }

            r->lval = false;
            r->ct = true;

            return true;
        }
        else
        {
            tkerr("lipseste expresia dupa operatorul unar -");
        }
    }

    iTk = start;

    if (consume(NOT))
    {
        if (exprUnary(r))
        {
            if (!canBeScalar(r))
            {
                tkerr("unary ! must have a scalar operand");
            }

            r->type = (Type){TB_INT, NULL, -1};
            r->lval = false;
            r->ct = true;

            return true;
        }
        else
        {
            tkerr("lipseste expresia dupa operatorul unar !");
        }
    }

    iTk = start;

    if (exprPostfix(r))
    {
        return true;
    }

    iTk = start;
    return false;
}
// exprCast: LPAR typeBase arrayDecl? RPAR exprCast | exprUnary
static bool exprCast(Ret *r)
{
    Token *start = iTk;

    if (consume(LPAR))
    {
        Type t;
        Ret op;

        if (typeBase(&t))
        {
            arrayDecl(&t);

            if (!consume(RPAR))
            {
                tkerr("lipseste ) in expresia de cast");
            }

            if (exprCast(&op))
            {
                if (t.tb == TB_STRUCT)
                {
                    tkerr("cannot convert to a struct type");
                }

                if (op.type.tb == TB_STRUCT)
                {
                    tkerr("cannot convert a struct");
                }

                if (op.type.n >= 0 && t.n < 0)
                {
                    tkerr("an array can be converted only to another array");
                }

                if (op.type.n < 0 && t.n >= 0)
                {
                    tkerr("a scalar can be converted only to another scalar");
                }

                *r = (Ret){t, false, true};
                return true;
            }

            tkerr("lipseste expresia dupa cast");
        }
    }

    iTk = start;

    if (exprUnary(r))
    {
        return true;
    }

    iTk = start;
    return false;
}

// exprMulPrim: ( MUL | DIV ) exprCast exprMulPrim | epsilon
static bool exprMulPrim(Ret *r)
{
    if (consume(MUL))
    {
        Ret right;

        // Retinem ultima instructiune generata pentru operandul stang.
        // Avem nevoie de ea daca trebuie inserata o conversie pentru stanga.
        Instr *lastLeft = lastInstr(owner->fn.instr);

        // Operandul stang poate fi lval, adica adresa.
        // Pentru inmultire avem nevoie de valoarea efectiva.
        addRVal(&owner->fn.instr, r->lval, &r->type);

        if (!exprCast(&right))
        {
            tkerr("lipseste expresie dupa *");
        }

        Type tDst;

        if (!arithTypeTo(&r->type, &right.type, &tDst))
        {
            tkerr("invalid operand type for *");
        }

        // Operandul drept poate fi si el lval, deci il transformam in valoare.
        addRVal(&owner->fn.instr, right.lval, &right.type);

        // Daca stanga/dreapta au tipuri diferite, inseram conversiile necesare.
        // Exemplu: int * double => converteste int la double.
        insertConvIfNeeded(lastLeft, &r->type, &tDst);
        insertConvIfNeeded(lastInstr(owner->fn.instr), &right.type, &tDst);

        // Generam instructiunea efectiva de inmultire.
        switch (tDst.tb)
        {
            case TB_INT:
            case TB_CHAR:
                addInstr(&owner->fn.instr, OP_MUL_I);
                break;

            case TB_DOUBLE:
                addInstr(&owner->fn.instr, OP_MUL_F);
                break;

            default:
                tkerr("invalid type for *");
        }

        *r = (Ret){tDst, false, true};

        if (exprMulPrim(r))
        {
            return true;
        }
    }

    if (consume(DIV))
    {
        Ret right;

        // Retinem ultima instructiune generata pentru operandul stang.
        Instr *lastLeft = lastInstr(owner->fn.instr);

        // Operandul stang trebuie sa fie valoare, nu adresa.
        addRVal(&owner->fn.instr, r->lval, &r->type);

        if (!exprCast(&right))
        {
            tkerr("lipseste expresie dupa /");
        }

        Type tDst;

        if (!arithTypeTo(&r->type, &right.type, &tDst))
        {
            tkerr("invalid operand type for /");
        }

        // Operandul drept trebuie sa fie valoare, nu adresa.
        addRVal(&owner->fn.instr, right.lval, &right.type);

        // Conversii daca e nevoie.
        insertConvIfNeeded(lastLeft, &r->type, &tDst);
        insertConvIfNeeded(lastInstr(owner->fn.instr), &right.type, &tDst);

        // Generam instructiunea efectiva de impartire.
        switch (tDst.tb)
        {
            case TB_INT:
            case TB_CHAR:
                addInstr(&owner->fn.instr, OP_DIV_I);
                break;

            case TB_DOUBLE:
                addInstr(&owner->fn.instr, OP_DIV_F);
                break;

            default:
                tkerr("invalid type for /");
        }

        *r = (Ret){tDst, false, true};

        if (exprMulPrim(r))
        {
            return true;
        }
    }

    return true;
}

// exprMul: exprUnary ( ( MUL | DIV ) exprUnary )*
static bool exprMul(Ret *r)
{
    if (exprCast(r))
    {
        if (exprMulPrim(r))
        {
            return true;
        }
    }

    return false;
}

// exprAddPrim: ( ADD | SUB ) exprMul exprAddPrim | epsilon
static bool exprAddPrim(Ret *r)
{
    if (consume(ADD))
    {
        Ret right;

        // Retinem ultima instructiune generata pentru operandul stang.
        // Daca trebuie conversie pe stanga, o inseram dupa aceasta instructiune.
        Instr *lastLeft = lastInstr(owner->fn.instr);

        // Operandul stang poate fi lval, deci adresa.
        // Pentru adunare avem nevoie de valoare.
        addRVal(&owner->fn.instr, r->lval, &r->type);

        if (!exprMul(&right))
        {
            tkerr("lipseste expresie dupa +");
        }

        Type tDst;

        if (!arithTypeTo(&r->type, &right.type, &tDst))
        {
            tkerr("invalid operand type for +");
        }

        // Operandul drept poate fi si el lval.
        // Il transformam in valoare daca este cazul.
        addRVal(&owner->fn.instr, right.lval, &right.type);

        // Inseram conversii daca tipurile difera.
        // Exemplu: int + double => int-ul devine double.
        insertConvIfNeeded(lastLeft, &r->type, &tDst);
        insertConvIfNeeded(lastInstr(owner->fn.instr), &right.type, &tDst);

        // Generam instructiunea efectiva de adunare.
        switch (tDst.tb)
        {
            case TB_INT:
            case TB_CHAR:
                addInstr(&owner->fn.instr, OP_ADD_I);
                break;

            case TB_DOUBLE:
                addInstr(&owner->fn.instr, OP_ADD_F);
                break;

            default:
                tkerr("invalid type for +");
        }

        *r = (Ret){tDst, false, true};

        if (exprAddPrim(r))
        {
            return true;
        }
    }

    if (consume(SUB))
    {
        Ret right;

        // Retinem ultima instructiune generata pentru operandul stang.
        Instr *lastLeft = lastInstr(owner->fn.instr);

        // Operandul stang trebuie sa fie valoare, nu adresa.
        addRVal(&owner->fn.instr, r->lval, &r->type);

        if (!exprMul(&right))
        {
            tkerr("lipseste expresie dupa -");
        }

        Type tDst;

        if (!arithTypeTo(&r->type, &right.type, &tDst))
        {
            tkerr("invalid operand type for -");
        }

        // Operandul drept trebuie sa fie valoare, nu adresa.
        addRVal(&owner->fn.instr, right.lval, &right.type);

        // Conversii daca e nevoie.
        insertConvIfNeeded(lastLeft, &r->type, &tDst);
        insertConvIfNeeded(lastInstr(owner->fn.instr), &right.type, &tDst);

        // Generam instructiunea efectiva de scadere.
        switch (tDst.tb)
        {
            case TB_INT:
            case TB_CHAR:
                addInstr(&owner->fn.instr, OP_SUB_I);
                break;

            case TB_DOUBLE:
                addInstr(&owner->fn.instr, OP_SUB_F);
                break;

            default:
                tkerr("invalid type for -");
        }

        *r = (Ret){tDst, false, true};

        if (exprAddPrim(r))
        {
            return true;
        }
    }

    return true;
}

// exprAdd: exprMul ( ( ADD | SUB ) exprMul )*
static bool exprAdd(Ret *r)
{
    Token *start = iTk;

    if (exprMul(r))
    {
        if (exprAddPrim(r))
        {
            return true;
        }
    }

    iTk = start;
    return false;
}
// exprRelPrim: ( LESS | LESSEQ | GREATER | GREATEREQ ) exprAdd exprRelPrim | epsilon
static bool exprRelPrim(Ret *r)
{
    Token *op = NULL;

    if (consume(LESS))
    {
        op = consumedTk;
    }
    else if (consume(LESSEQ))
    {
        op = consumedTk;
    }
    else if (consume(GREATER))
    {
        op = consumedTk;
    }
    else if (consume(GREATEREQ))
    {
        op = consumedTk;
    }
    else
    {
        return true;
    }

    Ret right;

    // Retinem ultima instructiune generata pentru operandul stang.
    // Daca trebuie conversie pe stanga, inseram dupa aceasta instructiune.
    Instr *lastLeft = lastInstr(owner->fn.instr);

    // Operandul stang poate fi lval, deci adresa.
    // Pentru comparatie avem nevoie de valoare.
    addRVal(&owner->fn.instr, r->lval, &r->type);

    if (!exprAdd(&right))
    {
        tkerr("lipseste expresie dupa operator relational");
    }

    Type tDst;

    if (!arithTypeTo(&r->type, &right.type, &tDst))
    {
        tkerr("invalid operand type for relational operator");
    }

    // Operandul drept poate fi si el lval, deci il transformam in valoare.
    addRVal(&owner->fn.instr, right.lval, &right.type);

    // Conversii daca avem, de exemplu: int < double.
    insertConvIfNeeded(lastLeft, &r->type, &tDst);
    insertConvIfNeeded(lastInstr(owner->fn.instr), &right.type, &tDst);

    // Generam instructiunea de comparatie.
    switch (op->code)
    {
        case LESS:
            switch (tDst.tb)
            {
                case TB_INT:
                case TB_CHAR:
                    addInstr(&owner->fn.instr, OP_LESS_I);
                    break;

                case TB_DOUBLE:
                    addInstr(&owner->fn.instr, OP_LESS_F);
                    break;

                default:
                    tkerr("invalid type for <");
            }
            break;

        /*
            Pentru testgc.c ne trebuie sigur LESS.
            Daca vm.c/vm.h de la profesor are si instructiuni pentru <=, >, >=,
            poti completa aici.

            Daca NU exista OP_LESSEQ_I, OP_GREATER_I etc.,
            lasa doar LESS implementat si pentru restul da eroare.
        */

        case LESSEQ:
            tkerr("operator <= not implemented in code generation yet");
            break;

        case GREATER:
            tkerr("operator > not implemented in code generation yet");
            break;

        case GREATEREQ:
            tkerr("operator >= not implemented in code generation yet");
            break;

        default:
            tkerr("invalid relational operator");
    }

    // Rezultatul unei comparatii este int: 0 sau 1.
    *r = (Ret){{TB_INT, NULL, -1}, false, true};

    if (exprRelPrim(r))
    {
        return true;
    }

    return true;
}
// exprRel: exprAdd exprRelPrim
static bool exprRel(Ret *r)
{
    Token *start = iTk;

    if (exprAdd(r))
    {
        if (exprRelPrim(r))
        {
            return true;
        }
    }

    iTk = start;
    return false;
}

// exprEqPrim: ( EQUAL | NOTEQ ) exprRel exprEqPrim | epsilon
static bool exprEqPrim(Ret *r)
{
    if (consume(EQUAL))
    {
        Ret right;

        if (!exprRel(&right))
        {
            tkerr("lipseste expresie dupa ==");
        }

        Type tDst;

        if (!arithTypeTo(&r->type, &right.type, &tDst))
        {
            tkerr("invalid operand type for ==");
        }

        *r = (Ret){{TB_INT, NULL, -1}, false, true};

        if (exprEqPrim(r))
        {
            return true;
        }
    }

    if (consume(NOTEQ))
    {
        Ret right;

        if (!exprRel(&right))
        {
            tkerr("lipseste expresie dupa !=");
        }

        Type tDst;

        if (!arithTypeTo(&r->type, &right.type, &tDst))
        {
            tkerr("invalid operand type for !=");
        }

        *r = (Ret){{TB_INT, NULL, -1}, false, true};

        if (exprEqPrim(r))
        {
            return true;
        }
    }

    return true;
}

// exprEq: exprRel exprEqPrim
static bool exprEq(Ret *r)
{
    Token *start = iTk;

    if (exprRel(r))
    {
        if (exprEqPrim(r))
        {
            return true;
        }
    }

    iTk = start;
    return false;
}

// exprAndPrim: AND exprEq exprAndPrim | epsilon
static bool exprAndPrim(Ret *r)
{
    if (consume(AND))
    {
        Ret right;

        if (!exprEq(&right))
        {
            tkerr("lipseste expresie dupa &&");
        }

        Type tDst;

        if (!arithTypeTo(&r->type, &right.type, &tDst))
        {
            tkerr("invalid operand type for &&");
        }

        *r = (Ret){{TB_INT, NULL, -1}, false, true};

        if (exprAndPrim(r))
        {
            return true;
        }
    }

    return true;
}

// exprAnd: exprEq exprAndPrim
static bool exprAnd(Ret *r)
{
    Token *start = iTk;

    if (exprEq(r))
    {
        if (exprAndPrim(r))
        {
            return true;
        }
    }

    iTk = start;
    return false;
}

// exprOrPrim: OR exprAnd exprOrPrim | epsilon
static bool exprOrPrim(Ret *r)
{
    if (consume(OR))
    {
        Ret right;

        if (!exprAnd(&right))
        {
            tkerr("lipseste expresie dupa ||");
        }

        Type tDst;

        if (!arithTypeTo(&r->type, &right.type, &tDst))
        {
            tkerr("invalid operand type for ||");
        }

        *r = (Ret){{TB_INT, NULL, -1}, false, true};

        if (exprOrPrim(r))
        {
            return true;
        }
    }

    return true;
}

// exprOr: exprAnd exprOrPrim
static bool exprOr(Ret *r)
{
    Token *start = iTk;

    if (exprAnd(r))
    {
        if (exprOrPrim(r))
        {
            return true;
        }
    }

    iTk = start;
    return false;
}

// exprAssign: exprUnary ASSIGN exprAssign | exprOr
// exprAssign: exprUnary ASSIGN exprAssign | exprOr
static bool exprAssign(Ret *r)
{
    Token *start = iTk;
    Instr *startInstr = owner ? lastInstr(owner->fn.instr) : NULL;
    Ret rDst;

    if (exprUnary(&rDst))
    {
        if (consume(ASSIGN))
        {
            if (!exprAssign(r))
            {
                tkerr("lipseste expresie dupa =");
            }

            if (!rDst.lval)
            {
                tkerr("the assign destination must be a left-value");
            }

            if (rDst.ct)
            {
                tkerr("the assign destination cannot be constant");
            }

            if (!canBeScalar(&rDst))
            {
                tkerr("the assign destination must be scalar");
            }

            if (!canBeScalar(r))
            {
                tkerr("the assign source must be scalar");
            }

            if (!convTo(&r->type, &rDst.type))
            {
                tkerr("the assign source cannot be converted to destination");
            }

            // partea dreapta poate fi lval, adica adresa.
            // Pentru STORE avem nevoie de valoare, deci facem LOAD daca trebuie.
            addRVal(&owner->fn.instr, r->lval, &r->type);

            // Daca sursa are alt tip decat destinatia, inseram conversie.
            // Exemplu: int x; x = 4.9; => CONV_F_I
            insertConvIfNeeded(lastInstr(owner->fn.instr), &r->type, &rDst.type);

            // Acum pe stiva avem:
            // 1. adresa destinatiei
            // 2. valoarea sursei
            // STORE scrie valoarea in adresa respectiva.
            switch (rDst.type.tb)
            {
                case TB_INT:
                case TB_CHAR:
                    addInstr(&owner->fn.instr, OP_STORE_I);
                    break;

                case TB_DOUBLE:
                    addInstr(&owner->fn.instr, OP_STORE_F);
                    break;

                default:
                    tkerr("unsupported type for assignment");
            }

            // Rezultatul atribuirii nu mai este lval.
            // Exemplu: dupa x = 3, rezultatul expresiei este valoarea 3.
            *r = (Ret){rDst.type, false, true};

            return true;
        }
    }

    // Daca am incercat exprUnary dar nu a urmat ASSIGN,
    // atunci nu era atribuire. Stergem codul generat de incercarea asta.
    if (owner)
    {
        delInstrAfter(startInstr);
    }

    iTk = start;

    if (exprOr(r))
    {
        return true;
    }

    if (owner)
    {
        delInstrAfter(startInstr);
    }

    iTk = start;
    return false;
}
        

// expr: exprAssign
static bool expr(Ret *r)
{
    return exprAssign(r);
}

// stmCompound: LACC ( varDef | stm )* RACC
static bool stmCompound(bool newDomain)
{
    Token *start = iTk;

    if (consume(LACC))
    {
        if (newDomain)
        {
            pushDomain();
        }

        for (;;)
        {
            if (varDef())
            {
            }
            else if (stm())
            {
            }
            else
            {
                break;
            }
        }

        if (consume(RACC))
        {
            if (newDomain)
            {
                dropDomain();
            }

            return true;
        }

        tkerr("lipseste } la finalul blocului");
    }

    iTk = start;
    return false;
}

// stm: stmCompound
//    | IF LPAR expr RPAR stm ( ELSE stm )?
//    | WHILE LPAR expr RPAR stm
//    | RETURN expr? SEMICOLON
//    | expr? SEMICOLON
static bool stm(void)
{
    Token *start = iTk;
    Instr *startInstr = owner ? lastInstr(owner->fn.instr) : NULL;

    // stmCompound
    if (stmCompound(true))
    {
        return true;
    }

    if (owner) delInstrAfter(startInstr);
    iTk = start;

    // IF LPAR expr RPAR stm ( ELSE stm )?
    if (consume(IF))
    {
        if (!consume(LPAR))
        {
            tkerr("lipseste ( dupa if");
        }

        Ret rCond;

        if (!expr(&rCond))
        {
            tkerr("lipseste conditie in if");
        }

        if (!consume(RPAR))
        {
            tkerr("lipseste ) dupa conditia din if");
        }

        if (!canBeScalar(&rCond))
        {
            tkerr("the if condition must be a scalar value");
        }

        addRVal(&owner->fn.instr, rCond.lval, &rCond.type);

        Type intType = {TB_INT, NULL, -1};
        insertConvIfNeeded(lastInstr(owner->fn.instr), &rCond.type, &intType);

        Instr *ifJF = addInstr(&owner->fn.instr, OP_JF);

        if (!stm())
        {
            tkerr("lipseste instructiune dupa if");
        }

        if (consume(ELSE))
        {
            Instr *ifJMP = addInstr(&owner->fn.instr, OP_JMP);

            ifJF->arg.instr = addInstr(&owner->fn.instr, OP_NOP);

            if (!stm())
            {
                tkerr("lipseste instructiune dupa else");
            }

            ifJMP->arg.instr = addInstr(&owner->fn.instr, OP_NOP);
        }
        else
        {
            ifJF->arg.instr = addInstr(&owner->fn.instr, OP_NOP);
        }

        return true;
    }

    if (owner) delInstrAfter(startInstr);
    iTk = start;

    // WHILE LPAR expr RPAR stm
    if (consume(WHILE))
    {
        Instr *beforeWhileCond = lastInstr(owner->fn.instr);

        if (!consume(LPAR))
        {
            tkerr("lipseste ( dupa while");
        }

        Ret rCond;

        if (!expr(&rCond))
        {
            tkerr("lipseste conditie in while");
        }

        if (!consume(RPAR))
        {
            tkerr("lipseste ) dupa conditia din while");
        }

        if (!canBeScalar(&rCond))
        {
            tkerr("the while condition must be a scalar value");
        }

        addRVal(&owner->fn.instr, rCond.lval, &rCond.type);

        Type intType = {TB_INT, NULL, -1};
        insertConvIfNeeded(lastInstr(owner->fn.instr), &rCond.type, &intType);

        Instr *whileJF = addInstr(&owner->fn.instr, OP_JF);

        if (!stm())
        {
            tkerr("lipseste instructiune dupa while");
        }

        addInstr(&owner->fn.instr, OP_JMP)->arg.instr = beforeWhileCond->next;

        whileJF->arg.instr = addInstr(&owner->fn.instr, OP_NOP);

        return true;
    }

    if (owner) delInstrAfter(startInstr);
    iTk = start;

    // RETURN expr? SEMICOLON
    if (consume(RETURN))
    {
        Ret rExpr;

        // return expr;
        if (expr(&rExpr))
        {
            if (!consume(SEMICOLON))
            {
                tkerr("lipseste ; dupa return");
            }

            if (owner->type.tb == TB_VOID)
            {
                tkerr("a void function cannot return a value");
            }

            if (!convTo(&rExpr.type, &owner->type))
            {
                tkerr("the return expression cannot be converted to the function return type");
            }

            addRVal(&owner->fn.instr, rExpr.lval, &rExpr.type);

            insertConvIfNeeded(lastInstr(owner->fn.instr), &rExpr.type, &owner->type);

            addInstrWithInt(&owner->fn.instr, OP_RET, symbolsLen(owner->fn.params));

            return true;
        }

        // return;
        if (!consume(SEMICOLON))
        {
            tkerr("lipseste ; dupa return");
        }

        if (owner->type.tb != TB_VOID)
        {
            tkerr("a non-void function must return a value");
        }

        addInstrWithInt(&owner->fn.instr, OP_RET_VOID, symbolsLen(owner->fn.params));

        return true;
    }

    if (owner) delInstrAfter(startInstr);
    iTk = start;

    // expr SEMICOLON
    {
        Ret rExpr;

        if (expr(&rExpr))
        {
            if (consume(SEMICOLON))
            {
                if (rExpr.type.tb != TB_VOID)
                {
                    addInstr(&owner->fn.instr, OP_DROP);
                }

                return true;
            }

            tkerr("lipseste ; dupa expresie");
        }
    }

    if (owner) delInstrAfter(startInstr);
    iTk = start;

    // SEMICOLON
    if (consume(SEMICOLON))
    {
        return true;
    }

    iTk = start;
    return false;
}

// unit: ( structDef | fnDef | varDef )* END
static bool unit(void)
{
    for (;;)
    {
        if (structDef())
        {
        }
        else if (fnDef())
        {
        }
        else if (varDef())
        {
        }
        else
            break;
    }

    if (consume(END))
        return true;
    return false;
}

void parse(Token *tokens)
{
    iTk = tokens;
    if (!unit())
        tkerr("eroare de sintaxa");
}