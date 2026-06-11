#include <stdio.h>
#include <stdlib.h>

#include "utils.h"
#include "ad.h"
#include "vm.h"

Instr *addInstr(Instr **list,Opcode op){
	Instr *i=(Instr*)safeAlloc(sizeof(Instr));
	i->op=op;
	i->next=NULL;
	if(*list){
		Instr *p=*list;
		while(p->next)p=p->next;
		p->next=i;
		}else{
		*list=i;
		}
	return i;
	}

Instr *addInstrWithInt(Instr **list,Opcode op,int argVal){
	Instr *i=addInstr(list,op);
	i->arg.i=argVal;
	return i;
	}

Instr *addInstrWithDouble(Instr **list,Opcode op,double argVal){
	Instr *i=addInstr(list,op);
	i->arg.f=argVal;
	return i;
	}
    //ADAUGAT
//- Este folosită în gc.c pentru conversii, de exemplu să insereze OP_CONV_F_I sau OP_CONV_I_F.
Instr *insertInstr(Instr *before, Opcode op)
{
    Instr *i = (Instr*)safeAlloc(sizeof(Instr));
    i->op = op;
    i->next = before->next;
    before->next = i;
    return i;
}
//ADAUGAT
//- Este folosită la backtracking în parser, când o regulă sintactică eșuează și trebuie șters codul generat greșit.
void delInstrAfter(Instr *instr)
{
    if (!instr)
    {
        return;
    }

    while (instr->next)
    {
        Instr *p = instr->next;
        instr->next = p->next;
        free(p);
    }
}
//ADAUGAT
//- Este folosită în parser ca să știm unde să inserăm conversii sau de unde să ștergem cod generat greșit.
Instr *lastInstr(Instr *list)
{
    if (!list)
    {
        return NULL;
    }

    Instr *p = list;

    while (p->next)
    {
        p = p->next;
    }

    return p;
}
	
Val stack[10000];		// the stack
Val *SP=stack-1;		// Stack pointer - the stack's top - points to the value from the top of the stack
Val *FP=NULL;		// the initial value doesn't matter

void pushv(Val v){
	if(SP+1==stack+10000)err("trying to push into a full stack");
	*++SP=v;
	}

Val popv(){
	if(SP==stack-1)err("trying to pop from empty stack");
	return *SP--;
	}

void pushi(int i){
	if(SP+1==stack+10000)err("trying to push into a full stack");
	(++SP)->i=i;
	}
//ADAUGAT 
void pushf(double f){
    if(SP+1==stack+10000)err("trying to push into a full stack");
    (++SP)->f=f;
}

double popf(){
    if(SP==stack-1)err("trying to pop from empty stack");
    return SP--->f;
}
int popi(){
	if(SP==stack-1)err("trying to pop from empty stack");
	return SP--->i;
	}

void pushp(void *p){
	if(SP+1==stack+10000)err("trying to push into a full stack");
	(++SP)->p=p;
	}

void *popp(){
	if(SP==stack-1)err("trying to pop from empty stack");
	return SP--->p;
	}

void put_i(){
	printf("=> %d",popi());
	}
//ADAUGAT
void put_d(){
    printf("=> %g",popf());
}
void vmInit(){
	Symbol *fn=addExtFn("put_i",put_i,(Type){TB_VOID,NULL,-1});
	addFnParam(fn,"i",(Type){TB_INT,NULL,-1});

	fn=addExtFn("put_d",put_d,(Type){TB_VOID,NULL,-1});
    addFnParam(fn,"d",(Type){TB_DOUBLE,NULL,-1});
	}

