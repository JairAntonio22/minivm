# MiniVM 1.0 Specification

**Status:** Frozen
**Version:** 1.0
**Architecture:** 16-bit stack virtual machine
**Binary format:** Flat binary
**Reference host:** SDL
**Compatibility:** MiniVM-specific

---

## 1. Purpose

MiniVM is a small, deterministic and portable stack-based virtual machine designed for:

* learning virtual-machine implementation;
* executing small assembled programs;
* console input and output;
* simple monochrome graphics;
* keyboard interaction;
* experimenting with bytecode, stacks, memory and memory-mapped devices.

MiniVM 1.0 is complete when every mandatory requirement and acceptance criterion in this document
has been implemented.

Everything not explicitly described in this specification is outside the scope of MiniVM 1.0.

---

## 2. Normative language

The terms **MUST**, **MUST NOT**, **SHOULD**, **SHOULD NOT** and **MAY** are normative.

* **MUST** indicates a required feature.
* **MUST NOT** indicates prohibited behavior.
* **SHOULD** indicates recommended behavior that may be omitted with justification.
* **MAY** indicates optional behavior.

Only requirements marked **MUST** or **MUST NOT** affect completion of MiniVM 1.0.

---

## 3. Project components

MiniVM 1.0 consists of exactly these components:

1. A portable virtual-machine core.
2. A host interface.
3. An SDL reference host.
4. A deterministic test host.
5. A two-pass assembler.
6. Automated tests.
7. Example programs.

---

## 4. Design constraints

The MiniVM core MUST:

* implement CPU execution;
* implement memory;
* implement stacks;
* implement MMIO semantics;
* define framebuffer layout;
* define MiniVM keyboard codes;
* contain no direct SDL calls;
* contain no direct operating-system graphics calls;
* contain no direct operating-system keyboard calls;
* contain no direct wall-clock or monotonic-clock calls;
* build independently from SDL.

The SDL reference host MUST:

* open and manage a graphical window;
* display the MiniVM framebuffer;
* translate host keyboard events into MiniVM key codes;
* provide monotonic time;
* provide console input and output;
* pump host events.

The deterministic test host MUST:

* require no graphical window;
* allow keyboard input to be injected;
* allow console input to be injected;
* record console output;
* record framebuffer presentation requests;
* expose deterministic timer values.

---

## 5. Non-goals

MiniVM 1.0 MUST NOT require or implement:

* multitasking;
* interrupts;
* threads;
* processes;
* virtual memory;
* filesystems;
* networking;
* guest dynamic memory allocation;
* garbage collection;
* floating-point arithmetic;
* JIT compilation;
* optimization passes;
* debugging protocols;
* breakpoints;
* source-level debugging;
* macros;
* modules;
* package management;
* dynamic linking;
* object files;
* relocatable binaries;
* a high-level programming language;
* compatibility with another VM or ISA;
* audio;
* color graphics;
* hardware-accurate timing;
* more than one production host implementation.

A debugger, disassembler, monitor, alternate host or high-level compiler may be built later, but
none are part of MiniVM 1.0.

---

# Part I — Machine architecture

## 6. Machine model

MiniVM is a 16-bit stack machine.

The machine contains:

* one 16-bit program counter;
* one data stack;
* one return stack;
* 65,536 bytes of byte-addressable memory;
* memory-mapped devices;
* one host interface.

MiniVM has no general-purpose registers.

---

## 7. Integer representation

All stack values are unsigned 16-bit integers unless an instruction explicitly interprets them as
signed.

Unsigned range:

```text
0x0000–0xFFFF
```

Signed operations use 16-bit two's-complement representation:

```text
-32768–32767
```

---

## 8. Byte order

All 16-bit values stored in memory or encoded as instruction operands use little-endian byte order.

For the value:

```text
0x1234
```

memory contains:

```text
address + 0: 0x34
address + 1: 0x12
```

---

## 9. Machine state

The VM state is an abstract data type containing:

| Component    | Abstract type                         |
| ------------ | ------------------------------------- |
| Memory       | Sequence of 65,536 bytes              |
| Data stack   | Stack of at most 256 unsigned 16-bit values |
| Return stack | Stack of at most 256 unsigned 16-bit addresses |
| PC           | Unsigned 16-bit address               |
| Status       | Unsigned 16-bit status register       |
| Timer epoch  | Monotonic-time value                  |
| Host         | Host interface defined in section 11  |

Internal representation is implementation-defined.
Observable behavior MUST match this specification.

### 9.1 Status register

The status register describes the global execution state of the VM.

| Range           | Meaning                 |
| --------------- | ----------------------- |
| `0x0000`        | Active                  |
| `0x0001`        | Halted successfully     |
| `0x0002–0x00FF` | Reserved                |
| `0x0100–0x7FFF` | Trap                    |
| `0x8000–0xFFFF` | Reserved                |

The defined status values are:

| Value    | Name                          |
| -------- | ----------------------------- |
| `0x0000` | `ACTIVE`                      |
| `0x0001` | `HALTED`                      |
| `0x0100` | `UNKNOWN_OPCODE`              |
| `0x0101` | `DATA_STACK_UNDERFLOW`        |
| `0x0102` | `DATA_STACK_OVERFLOW`         |
| `0x0103` | `RETURN_STACK_UNDERFLOW`      |
| `0x0104` | `RETURN_STACK_OVERFLOW`       |
| `0x0105` | `DIVISION_BY_ZERO`            |
| `0x0106` | `MODULO_BY_ZERO`              |
| `0x0107` | `INVALID_INSTRUCTION_FETCH`   |
| `0x0108` | `TRUNCATED_IMMEDIATE`         |
| `0x0109` | `INVALID_WORD_ACCESS`         |
| `0x010A` | `CROSS_DEVICE_WORD_ACCESS`    |
| `0x010B` | `WRITE_TO_READ_ONLY_MMIO`     |
| `0x010C` | `READ_FROM_WRITE_ONLY_MMIO`   |
| `0x010D` | `UNDEFINED_MMIO`              |

The VM is active only when status is `ACTIVE`. It terminated successfully only when status is
`HALTED`. It is trapped when status is in the trap range.

---

# Part II — Host interface

## 10. Host interface purpose

The host interface connects the portable VM core to external capabilities.

The MiniVM core MUST NOT perform direct operating-system or platform I/O. All external effects MUST
use the host interface.

The host interface MUST provide operations for:

* console input;
* console output;
* console flushing;
* framebuffer presentation;
* keyboard input;
* monotonic time.

The host interface MUST NOT expose raw MiniVM MMIO addresses.

The MiniVM core remains responsible for interpreting the MMIO memory map.

---

## 11. Host interface definition

The host interface is an abstract data type providing these operations:

| Operation             | Input                         | Result                         |
| --------------------- | ----------------------------- | ------------------------------ |
| Console write         | One byte                      | None                           |
| Console read          | None                          | An optional byte               |
| Console flush         | None                          | None                           |
| Framebuffer present   | Read-only sequence of bytes   | None                           |
| Keyboard read         | None                          | An optional MiniVM key code    |
| Monotonic time        | None                          | Unsigned 64-bit milliseconds   |

The following properties MUST hold:

* the host implementation is stored outside the VM core;
* the host may retain private state through an opaque context;
* the VM core does not depend on SDL development interfaces;
* the VM core does not depend on SDL symbols;
* keyboard reads are non-blocking;
* console reads are non-blocking;
* monotonic time never moves backward during one VM execution.

---

## 12. Missing host operations

All host operations required by MiniVM 1.0 MUST be provided.

Passing a host interface with missing required operations MUST cause initialization to fail.

The VM MUST NOT silently replace missing host operations with platform-specific behavior.

---

## 13. Execution ownership

The host application owns the main event loop.

The SDL host MUST retain control of VM execution rather than delegate it to a platform-specific
execution loop hidden by the core.

The core interface MUST provide these operations:

| Operation  | Input                         | Result                                  |
| ---------- | ----------------------------- | --------------------------------------- |
| Initialize | VM storage and host interface | Success or initialization failure       |
| Load       | VM and binary byte sequence   | Success or binary-loading failure       |
| Step       | VM                            | None                                    |

The step operation MUST execute exactly one instruction only when status is `ACTIVE`. Its outcome
MUST be recorded in the VM status register.

A convenience operation that executes multiple instructions MAY exist, but it is not required.

---

## 14. Reference execution loop

The SDL executable MUST repeatedly perform the following sequence while status is `ACTIVE`:

1. Poll SDL host events.
2. Execute up to an implementation-defined instruction budget using the step operation.
3. Stop the current instruction batch immediately if status changes from `ACTIVE`.

The exact instruction budget is implementation-defined.

The host event queue MUST be pumped frequently enough for the window and keyboard input to remain
responsive.

---

# Part III — Stacks

## 15. Data stack

The data stack stores 16-bit values.

Its capacity is exactly:

```text
256 values
```

Stack notation uses:

```text
( before -- after )
```

The rightmost value is the top of the stack.

Example:

```text
( a b -- result )
```

Here `b` is the topmost value.

---

## 16. Return stack

The return stack stores return addresses used by `CALL` and `RET`.

Its capacity is exactly:

```text
256 addresses
```

Guest programs cannot directly access the return stack.

---

## 17. Stack traps

The VM MUST trap on:

* data stack underflow;
* data stack overflow;
* return stack underflow;
* return stack overflow.

No stack operation may silently wrap, overwrite or discard values.

---

# Part IV — Memory model

## 18. Address space

MiniVM has exactly 65,536 byte-addressable locations:

```text
0x0000–0xFFFF
```

---

## 19. Memory map

