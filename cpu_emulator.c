/*
 * Author:      Ashish Dasu
 * file:        cpu_emulator.c
 * description: emulator for a simple 16-bit CPU instruction set
 */

#include <stdio.h>
#include <stdlib.h>

#include "lab1.h"

void store2(struct cpu *cpu, uint16_t data, uint16_t addr) {
    cpu->memory[addr] = data & 0xFF;
    cpu->memory[addr+1] = (data >> 8) & 0xFF;
}

uint16_t load2(struct cpu *cpu, uint16_t addr) {
    return (cpu->memory[addr] | (cpu->memory[addr+1] << 8));
}

static int cond_eval(struct cpu *cpu, int code) {
	switch(code & 7) {
		case 0: return 1;						// JMP
		case 1: return cpu->Z;					// Z
		case 2: return !cpu->Z;					// NZ
		case 3: return cpu->N;					// LT (negative)
		case 4: return (!cpu->N && !cpu->Z);	// GT
		case 5: return (cpu->N || cpu->Z);		// LE
		case 6: return (!cpu->N);				// GE
		default: return 0;
	}
}

uint16_t alu_helper(struct cpu *cpu, uint16_t insn, int a, int b) {
    if ((insn & 0x0E00) == 0x0000) /* ADD */
        return cpu->R[a] + cpu->R[b];

    if ((insn & 0x0E00) == 0x0200) /* ADDI */
        return cpu->R[a] + b;

    if ((insn & 0x0E00) == 0x0400) /* SUB */
        return cpu->R[a] - cpu->R[b];

    if ((insn & 0x0E00) == 0x0600) /* SUBI */
        return cpu->R[a] - b;

    if ((insn & 0x0E00) == 0x0800) /* AND */
        return cpu->R[a] & cpu->R[b];

    if ((insn & 0x0E00) == 0x0A00) /* OR */
        return cpu->R[a] | cpu->R[b];

    if ((insn & 0x0E00) == 0x0C00) /* SHIFT right */
        return cpu->R[a] >> (cpu->R[b] & 0xF);

    if ((insn & 0x0E00) == 0x0E00) /* XOR */
        return cpu->R[a] ^ cpu->R[b];

    return 0;
}


static void set_nz_flags(struct cpu *cpu, uint16_t val) {
    cpu->Z = (val == 0);
    cpu->N = (val & 0x8000) != 0;
}

/* emulate(struct cpu*) - emulate a single instruction
 *     - returns 1 for halt, 0 for no halt
 */