void run(Instr *IP){
	Val v;
	int iArg,iTop,iBefore;
	void(*extFnPtr)();
	for(;;){
		// shows the index of the current instruction and the number of values from stack
		printf("%p/%d\t",IP,(int)(SP-stack+1));
		switch(IP->op){
			case OP_HALT:
				printf("HALT");
				return;
			case OP_PUSH_I:
				printf("PUSH.i\t%d",IP->arg.i);
				pushi(IP->arg.i);
				IP=IP->next;
				break;
			case OP_PUSH_F:
				printf("PUSH.f\t%f",IP->arg.f);
				pushf(IP->arg.f);
				IP=IP->next;
				break;
			case OP_CALL:
				pushp(IP->next);
				printf("CALL\t%p",IP->arg.instr);
				IP=IP->arg.instr;
				break;
			case OP_CALL_EXT:
				extFnPtr=IP->arg.extFnPtr;
				printf("CALL_EXT\t%p\n",extFnPtr);
				extFnPtr();
				IP=IP->next;
				break;
			case OP_ENTER:
				pushp(FP);
				FP=SP;
				SP+=IP->arg.i;
				printf("ENTER\t%d",IP->arg.i);
				IP=IP->next;
				break;
			case OP_RET_VOID:
				iArg=IP->arg.i;
				printf("RET_VOID\t%d",iArg);
				IP=FP[-1].p;
				SP=FP-iArg-2;
				FP=FP[0].p;
				break;
			case OP_JMP:
				printf("JMP\t%p",IP->arg.instr);
				IP=IP->arg.instr;
				break;
			case OP_JF:
				iTop=popi();
				printf("JF\t%p\t// %d",IP->arg.instr,iTop);
				IP=iTop ? IP->next : IP->arg.instr;
				break;
			case OP_FPLOAD:
				v=FP[IP->arg.i];
				pushv(v);
				printf("FPLOAD\t%d\t// i:%d, f:%g",IP->arg.i,v.i,v.f);
				IP=IP->next;
				break;
			case OP_FPSTORE:
				v=popv();
				FP[IP->arg.i]=v;
				printf("FPSTORE\t%d\t// i:%d, f:%g",IP->arg.i,v.i,v.f);
				IP=IP->next;
				break;
			case OP_ADD_I:
				iTop=popi();
				iBefore=popi();
				pushi(iBefore+iTop);
				printf("ADD.i\t// %d+%d -> %d",iBefore,iTop,iBefore+iTop);
				IP=IP->next;
				break;
			case OP_ADD_F:
				{double fTop = popf();
				double fBefore = popf();
				pushf(fBefore + fTop);
				printf("ADD.f\t// %g+%g -> %g", fBefore, fTop, fBefore + fTop);
				IP = IP->next;					
				break;}
			case OP_LESS_I:
				iTop=popi();
				iBefore=popi();
				pushi(iBefore<iTop);
				printf("LESS.i\t// %d<%d -> %d",iBefore,iTop,iBefore<iTop);
				IP=IP->next;
				break;
			case OP_LESS_F:
			{
				double fTop = popf();
    			double fBefore = popf();
   				pushi(fBefore < fTop);
    			printf("LESS.f\t// %g<%g -> %d", fBefore, fTop, fBefore < fTop);
    			IP = IP->next;
    			break;
			}
			//pentru generarea de cod
			case OP_CONV_I_F:
            {
                int i = popi();
                double f = (double)i;
                pushf(f);
                printf("CONV.i.f\t// %d -> %g", i, f);
                IP = IP->next;
                break;
            }	
			case OP_CONV_F_I:
            {
                double f = popf();
                int i = (int)f;
                pushi(i);
                printf("CONV.f.i\t// %g -> %d", f, i);
                IP = IP->next;
                break;
            }
            case OP_LOAD_I:
            {
                int *addr = (int*)popp();
                int val = *addr;
                pushi(val);
                printf("LOAD.i\t// %d", val);
                IP = IP->next;
                break;
            }
            case OP_LOAD_F:
            {
                double *addr = (double*)popp();
                double val = *addr;
                pushf(val);
                printf("LOAD.f\t// %g", val);
                IP = IP->next;
                break;
            }
            case OP_STORE_I:
            {
                int val = popi();
                int *addr = (int*)popp();
                *addr = val;
                pushi(val);
                printf("STORE.i\t// %d", val);
                IP = IP->next;
                break;
            }
            case OP_STORE_F:
            {
                double val = popf();
                double *addr = (double*)popp();
                *addr = val;
                pushf(val);
                printf("STORE.f\t// %g", val);
                IP = IP->next;
                break;
            }
            case OP_ADDR:
            {
                pushp(IP->arg.p);
                printf("ADDR\t%p", IP->arg.p);
                IP = IP->next;
                break;
            }
            case OP_FPADDR_I:
            {
                pushp(&FP[IP->arg.i].i);
                printf("FPADDR.i\t%d", IP->arg.i);
                IP = IP->next;
                break;
            }
            case OP_FPADDR_F:
            {
                pushp(&FP[IP->arg.i].f);
                printf("FPADDR.f\t%d", IP->arg.i);
                IP = IP->next;
                break;
            }
            case OP_SUB_I:
            {
                int iTop = popi();
                int iBefore = popi();
                pushi(iBefore - iTop);
                printf("SUB.i\t// %d-%d -> %d", iBefore, iTop, iBefore - iTop);
                IP = IP->next;
                break;
            }
            case OP_SUB_F:
            {
                double fTop = popf();
                double fBefore = popf();
                pushf(fBefore - fTop);
                printf("SUB.f\t// %g-%g -> %g", fBefore, fTop, fBefore - fTop);
                IP = IP->next;
                break;
            }
            case OP_MUL_I:
            {
                int iTop = popi();
                int iBefore = popi();
                pushi(iBefore * iTop);
                printf("MUL.i\t// %d*%d -> %d", iBefore, iTop, iBefore * iTop);
                IP = IP->next;
                break;
            }
            case OP_MUL_F:
            {
                double fTop = popf();
                double fBefore = popf();
                pushf(fBefore * fTop);
                printf("MUL.f\t// %g*%g -> %g", fBefore, fTop, fBefore * fTop);
                IP = IP->next;
                break;
            }
            case OP_DIV_I:
            {
                int iTop = popi();
                int iBefore = popi();
                pushi(iBefore / iTop);
                printf("DIV.i\t// %d/%d -> %d", iBefore, iTop, iBefore / iTop);
                IP = IP->next;
                break;
            }
            case OP_DIV_F:
            {
                double fTop = popf();
                double fBefore = popf();
                pushf(fBefore / fTop);
                printf("DIV.f\t// %g/%g -> %g", fBefore, fTop, fBefore / fTop);
                IP = IP->next;
                break;
            }
            case OP_DROP:
            {
                Val v = popv();
                printf("DROP\t// i:%d f:%g p:%p", v.i, v.f, v.p);
                IP = IP->next;
                break;
            }
            case OP_NOP:
            {
                printf("NOP");
                IP = IP->next;
                break;
            }
			case OP_RET:
            {
                Val ret = popv();
                iArg = IP->arg.i;
                printf("RET\t%d\t// i:%d f:%g p:%p", iArg, ret.i, ret.f, ret.p);
                IP = FP[-1].p;
                SP = FP - iArg - 2;
                FP = FP[0].p;
                pushv(ret);
                break;
            }
		default:err("run: instructiune neimplementata: %d",IP->op);
			}
		putchar('\n');
		}
	}

