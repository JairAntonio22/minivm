#include <minivm/opcodes.h>
#include <minivm/vm.h>
#include <stdint.h>

static bool valid_host(const minivm_host *host)
{
	return host->console_write && host->console_read && host->console_flush &&
	       host->framebuffer_present && host->keyboard_read && host->monotonic_ms;
}

bool minivm_init(minivm *vm, const minivm_host *host)
{
	if (!vm || !host || !valid_host(host)) {
		return false;
	}

	*vm = (minivm){0};
	vm->pc = PROGRAM_START;
	vm->status = ACTIVE;
	vm->trap_pc = 0x0000;
	vm->timer_epoch_ms = host->monotonic_ms(host->context);
	vm->host = *host;

	return true;
}

bool minivm_load(minivm *vm, const uint8_t *program, size_t program_size)
{
	if (!vm || !program || !program_size || program_size > PROGRAM_SIZE) {
		return false;
	}

	for (size_t i = 0; i < program_size; i++) {
		vm->memory[PROGRAM_START + i] = program[i];
	}

	return true;
}

static void raise_trap(minivm *vm, minivm_status status, uint16_t pc)
{
	vm->status = status;
	vm->trap_pc = pc;
}

void minivm_step(minivm *vm)
{
	if (vm->status != ACTIVE) {
		return;
	}

	uint16_t instruction_pc = vm->pc;

	if (vm->pc > 0xfeff) {
		raise_trap(vm, INVALID_INSTRUCTION_FETCH, instruction_pc);
		return;
	}

	minivm_opcode opcode = vm->memory[vm->pc++];

	switch (opcode) {
	case BRK: {
		vm->status = HALTED;
	} break;

	case NOP: {
	} break;

	case LIT: {
		if (vm->pc > 0xfefe) {
			raise_trap(vm, TRUNCATED_IMMEDIATE, instruction_pc);
			return;
		}

		if (vm->data_sp >= STACK_SIZE) {
			raise_trap(vm, DATA_STACK_OVERFLOW, instruction_pc);
			return;
		}

		uint16_t low = vm->memory[vm->pc++];
		uint16_t high = vm->memory[vm->pc++];
		uint16_t value = (uint16_t)(low | (high << 8));

		vm->data_stack[vm->data_sp++] = value;
	} break;

	case DUP: {
		if (vm->data_sp == 0) {
			raise_trap(vm, DATA_STACK_UNDERFLOW, instruction_pc);
			return;
		}

		if (vm->data_sp >= STACK_SIZE) {
			raise_trap(vm, DATA_STACK_OVERFLOW, instruction_pc);
			return;
		}

		uint16_t top = vm->data_stack[vm->data_sp - 1];
		vm->data_stack[vm->data_sp++] = top;
	} break;

	case DROP: {
		if (vm->data_sp == 0) {
			raise_trap(vm, DATA_STACK_UNDERFLOW, instruction_pc);
			return;
		}

		vm->data_sp--;
	} break;

	case SWAP: {
		if (vm->data_sp < 2) {
			raise_trap(vm, DATA_STACK_UNDERFLOW, instruction_pc);
			return;
		}

		uint16_t tmp = vm->data_stack[vm->data_sp - 1];
		vm->data_stack[vm->data_sp - 1] = vm->data_stack[vm->data_sp - 2];
		vm->data_stack[vm->data_sp - 2] = tmp;
	} break;

	case OVER: {
		if (vm->data_sp < 2) {
			raise_trap(vm, DATA_STACK_UNDERFLOW, instruction_pc);
			return;
		}

		if (vm->data_sp >= STACK_SIZE) {
			raise_trap(vm, DATA_STACK_OVERFLOW, instruction_pc);
			return;
		}

		uint16_t second = vm->data_stack[vm->data_sp - 2];
		vm->data_stack[vm->data_sp++] = second;
	} break;

	case ADD: {
		if (vm->data_sp < 2) {
			raise_trap(vm, DATA_STACK_UNDERFLOW, instruction_pc);
			return;
		}

		uint16_t b = vm->data_stack[vm->data_sp - 1];
		uint16_t a = vm->data_stack[vm->data_sp - 2];
		vm->data_stack[vm->data_sp - 2] = (uint16_t)(a + b);
		vm->data_sp--;
	} break;

	case SUB: {
		if (vm->data_sp < 2) {
			raise_trap(vm, DATA_STACK_UNDERFLOW, instruction_pc);
			return;
		}

		uint16_t b = vm->data_stack[vm->data_sp - 1];
		uint16_t a = vm->data_stack[vm->data_sp - 2];
		vm->data_stack[vm->data_sp - 2] = (uint16_t)(a - b);
		vm->data_sp--;
	} break;

	case MUL: {
		if (vm->data_sp < 2) {
			raise_trap(vm, DATA_STACK_UNDERFLOW, instruction_pc);
			return;
		}

		uint16_t b = vm->data_stack[vm->data_sp - 1];
		uint16_t a = vm->data_stack[vm->data_sp - 2];
		vm->data_stack[vm->data_sp - 2] = (uint16_t)(a * b);
		vm->data_sp--;
	} break;

	case DIV: {
		if (vm->data_sp < 2) {
			raise_trap(vm, DATA_STACK_UNDERFLOW, instruction_pc);
			return;
		}

		uint16_t b = vm->data_stack[vm->data_sp - 1];
		uint16_t a = vm->data_stack[vm->data_sp - 2];

		if (!b) {
			raise_trap(vm, DIVISION_BY_ZERO, instruction_pc);
			return;
		}

		vm->data_stack[vm->data_sp - 2] = (uint16_t)(a / b);
		vm->data_sp--;
	} break;

	case MOD: {
		if (vm->data_sp < 2) {
			raise_trap(vm, DATA_STACK_UNDERFLOW, instruction_pc);
			return;
		}

		uint16_t b = vm->data_stack[vm->data_sp - 1];
		uint16_t a = vm->data_stack[vm->data_sp - 2];

		if (!b) {
			raise_trap(vm, MODULO_BY_ZERO, instruction_pc);
			return;
		}

		vm->data_stack[vm->data_sp - 2] = (uint16_t)(a % b);
		vm->data_sp--;
	} break;

	case AND: {
		if (vm->data_sp < 2) {
			raise_trap(vm, DATA_STACK_UNDERFLOW, instruction_pc);
			return;
		}

		uint16_t b = vm->data_stack[vm->data_sp - 1];
		uint16_t a = vm->data_stack[vm->data_sp - 2];
		vm->data_stack[vm->data_sp - 2] = (uint16_t)(a & b);
		vm->data_sp--;
	} break;

	case OR: {
		if (vm->data_sp < 2) {
			raise_trap(vm, DATA_STACK_UNDERFLOW, instruction_pc);
			return;
		}

		uint16_t b = vm->data_stack[vm->data_sp - 1];
		uint16_t a = vm->data_stack[vm->data_sp - 2];
		vm->data_stack[vm->data_sp - 2] = (uint16_t)(a | b);
		vm->data_sp--;
	} break;

	case XOR: {
		if (vm->data_sp < 2) {
			raise_trap(vm, DATA_STACK_UNDERFLOW, instruction_pc);
			return;
		}

		uint16_t b = vm->data_stack[vm->data_sp - 1];
		uint16_t a = vm->data_stack[vm->data_sp - 2];
		vm->data_stack[vm->data_sp - 2] = (uint16_t)(a ^ b);
		vm->data_sp--;
	} break;

	case NOT: {
		if (vm->data_sp == 0) {
			raise_trap(vm, DATA_STACK_UNDERFLOW, instruction_pc);
			return;
		}

		uint16_t a = vm->data_stack[vm->data_sp - 1];
		vm->data_stack[vm->data_sp - 1] = (uint16_t)(~a);
	} break;

	case SHL: {
		if (vm->data_sp < 2) {
			raise_trap(vm, DATA_STACK_UNDERFLOW, instruction_pc);
			return;
		}

		uint16_t b = vm->data_stack[vm->data_sp - 1];
		uint16_t a = vm->data_stack[vm->data_sp - 2];
		vm->data_stack[vm->data_sp - 2] = (uint16_t)(a << (b & 0x0f));
		vm->data_sp--;
	} break;

	case SHR: {
		if (vm->data_sp < 2) {
			raise_trap(vm, DATA_STACK_UNDERFLOW, instruction_pc);
			return;
		}

		uint16_t b = vm->data_stack[vm->data_sp - 1];
		uint16_t a = vm->data_stack[vm->data_sp - 2];
		vm->data_stack[vm->data_sp - 2] = (uint16_t)(a >> (b & 0x0f));
		vm->data_sp--;
	} break;

	default: {
		raise_trap(vm, UNKNOWN_OPCODE, instruction_pc);
		return;
	} break;
	}
}
