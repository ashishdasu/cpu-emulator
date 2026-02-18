/*
 * Author: Ashish Dasu
 * file:   cpu_emulator_tests.c
 * description: unit tests for the 16-bit CPU emulator
 */

#include <stdio.h>
#include <assert.h>

#include "lab1.h"

/* these functions are already provided in cpu_emulator.c
 */
extern void store2(struct cpu *cpu, uint16_t data, uint16_t addr);
extern uint16_t load2(struct cpu *cpu, uint16_t addr);

/* set all registers, flags, and memory to zero
 */
void zerocpu(struct cpu *cpu)
{
    cpu->Z = cpu->N = 0;
    cpu->PC = cpu->SP = 0;
    for (int i = 0; i < 8; i++)
        cpu->R[i] = 0;
    memset(cpu->memory, 0, 64*1024);
}

/* 0000 : 5073      : ADD R3 + R6 -> R1
 */
void test1(struct cpu *cpu)
{
    zerocpu(cpu);
    cpu->R[3] = 5;
    cpu->R[6] = 10;
    store2(cpu, 0x5073, 0);

    int val = emulate(cpu);
    assert(val == 0);
    assert(cpu->R[1] == 15);
}

/* 0002 : 3402 0008 : STORE.B R2 -> *0x0008
 */
void test2(struct cpu *cpu)
{
    zerocpu(cpu);
    cpu->R[2] = 0x1234;
    store2(cpu, 0x3402, 2);
    store2(cpu, 0x0008, 4);
    cpu->PC = 2;

    int val = emulate(cpu);
    assert(val == 0);
    assert(cpu->R[2] == 0x1234);
    assert(cpu->memory[0x0007] == 0); /* not here */
    assert(cpu->memory[0x0008] == 0x34); /* store single byte here */
    assert(cpu->memory[0x0009] == 0); /* not here */
}

/*
 * START OF MY TESTS
 */

// SET Test
void test_set(struct cpu *cpu) {
	zerocpu(cpu);

	// SET R3 = 0x1234
	uint16_t opc1 = 0x1003;
	// Storing 2 byte integer.
	store2(cpu, 0x1234, cpu->PC+2);
	// Storing instruction.
	store2(cpu, opc1, cpu->PC);
	bool halted = emulate(cpu);

	// SET R3 = 0xABCD. Testing overwrite
	store2(cpu, 0xABCD, cpu->PC+2);
	store2(cpu, opc1, cpu->PC);

	halted = emulate(cpu);

	assert(cpu->R[3] == 0xABCD);
	assert(halted == false);
	// Assert PC overwritten
	assert(cpu->PC == 8);

	printf("SET tests passed.\n\n");
}


// LOAD Test
void test_load(struct cpu *cpu) {
	zerocpu(cpu);

	// Initial values
	// storing word at 0x4000
	store2(cpu, 0xAA55, 0x4000);

	// R5 location
	cpu->R[5] = 0x4200;
	// Storing 0xBEEF at 0x4200
	store2(cpu, 0xBEEF, 0x4200);

	// Doing similar to R6, but with a byte
	cpu->R[6] = 0x4300;
	cpu->memory[0x4300] = 0x77;

	// Manual PC incrementer
	uint16_t a = 0;

	// LOAD R0 <- *0x4000 (direct word)
	store2(cpu, 0x2000, a);
	a+=2;
	store2(cpu, 0x4000, a);
	a+=2;

	// LOAD.B R1 <- *0x4001 (direct byte)
	// 0x2000 opcode + 0x0400 byte flag + 0x0001 R1 destination
	store2(cpu, 0x2401, a);
	a+=2;
	//
	store2(cpu, 0x4001, a);
	a+=2;

	// LOAD R2 <- *R5 (indirect word)
	// 0x2000 opcode + 0x0800 indirect flag + (5<<3) R5 base + 0x0002 R2 dest
	store2(cpu, 0x282A, a);
	a+=2;

	// LOAD.B R3 <- *R6 (indirect byte)
	// 0x2000 opcode + (0x0800 + 0x0400) indirect byte flags + 6<<3 R6 base + 0x0003 R3 dest
	store2(cpu, 0x2C33, a);
	a+=2;

	// HALT
	store2(cpu, 0xF000, a);

	while(1) {
		if (emulate(cpu)) {
			break;
		}
	}

	assert(cpu->R[0] == 0xAA55);
	assert((cpu->R[1] & 0xFF) == 0xAA); // High byte of 0xAA55
	assert(cpu->R[2] == 0xBEEF);
	assert((cpu->R[3] & 0xFF) == 0x77);

	printf("LOAD tests passed.\n\n");
}