/* The program implements the following AtomC source code:
f(2);
void f(int n){		// stack frame: n[-2] ret[-1] oldFP[0] i[1]
	int i=0;
	while(i<n){
		put_i(i);
		i=i+1;
		}
	}
*/
Instr *genTestProgram(){
	Instr *code=NULL;
	addInstrWithInt(&code,OP_PUSH_I,2);
	Instr *callPos=addInstr(&code,OP_CALL);
	addInstr(&code,OP_HALT);
	callPos->arg.instr=addInstrWithInt(&code,OP_ENTER,1);
	// int i=0;
	addInstrWithInt(&code,OP_PUSH_I,0);
	addInstrWithInt(&code,OP_FPSTORE,1);
	// while(i<n){
	Instr *whilePos=addInstrWithInt(&code,OP_FPLOAD,1);
	addInstrWithInt(&code,OP_FPLOAD,-2);
	addInstr(&code,OP_LESS_I);
	Instr *jfAfter=addInstr(&code,OP_JF);
	// put_i(i);
	addInstrWithInt(&code,OP_FPLOAD,1);
	Symbol *s=findSymbol("put_i");
	if(!s)err("undefined: put_i");
	addInstr(&code,OP_CALL_EXT)->arg.extFnPtr=s->fn.extFnPtr;
	// i=i+1;
	addInstrWithInt(&code,OP_FPLOAD,1);
	addInstrWithInt(&code,OP_PUSH_I,1);
	addInstr(&code,OP_ADD_I);
	addInstrWithInt(&code,OP_FPSTORE,1);
	// } ( the next iteration)
	addInstr(&code,OP_JMP)->arg.instr=whilePos;
	// returns from function
	jfAfter->arg.instr=addInstrWithInt(&code,OP_RET_VOID,1);
	return code;
	}


/*f(2.0);

void f(double n){
    double i = 0.0;
    while(i < n){
        put_d(i);
        i = i + 0.5;
    }
}*/
Instr *genTestProgramDouble()
{
	Instr *code = NULL;

    // f(2.0);
    addInstrWithDouble(&code, OP_PUSH_F, 2.0);
    Instr *callPos = addInstr(&code, OP_CALL);
    addInstr(&code, OP_HALT);

    // void f(double n){
    callPos->arg.instr = addInstrWithInt(&code, OP_ENTER, 1);

    // double i = 0.0;
    addInstrWithDouble(&code, OP_PUSH_F, 0.0);
    addInstrWithInt(&code, OP_FPSTORE, 1);

    // while(i < n){
    Instr *whilePos = addInstrWithInt(&code, OP_FPLOAD, 1);
    addInstrWithInt(&code, OP_FPLOAD, -2);
    addInstr(&code, OP_LESS_F);

    Instr *jfAfter = addInstr(&code, OP_JF);

    // put_d(i);
    addInstrWithInt(&code, OP_FPLOAD, 1);

    Symbol *s = findSymbol("put_d");
    if(!s)err("undefined: put_d");

    addInstr(&code, OP_CALL_EXT)->arg.extFnPtr = s->fn.extFnPtr;

    // i = i + 0.5;
    addInstrWithInt(&code, OP_FPLOAD, 1);
    addInstrWithDouble(&code, OP_PUSH_F, 0.5);
    addInstr(&code, OP_ADD_F);
    addInstrWithInt(&code, OP_FPSTORE, 1);

    // } next iteration
    addInstr(&code, OP_JMP)->arg.instr = whilePos;

    // return from function
    jfAfter->arg.instr = addInstrWithInt(&code, OP_RET_VOID, 1);

    return code;
}