| Range           |         Size | Purpose                       |
| --------------- | -----------: | ----------------------------- |
| `0x0000–0x00FF` |    256 bytes | Zero-page general RAM         |
| `0x0100–0xDFFF` | 57,088 bytes | Program image and general RAM |
| `0xE000–0xE3FF` |  1,024 bytes | Monochrome framebuffer        |
| `0xE400–0xFEFF` |  6,912 bytes | General RAM                   |
| `0xFF00–0xFFFF` |    256 bytes | Memory-mapped I/O             |

---

## 20. Reset state

At VM initialization:

1. All memory MUST be initialized to zero.
2. Both stacks MUST be empty.
3. The program counter MUST be set to `0x0100`.
4. Status MUST be set to `ACTIVE`.
5. Timer epoch MUST correspond to initialization time.

The program image is loaded after initialization.

---

## 21. Binary loading

A binary image is loaded beginning at:

```text
0x0100
```

The minimum binary size is:

```text
1 byte
```

The maximum binary size is:

```text
0xDF00 bytes
```

This corresponds to:

```text
0x0100–0xDFFF
```

Loading an oversized binary MUST fail before execution begins.

Loading an empty binary MUST fail before execution begins.

Loading a binary MUST NOT modify:

* the framebuffer;
* MMIO;
* memory below `0x0100`.

---

## 22. Memory access

Normal RAM reads and writes behave as ordinary byte-addressed memory.

The framebuffer range behaves as readable and writable RAM.

The MMIO range uses the device behavior defined later.

---

## 23. Word access

A 16-bit memory operation accesses:

```text
address
address + 1
```

Word accesses do not require alignment.

A 16-bit access beginning at `0xFFFF` MUST trap.

Examples:

```text
LD16 0x1235: valid
LD16 0xFFFE: device-dependent
LD16 0xFFFF: trap
```

A 16-bit access spanning two unrelated device registers MUST trap unless explicitly defined by this
specification.

---

# Part V — Program counter and execution

## 24. Program counter

The program counter is a 16-bit address.

Instruction fetch is allowed only from:

```text
0x0000–0xFEFF
```

Attempting to fetch an opcode or immediate operand from MMIO MUST trap.

The program counter MUST NOT silently wrap from `0xFFFF` to `0x0000`.

---

## 25. Instruction encoding

Every instruction begins with a one-byte opcode.

Most instructions are one byte long.

Instructions with immediate operands encode those operands directly after the opcode.

A 16-bit immediate uses little-endian order.

Example:

```text
LIT 0x1234
```

is encoded as:

```text
02 34 12
```

---

# Part VI — Instruction set

## 26. Machine control

| Opcode | Mnemonic    | Size | Stack effect   | Description          |
| -----: | ----------- | ---: | -------------- | -------------------- |
| `0x00` | `BRK`       |    1 | `( -- )`       | Halt successfully    |
| `0x01` | `NOP`       |    1 | `( -- )`       | Perform no operation |
| `0x02` | `LIT imm16` |    3 | `( -- value )` | Push immediate value |

`BRK` MUST terminate execution normally.

---

## 27. Stack operations

| Opcode | Mnemonic | Stack effect       | Description              |
| -----: | -------- | ------------------ | ------------------------ |
| `0x10` | `DUP`    | `( a -- a a )`     | Duplicate top value      |
| `0x11` | `DROP`   | `( a -- )`         | Remove top value         |
| `0x12` | `SWAP`   | `( a b -- b a )`   | Exchange top two values  |
| `0x13` | `OVER`   | `( a b -- a b a )` | Copy second value to top |

---

## 28. Arithmetic operations

| Opcode | Mnemonic | Stack effect        | Description      |
| -----: | -------- | ------------------- | ---------------- |
| `0x20` | `ADD`    | `( a b -- result )` | `a + b`          |
| `0x21` | `SUB`    | `( a b -- result )` | `a - b`          |
| `0x22` | `MUL`    | `( a b -- result )` | `a * b`          |
| `0x23` | `DIV`    | `( a b -- result )` | Unsigned `a / b` |
| `0x24` | `MOD`    | `( a b -- result )` | Unsigned `a % b` |

Arithmetic results wrap modulo `65536`.

Examples:

```text
0xFFFF + 1 = 0x0000
0x0000 - 1 = 0xFFFF
```

`DIV` and `MOD` MUST trap when `b` is zero.

---

## 29. Bitwise operations

| Opcode | Mnemonic | Stack effect                | Description         |
| -----: | -------- | --------------------------- | ------------------- |
| `0x25` | `AND`    | `( a b -- result )`         | Bitwise AND         |
| `0x26` | `OR`     | `( a b -- result )`         | Bitwise OR          |
| `0x27` | `XOR`    | `( a b -- result )`         | Bitwise XOR         |
| `0x28` | `NOT`    | `( a -- result )`           | Bitwise complement  |
| `0x29` | `SHL`    | `( value count -- result )` | Logical shift left  |
| `0x2A` | `SHR`    | `( value count -- result )` | Logical shift right |