// Test STORE
void test_store(struct cpu *cpu) {
	zerocpu(cpu);

	cpu->R[0] = 0xFACE;
	cpu->R[1] = 0x00EF;
	cpu->R[2] = 0x1234;
	cpu->R[3] = 0x0042;
	cpu->R[5] = 0x1100;
	cpu->R[6] = 0x1200;

	uint16_t a = 0;

	// STORE R0 -> *0x1000 (direct word)
	// Storing 0x3000 opcode + 0x0000 R0
	store2(cpu, 0x3000, a);
	a+=2;
	store2(cpu, 0x1000, a);
	a+=2;

	// STORE.B R1 -> *0x1002 (direct byte)
	// 0x3000 opcode + 0x0400 byte flag + 0x0001 R1
	store2(cpu, 0x3401, a);
	a+=2;
	store2(cpu, 0x1002, a);
	a+=2;

	// STORE R2 -> *R5 (indirect word)
	// 0x3000 + 0x0800 + (5<<3) + 0x0002
	store2(cpu, 0x382A, a);
	a+=2;

	// STORE.B R3 -> *R6 (indirect byte)
	// 0x3000 + 0x0800 + 0x0400 + (6<<3) + 0x0003
	store2(cpu, 0x3C33, a);
	a+=2;

	// HALT
	store2(cpu, 0xF000, a);

	while(1) {
		if (emulate(cpu)) {
			break;
		}
	}

	assert(load2(cpu, 0x1000));
	assert(cpu->memory[0x1002] == 0xEF); // byte
	assert(load2(cpu, 0x1100) == 0x1234);
	assert(cpu->memory[0x1200] == 0x42); // byte

	printf("STORE tests passed.\n\n");
}

void test_copy(struct cpu *cpu) {
    zerocpu(cpu);

    // Initial values.
    cpu->R[5] = 0xBEEF;
    cpu->R[1] = 0x1234;
    cpu->SP   = 0xFACE;

    uint16_t a = 0;

    // COPY R2 <- R5
    // 0x4000 opcode + (2<<4) + 5 = 0x4025)
    store2(cpu, 0x4025, a);
    a += 2;

    // COPY SP <- R1  (d=8, s=1 → 0x4000 | (8<<4) | 1 = 0x4081)
    store2(cpu, 0x4081, a);
    a += 2;

    // COPY R7 <- SP  (d=7, s=8)
    // 0x4000 + (7<<4) + 8
    store2(cpu, 0x4078, a);
    a += 2;

    // COPY SP <- SP  (d=8, s=8)
    // 0x4000 + (8<<4) + 8
    store2(cpu, 0x4088, a);
    a += 2;

    // HALT
    store2(cpu, 0xF000, a);

    while (!emulate(cpu)) {}

    assert(cpu->R[2] == 0xBEEF);  // R2 <- R5
    assert(cpu->SP == 0x1234);  // SP <- R1
    assert(cpu->R[7] == 0x1234);  // R7 <- SP (updated)
    assert(cpu->SP == 0x1234);  // SP <- SP should be unchanged

    printf("COPY tests passed.\n\n");
}

