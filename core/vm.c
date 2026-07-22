#include <minivm/opcodes.h>
#include <minivm/vm.h>
#include <stdint.h>

static bool host_is_valid(const minivm_host *host)
{
	return host->console_write && host->console_read && host->console_flush &&
	       host->framebuffer_present && host->keyboard_read && host->monotonic_ms;
}

static void raise_trap(minivm *vm, minivm_status status)
{
	vm->status = status;
}

bool minivm_init(minivm *vm, const minivm_host *host)
{
	if (!vm || !host || !host_is_valid(host)) {
		return false;
	}

	*vm = (minivm){0};
	vm->pc = PROGRAM_START;
	vm->status = ACTIVE;
	vm->timer_epoch_ms = host->monotonic_ms(host->context);
	vm->host = *host;

	return true;
}

bool minivm_load(minivm *vm, const uint8_t *program, size_t program_size)
{
	if (!vm || !program || !program_size || program_size > PROGRAM_SIZE) {
		return false;
	}

	for (size_t offset = 0; offset < program_size; offset++) {
		vm->memory[PROGRAM_START + offset] = program[offset];
	}

	return true;
}

void minivm_step(minivm *vm)
{
	if (vm->status != ACTIVE) {
		return;
	}

	if (vm->pc > 0xfeff) {
		raise_trap(vm, INVALID_INSTRUCTION_FETCH);
		return;
	}

	switch (vm->memory[vm->pc]) {
	case BRK: {
		vm->status = HALTED;
		vm->pc++;
	} break;

	case NOP: {
		vm->pc++;
	} break;

	case LIT: {
		if (vm->pc > 0xfefd) {
			raise_trap(vm, TRUNCATED_IMMEDIATE);
			return;
		}

		if (vm->data_stack_depth >= STACK_SIZE) {
			raise_trap(vm, DATA_STACK_OVERFLOW);
			return;
		}

		uint16_t low_byte = vm->memory[vm->pc + 1];
		uint16_t high_byte = vm->memory[vm->pc + 2];
		uint16_t literal = (uint16_t)(low_byte | (high_byte << 8));

		vm->data_stack[vm->data_stack_depth++] = literal;
		vm->pc += 3;
	} break;

	case DUP: {
		if (vm->data_stack_depth == 0) {
			raise_trap(vm, DATA_STACK_UNDERFLOW);
			return;
		}

		if (vm->data_stack_depth >= STACK_SIZE) {
			raise_trap(vm, DATA_STACK_OVERFLOW);
			return;
		}

		uint16_t top = vm->data_stack[vm->data_stack_depth - 1];
		vm->data_stack[vm->data_stack_depth] = top;
		vm->data_stack_depth++;
		vm->pc++;
	} break;

	case DROP: {
		if (vm->data_stack_depth == 0) {
			raise_trap(vm, DATA_STACK_UNDERFLOW);
			return;
		}

		vm->data_stack_depth--;
		vm->pc++;
	} break;

	case SWAP: {
		if (vm->data_stack_depth < 2) {
			raise_trap(vm, DATA_STACK_UNDERFLOW);
			return;
		}

		uint16_t top = vm->data_stack[vm->data_stack_depth - 1];
		vm->data_stack[vm->data_stack_depth - 1] = vm->data_stack[vm->data_stack_depth - 2];
		vm->data_stack[vm->data_stack_depth - 2] = top;
		vm->pc++;
	} break;

	case OVER: {
		if (vm->data_stack_depth < 2) {
			raise_trap(vm, DATA_STACK_UNDERFLOW);
			return;
		}

		if (vm->data_stack_depth >= STACK_SIZE) {
			raise_trap(vm, DATA_STACK_OVERFLOW);
			return;
		}

		uint16_t second_from_top = vm->data_stack[vm->data_stack_depth - 2];
		vm->data_stack[vm->data_stack_depth] = second_from_top;
		vm->data_stack_depth++;
		vm->pc++;
	} break;

	case ADD: {
		if (vm->data_stack_depth < 2) {
			raise_trap(vm, DATA_STACK_UNDERFLOW);
			return;
		}

		uint16_t b = vm->data_stack[vm->data_stack_depth - 1];
		uint16_t a = vm->data_stack[vm->data_stack_depth - 2];
		vm->data_stack[vm->data_stack_depth - 2] = (uint16_t)(a + b);
		vm->data_stack_depth--;
		vm->pc++;
	} break;

	case SUB: {
		if (vm->data_stack_depth < 2) {
			raise_trap(vm, DATA_STACK_UNDERFLOW);
			return;
		}

		uint16_t b = vm->data_stack[vm->data_stack_depth - 1];
		uint16_t a = vm->data_stack[vm->data_stack_depth - 2];
		vm->data_stack[vm->data_stack_depth - 2] = (uint16_t)(a - b);
		vm->data_stack_depth--;
		vm->pc++;
	} break;

	case MUL: {
		if (vm->data_stack_depth < 2) {
			raise_trap(vm, DATA_STACK_UNDERFLOW);
			return;
		}

		uint16_t b = vm->data_stack[vm->data_stack_depth - 1];
		uint16_t a = vm->data_stack[vm->data_stack_depth - 2];
		vm->data_stack[vm->data_stack_depth - 2] = (uint16_t)(a * b);
		vm->data_stack_depth--;
		vm->pc++;
	} break;

	case DIV: {
		if (vm->data_stack_depth < 2) {
			raise_trap(vm, DATA_STACK_UNDERFLOW);
			return;
		}

		uint16_t divisor = vm->data_stack[vm->data_stack_depth - 1];
		uint16_t dividend = vm->data_stack[vm->data_stack_depth - 2];

		if (divisor == 0) {
			raise_trap(vm, DIVISION_BY_ZERO);
			return;
		}

		vm->data_stack[vm->data_stack_depth - 2] = (uint16_t)(dividend / divisor);
		vm->data_stack_depth--;
		vm->pc++;
	} break;

	case MOD: {
		if (vm->data_stack_depth < 2) {
			raise_trap(vm, DATA_STACK_UNDERFLOW);
			return;
		}

		uint16_t divisor = vm->data_stack[vm->data_stack_depth - 1];
		uint16_t dividend = vm->data_stack[vm->data_stack_depth - 2];

		if (divisor == 0) {
			raise_trap(vm, MODULO_BY_ZERO);
			return;
		}

		vm->data_stack[vm->data_stack_depth - 2] = (uint16_t)(dividend % divisor);
		vm->data_stack_depth--;
		vm->pc++;
	} break;

	case AND: {
		if (vm->data_stack_depth < 2) {
			raise_trap(vm, DATA_STACK_UNDERFLOW);
			return;
		}

		uint16_t b = vm->data_stack[vm->data_stack_depth - 1];
		uint16_t a = vm->data_stack[vm->data_stack_depth - 2];
		vm->data_stack[vm->data_stack_depth - 2] = (uint16_t)(a & b);
		vm->data_stack_depth--;
		vm->pc++;
	} break;

	case OR: {
		if (vm->data_stack_depth < 2) {
			raise_trap(vm, DATA_STACK_UNDERFLOW);
			return;
		}

		uint16_t b = vm->data_stack[vm->data_stack_depth - 1];
		uint16_t a = vm->data_stack[vm->data_stack_depth - 2];
		vm->data_stack[vm->data_stack_depth - 2] = (uint16_t)(a | b);
		vm->data_stack_depth--;
		vm->pc++;
	} break;

	case XOR: {
		if (vm->data_stack_depth < 2) {
			raise_trap(vm, DATA_STACK_UNDERFLOW);
			return;
		}

		uint16_t b = vm->data_stack[vm->data_stack_depth - 1];
		uint16_t a = vm->data_stack[vm->data_stack_depth - 2];
		vm->data_stack[vm->data_stack_depth - 2] = (uint16_t)(a ^ b);
		vm->data_stack_depth--;
		vm->pc++;
	} break;

	case NOT: {
		if (vm->data_stack_depth == 0) {
			raise_trap(vm, DATA_STACK_UNDERFLOW);
			return;
		}

		uint16_t a = vm->data_stack[vm->data_stack_depth - 1];
		vm->data_stack[vm->data_stack_depth - 1] = (uint16_t)(~a);
		vm->pc++;
	} break;

	case SHL: {
		if (vm->data_stack_depth < 2) {
			raise_trap(vm, DATA_STACK_UNDERFLOW);
			return;
		}

		uint16_t count = vm->data_stack[vm->data_stack_depth - 1];
		uint16_t value = vm->data_stack[vm->data_stack_depth - 2];
		vm->data_stack[vm->data_stack_depth - 2] = (uint16_t)(value << (count & 0x000f));
		vm->data_stack_depth--;
		vm->pc++;
	} break;

	case SHR: {
		if (vm->data_stack_depth < 2) {
			raise_trap(vm, DATA_STACK_UNDERFLOW);
			return;
		}

		uint16_t count = vm->data_stack[vm->data_stack_depth - 1];
		uint16_t value = vm->data_stack[vm->data_stack_depth - 2];
		vm->data_stack[vm->data_stack_depth - 2] = (uint16_t)(value >> (count & 0x000f));
		vm->data_stack_depth--;
		vm->pc++;
	} break;

	case EQ: {
		if (vm->data_stack_depth < 2) {
			raise_trap(vm, DATA_STACK_UNDERFLOW);
			return;
		}

		uint16_t b = vm->data_stack[vm->data_stack_depth - 1];
		uint16_t a = vm->data_stack[vm->data_stack_depth - 2];
		vm->data_stack[vm->data_stack_depth - 2] = a == b;
		vm->data_stack_depth--;
		vm->pc++;
	} break;

	case NE: {
		if (vm->data_stack_depth < 2) {
			raise_trap(vm, DATA_STACK_UNDERFLOW);
			return;
		}

		uint16_t b = vm->data_stack[vm->data_stack_depth - 1];
		uint16_t a = vm->data_stack[vm->data_stack_depth - 2];
		vm->data_stack[vm->data_stack_depth - 2] = a != b;
		vm->data_stack_depth--;
		vm->pc++;
	} break;

	case LT: {
		if (vm->data_stack_depth < 2) {
			raise_trap(vm, DATA_STACK_UNDERFLOW);
			return;
		}

		uint16_t b = vm->data_stack[vm->data_stack_depth - 1];
		uint16_t a = vm->data_stack[vm->data_stack_depth - 2];
		vm->data_stack[vm->data_stack_depth - 2] = a < b;
		vm->data_stack_depth--;
		vm->pc++;
	} break;

	case GT: {
		if (vm->data_stack_depth < 2) {
			raise_trap(vm, DATA_STACK_UNDERFLOW);
			return;
		}

		uint16_t b = vm->data_stack[vm->data_stack_depth - 1];
		uint16_t a = vm->data_stack[vm->data_stack_depth - 2];
		vm->data_stack[vm->data_stack_depth - 2] = a > b;
		vm->data_stack_depth--;
		vm->pc++;
	} break;

	case SLT: {
		if (vm->data_stack_depth < 2) {
			raise_trap(vm, DATA_STACK_UNDERFLOW);
			return;
		}

		uint16_t right_ordered = vm->data_stack[vm->data_stack_depth - 1] ^ 0x8000u;
		uint16_t left_ordered = vm->data_stack[vm->data_stack_depth - 2] ^ 0x8000u;
		vm->data_stack[vm->data_stack_depth - 2] = left_ordered < right_ordered;
		vm->data_stack_depth--;
		vm->pc++;
	} break;

	case SGT: {
		if (vm->data_stack_depth < 2) {
			raise_trap(vm, DATA_STACK_UNDERFLOW);
			return;
		}

		uint16_t right_ordered = vm->data_stack[vm->data_stack_depth - 1] ^ 0x8000u;
		uint16_t left_ordered = vm->data_stack[vm->data_stack_depth - 2] ^ 0x8000u;
		vm->data_stack[vm->data_stack_depth - 2] = left_ordered > right_ordered;
		vm->data_stack_depth--;
		vm->pc++;
	} break;

	case LD8: {
		if (vm->data_stack_depth == 0) {
			raise_trap(vm, DATA_STACK_UNDERFLOW);
			return;
		}

		uint16_t address = vm->data_stack[vm->data_stack_depth - 1];
		vm->data_stack[vm->data_stack_depth - 1] = vm->memory[address];
		vm->pc++;
	} break;

	case ST8: {
		if (vm->data_stack_depth < 2) {
			raise_trap(vm, DATA_STACK_UNDERFLOW);
			return;
		}

		uint16_t address = vm->data_stack[vm->data_stack_depth - 1];
		uint16_t value = vm->data_stack[vm->data_stack_depth - 2];
		vm->memory[address] = value & 0x00ff;
		vm->data_stack_depth -= 2;
		vm->pc++;
	} break;

	case LD16: {
		if (vm->data_stack_depth == 0) {
			raise_trap(vm, DATA_STACK_UNDERFLOW);
			return;
		}

		uint16_t address = vm->data_stack[vm->data_stack_depth - 1];

		if (address == 0xffff) {
			raise_trap(vm, INVALID_WORD_ACCESS);
			return;
		}

		uint8_t low_byte = vm->memory[address];
		uint8_t high_byte = vm->memory[address + 1];
		uint16_t value = (uint16_t)(low_byte | (high_byte << 8));

		vm->data_stack[vm->data_stack_depth - 1] = value;
		vm->pc++;
	} break;

	case ST16: {
		if (vm->data_stack_depth < 2) {
			raise_trap(vm, DATA_STACK_UNDERFLOW);
			return;
		}

		uint16_t address = vm->data_stack[vm->data_stack_depth - 1];
		uint16_t value = vm->data_stack[vm->data_stack_depth - 2];

		if (address == 0xffff) {
			raise_trap(vm, INVALID_WORD_ACCESS);
			return;
		}

		vm->memory[address] = value & 0x00ff;
		vm->memory[address + 1] = (value >> 8) & 0x00ff;
		vm->data_stack_depth -= 2;
		vm->pc++;
	} break;

	case JMP: {
		if (vm->pc > 0xfefd) {
			raise_trap(vm, TRUNCATED_IMMEDIATE);
			return;
		}

		uint8_t low_byte = vm->memory[vm->pc + 1];
		uint8_t high_byte = vm->memory[vm->pc + 2];
		uint16_t target = (uint16_t)(low_byte | (high_byte << 8));

		vm->pc = target;
	} break;

	case JZ: {
		if (vm->pc > 0xfefd) {
			raise_trap(vm, TRUNCATED_IMMEDIATE);
			return;
		}

		if (vm->data_stack_depth == 0) {
			raise_trap(vm, DATA_STACK_UNDERFLOW);
			return;
		}

		uint16_t condition = vm->data_stack[vm->data_stack_depth - 1];

		uint8_t low_byte = vm->memory[vm->pc + 1];
		uint8_t high_byte = vm->memory[vm->pc + 2];
		uint16_t target = (uint16_t)(low_byte | (high_byte << 8));

		if (condition == 0) {
			vm->pc = target;
		} else {
			vm->pc += 3;
		}

		vm->data_stack_depth--;
	} break;

	case JNZ: {
		if (vm->pc > 0xfefd) {
			raise_trap(vm, TRUNCATED_IMMEDIATE);
			return;
		}

		if (vm->data_stack_depth == 0) {
			raise_trap(vm, DATA_STACK_UNDERFLOW);
			return;
		}

		uint16_t condition = vm->data_stack[vm->data_stack_depth - 1];

		uint8_t low_byte = vm->memory[vm->pc + 1];
		uint8_t high_byte = vm->memory[vm->pc + 2];
		uint16_t target = (uint16_t)(low_byte | (high_byte << 8));

		if (condition != 0) {
			vm->pc = target;
		} else {
			vm->pc += 3;
		}

		vm->data_stack_depth--;
	} break;

	case CALL: {
		if (vm->pc > 0xfefd) {
			raise_trap(vm, TRUNCATED_IMMEDIATE);
			return;
		}

		if (vm->return_stack_depth >= STACK_SIZE) {
			raise_trap(vm, RETURN_STACK_OVERFLOW);
			return;
		}

		uint8_t low_byte = vm->memory[vm->pc + 1];
		uint8_t high_byte = vm->memory[vm->pc + 2];
		uint16_t target = (uint16_t)(low_byte | (high_byte << 8));

		vm->return_stack[vm->return_stack_depth] = vm->pc + 3;
		vm->return_stack_depth++;
		vm->pc = target;
	} break;

	case RET: {
		if (vm->return_stack_depth == 0) {
			raise_trap(vm, RETURN_STACK_UNDERFLOW);
			return;
		}

		vm->pc = vm->return_stack[vm->return_stack_depth - 1];
		vm->return_stack_depth--;
	} break;
	default: {
		raise_trap(vm, UNKNOWN_OPCODE);
		return;
	} break;
	}
}