Shift operations use only the lowest four bits of `count`:

```text
effective_count = count & 0x000F
```

`SHR` always performs a logical shift.

---

## 30. Comparison operations

| Opcode | Mnemonic | Stack effect      | Interpretation   |
| -----: | -------- | ----------------- | ---------------- |
| `0x30` | `EQ`     | `( a b -- bool )` | `a == b`         |
| `0x31` | `NE`     | `( a b -- bool )` | `a != b`         |
| `0x32` | `LT`     | `( a b -- bool )` | Unsigned `a < b` |
| `0x33` | `GT`     | `( a b -- bool )` | Unsigned `a > b` |
| `0x34` | `SLT`    | `( a b -- bool )` | Signed `a < b`   |
| `0x35` | `SGT`    | `( a b -- bool )` | Signed `a > b`   |

Boolean results MUST be:

```text
false = 0x0000
true  = 0x0001
```

---

## 31. Memory operations

| Opcode | Mnemonic | Stack effect           | Description                   |
| -----: | -------- | ---------------------- | ----------------------------- |
| `0x40` | `LD8`    | `( address -- value )` | Load one byte and zero-extend |
| `0x41` | `ST8`    | `( value address -- )` | Store low eight bits          |
| `0x42` | `LD16`   | `( address -- value )` | Load little-endian word       |
| `0x43` | `ST16`   | `( value address -- )` | Store little-endian word      |

`LD8` pushes a value in:

```text
0x0000–0x00FF
```

`ST8` ignores the high eight bits.

---

## 32. Control flow

| Opcode | Mnemonic      | Size | Stack effect       | Description           |
| -----: | ------------- | ---: | ------------------ | --------------------- |
| `0x50` | `JMP addr16`  |    3 | `( -- )`           | Absolute jump         |
| `0x51` | `JZ addr16`   |    3 | `( condition -- )` | Jump when zero        |
| `0x52` | `JNZ addr16`  |    3 | `( condition -- )` | Jump when nonzero     |
| `0x53` | `CALL addr16` |    3 | `( -- )`           | Call absolute address |
| `0x54` | `RET`         |    1 | `( -- )`           | Return from call      |

`JZ` and `JNZ` always consume the condition.

`CALL` MUST:

1. Push the address following the instruction onto the return stack.
2. Set the program counter to `addr16`.

`RET` MUST pop one return address and jump to it.

---

## 33. Undefined opcodes

Any opcode not defined in this specification MUST trap.

Undefined opcodes MUST NOT behave as `NOP`.

---

## 34. Instruction execution

The VM MUST behave equivalently to:

```text
instruction_pc = pc
verify instruction_pc is executable
fetch opcode without changing pc
fetch and validate immediate operands without changing pc
validate all instruction preconditions
execute the instruction and commit its state changes
```

Instruction execution is transactional. Before a successful commit, an instruction MUST NOT mutate
visible VM state.

For a successfully completed instruction that does not alter control flow, `PC` MUST be set to the
address immediately following that instruction. A successful jump, call or return MUST instead set
`PC` to its specified destination.

If any fetch or validation step traps, `PC` MUST remain equal to `instruction_pc`. The data stack,
return stack, memory and device state MUST remain unchanged. Only the trap state described in
section 36 may change.

---

# Part VII — Traps

## 35. Trap conditions

The VM MUST trap on:

* unknown opcode;
* data stack underflow;
* data stack overflow;
* return stack underflow;
* return stack overflow;
* division by zero;
* modulo by zero;
* invalid instruction fetch;
* truncated immediate operand;
* invalid 16-bit access at `0xFFFF`;
* invalid cross-device word access;
* write to read-only MMIO;
* read from write-only MMIO;
* undefined MMIO access.

Binary-loading errors are host application errors, not VM traps.

---

## 36. Trap state

A trap MUST:

1. Stop VM execution.
2. Leave PC at the address of the failing instruction.
3. Set status to the corresponding machine-readable trap value.
4. Allow the host application to print a diagnostic.
5. Produce process exit status `2` in the SDL executable.

Recommended diagnostic:

```text
minivm: trap at 0x013A: data stack underflow
```

Precise wording is not normative.

---

# Part VIII — MMIO devices

## 37. MMIO range

The MMIO range is:

```text
0xFF00–0xFFFF
```

Only explicitly defined addresses are valid.

The MiniVM core MUST implement the MMIO dispatch logic.

Host implementations MUST NOT independently interpret MMIO addresses.

---

## 38. Console device

|  Address | Name               | Access | Behavior                    |
| -------: | ------------------ | ------ | --------------------------- |
| `0xFF00` | `CONSOLE_RX_READY` | Read   | `1` when input is available |
| `0xFF01` | `CONSOLE_RX_DATA`  | Read   | Remove and return next byte |
| `0xFF02` | `CONSOLE_TX_DATA`  | Write  | Output one byte             |
| `0xFF03` | `CONSOLE_TX_FLUSH` | Write  | Flush output                |