// ALU Test
void test_alu(struct cpu *cpu) {
	zerocpu(cpu);

	// Initial values
	cpu->R[0] = 5;
	cpu->R[1] = 10;
	cpu->R[3] = 7;
	cpu->R[4] = 0x1234;
	cpu->R[5] = 0x1234;
	cpu->R[6] = 0x8000;
	cpu->R[2] = 0x0001;

	uint16_t a = 0;

	// ADD R7 = R0 + R1
	// 0x5000 + (0<<9) + (3<<6) + (1<<3) + 0 = 0x51C8
	store2(cpu, 0x51C8, a);
	a += 2;
	emulate(cpu);
	assert(cpu->R[7] == 15);

	// ADDI R0 = R3 + 5
	// 0x5000 + (1<<9) + (0<<6) + (5<<3) + 3 = 0x522B
	store2(cpu, 0x522B, a);
	a += 2;
	emulate(cpu);
	assert(cpu->R[0] == 12);

	// SUB R1 = R4 - R5
	// 0x5000 + (2<<9) + (1<<6) + (5<<3) + 4 = 0x546C
	store2(cpu, 0x546C, a);
	a += 2;
	emulate(cpu);
	assert(cpu->R[1] == 0x0000); // 0x1234 - 0x1234 = 0
	assert(cpu->Z == 1 && cpu->N == 0);

	// OR R7 = R6 | R2
	// 0x5000 + (5<<9) + (7<<6) + (2<<3) + 6 = 0x5BD6
	store2(cpu, 0x5BD6, a);
	a += 2;
	emulate(cpu);
	assert(cpu->R[7] == 0x8001); // 0x8000 | 0x0001 = 0x8001
	assert(cpu->N == 1 && cpu->Z == 0);

	// HALT
	store2(cpu, 0xF000, a);
	emulate(cpu);

	printf("ALU tests passed.\n\n");
}

// JMP tests
void test_jmp(struct cpu *cpu) {
	zerocpu(cpu);

	uint16_t a = 0;

	// Direct jump always (condition = 0)
	// 0x6000 + (0<<9) = 0x6000
	store2(cpu, 0x6000, a); a += 2;
	store2(cpu, 0x0040, a); a += 2; // target = 0x0040

	// HALT (placed at 0x0040)
	store2(cpu, 0xF000, 0x0040);

	emulate(cpu);
	assert(cpu->PC == 0x0040);

	zerocpu(cpu);

	// Indirect jump (condition = 0 → always)
	// 0x7000 + (0<<8) + R3 = 0x7003
	cpu->R[3] = 0x0060;
	store2(cpu, 0x7003, 0);
	store2(cpu, 0xF000, 0x0060);

	emulate(cpu);
	assert(cpu->PC == 0x0060);

	printf("JMP tests passed.\n\n");
}

// CALL Test (direct + indirect)
void test_call(struct cpu *cpu) {
    zerocpu(cpu);

    // --- direct: CALL 0x0040
    cpu->SP = 0x0200;                // stack starts here
    uint16_t a = 0;
    store2(cpu, 0x8000, a); a += 2;  // CALL direct
    store2(cpu, 0x0040, a); a += 2;  // target
    store2(cpu, 0xF000, 0x0040);     // HALT at target (optional)

    emulate(cpu);                    // execute CALL
    assert(cpu->PC == 0x0040);       // jumped to target
    assert(cpu->SP == 0x01FE);       // pushed return addr
    assert(load2(cpu, cpu->SP) == 0x0004); // ret = old PC + 4

    // --- indirect: CALL *R3
    zerocpu(cpu);
    cpu->SP = 0x0300;
    cpu->R[3] = 0x0060;              // target in R3
    store2(cpu, 0x9003, 0);          // CALL indirect via R3
    store2(cpu, 0xF000, 0x0060);     // HALT at target (optional)

    emulate(cpu);                    // execute CALL
    assert(cpu->PC == 0x0060);       // jumped to *R3
    assert(cpu->SP == 0x02FE);       // pushed return addr
    assert(load2(cpu, cpu->SP) == 0x0002); // ret = old PC + 2

    printf("CALL tests passed.\n\n");
}

// IN/OUT Tests
void test_io(struct cpu *cpu) {
    /* ---- IN test ---- */
    zerocpu(cpu);

    // make a tiny input file containing one byte: 'w' (0x77)
    FILE *tmp_in = fopen("in_test.bin", "wb");
    fputc('w', tmp_in);
    fclose(tmp_in);

    // redirect stdin to that file
    freopen("in_test.bin", "rb", stdin);

    uint16_t a = 0;
    // IN R2   (0xD000 | a=2)
    store2(cpu, 0xD002, a); a += 2;
    // HALT
    store2(cpu, 0xF000, a);

    // run IN, then HALT
    int halted = emulate(cpu);
    assert(halted == 0);
    halted = emulate(cpu);
    assert(halted == 1);

    // R2 should hold 0x0077
    assert(cpu->R[2] == 0x0077);
	printf("IN tests passed.\n\n");
}

