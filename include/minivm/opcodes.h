#ifndef OPCODES_H
#define OPCODES_H

typedef enum {
	// Machine Control
	BRK = 0x00,
	NOP = 0x01,
	LIT = 0X02,

	// Stack Operations
	DUP = 0x10,
	DROP = 0x11,
	SWAP = 0x12,
	OVER = 0x13,

	// Arithmetic Operations
	ADD = 0x20,
	SUB = 0x21,
	MUL = 0x22,
	DIV = 0x23,
	MOD = 0x24,

	// Bitwise Operations
	AND = 0x25,
	OR = 0x26,
	XOR = 0x27,
	NOT = 0x28,
	SHL = 0x29,
	SHR = 0x2a,

	// Bitwise Operations
	EQ = 0x30,
	NE = 0x31,
	LT = 0x32,
	GT = 0x33,
	SLT = 0x34,
	SGT = 0x35,

	// Memory Operations
	LD8 = 0x40,
	ST8 = 0x41,
	LD16 = 0x42,
	ST16 = 0x43,

	// Control Flow
	JMP = 0x50,
	JZ = 0x51,
	JNZ = 0x52,
	CALL = 0x53,
	RET = 0x54,
} minivm_opcode;

#endif