When no input is available:

```text
CONSOLE_RX_READY = 0
CONSOLE_RX_DATA  = 0
```

Reading `CONSOLE_RX_DATA` when empty MUST NOT block.

Writing `CONSOLE_TX_DATA` invokes the host console-output operation.

Writing any value to `CONSOLE_TX_FLUSH` invokes the host flush operation.

---

## 39. Framebuffer memory

The framebuffer is a monochrome bitmap:

```text
128 × 64 pixels
```

Memory range:

```text
0xE000–0xE3FF
```

Total size:

```text
1024 bytes
```

Pixels are stored row by row.

Each byte represents eight horizontal pixels.

The most significant bit is the leftmost pixel.

Pixel address:

```text
byte_index = y * 16 + x / 8
bit_index  = 7 - (x % 8)
address    = 0xE000 + byte_index
```

Valid coordinates:

```text
0 <= x < 128
0 <= y < 64
```

The VM core owns the framebuffer bytes.

The host receives a read-only view when presentation is requested.

---

## 40. Framebuffer registers

|  Address | Name         | Access | Behavior                    |
| -------: | ------------ | ------ | --------------------------- |
| `0xFF10` | `FB_PRESENT` | Write  | Present current framebuffer |
| `0xFF11` | `FB_WIDTH`   | Read   | Return `128`                |
| `0xFF12` | `FB_HEIGHT`  | Read   | Return `64`                 |

Writing any value to `FB_PRESENT` invokes the host framebuffer-present operation with a read-only
view of the 1,024 bytes beginning at address `0xE000`.

The VM core does not automatically present after framebuffer writes.

---

## 41. Keyboard device

|  Address | Name        | Access | Behavior                   |
| -------: | ----------- | ------ | -------------------------- |
| `0xFF20` | `KEY_READY` | Read   | `1` when a key is queued   |
| `0xFF21` | `KEY_DATA`  | Read   | Remove and return next key |

When no key is available:

```text
KEY_READY = 0
KEY_DATA  = 0
```

Keyboard reads MUST NOT block.

---

## 42. MiniVM key codes

Printable ASCII keys use:

```text
0x20–0x7E
```

Special keys use:

| Key       |   Code |
| --------- | -----: |
| Backspace | `0x08` |
| Tab       | `0x09` |
| Enter     | `0x0A` |
| Escape    | `0x1B` |
| Up        | `0x80` |
| Down      | `0x81` |
| Left      | `0x82` |
| Right     | `0x83` |

Key-release events are not exposed.

Host repeat events MAY produce repeated MiniVM key events.

The SDL host MUST translate host key events into these values.

---

## 43. Timer device

The timer reports milliseconds elapsed since VM initialization.

|  Address | Name            | Access |
| -------: | --------------- | ------ |
| `0xFF30` | `TIMER_MS_LOW`  | Read   |
| `0xFF31` | `TIMER_MS_HIGH` | Read   |

The timer value is:

```text
elapsed_monotonic_ms modulo 65536
```

The timer wraps after:

```text
65.536 seconds
```

An `LD16` at `0xFF30` MUST produce one atomic timer snapshot.

Independent `LD8` reads are not required to be atomic.

The timer implementation MUST use the host monotonic-time callback.

---

# Part IX — SDL reference host

## 44. SDL requirement

MiniVM 1.0 MUST include one SDL-based reference host.

The supported SDL major version MUST be documented in `README.md`.

The implementation MAY use SDL2 or SDL3.

The project MUST use only one SDL major version.

---

## 45. SDL responsibilities

The SDL host MUST:

* initialize SDL;
* create a window;
* maintain a responsive event loop;
* translate keyboard events;
* present the framebuffer;
* provide monotonic time;
* provide console input and output;
* shut down cleanly.

The SDL host MUST NOT:

* implement VM instructions;
* interpret MiniVM MMIO addresses;
* mutate VM stacks directly;
* own the canonical framebuffer;
* duplicate device semantics from the VM core.

---

## 46. SDL framebuffer presentation

The SDL host MUST display the logical framebuffer at an integer scale of at least:

```text
4×
```

The host MUST preserve:

* `128 × 64` logical resolution;
* nearest-neighbor scaling;
* pixel aspect ratio;
* distinction between foreground and background pixels.

No specific colors are required.

The implementation MAY use:

* an SDL texture;
* an SDL surface;
* explicit rectangle rendering.

---

## 47. SDL keyboard handling

The SDL host MUST translate:

* printable ASCII keys;
* Backspace;
* Tab;
* Enter;
* Escape;
* arrow keys.

Unsupported host keys MUST be ignored.

The SDL host MUST maintain an internal keyboard event queue.

The queue MUST preserve event order.

The queue MUST hold at least:

```text
64 key events
```