// RET Test
void test_ret(struct cpu *cpu) {
    zerocpu(cpu);

    cpu->SP = 0x0200;                // stack starts here
    cpu->PC = 0x0010;                // arbitrary current PC
    store2(cpu, 0x0040, cpu->SP);    // pretend CALL pushed 0x0040
    // RET instruction
    store2(cpu, 0xA000, 0x0010);     // 0xA000 = RET
    // HALT after it
    store2(cpu, 0xF000, 0x0012);

    emulate(cpu);                    // execute RET
    assert(cpu->PC == 0x0040);       // jumped to return address
    assert(cpu->SP == 0x0202);       // stack popped
    printf("RET test passed.\n\n");
}

// Regression tests for JMP_Z, JMP_LT, PUSH R3, JMP_GT
void test_regression_jmp_push(struct cpu *cpu) {
    // 0x0032: JMP_Z *R1, Z=1 : expect PC -> 0x1030
    zerocpu(cpu);
    cpu->PC = 0x0032;
    cpu->R[1] = 0x1030;          // target in R1
    cpu->Z = 1; cpu->N = 0;      // Z=1
    // Encode: opcode=0x7 (indirect), cond=Z(1) in bits 11-9, a=1 -> 0x7000 | (1<<9) | 1 = 0x7201
    store2(cpu, 0x7201, 0x0032);
    emulate(cpu);
    assert(cpu->PC == 0x1030);

    // 0x0032: JMP_LT *R2, N=1 : expect PC -> 0x1030
    zerocpu(cpu);
    cpu->PC = 0x0032;
    cpu->R[2] = 0x1030;          // target in R2
    cpu->Z = 0; cpu->N = 1;      // LT means N=1
    // cond=LT(3) → 0x7000 | (3<<9) | a=2 = 0x7602
    store2(cpu, 0x7602, 0x0032);
    emulate(cpu);
    assert(cpu->PC == 0x1030);

    // 0x0050: PUSH R3, R3=0x1234, SP=0xBFFE : expect PC -> 0x0052
    zerocpu(cpu);
    cpu->PC = 0x0050;
    cpu->SP = 0xBFFE;
    cpu->R[3] = 0x1234;
    // PUSH opcode=0xB, a=3 -> 0xB003
    store2(cpu, 0xB003, 0x0050);
    emulate(cpu);
    assert(cpu->PC == 0x0052);               // must advance by 2
    assert(cpu->SP == 0xBFFC);               // stack grows down by 2
    assert(load2(cpu, 0xBFFC) == 0x1234);    // value pushed

    // 0x0032: JMP_GT *R3, N=0,Z=1 : expect NOT taken -> PC -> 0x0034
    zerocpu(cpu);
    cpu->PC = 0x0032;
    cpu->R[3] = 0x1040;          // some address; should NOT jump there
    cpu->Z = 1; cpu->N = 0;      // Z=1 means NOT GT
    // cond=GT(4) -> 0x7000 | (4<<9) | a=3 = 0x7803
    store2(cpu, 0x7803, 0x0032);
    emulate(cpu);
    assert(cpu->PC == 0x0034);   // fell through (skip 1-word insn)

    printf("regression_jmp_push passed\n\n");
}



char memory[64*1024];
struct cpu cpu;

int main(int argc, char **argv)
{
	/*
    test1(&cpu);
    test2(&cpu);
	*/

	printf("Testing SET...\n");
	test_set(&cpu);
	printf("Testing LOAD...\n");
	test_load(&cpu);
	printf("Testing STORE...\n");
	test_store(&cpu);
	printf("Testing COPY...\n");
	test_copy(&cpu);
	printf("Testing ALU...\n");
	test_alu(&cpu);
	printf("Testing JMP...\n");
	test_jmp(&cpu);
	printf("Testing CALL...\n");
	test_call(&cpu);
	printf("Testing IN/OUT...\n");
	test_io(&cpu);
	printf("Testing RET...\n");
	test_ret(&cpu);
	printf("Testing regression...\n");
	test_regression_jmp_push(&cpu);


    printf("all tests PASS\n");
}