bool emulate(struct cpu *cpu)
{
    uint16_t insn = load2(cpu, cpu->PC);
	// 12-15 bits for instruction. Masking with 0xF
	uint16_t opcode = (insn >> 12) & 0xF;

	switch(opcode) {
		case 0x1: { // SET
			// Will use &7 to get lowest 3 bits (&0000 0000 0000 0111).
			int ra = insn & 7;
		    // Loading 16-bit integer from PC+2 and PC+3
			uint16_t cons = load2(cpu, cpu->PC + 2);
			// cpu struct has array of size 8 for specified 3 bit binary register value.
			cpu->R[ra] = cons;
			// Incrementing PC
			cpu->PC = cpu->PC + 4;
			return false;
		}

		case 0x2: { // LOAD
			int ra = insn & 7;
			// Given fragment for determining 1 vs 2 byte.
			int is_indirect = ((insn & 0x0800) != 0);
			int is_byte = ((insn & 0x0400) != 0);
			// Consistent with load2 memory[addr]
			uint16_t addr;

			// Setting up load from register if low bit in first byte = 1.
			if (is_indirect) {
				int rb = (insn >> 3) & 7;
				// Loading from address specified at Rb
				addr = cpu->R[rb];
				// Incrementing PC 2 bytes
				cpu->PC = cpu->PC + 2;

			} else { // Not indirect so loading immediate value.
				addr = load2(cpu, cpu->PC + 2);
				// Incrementing PC 4 bytes
				cpu->PC = cpu->PC +4;
			}

			// B = 1. Just loading single byte at addr into Ra
			if (is_byte) {
				cpu->R[ra] = cpu->memory[addr];
			}

			else { // Using load2 if B = 0.
				cpu->R[ra] = load2(cpu, addr);
			}

			return false;
		}

		case 0x3: { // STORE
			// This is the opposite of LOAD in a way.
			// Storing what is in Register into memory.
			int ra = insn & 7;
			int is_indirect = ((insn & 0x0800) != 0);
			int is_byte = ((insn & 0x0400) != 0);
			uint16_t addr;

			if (is_indirect) {
				int rb = (insn >> 3) & 7;
				addr = cpu->R[rb];
				cpu->PC = cpu->PC + 2;

			} else {
				addr = load2(cpu, cpu->PC + 2);
				cpu->PC = cpu->PC + 4;
			}

			if (is_byte) {
				cpu->memory[addr] = cpu->R[ra] & 0xFF; // 8-bit
			} else {
				store2(cpu, cpu->R[ra], addr);
			}

			return false;
		}

		case 0x4: { //COPY
			// Source field (lowest 4 bits)
			int s = insn & 0xF;
			// Destination field (next 4 bits)
			int d = (insn >> 4) & 0xF;
			// One of register 0-7 as source
			uint16_t val = cpu->R[s&7];

			// Stack Pointer is source
			if (s == 8) {
				val = cpu->SP;
			}

			// Same logic as with source decision
			if (d == 8) {
				cpu->SP = val;
			} else {
				cpu->R[d & 7] = val;
			}

			// COPY instruction is 2 bytes long
			cpu->PC = cpu->PC + 2;

			return false;
		}

		// ALU
		case 0x5: {
		    int a = insn & 7;
		    int b = (insn >> 3) & 7;
		    int c = (insn >> 6) & 7;

		    uint16_t result = alu_helper(cpu, insn, a, b);

		    cpu->R[c] = result;
		    set_nz_flags(cpu, result);

			cpu->PC += 2;

			return false;
		}

		case 0x6: { // JMP direct with condition in bits 11-9
			int condition = (insn >> 9) & 7;

			// JUMP target address
			uint16_t target = load2(cpu, cpu->PC + 2);

			if (cond_eval(cpu, condition)) {
				cpu->PC = target;

			// Skipping over operand
			} else {
				cpu->PC += 4;
			}

			return false;
		}

		case 0x7: { // JMP indirect with condition in bits 11-9
			int condition = (insn >> 9) & 7;
			int a = insn & 7;

			// JUMP to address in Ra
			if (cond_eval(cpu, condition)) {
				cpu->PC = cpu->R[a];
			} else {
				cpu->PC += 2;
			}

			return false;
		}

		case 0x8: { // CALL direct
			// Return address after two word call.
			uint16_t ret = cpu->PC + 4;
			// Making space on stack
			cpu->SP -= 2;
			// Pushing return address
			store2(cpu, ret, cpu->SP);
			uint16_t target = load2(cpu, cpu->PC + 2);
			// Jump to target
			cpu->PC = target;

			return false;
		}

		case 0x9: { // CALL indirect (register)
			int a = insn & 7;
			// Return address after one word instruction
			uint16_t ret = cpu->PC + 2;
			// Making space on stack
			cpu->SP -= 2;
			store2(cpu, ret, cpu->SP);
			// Jump to *R[a]
			cpu->PC = cpu->R[a];

			return false;
		}

		case 0xA: { // RET
			// Following defined steps.
			uint16_t ret = load2(cpu, cpu->SP);
			cpu->SP += 2;
			cpu->PC = ret;
			return false;
		}

		case 0xB: { // PUSH Ra
			// Following defined steps.
			int a = insn & 7;
			cpu->SP -= 2;
			store2(cpu, cpu->R[a], cpu->SP);
			cpu->PC += 2;
			return false;
		}

		case 0xC: { // POP Ra
			// Following defined steps.
			int a = insn & 7;
			cpu->R[a] = load2(cpu, cpu->SP);
			cpu->SP += 2;
			cpu->PC += 2;
			return false;
		}

		case 0xD: { // IN Ra
			int a = insn & 7;
			// Reading 1 byte from stdin
			int ch = fgetc(stdin);
			// Store byte in Ra
			cpu->R[a] = ch & 0xFF;
			// PC next instruction
			cpu->PC += 2;

			return false;
		}

		case 0xE: { // OUT Ra
			int a = insn & 7;
			// Write 1 byte to stdout
			fputc(cpu->R[a] & 0xFF, stdout);
			// Ensures output hits disk.
			fflush(stdout);
			cpu->PC += 2;

			return false;
		}

		case 0xF: { // HALT
			return true;
		}

		default: // Increment PC to next instruction.
			cpu->PC = (uint16_t)(cpu->PC + 2);
			return false;

	}

}