If the queue is full, the oldest unconsumed event MAY be dropped.

The chosen overflow behavior MUST be documented.

---

## 48. SDL window close behavior

Closing the SDL window MUST terminate the host application cleanly.

Window closure does not need to appear as a guest-visible keyboard event.

The application MAY report window closure as successful termination.

---

# Part X — Deterministic test host

## 49. Test-host requirements

The project MUST include a host implementation for automated tests.

The test host MUST:

* build without SDL;
* open no window;
* perform no blocking input;
* record console output;
* provide queued console input;
* provide queued keyboard input;
* record framebuffer presentation calls;
* expose manually controlled monotonic time.

---

## 50. Deterministic timer

The test host MUST allow tests to set its monotonic time explicitly.

The test-host interface MUST provide an operation that sets the controlled monotonic-time value in
milliseconds.

Reading the timer afterward MUST return a value derived from that controlled time.

Automated timer tests MUST NOT depend on sleeping or real wall-clock delays.

---

# Part XI — Binary format

## 51. Flat binary image

MiniVM programs use a raw flat binary format.

The file contains exactly the bytes loaded beginning at:

```text
0x0100
```

The format has:

* no header;
* no magic number;
* no entry-point field;
* no sections;
* no symbols;
* no relocations;
* no metadata.

Execution always begins at:

```text
0x0100
```

---

# Part XII — Assembler

## 52. Assembler executable

The assembler executable is named:

```text
miniasm
```

It MUST translate MiniVM assembly into a flat binary.

It MUST use two passes:

1. Discover labels and output addresses.
2. Emit final bytecode.

---

## 53. Command-line interface

Mandatory invocation:

```sh
miniasm input.mvm -o output.bin
```

The assembler MUST:

* return `0` on success;
* return nonzero on failure;
* print diagnostics to standard error;
* include source line numbers.

Example:

```text
example.mvm:14: unknown instruction: FOO
```

---

## 54. Whitespace and comments

Spaces and tabs separate tokens.

Blank lines are ignored.

A semicolon begins a comment:

```asm
LIT 42 ; push value
```

The comment continues to the end of the line.

---

## 55. Identifiers

Identifiers MUST match:

```text
[A-Za-z_][A-Za-z0-9_]*
```

Labels and constants are case-sensitive.

Mnemonics and directives are case-insensitive.

---

## 56. Integer literals

The assembler MUST support:

```text
42
0x2A
0b101010
```

Instruction immediates and `.word` operands MUST fit in 16 bits.

`.byte` operands MUST fit in eight bits.

Negative decimal values MAY be accepted by converting them to 16-bit two's complement.

---

## 57. Character literals

The assembler MUST support:

```asm
'A'
'\n'
'\r'
'\t'
'\0'
'\\'
'\''
```

A character literal represents one byte.

---

## 58. String literals

String literals use double quotes:

```asm
"Hello, MiniVM!\n"
```

Required escapes:

```text
\n
\r
\t
\0
\\
\"
```

---

## 59. Labels

A label is declared using:

```asm
loop:
```

A label represents the absolute VM address of the next emitted byte.

Labels may be used with:

* `LIT`;
* `JMP`;
* `JZ`;
* `JNZ`;
* `CALL`;
* `.word`.

Duplicate labels MUST be rejected.

Undefined labels MUST be rejected.

---

## 60. Constants

The assembler MUST support:

```asm
.equ NAME value
```

Example:

```asm
.equ CONSOLE_TX 0xFF02
```

A constant may refer to:

* an integer literal;
* a character literal;
* a previously declared constant.

Constants cannot be redefined.

Arithmetic expressions are not required.

---

## 61. Directives

### 61.1 `.org`

```asm
.org address
```

`.org` sets the absolute output address.

The address MUST be between:

```text
0x0100 and 0xDFFF
```

`.org` may only move forward.

Skipped bytes MUST be emitted as zero.

### 61.2 `.byte`

```asm
.byte 1, 2, 3, 0xFF
```

Each operand emits one byte.

### 61.3 `.word`

```asm
.word 0x1234, label
```

Each operand emits one little-endian word.

### 61.4 `.ascii`

```asm
.ascii "Hello"
```

Emits string bytes without a terminator.

### 61.5 `.asciz`

```asm
.asciz "Hello"
```

Emits string bytes followed by one zero byte.

---

## 62. Instruction syntax

Instructions use the exact mnemonics defined by the ISA.

Examples:

```asm
BRK
DUP
ADD
LD16
RET
```

Immediate instructions use:

```asm
LIT 42
JMP loop
JZ done
JNZ loop
CALL print
```

---

## 63. Assembler exclusions

The assembler MUST NOT implement:

* macros;
* include files;
* conditional assembly;
* local labels;
* namespaces;
* sections;
* relocations;
* arithmetic expressions;
* link-time symbols;
* automatic stack analysis;
* optimization.

---

# Part XIII — Host executable

## 64. Executable name

