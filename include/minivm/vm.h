#ifndef VM_H
#define VM_H

#include <stdbool.h>
#include <stdint.h>

#include <minivm/host.h>

#define MEMORY_SIZE 0x10000
#define STACK_SIZE 0x100

#define PROGRAM_START 0x0100
#define PROGRAM_SIZE 0xdf00

typedef enum {
	ACTIVE = 0x0000,
	HALTED = 0x0001,

	UNKNOWN_OPCODE = 0x0100,
	DATA_STACK_UNDERFLOW = 0x0101,
	DATA_STACK_OVERFLOW = 0x0102,
	RETURN_STACK_UNDERFLOW = 0x0103,
	RETURN_STACK_OVERFLOW = 0x0104,
	DIVISION_BY_ZERO = 0x0105,
	MODULO_BY_ZERO = 0x0106,
	INVALID_INSTRUCTION_FETCH = 0x0107,
	TRUNCATED_IMMEDIATE = 0x0108,
	INVALID_WORD_ACCESS = 0x0109,
	CROSS_DEVICE_WORD_ACCESS = 0x010a,
	WRITE_TO_READ_ONLY_MMIO = 0x010b,
	READ_FROM_WRITE_ONLY_MMIO = 0x010c,
	UNDEFINED_MMIO = 0x010d,
} minivm_status;

typedef struct {
	uint8_t memory[MEMORY_SIZE];

	uint16_t data_stack[STACK_SIZE];
	uint16_t return_stack[STACK_SIZE];

	uint16_t pc;
	uint16_t data_stack_depth;
	uint16_t return_stack_depth;

	minivm_status status;
	uint16_t trap_pc;

	uint64_t timer_epoch_ms;

	minivm_host host;
} minivm;

bool minivm_init(minivm *vm, const minivm_host *host);

bool minivm_load(minivm *vm, const uint8_t *program, size_t program_size);

void minivm_step(minivm *vm);

#endif
