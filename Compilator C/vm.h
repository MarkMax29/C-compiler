#pragma once

// stack based virtual machine

// the instructions of the virtual machine
// FORMAT: OP_<name>.<data_type>    // [argument] effect
//		OP_ - common prefix (operation code)
//		<name> - instruction name
//		<data_type> - if present, the data type on which the instruction acts
//			.i - int
//			.f - double
//			.c - char
//			.p - pointer
//		[argument] - if present, the instruction argument
//		effect - the effect of the instruction
typedef enum{
    OP_HALT
    ,OP_PUSH_I
    ,OP_CALL
    ,OP_CALL_EXT
    ,OP_ENTER
    ,OP_RET
    ,OP_RET_VOID
    ,OP_JMP
    ,OP_JF
    ,OP_JT

    // instructiuni vechi VM - le pastram
    ,OP_FPLOAD
    ,OP_FPSTORE

    // operatii vechi VM
    ,OP_ADD_I
    ,OP_LESS_I
    ,OP_PUSH_F
    ,OP_ADD_F
    ,OP_LESS_F

    // instructiuni noi pentru generarea de cod
    ,OP_CONV_F_I
    ,OP_CONV_I_F
    ,OP_LOAD_I
    ,OP_LOAD_F
    ,OP_STORE_I
    ,OP_STORE_F
    ,OP_ADDR
    ,OP_FPADDR_I
    ,OP_FPADDR_F
    ,OP_SUB_I
    ,OP_SUB_F
    ,OP_MUL_I
    ,OP_MUL_F
    ,OP_DIV_I
    ,OP_DIV_F
    ,OP_DROP
    ,OP_NOP
}Opcode;
typedef struct Instr Instr;

// an universal value - used both as a stack cell and as an instruction argument
typedef union{
	int i;			// int and index values
	double f;		// float values
	void *p;		// pointers
	void(*extFnPtr)();		// pointer to an extern (host) function
	Instr *instr;		// pointer to an instruction
	}Val;

// a VM instruction
struct Instr{
	Opcode op;		// opcode: OP_*
	Val arg;
	Instr *next;		// the link to the next instruction in list
	};

// adds a new instruction to the end of list and sets its "op" field
// returns the newly added instruction
Instr *addInstr(Instr **list,Opcode op);

// add an instruction which has an argument of type int
Instr *addInstrWithInt(Instr **list,Opcode op,int argVal);

// add an instruction which has an argument of type double
Instr *addInstrWithDouble(Instr **list,Opcode op,double argVal);

// MV initialisation
void vmInit();

// executes the code starting with the given instruction (IP - Instruction Pointer)
void run(Instr *IP);

// generates a test program
Instr *genTestProgram();

//generates the double test program
Instr *genTestProgramDouble();


Instr *insertInstr(Instr *before, Opcode op);
void delInstrAfter(Instr *instr);
Instr *lastInstr(Instr *list);