The SDL-backed VM executable is named:

```text
minivm
```

Mandatory invocation:

```sh
minivm program.bin
```

---

## 65. Startup sequence

The executable MUST:

1. Parse command-line arguments.
2. Read and validate the binary.
3. Initialize the SDL host.
4. Initialize the VM core with the host interface.
5. Load the binary at `0x0100`.
6. Enter the host-controlled execution loop.
7. Exit on `BRK`, trap or window close.
8. Release SDL resources.

---

## 66. Exit statuses

| Status | Meaning                                                 |
| -----: | ------------------------------------------------------- |
|    `0` | Normal `BRK` or clean window closure                    |
|    `1` | Command-line, file-loading or host-initialization error |
|    `2` | VM trap                                                 |

Additional nonzero statuses MAY be used, provided these meanings remain valid.

---

# Part XIV — Required example programs

## 67. Program list

The repository MUST contain:

```text
programs/
├── hello.mvm
├── arithmetic.mvm
├── calls.mvm
├── checkerboard.mvm
└── keyboard.mvm
```

---

## 68. `hello.mvm`

Must print exactly:

```text
Hello, MiniVM!
```

followed by a newline, then halt.

---

## 69. `arithmetic.mvm`

Must exercise:

* addition;
* subtraction;
* multiplication;
* division;
* modulo;
* comparison;
* conditional branching.

It must print:

```text
arithmetic: ok
```

followed by a newline when successful.

---

## 70. `calls.mvm`

Must exercise:

* `CALL`;
* nested calls;
* `RET`;
* data-stack preservation by convention.

It must print:

```text
calls: ok
```

followed by a newline when successful.

---

## 71. `checkerboard.mvm`

Must:

1. Fill the framebuffer with a checkerboard pattern.
2. Write to `FB_PRESENT`.
3. Continue polling keyboard input.
4. Halt when Escape is pressed.

---

## 72. `keyboard.mvm`

Must:

1. Read keyboard events.
2. Print printable ASCII keys to the console.
3. Print textual names for arrow-key events.
4. Halt when Escape is pressed.

---

# Part XV — Testing

## 73. Automated instruction tests

Every opcode MUST have at least one direct test.

Tests MUST verify as applicable:

* resulting stack values;
* stack depth;
* program counter;
* memory writes;
* return-stack behavior;
* halt behavior;
* trap behavior.

Tests for trapping instructions MUST verify that `PC` remains at the failing instruction and that
the instruction does not partially mutate stacks, memory or device state.

---

## 74. Arithmetic edge cases

Tests MUST cover:

```text
0xFFFF + 1
0 - 1
0xFFFF * 2
division by zero
modulo by zero
shift by 0
shift by 15
shift by 16
signed comparison involving 0xFFFF
```

---

## 75. Stack traps

Tests MUST cover:

* empty-stack `DROP`;
* empty-stack `DUP`;
* insufficient operands;
* more than 256 data-stack values;
* `RET` with an empty return stack;
* more than 256 nested calls.

---

## 76. Memory tests

Tests MUST cover:

* byte load and store;
* word load and store;
* unaligned word access;
* little-endian order;
* framebuffer memory;
* word access beginning at `0xFFFF`;
* invalid cross-device word access.

---

## 77. Control-flow tests

Tests MUST cover:

* taken `JZ`;
* non-taken `JZ`;
* taken `JNZ`;
* non-taken `JNZ`;
* unconditional jump;
* nested calls;
* correct return addresses.

---

## 78. Assembler tests

Tests MUST verify:

* every mnemonic;
* decimal literals;
* hexadecimal literals;
* binary literals;
* character literals;
* strings and escapes;
* forward labels;
* backward labels;
* `.org`;
* `.byte`;
* `.word`;
* `.ascii`;
* `.asciz`;
* `.equ`;
* duplicate-label errors;
* undefined-label errors;
* invalid-opcode errors;
* out-of-range literals.

---

## 79. Device and host tests

Using the deterministic test host, tests MUST verify:

* console output;
* queued console input;
* console readiness;
* framebuffer addressing;
* framebuffer presentation request;
* framebuffer pointer and size;
* keyboard queue behavior;
* keyboard readiness;
* deterministic timer values;
* atomic `LD16` timer reads;
* MMIO access-direction traps;
* undefined MMIO traps.

Automated tests MUST NOT open an SDL window.

---

## 80. SDL smoke test

The project MUST document a manual smoke test for the SDL host.

The smoke test MUST cover:

1. Opening the window.
2. Displaying `checkerboard.mvm`.
3. Receiving keyboard input.
4. Closing through Escape.
5. Closing through the host window controls.

This smoke test need not run through the automated test command.

---

## 81. Test command

The project MUST document one command that runs the complete automated test suite.

The command MUST report success only when all automated tests pass.

---

# Part XVI — Repository structure

## 82. Required organization

The repository MUST keep the following boundaries clear and independently testable:

