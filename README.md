# CPU Emulator

A software emulator for a custom 16-bit CPU, written in C.

## cpu_emulator.c

Implements `emulate()`, which decodes and executes a single instruction from memory on each call, returning true when it hits a HALT. The CPU state is a struct holding 8 general-purpose registers, a stack pointer, a program counter, two condition flags (N and Z), and a 64 KB flat memory array.

The instruction set covers immediate loads, word and byte memory reads and writes in both direct and register-indirect addressing modes, arithmetic and bitwise operations (ADD, SUB, AND, OR, XOR, right shift) that update the N/Z flags, conditional and unconditional jumps in both direct and indirect forms, direct and indirect subroutine calls with hardware-style return address pushing, stack push/pop, and single-byte stdin/stdout I/O.

Helper functions `load2` and `store2` handle little-endian 16-bit memory access on the flat byte array.

## cpu_emulator_tests.c

Unit tests for every instruction class. Each test function manually encodes instructions into the CPU's memory using `store2`, runs `emulate()` in a loop, and asserts on the resulting register values, memory contents, flags, PC, and SP. Tests cover SET, LOAD (direct/indirect, word/byte), STORE (direct/indirect, word/byte), COPY (register-to-register and register-to-SP), all ALU operations and flag behavior, direct and indirect conditional jumps including taken and not-taken cases, CALL and RET with stack verification, IN, PUSH/POP, and a regression suite for conditional branch edge cases.