* VM core;
* SDL host;
* deterministic test host;
* assembler;
* example programs;
* automated tests;
* specification and user documentation.

Directory names, file names and source-file organization are implementation-defined.

---

# Part XVII — Build requirements

## 83. Build command

The project MUST document one command that builds the complete implementation.

The build MUST produce:

```text
build/minivm
build/miniasm
```

The build system MUST also support building and testing the core without launching SDL.

---

## 84. Core build

The VM core MUST be buildable without SDL development files or SDL libraries.

The project MUST document a command that builds the core independently from the SDL host.

---

## 85. Implementation language

The implementation language and toolchain are implementation-defined.

The complete implementation MUST build without diagnostics classified as warnings or errors by its
documented toolchain configuration.

---

# Part XVIII — Definition of Done

## 86. MiniVM 1.0 completion checklist

MiniVM 1.0 is complete only when all of the following are true:

### Core

* [ ] The core builds without SDL.
* [ ] The core has no SDL dependency.
* [ ] The core contains no platform-specific graphics calls.
* [ ] The core contains no platform-specific keyboard calls.
* [ ] The core contains no platform-specific timer calls.
* [ ] The host interface is implemented.
* [ ] Host initialization rejects missing required operations.
* [ ] The step operation executes exactly one instruction.
* [ ] All defined opcodes are implemented.
* [ ] Undefined opcodes trap.
* [ ] Data stack capacity is 256.
* [ ] Return stack capacity is 256.
* [ ] All stack traps work.
* [ ] Arithmetic wraps to 16 bits.
* [ ] Division and modulo by zero trap.
* [ ] Signed and unsigned comparisons work.
* [ ] Memory is exactly 65,536 bytes.
* [ ] Word values use little-endian order.
* [ ] Unaligned word access works.
* [ ] Invalid word access at `0xFFFF` traps.
* [ ] Invalid cross-device word access traps.
* [ ] Binary loading begins at `0x0100`.
* [ ] Oversized binaries are rejected.
* [ ] MMIO semantics are implemented in the core.
* [ ] Undefined MMIO accesses trap.
* [ ] Access-direction violations trap.

### SDL host

* [ ] The SDL reference host builds.
* [ ] The SDL host opens a window.
* [ ] The SDL host remains responsive.
* [ ] The framebuffer displays at integer scale.
* [ ] Nearest-neighbor presentation is preserved.
* [ ] Printable keyboard input works.
* [ ] Arrow keys work.
* [ ] Escape works.
* [ ] Console input and output work.
* [ ] Monotonic time works.
* [ ] Window closure terminates cleanly.
* [ ] SDL code does not implement MMIO semantics.
* [ ] SDL code does not implement VM instructions.

### Test host

* [ ] The deterministic test host builds without SDL.
* [ ] Console input can be injected.
* [ ] Console output can be observed.
* [ ] Keyboard input can be injected.
* [ ] Framebuffer presentation can be observed.
* [ ] Timer values can be controlled deterministically.
* [ ] Tests open no graphical window.

### Assembler

* [ ] `miniasm` builds.
* [ ] Every instruction mnemonic is supported.
* [ ] Every required directive is supported.
* [ ] Forward labels work.
* [ ] Backward labels work.
* [ ] Constants work.
* [ ] Diagnostics include line numbers.
* [ ] Invalid programs are rejected.

### Programs and tests

* [ ] The complete automated test suite passes.
* [ ] `hello.mvm` works.
* [ ] `arithmetic.mvm` works.
* [ ] `calls.mvm` works.
* [ ] `checkerboard.mvm` works.
* [ ] `keyboard.mvm` works.
* [ ] The documented SDL smoke test passes.

### Documentation

* [ ] `README.md` documents dependencies.
* [ ] `README.md` documents the supported SDL version.
* [ ] `README.md` documents build commands.
* [ ] `README.md` documents execution commands.
* [ ] `README.md` documents keyboard-queue overflow behavior.
* [ ] `SPEC.md` matches this specification.
* [ ] Future ideas are recorded only in `FUTURE.md`.
* [ ] No mandatory component contains unresolved `TODO` or `FIXME` markers.

When every checklist item is complete, MiniVM 1.0 is finished.

---

# Part XIX — Change control

## 87. Frozen scope

This specification is frozen for MiniVM 1.0.

During implementation:

* contradictions may be corrected;
* ambiguous wording may be clarified;
* implementation-neutral details may be made more precise.

The following are not clarifications:

* adding opcodes;
* adding devices;
* changing the stack model;
* adding audio;
* adding color;
* adding a debugger;
* adding a language;
* adding macros;
* changing the binary format;
* adding additional required hosts;
* replacing the host boundary with raw MMIO callbacks.

Such changes belong to a future version or separate project.

Ideas outside MiniVM 1.0 MUST be recorded in:

```text
FUTURE.md
```

They MUST NOT block completion of version 1.0.
