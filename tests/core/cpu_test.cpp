#include <gtest/gtest.h>
#include <cpu/cpu.h>
#include <mmu/mmu.h>

class CpuTest : public ::testing::Test {
protected:
    Mmu mmu;
    Cpu cpu;

    CpuTest() : cpu(mmu) {}
    void SetUp() override { cpu.set_registers({.pc = 0x0100}); }
};

TEST_F(CpuTest, Reset) {
    cpu.reset(Cpu::BootMode::SkipBootRom);

    Cpu::Registers registers = cpu.get_registers();
    EXPECT_EQ(registers.a, 0x01);
    EXPECT_EQ(registers.b, 0x00);
    EXPECT_EQ(registers.c, 0x13);
    EXPECT_EQ(registers.d, 0x00);
    EXPECT_EQ(registers.e, 0xD8);
    EXPECT_EQ(registers.f, 0xB0);
    EXPECT_EQ(registers.h, 0x01);
    EXPECT_EQ(registers.l, 0x4D);
    EXPECT_EQ(registers.sp, 0xFFFE);
    EXPECT_EQ(registers.pc, 0x0100);

    // Running the boot ROM: power-on state, starting at 0x0000
    cpu.reset(Cpu::BootMode::BootRom);

    registers = cpu.get_registers();
    EXPECT_EQ(registers.a, 0x00);
    EXPECT_EQ(registers.b, 0x00);
    EXPECT_EQ(registers.c, 0x00);
    EXPECT_EQ(registers.d, 0x00);
    EXPECT_EQ(registers.e, 0x00);
    EXPECT_EQ(registers.f, 0x00);
    EXPECT_EQ(registers.h, 0x00);
    EXPECT_EQ(registers.l, 0x00);
    EXPECT_EQ(registers.sp, 0x0000);
    EXPECT_EQ(registers.pc, 0x0000);
}

TEST_F(CpuTest, SetRegisters) {
    cpu.set_registers({.a = 0x12, .b = 0x34, .c = 0x56, .d = 0x78, .e = 0x9A,
                       .f = 0xB0, .h = 0xCD, .l = 0xEF, .sp = 0xC000, .pc = 0x0200});

    Cpu::Registers registers = cpu.get_registers();
    EXPECT_EQ(registers.a, 0x12);
    EXPECT_EQ(registers.b, 0x34);
    EXPECT_EQ(registers.c, 0x56);
    EXPECT_EQ(registers.d, 0x78);
    EXPECT_EQ(registers.e, 0x9A);
    EXPECT_EQ(registers.f, 0xB0);
    EXPECT_EQ(registers.h, 0xCD);
    EXPECT_EQ(registers.l, 0xEF);
    EXPECT_EQ(registers.sp, 0xC000);
    EXPECT_EQ(registers.pc, 0x0200);

    cpu.set_registers({.pc = 0x0150});

    registers = cpu.get_registers();
    EXPECT_EQ(registers.a, 0x00);
    EXPECT_EQ(registers.b, 0x00);
    EXPECT_EQ(registers.c, 0x00);
    EXPECT_EQ(registers.d, 0x00);
    EXPECT_EQ(registers.e, 0x00);
    EXPECT_EQ(registers.f, 0x00);
    EXPECT_EQ(registers.h, 0x00);
    EXPECT_EQ(registers.l, 0x00);
    EXPECT_EQ(registers.sp, 0x0000);
    EXPECT_EQ(registers.pc, 0x0150);
}

TEST_F(CpuTest, RegisterPairs) {
    Cpu::Registers registers = cpu.get_registers();

    registers.set_af(0x1234);
    registers.set_bc(0x5678);
    registers.set_de(0x9012);
    registers.set_hl(0x3456);

    EXPECT_EQ(registers.a, 0x12);
    EXPECT_EQ(registers.b, 0x56);
    EXPECT_EQ(registers.c, 0x78);
    EXPECT_EQ(registers.d, 0x90);
    EXPECT_EQ(registers.e, 0x12);
    EXPECT_EQ(registers.f, 0x30);
    EXPECT_EQ(registers.h, 0x34);
    EXPECT_EQ(registers.l, 0x56);

    registers.a = 0x01;
    registers.b = 0x02;
    registers.c = 0x03;
    registers.d = 0x04;
    registers.e = 0x05;
    registers.f = 0x60;
    registers.h = 0x07;
    registers.l = 0x08;

    EXPECT_EQ(registers.get_af(), 0x0160);
    EXPECT_EQ(registers.get_bc(), 0x0203);
    EXPECT_EQ(registers.get_de(), 0x0405);
    EXPECT_EQ(registers.get_hl(), 0x0708);
}

TEST_F(CpuTest, Inc_r8_Inc_hl) {
    mmu.write(cpu.get_registers().pc, 0x04);        // INC B
    uint8_t cycles = cpu.tick();

    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().b, 0x01);
    EXPECT_EQ(cpu.get_registers().pc, 0x0101);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));

    for (int i = 0; i < 14; ++i) {
        mmu.write(cpu.get_registers().pc, 0x04);    // INC B
        cpu.tick();
    }
    EXPECT_EQ(cpu.get_registers().b, 0x0F);

    mmu.write(cpu.get_registers().pc, 0x04);
    cpu.tick();

    EXPECT_EQ(cpu.get_registers().b, 0x10);
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));

    mmu.write(0x0000, 0xFF);
    mmu.write(cpu.get_registers().pc, 0x34);        // INC [HL]

    cycles = cpu.tick();

    EXPECT_EQ(cycles, 3);
    EXPECT_EQ(mmu.read(0x0000), 0x00);

    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
}

TEST_F(CpuTest, Ld_r8_r8) {
    mmu.write(cpu.get_registers().pc, 0x0C);    // INC C
    cpu.tick();
    EXPECT_EQ(cpu.get_registers().c, 0x01);

    mmu.write(cpu.get_registers().pc, 0x41);    // LD B, C
    uint8_t cycles = cpu.tick();

    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().b, 0x01);
}

TEST_F(CpuTest, Ld_r8_hl) {
    mmu.write(0x0000, 0xAA);            // Writing 0xAA in address pointed by [HL]

    mmu.write(cpu.get_registers().pc, 0x46);   // LD B, [HL]
    uint8_t cycles = cpu.tick();

    EXPECT_EQ(cycles, 2);
    EXPECT_EQ(cpu.get_registers().b, 0xAA);
}

TEST_F(CpuTest, Ld_hl_r8) {
    mmu.write(cpu.get_registers().pc, 0x04);    // INC B
    cpu.tick();
    mmu.write(cpu.get_registers().pc, 0x04);    // INC B
    cpu.tick();
    EXPECT_EQ(cpu.get_registers().b, 0x02);

    mmu.write(cpu.get_registers().pc, 0x70);    // LD [HL], B
    uint8_t cycles = cpu.tick();

    EXPECT_EQ(cycles, 2);
    EXPECT_EQ(mmu.read(0x0000), 0x02);
}

TEST_F(CpuTest, Dec_r8_Dec_hl) {
    for(int i=0; i<16; ++i) {
        mmu.write(cpu.get_registers().pc, 0x04);    // INC B
        cpu.tick();
    }
    EXPECT_EQ(cpu.get_registers().b, 0x10);

    mmu.write(cpu.get_registers().pc, 0x05);        // DEC B
    uint8_t cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().b, 0x0F);

    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));

    mmu.write(0x0000, 0x01);
    mmu.write(cpu.get_registers().pc, 0x035);       // DEC [HL]
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 3);
    EXPECT_EQ(mmu.read(0x0000), 0x00);
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
}

TEST_F(CpuTest, Ld_r8_imm8) {
    mmu.write(cpu.get_registers().pc, 0x06);            // LD B, imm8
    mmu.write(cpu.get_registers().pc + 1, 0x42); // imm8 = 0x42
    uint8_t cycles = cpu.tick();
    EXPECT_EQ(cycles, 2);
    EXPECT_EQ(cpu.get_registers().b, 0x42);
    EXPECT_EQ(cpu.get_registers().pc, 0x0102);

    mmu.write(cpu.get_registers().pc, 0x36);            // LD [HL], imm8
    mmu.write(cpu.get_registers().pc + 1, 0x99); // imm8 = 0x99
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 3);
    EXPECT_EQ(mmu.read(0x0000), 0x99);
    EXPECT_EQ(cpu.get_registers().pc, 0x0104);
}

TEST_F(CpuTest, Ld_r16_imm16) {
    mmu.write(cpu.get_registers().pc, 0x01);            // LD BC, 0x1234
    mmu.write(cpu.get_registers().pc + 1, 0x34);
    mmu.write(cpu.get_registers().pc + 2, 0x12);

    uint8_t cycles = cpu.tick();
    EXPECT_EQ(cycles, 3);
    EXPECT_EQ(cpu.get_registers().pc, 0x0103);

    EXPECT_EQ(cpu.get_registers().b, 0x12);
    EXPECT_EQ(cpu.get_registers().c, 0x34);
    EXPECT_EQ(cpu.get_registers().get_bc(), 0x1234);
}

TEST_F(CpuTest, Ld_r16mem_a) {
    uint16_t start_pc = cpu.get_registers().pc;

    std::vector<uint8_t> program = {
        // Test 1: LD [BC], A
        0x3E, 0x42,       // LD A, 0x42
        0x01, 0x00, 0xC0, // LD BC, 0xC000
        0x02,             // LD [BC], A

        // Test 2: LD [DE], A
        0x3E, 0x99,       // LD A, 0x99
        0x11, 0x00, 0xD0, // LD DE, 0xD000
        0x12,             // LD [DE], A

        0x3E, 0xAA,       // LD A, 0xAA
        0x21, 0x00, 0x80, // LD HL, 0x8000
        0x22,             // LD [HL+], A

        // Test 4: LD [HL-], A
        0x3E, 0xBB,       // LD A, 0xBB
        0x32              // LD [HL-], A
    };
    for (size_t i = 0; i < program.size(); ++i) mmu.write(start_pc + i, program[i]);

    // Test 1: LD [BC], A
    cpu.tick();
    cpu.tick();
    uint8_t cycles = cpu.tick();
    EXPECT_EQ(cycles, 2);
    EXPECT_EQ(mmu.read(0xC000), 0x42);

    // Test 2: LD [DE], A
    cpu.tick();
    cpu.tick();
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 2);
    EXPECT_EQ(mmu.read(0xD000), 0x99);

    // Test 3: LD [HL+], A
    cpu.tick();
    cpu.tick();
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 2);
    EXPECT_EQ(mmu.read(0x8000), 0xAA);
    EXPECT_EQ(cpu.get_registers().get_hl(), 0x8001);

    // Test 4: LD [HL-], A
    cpu.tick();
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 2);
    EXPECT_EQ(mmu.read(0x8001), 0xBB);
    EXPECT_EQ(cpu.get_registers().get_hl(), 0x8000);
}

TEST_F(CpuTest, Ld_a_r16mem) {
    uint16_t start_pc = cpu.get_registers().pc;

    mmu.write(0xC000, 0x11); // [BC]
    mmu.write(0xD000, 0x22); // [DE]
    mmu.write(0x8000, 0x33); // [HL+]
    mmu.write(0x8001, 0x44); // [HL-]

    std::vector<uint8_t> program = {
        // Test 1: LD A, [BC]
        0x01, 0x00, 0xC0, // LD BC, 0xC000
        0x0A,             // LD A, [BC]

        // Test 2: LD A, [DE]
        0x11, 0x00, 0xD0, // LD DE, 0xD000
        0x1A,             // LD A, [DE]

        // Test 3: LD A, [HL+]
        0x21, 0x00, 0x80, // LD HL, 0x8000
        0x2A,             // LD A, [HL+]

        // Test 4: LD A, [HL-]
        0x3A              // LD A, [HL-]
    };
    for (size_t i = 0; i < program.size(); ++i) mmu.write(start_pc + i, program[i]);

    // Test 1: LD A, [BC]
    cpu.tick();
    uint8_t cycles = cpu.tick();
    EXPECT_EQ(cycles, 2);
    EXPECT_EQ(cpu.get_registers().a, 0x11);

    // Test 2: LD A, [DE]
    cpu.tick();
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 2);
    EXPECT_EQ(cpu.get_registers().a, 0x22);

    // Test 3: LD A, [HL+]
    cpu.tick();
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 2);
    EXPECT_EQ(cpu.get_registers().a, 0x33);
    EXPECT_EQ(cpu.get_registers().get_hl(), 0x8001);

    // Test 4: LD A, [HL-]
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 2);
    EXPECT_EQ(cpu.get_registers().a, 0x44);
    EXPECT_EQ(cpu.get_registers().get_hl(), 0x8000);
}

TEST_F(CpuTest, Ld_imm16_sp) {
    uint16_t pc = cpu.get_registers().pc;

    // LD SP, 0xAABB
    mmu.write(pc, 0x31);
    mmu.write(pc + 1, 0xBB);
    mmu.write(pc + 2, 0xAA);
    cpu.tick();
    EXPECT_EQ(cpu.get_registers().sp, 0xAABB);

    pc = cpu.get_registers().pc;

    // LD 0xC000, SP
    mmu.write(pc, 0x08);
    mmu.write(pc + 1, 0x00);
    mmu.write(pc + 2, 0xC0);

    uint8_t cycles = cpu.tick();
    EXPECT_EQ(cycles, 5);
    EXPECT_EQ(cpu.get_registers().pc, pc + 3);
    EXPECT_EQ(mmu.read(0xC000), 0xBB);
    EXPECT_EQ(mmu.read(0xC001), 0xAA);
}

TEST_F(CpuTest, Inc_r16) {
    uint16_t start_pc = cpu.get_registers().pc;

    std::vector<uint8_t> program = {
        0x01, 0xFF, 0x00, // LD BC, 0x00FF
        0x03              // INC BC
    };
    for (size_t i = 0; i < program.size(); ++i) mmu.write(start_pc + i, program[i]);

    cpu.tick();
    uint8_t cycles = cpu.tick();
    EXPECT_EQ(cycles, 2);
    EXPECT_EQ(cpu.get_registers().get_bc(), 0x0100);
    EXPECT_EQ(cpu.get_registers().f, 0x00);
}

TEST_F(CpuTest, Dec_r16) {
    uint16_t start_pc = cpu.get_registers().pc;

    std::vector<uint8_t> program = {
        0x11, 0x00, 0x01, // LD DE, 0x0100
        0x1B              // DEC DE
    };
    for (size_t i = 0; i < program.size(); ++i) mmu.write(start_pc + i, program[i]);

    cpu.tick();
    uint8_t cycles = cpu.tick();
    EXPECT_EQ(cycles, 2);
    EXPECT_EQ(cpu.get_registers().get_de(), 0x00FF);
    EXPECT_EQ(cpu.get_registers().f, 0x00);
}

TEST_F(CpuTest, Add_hl_r16) {
    uint16_t start_pc = cpu.get_registers().pc;

    std::vector<uint8_t> program = {
        // Test 1: ADD HL, BC (half-carry, no carry)
        0x21, 0xA2, 0x08, // LD HL, 0x08A2
        0x01, 0x5E, 0x08, // LD BC, 0x085E
        0x09,             // ADD HL, BC

        // Test 2: ADD HL, DE (both half-carry and carry)
        0x11, 0x01, 0x00, // LD DE, 0x0001
        0x21, 0xFF, 0xFF, // LD HL, 0xFFFF
        0x19,             // ADD HL, DE

        // Test 3: ADD HL, HL (carry, no half-carry)
        0x21, 0x00, 0xF0, // LD HL, 0xF000
        0x21, 0x00, 0xF0, // LD HL, 0xF000
        0x29              // ADD HL, HL
    };
    for (size_t i = 0; i < program.size(); ++i) mmu.write(start_pc + i, program[i]);

    // Test 1
    cpu.tick();
    cpu.tick();
    uint8_t cycles = cpu.tick();
    EXPECT_EQ(cycles, 2);
    EXPECT_EQ(cpu.get_registers().get_hl(), 0x1100);
    EXPECT_FALSE(cpu.get_registers().f & Cpu::Registers::Flag::N);
    EXPECT_TRUE(cpu.get_registers().f & Cpu::Registers::Flag::H);
    EXPECT_FALSE(cpu.get_registers().f & Cpu::Registers::Flag::C);

    // Test 2
    cpu.tick();
    cpu.tick();
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 2);
    EXPECT_EQ(cpu.get_registers().get_hl(), 0x0000);
    EXPECT_FALSE(cpu.get_registers().f & Cpu::Registers::Flag::N);
    EXPECT_TRUE(cpu.get_registers().f & Cpu::Registers::Flag::H);
    EXPECT_TRUE(cpu.get_registers().f & Cpu::Registers::Flag::C);

    // Test 3
    cpu.tick();
    cpu.tick();
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 2);
    EXPECT_EQ(cpu.get_registers().get_hl(), 0xE000);
    EXPECT_FALSE(cpu.get_registers().f & Cpu::Registers::Flag::N);
    EXPECT_FALSE(cpu.get_registers().f & Cpu::Registers::Flag::H);
    EXPECT_TRUE(cpu.get_registers().f & Cpu::Registers::Flag::C);
}

TEST_F(CpuTest, Rlca) {
    uint16_t start_pc = cpu.get_registers().pc;

    std::vector<uint8_t> program = {
        // Test 1: RLCA (bit 7 wraps around into bit 0 and into C)
        0x3E, 0x80,       // LD A, 0x80
        0x07,             // RLCA

        // Test 2: RLCA (bit 7 clear: C is cleared, bit 0 stays 0)
        0x3E, 0x01,       // LD A, 0x01
        0x07,             // RLCA

        // Test 3: RLCA (Z is always cleared, even when the result is zero)
        0xAF,             // XOR A, A (A = 0x00, Z = 1)
        0x07,             // RLCA

        // Test 4: RLCA (N and H are always cleared)
        0x3E, 0x10,       // LD A, 0x10
        0x06, 0x01,       // LD B, 0x01
        0xB8,             // CP A, B (N = 1, H = 1)
        0x07              // RLCA
    };
    for (size_t i = 0; i < program.size(); ++i) mmu.write(start_pc + i, program[i]);

    // Test 1
    cpu.tick();
    uint8_t cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0x01);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 2
    cpu.tick();
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0x02);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 3
    cpu.tick();
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0x00);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 4
    cpu.tick();
    cpu.tick();
    cpu.tick();
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0x20);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
}

TEST_F(CpuTest, Rrca) {
    uint16_t start_pc = cpu.get_registers().pc;

    std::vector<uint8_t> program = {
        // Test 1: RRCA (bit 0 wraps around into bit 7 and into C)
        0x3E, 0x01,       // LD A, 0x01
        0x0F,             // RRCA

        // Test 2: RRCA (C is not rotated in: bit 7 stays 0, C is cleared)
        0x3E, 0x80,       // LD A, 0x80
        0x0F,             // RRCA

        // Test 3: RRCA (Z is always cleared, even when the result is zero)
        0xAF,             // XOR A, A (A = 0x00, Z = 1)
        0x0F,             // RRCA

        // Test 4: RRCA (N and H are always cleared)
        0x3E, 0x10,       // LD A, 0x10
        0x06, 0x01,       // LD B, 0x01
        0xB8,             // CP A, B (N = 1, H = 1)
        0x0F              // RRCA
    };
    for (size_t i = 0; i < program.size(); ++i) mmu.write(start_pc + i, program[i]);

    // Test 1
    cpu.tick();
    uint8_t cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0x80);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 2
    cpu.tick();
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0x40);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 3
    cpu.tick();
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0x00);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 4
    cpu.tick();
    cpu.tick();
    cpu.tick();
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0x08);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
}

TEST_F(CpuTest, Rla) {
    uint16_t start_pc = cpu.get_registers().pc;

    std::vector<uint8_t> program = {
        // Test 1: RLA (C = 0: bit 7 goes into C, Z is cleared even though the result is zero)
        0xAF,             // XOR A, A (Z = 1, C = 0)
        0x3E, 0x80,       // LD A, 0x80
        0x17,             // RLA

        // Test 2: RLA (C = 1 from Test 1: old C goes into bit 0, C is cleared)
        0x3E, 0x01,       // LD A, 0x01
        0x17,             // RLA

        // Test 3: RLA (C = 1 in and out at the same time, N and H are cleared)
        0x3E, 0x00,       // LD A, 0x00
        0x06, 0x01,       // LD B, 0x01
        0xB8,             // CP A, B (N = 1, H = 1, C = 1)
        0x3E, 0x80,       // LD A, 0x80
        0x17              // RLA
    };
    for (size_t i = 0; i < program.size(); ++i) mmu.write(start_pc + i, program[i]);

    // Test 1
    cpu.tick();
    cpu.tick();
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
    uint8_t cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0x00);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 2
    cpu.tick();
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0x03);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 3
    cpu.tick();
    cpu.tick();
    cpu.tick();
    cpu.tick();
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0x01);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
}

TEST_F(CpuTest, Rra) {
    uint16_t start_pc = cpu.get_registers().pc;

    std::vector<uint8_t> program = {
        // Test 1: RRA (C = 0: bit 0 goes into C, Z is cleared even though the result is zero)
        0xAF,             // XOR A, A (Z = 1, C = 0)
        0x3E, 0x01,       // LD A, 0x01
        0x1F,             // RRA

        // Test 2: RRA (C = 1 from Test 1: old C goes into bit 7, C is cleared)
        0x3E, 0x80,       // LD A, 0x80
        0x1F,             // RRA

        // Test 3: RRA (C = 1 in and out at the same time, N and H are cleared)
        0x3E, 0x00,       // LD A, 0x00
        0x06, 0x01,       // LD B, 0x01
        0xB8,             // CP A, B (N = 1, H = 1, C = 1)
        0x3E, 0x01,       // LD A, 0x01
        0x1F              // RRA
    };
    for (size_t i = 0; i < program.size(); ++i) mmu.write(start_pc + i, program[i]);

    // Test 1
    cpu.tick();
    cpu.tick();
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
    uint8_t cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0x00);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 2
    cpu.tick();
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0xC0);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 3
    cpu.tick();
    cpu.tick();
    cpu.tick();
    cpu.tick();
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0x80);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
}

TEST_F(CpuTest, Daa) {
    uint16_t start_pc = cpu.get_registers().pc;

    std::vector<uint8_t> program = {
        // Test 1: DAA after ADD (low digit above 9: 0x05 + 0x05 = 0x0A -> 0x10)
        0x3E, 0x05,       // LD A, 0x05
        0x06, 0x05,       // LD B, 0x05
        0x80,             // ADD A, B (A = 0x0A)
        0x27,             // DAA

        // Test 2: DAA after ADD (already valid BCD, no adjustment: 0x12 + 0x03 = 0x15)
        0x3E, 0x12,       // LD A, 0x12
        0x06, 0x03,       // LD B, 0x03
        0x80,             // ADD A, B (A = 0x15)
        0x27,             // DAA

        // Test 3: DAA after ADD (half carry: 0x08 + 0x08 = 0x10 -> 0x16)
        0x3E, 0x08,       // LD A, 0x08
        0x06, 0x08,       // LD B, 0x08
        0x80,             // ADD A, B (A = 0x10, H = 1)
        0x27,             // DAA

        // Test 4: DAA after ADD (carry: 0x90 + 0x90 = 0x120 -> 0x80, C stays set)
        0x3E, 0x90,       // LD A, 0x90
        0x06, 0x90,       // LD B, 0x90
        0x80,             // ADD A, B (A = 0x20, C = 1)
        0x27,             // DAA

        // Test 5: DAA after ADD (high digit above 9: 0x50 + 0x50 = 0xA0 -> 0x00, C = 1, Z = 1)
        0x3E, 0x50,       // LD A, 0x50
        0x06, 0x50,       // LD B, 0x50
        0x80,             // ADD A, B (A = 0xA0)
        0x27,             // DAA

        // Test 6: DAA after ADD (both digits adjusted: 0x99 + 0x01 = 0x9A -> 0x00, C = 1, Z = 1)
        0x3E, 0x99,       // LD A, 0x99
        0x06, 0x01,       // LD B, 0x01
        0x80,             // ADD A, B (A = 0x9A)
        0x27,             // DAA

        // Test 7: DAA after SUB (half borrow: 0x10 - 0x01 = 0x0F -> 0x09)
        0x3E, 0x10,       // LD A, 0x10
        0x06, 0x01,       // LD B, 0x01
        0x90,             // SUB A, B (A = 0x0F, N = 1, H = 1)
        0x27,             // DAA

        // Test 8: DAA after SUB (borrow on both digits: 0x00 - 0x01 = 0xFF -> 0x99, C stays set)
        0x3E, 0x00,       // LD A, 0x00
        0x06, 0x01,       // LD B, 0x01
        0x90,             // SUB A, B (A = 0xFF, N = 1, H = 1, C = 1)
        0x27              // DAA
    };
    for (size_t i = 0; i < program.size(); ++i) mmu.write(start_pc + i, program[i]);

    // Test 1
    cpu.tick();
    cpu.tick();
    cpu.tick();
    uint8_t cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0x10);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 2
    cpu.tick();
    cpu.tick();
    cpu.tick();
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0x15);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 3
    cpu.tick();
    cpu.tick();
    cpu.tick();
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0x16);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 4
    cpu.tick();
    cpu.tick();
    cpu.tick();
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0x80);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 5
    cpu.tick();
    cpu.tick();
    cpu.tick();
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0x00);
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 6
    cpu.tick();
    cpu.tick();
    cpu.tick();
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0x00);
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 7
    cpu.tick();
    cpu.tick();
    cpu.tick();
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0x09);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 8
    cpu.tick();
    cpu.tick();
    cpu.tick();
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0x99);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
}

TEST_F(CpuTest, Cpl) {
    uint16_t start_pc = cpu.get_registers().pc;

    std::vector<uint8_t> program = {
        // Test 1: CPL (A is inverted, N and H are set, Z and C stay clear)
        0x3E, 0x35,       // LD A, 0x35
        0xB7,             // OR A, A (Z = 0, N = 0, H = 0, C = 0)
        0x2F,             // CPL

        // Test 2: CPL (Z and C stay set, even though the result is not zero)
        0x3E, 0x80,       // LD A, 0x80
        0x06, 0x80,       // LD B, 0x80
        0x80,             // ADD A, B (A = 0x00, Z = 1, C = 1)
        0x2F              // CPL
    };
    for (size_t i = 0; i < program.size(); ++i) mmu.write(start_pc + i, program[i]);

    // Test 1
    cpu.tick();
    cpu.tick();
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    uint8_t cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0xCA);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 2
    cpu.tick();
    cpu.tick();
    cpu.tick();
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0xFF);
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
}

TEST_F(CpuTest, Scf) {
    uint16_t start_pc = cpu.get_registers().pc;

    std::vector<uint8_t> program = {
        // Test 1: SCF (C is set, N and H are cleared, Z = 0 and A are left alone)
        0x3E, 0x10,       // LD A, 0x10
        0x06, 0x01,       // LD B, 0x01
        0xB8,             // CP A, B (Z = 0, N = 1, H = 1, C = 0)
        0x37,             // SCF

        // Test 2: SCF (C stays set instead of toggling, Z = 1 is left alone)
        0x3E, 0x80,       // LD A, 0x80
        0x06, 0x80,       // LD B, 0x80
        0x80,             // ADD A, B (A = 0x00, Z = 1, C = 1)
        0x37              // SCF
    };
    for (size_t i = 0; i < program.size(); ++i) mmu.write(start_pc + i, program[i]);

    // Test 1
    cpu.tick();
    cpu.tick();
    cpu.tick();
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
    uint8_t cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0x10);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 2
    cpu.tick();
    cpu.tick();
    cpu.tick();
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0x00);
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
}

TEST_F(CpuTest, Ccf) {
    uint16_t start_pc = cpu.get_registers().pc;

    std::vector<uint8_t> program = {
        // Test 1: CCF (C = 0 is flipped to 1, N and H are cleared, Z = 0 and A are left alone)
        0x3E, 0x10,       // LD A, 0x10
        0x06, 0x01,       // LD B, 0x01
        0xB8,             // CP A, B (Z = 0, N = 1, H = 1, C = 0)
        0x3F,             // CCF

        // Test 2: CCF (C = 1 is flipped to 0, Z = 1 is left alone)
        0x3E, 0x80,       // LD A, 0x80
        0x06, 0x80,       // LD B, 0x80
        0x80,             // ADD A, B (A = 0x00, Z = 1, C = 1)
        0x3F              // CCF
    };
    for (size_t i = 0; i < program.size(); ++i) mmu.write(start_pc + i, program[i]);

    // Test 1
    cpu.tick();
    cpu.tick();
    cpu.tick();
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
    uint8_t cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0x10);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 2
    cpu.tick();
    cpu.tick();
    cpu.tick();
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0x00);
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
}

TEST_F(CpuTest, Jr_imm8) {
    uint16_t pc = cpu.get_registers().pc;

    // JR +5
    mmu.write(pc, 0x18);
    mmu.write(pc + 1, 0x05);
    uint8_t cycles = cpu.tick();
    EXPECT_EQ(cycles, 3);
    EXPECT_EQ(cpu.get_registers().pc, 0x0107);

    // JR -6
    pc = cpu.get_registers().pc;
    mmu.write(pc, 0x18);
    mmu.write(pc + 1, 0xFA);
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 3);
    EXPECT_EQ(cpu.get_registers().pc, 0x0103);
}

TEST_F(CpuTest, Jr_cond_imm8) {
    uint16_t pc = cpu.get_registers().pc;

    // JR NZ, +4
    mmu.write(pc, 0x20);
    mmu.write(pc + 1, 0x04);
    uint8_t cycles = cpu.tick();
    EXPECT_EQ(cycles, 3);
    EXPECT_EQ(cpu.get_registers().pc, 0x0106);

    // JR Z, +50
    pc = cpu.get_registers().pc;
    mmu.write(pc, 0x28);
    mmu.write(pc + 1, 0x50);
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 2);
    EXPECT_EQ(cpu.get_registers().pc, 0x0108);
}

TEST_F(CpuTest, Add_a_r8_hl) {
    uint16_t start_pc = cpu.get_registers().pc;
    mmu.write(0x8000, 0x01);

    std::vector<uint8_t> program = {
        // Test 1: ADD A, B (Simple addition, no carry/half-carry)
        0x3E, 0x10,       // LD A, 0x10
        0x06, 0x20,       // LD B, 0x20
        0x80,             // ADD A, B

        // Test 2: ADD A, C (Half carry)
        0x3E, 0x0F,       // LD A, 0x0F
        0x0E, 0x01,       // LD C, 0x01
        0x81,             // ADD A, C

        // Test 3: ADD A, D (Zero, Half-carry, Carry)
        0x3E, 0xFF,       // LD A, 0xFF
        0x16, 0x01,       // LD D, 0x01
        0x82,             // ADD A, D

        // Test 4: ADD A, [HL]
        0x3E, 0x01,       // LD A, 0x01
        0x21, 0x00, 0x80, // LD HL, 0x8000
        0x86              // ADD A, [HL]
    };
    for (size_t i = 0; i < program.size(); ++i) mmu.write(start_pc + i, program[i]);

    // Test 1
    cpu.tick();
    cpu.tick();
    uint8_t cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0x30);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 2
    cpu.tick();
    cpu.tick();
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0x10);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 3
    cpu.tick();
    cpu.tick();
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0x00);
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 4
    cpu.tick();
    cpu.tick();
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 2);
    EXPECT_EQ(cpu.get_registers().a, 0x02);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
}

TEST_F(CpuTest, Adc_a_r8_hl) {
    uint16_t start_pc = cpu.get_registers().pc;
    mmu.write(0x8000, 0x00);

    std::vector<uint8_t> program = {
        // Test 1: ADC A, B (Carry = 0)
        0x3E, 0x10,       // LD A, 0x10
        0x06, 0x20,       // LD B, 0x20
        0x88,             // ADC A, B

        // Test 2: ADC A, C (Carry = 1)
        0x3E, 0xFF,       // LD A, 0xFF
        0x87,             // ADD A, A
        0x3E, 0x10,       // LD A, 0x10
        0x0E, 0x20,       // LD C, 0x20
        0x89,             // ADC A, C

        // Test 3: ADC A, D (Carry = 1, Half-carry trigger)
        0x3E, 0xFF,       // LD A, 0xFF
        0x87,             // ADD A, A
        0x3E, 0x0F,       // LD A, 0x0F
        0x16, 0x00,       // LD D, 0x00
        0x8A,             // ADC A, D

        // Test 4: ADC A, [HL] (Carry = 1, Zero trigger, Overflow trigger)
        0x3E, 0xFF,       // LD A, 0xFF
        0x87,             // ADD A, A
        0x3E, 0xFF,       // LD A, 0xFF
        0x21, 0x00, 0x80, // LD HL, 0x8000
        0x8E              // ADC A, [HL]
    };
    for (size_t i = 0; i < program.size(); ++i) mmu.write(start_pc + i, program[i]);

    // Test 1
    cpu.tick();
    cpu.tick();
    uint8_t cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0x30);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 2
    cpu.tick();
    cpu.tick();
    cpu.tick();
    cpu.tick();
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0x31);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 3
    cpu.tick();
    cpu.tick();
    cpu.tick();
    cpu.tick();
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0x10);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 4
    cpu.tick();
    cpu.tick();
    cpu.tick();
    cpu.tick();
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 2);
    EXPECT_EQ(cpu.get_registers().a, 0x00);
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
}

TEST_F(CpuTest, Sub_a_r8_hl) {
    uint16_t start_pc = cpu.get_registers().pc;
    mmu.write(0x8000, 0x05);

    std::vector<uint8_t> program = {
        // Test 1: SUB A, B (Half carry)
        0x3E, 0x10,       // LD A, 0x10
        0x06, 0x01,       // LD B, 0x01
        0x90,             // SUB A, B

        // Test 2: SUB A, C (Carry, Half carry)
        0x3E, 0x10,       // LD A, 0x10
        0x0E, 0x20,       // LD C, 0x20
        0x91,             // SUB A, C

        // Test 3: SUB A, [HL] (Zero flag)
        0x3E, 0x05,       // LD A, 0x05
        0x21, 0x00, 0x80, // LD HL, 0x8000
        0x96              // SUB A, [HL]
    };
    for (size_t i = 0; i < program.size(); ++i) mmu.write(start_pc + i, program[i]);

    // Test 1
    cpu.tick();
    cpu.tick();
    uint8_t cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0x0F);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 2
    cpu.tick();
    cpu.tick();
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0xF0);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 3
    cpu.tick();
    cpu.tick();
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 2);
    EXPECT_EQ(cpu.get_registers().a, 0x00);
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
}

TEST_F(CpuTest, Sbc_a_r8_hl) {
    uint16_t start_pc = cpu.get_registers().pc;
    mmu.write(0x8000, 0x05);

    std::vector<uint8_t> program = {
        // Test 1: SBC A, B (Carry = 0)
        0x3E, 0x10,       // LD A, 0x10
        0x06, 0x01,       // LD B, 0x01
        0x98,             // SBC A, B

        // Test 2: SBC A, C (Carry = 1)
        0x3E, 0x00,       // LD A, 0x00
        0x0E, 0x01,       // LD C, 0x01
        0x91,             // SUB A, C
        0x3E, 0x10,       // LD A, 0x10
        0x0E, 0x02,       // LD C, 0x02
        0x99,             // SBC A, C

        // Test 3: SBC A, [HL] (Carry = 1, Overflow wrap)
        0x3E, 0x00,       // LD A, 0x00
        0x16, 0x01,       // LD D, 0x01
        0x92,             // SUB A, D
        0x3E, 0x05,       // LD A, 0x05
        0x21, 0x00, 0x80, // LD HL, 0x8000
        0x9E              // SBC A, [HL]
    };
    for (size_t i = 0; i < program.size(); ++i) mmu.write(start_pc + i, program[i]);

    // Test 1
    cpu.tick();
    cpu.tick();
    uint8_t cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0x0F);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 2
    cpu.tick();
    cpu.tick();
    cpu.tick();
    cpu.tick();
    cpu.tick();
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0x0D);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 3
    cpu.tick();
    cpu.tick();
    cpu.tick();
    cpu.tick();
    cpu.tick();
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 2);
    EXPECT_EQ(cpu.get_registers().a, 0xFF);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
}

TEST_F(CpuTest, And_a_r8_hl) {
    uint16_t start_pc = cpu.get_registers().pc;
    mmu.write(0x8000, 0x55);

    std::vector<uint8_t> program = {
        // Test 1: AND A, B (Non-zero result)
        0x3E, 0xFF,       // LD A, 0xFF
        0x06, 0x0F,       // LD B, 0x0F
        0xA0,             // AND A, B

        // Test 2: AND A, C (Zero result)
        0x3E, 0x10,       // LD A, 0x10
        0x0E, 0x01,       // LD C, 0x01
        0xA1,             // AND A, C

        // Test 3: AND A, [HL]
        0x3E, 0xAA,       // LD A, 0xAA
        0x21, 0x00, 0x80, // LD HL, 0x8000
        0xA6              // AND A, [HL]
    };
    for (size_t i = 0; i < program.size(); ++i) mmu.write(start_pc + i, program[i]);

    // Test 1
    cpu.tick();
    cpu.tick();
    uint8_t cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0x0F);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 2
    cpu.tick();
    cpu.tick();
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0x00);
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 3
    cpu.tick();
    cpu.tick();
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 2);
    EXPECT_EQ(cpu.get_registers().a, 0x00);
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
}

TEST_F(CpuTest, Xor_a_r8_hl) {
    uint16_t start_pc = cpu.get_registers().pc;
    mmu.write(0x8000, 0x55);

    std::vector<uint8_t> program = {
        // Test 1: XOR A, B (Non-zero result)
        0x3E, 0xFF,       // LD A, 0xFF
        0x06, 0x0F,       // LD B, 0x0F
        0xA8,             // XOR A, B

        // Test 2: XOR A, A (Zero result)
        0x3E, 0x42,       // LD A, 0x42
        0xAF,             // XOR A, A

        // Test 3: XOR A, [HL] (All bits set)
        0x3E, 0xAA,       // LD A, 0xAA
        0x21, 0x00, 0x80, // LD HL, 0x8000
        0xAE              // XOR A, [HL]
    };
    for (size_t i = 0; i < program.size(); ++i) mmu.write(start_pc + i, program[i]);

    // Test 1
    cpu.tick();
    cpu.tick();
    uint8_t cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0xF0);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 2
    cpu.tick();
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0x00);
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 3
    cpu.tick();
    cpu.tick();
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 2);
    EXPECT_EQ(cpu.get_registers().a, 0xFF);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
}

TEST_F(CpuTest, Or_a_r8_hl) {
    uint16_t start_pc = cpu.get_registers().pc;
    mmu.write(0x8000, 0x55);

    std::vector<uint8_t> program = {
        // Test 1: OR A, B (Non-zero result)
        0x3E, 0x0A,       // LD A, 0x0A
        0x06, 0x05,       // LD B, 0x05
        0xB0,             // OR A, B

        // Test 2: OR A, C (Zero result)
        0x3E, 0x00,       // LD A, 0x00
        0x0E, 0x00,       // LD C, 0x00
        0xB1,             // OR A, C

        // Test 3: OR A, [HL] (All bits set)
        0x3E, 0xAA,       // LD A, 0xAA
        0x21, 0x00, 0x80, // LD HL, 0x8000
        0xB6              // OR A, [HL]
    };
    for (size_t i = 0; i < program.size(); ++i) mmu.write(start_pc + i, program[i]);

    // Test 1
    cpu.tick();
    cpu.tick();
    uint8_t cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0x0F);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 2
    cpu.tick();
    cpu.tick();
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0x00);
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 3
    cpu.tick();
    cpu.tick();
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 2);
    EXPECT_EQ(cpu.get_registers().a, 0xFF);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
}

TEST_F(CpuTest, Cp_a_r8_hl) {
    uint16_t start_pc = cpu.get_registers().pc;
    mmu.write(0x8000, 0x05);

    std::vector<uint8_t> program = {
        // Test 1: CP A, B (A > B, No carry, No half-carry)
        0x3E, 0x20,       // LD A, 0x20
        0x06, 0x10,       // LD B, 0x10
        0xB8,             // CP A, B

        // Test 2: CP A, C (A < C, Carry, Half-carry)
        0x3E, 0x10,       // LD A, 0x10
        0x0E, 0x11,       // LD C, 0x11
        0xB9,             // CP A, C

        // Test 3: CP A, C (A < C, Carry, No half-carry)
        0x3E, 0x01,       // LD A, 0x01
        0x0E, 0x10,       // LD C, 0x10
        0xB9,             // CP A, C

        // Test 4: CP A, [HL] (A == [HL], Zero flag set)
        0x3E, 0x05,       // LD A, 0x05
        0x21, 0x00, 0x80, // LD HL, 0x8000
        0xBE              // CP A, [HL]
    };
    for (size_t i = 0; i < program.size(); ++i) mmu.write(start_pc + i, program[i]);

    // Test 1
    cpu.tick();
    cpu.tick();
    uint8_t cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0x20);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 2
    cpu.tick();
    cpu.tick();
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0x10);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 3
    cpu.tick();
    cpu.tick();
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 1);
    EXPECT_EQ(cpu.get_registers().a, 0x01);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 4
    cpu.tick();
    cpu.tick();
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 2);
    EXPECT_EQ(cpu.get_registers().a, 0x05);
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
}

TEST_F(CpuTest, Add_a_imm8) {
    uint16_t start_pc = cpu.get_registers().pc;

    std::vector<uint8_t> program = {
        // Test 1: ADD A, imm8 (Zero, Half-carry, Carry: 0x3A + 0xC6 = 0x100)
        0x3E, 0x3A,       // LD A, 0x3A
        0xC6, 0xC6,       // ADD A, 0xC6

        // Test 2: ADD A, imm8 (Z, H and C from Test 1 are cleared: 0x12 + 0x34 = 0x46)
        0x3E, 0x12,       // LD A, 0x12
        0xC6, 0x34        // ADD A, 0x34
    };
    for (size_t i = 0; i < program.size(); ++i) mmu.write(start_pc + i, program[i]);

    // Test 1
    cpu.tick();
    uint16_t pc = cpu.get_registers().pc;
    uint8_t cycles = cpu.tick();
    EXPECT_EQ(cycles, 2);
    EXPECT_EQ(cpu.get_registers().pc, pc + 2);
    EXPECT_EQ(cpu.get_registers().a, 0x00);
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 2
    cpu.tick();
    pc = cpu.get_registers().pc;
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 2);
    EXPECT_EQ(cpu.get_registers().pc, pc + 2);
    EXPECT_EQ(cpu.get_registers().a, 0x46);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
}

TEST_F(CpuTest, Adc_a_imm8) {
    uint16_t start_pc = cpu.get_registers().pc;

    std::vector<uint8_t> program = {
        // Test 1: ADC A, imm8 (C = 0: nothing extra is added: 0x12 + 0x34 = 0x46)
        0x3E, 0x12,       // LD A, 0x12
        0xCE, 0x34,       // ADC A, 0x34

        // Test 2: ADC A, imm8 (C = 1 alone overflows: 0xFF + 0x00 + 1 = 0x100, Zero, Half-carry, Carry)
        0x37,             // SCF (C = 1)
        0x3E, 0xFF,       // LD A, 0xFF
        0xCE, 0x00        // ADC A, 0x00
    };
    for (size_t i = 0; i < program.size(); ++i) mmu.write(start_pc + i, program[i]);

    // Test 1
    cpu.tick();
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
    uint16_t pc = cpu.get_registers().pc;
    uint8_t cycles = cpu.tick();
    EXPECT_EQ(cycles, 2);
    EXPECT_EQ(cpu.get_registers().pc, pc + 2);
    EXPECT_EQ(cpu.get_registers().a, 0x46);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 2
    cpu.tick();
    cpu.tick();
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
    pc = cpu.get_registers().pc;
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 2);
    EXPECT_EQ(cpu.get_registers().pc, pc + 2);
    EXPECT_EQ(cpu.get_registers().a, 0x00);
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
}

TEST_F(CpuTest, Sub_a_imm8) {
    uint16_t start_pc = cpu.get_registers().pc;

    std::vector<uint8_t> program = {
        // Test 1: SUB A, imm8 (Half-borrow, Borrow: 0x10 - 0x21 = 0xEF)
        0x3E, 0x10,       // LD A, 0x10
        0xD6, 0x21,       // SUB A, 0x21

        // Test 2: SUB A, imm8 (Zero, H and C from Test 1 are cleared: 0x3E - 0x3E = 0x00)
        0x3E, 0x3E,       // LD A, 0x3E
        0xD6, 0x3E        // SUB A, 0x3E
    };
    for (size_t i = 0; i < program.size(); ++i) mmu.write(start_pc + i, program[i]);

    // Test 1
    cpu.tick();
    uint16_t pc = cpu.get_registers().pc;
    uint8_t cycles = cpu.tick();
    EXPECT_EQ(cycles, 2);
    EXPECT_EQ(cpu.get_registers().pc, pc + 2);
    EXPECT_EQ(cpu.get_registers().a, 0xEF);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 2
    cpu.tick();
    pc = cpu.get_registers().pc;
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 2);
    EXPECT_EQ(cpu.get_registers().pc, pc + 2);
    EXPECT_EQ(cpu.get_registers().a, 0x00);
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
}

TEST_F(CpuTest, Sbc_a_imm8) {
    uint16_t start_pc = cpu.get_registers().pc;

    std::vector<uint8_t> program = {
        // Test 1: SBC A, imm8 (C = 0: nothing extra is subtracted: 0x3B - 0x2A = 0x11)
        0x3E, 0x3B,       // LD A, 0x3B
        0xDE, 0x2A,       // SBC A, 0x2A

        // Test 2: SBC A, imm8 (C = 1: 0x00 - 0xFF - 1 wraps to 0x00, Zero, Half-borrow, Borrow)
        0x37,             // SCF (C = 1)
        0x3E, 0x00,       // LD A, 0x00
        0xDE, 0xFF,       // SBC A, 0xFF

        // Test 3: SBC A, imm8 (C = 1 from Test 2: equal low digits, so the half-borrow comes only from C: 0x3B - 0x0B - 1 = 0x2F)
        0x3E, 0x3B,       // LD A, 0x3B
        0xDE, 0x0B        // SBC A, 0x0B
    };
    for (size_t i = 0; i < program.size(); ++i) mmu.write(start_pc + i, program[i]);

    // Test 1
    cpu.tick();
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
    uint16_t pc = cpu.get_registers().pc;
    uint8_t cycles = cpu.tick();
    EXPECT_EQ(cycles, 2);
    EXPECT_EQ(cpu.get_registers().pc, pc + 2);
    EXPECT_EQ(cpu.get_registers().a, 0x11);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 2
    cpu.tick();
    cpu.tick();
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
    pc = cpu.get_registers().pc;
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 2);
    EXPECT_EQ(cpu.get_registers().pc, pc + 2);
    EXPECT_EQ(cpu.get_registers().a, 0x00);
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 3
    cpu.tick();
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
    pc = cpu.get_registers().pc;
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 2);
    EXPECT_EQ(cpu.get_registers().pc, pc + 2);
    EXPECT_EQ(cpu.get_registers().a, 0x2F);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
}

TEST_F(CpuTest, And_a_imm8) {
    uint16_t start_pc = cpu.get_registers().pc;

    std::vector<uint8_t> program = {
        // Test 1: AND A, imm8 (Zero, H is always set: 0xF0 & 0x0F = 0x00)
        0x3E, 0xF0,       // LD A, 0xF0
        0xE6, 0x0F,       // AND A, 0x0F

        // Test 2: AND A, imm8 (N and C are cleared: 0xAC & 0x0F = 0x0C)
        0x3E, 0x10,       // LD A, 0x10
        0x06, 0x21,       // LD B, 0x21
        0xB8,             // CP A, B (N = 1, H = 1, C = 1)
        0x3E, 0xAC,       // LD A, 0xAC
        0xE6, 0x0F        // AND A, 0x0F
    };
    for (size_t i = 0; i < program.size(); ++i) mmu.write(start_pc + i, program[i]);

    // Test 1
    cpu.tick();
    uint16_t pc = cpu.get_registers().pc;
    uint8_t cycles = cpu.tick();
    EXPECT_EQ(cycles, 2);
    EXPECT_EQ(cpu.get_registers().pc, pc + 2);
    EXPECT_EQ(cpu.get_registers().a, 0x00);
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 2
    cpu.tick();
    cpu.tick();
    cpu.tick();
    cpu.tick();
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
    pc = cpu.get_registers().pc;
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 2);
    EXPECT_EQ(cpu.get_registers().pc, pc + 2);
    EXPECT_EQ(cpu.get_registers().a, 0x0C);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
}

TEST_F(CpuTest, Xor_a_imm8) {
    uint16_t start_pc = cpu.get_registers().pc;

    std::vector<uint8_t> program = {
        // Test 1: XOR A, imm8 (Zero: 0x5A ^ 0x5A = 0x00)
        0x3E, 0x5A,       // LD A, 0x5A
        0xEE, 0x5A,       // XOR A, 0x5A

        // Test 2: XOR A, imm8 (N, H and C are cleared: 0x5A ^ 0xFF = 0xA5)
        0x3E, 0x10,       // LD A, 0x10
        0x06, 0x21,       // LD B, 0x21
        0xB8,             // CP A, B (N = 1, H = 1, C = 1)
        0x3E, 0x5A,       // LD A, 0x5A
        0xEE, 0xFF        // XOR A, 0xFF
    };
    for (size_t i = 0; i < program.size(); ++i) mmu.write(start_pc + i, program[i]);

    // Test 1
    cpu.tick();
    uint16_t pc = cpu.get_registers().pc;
    uint8_t cycles = cpu.tick();
    EXPECT_EQ(cycles, 2);
    EXPECT_EQ(cpu.get_registers().pc, pc + 2);
    EXPECT_EQ(cpu.get_registers().a, 0x00);
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 2
    cpu.tick();
    cpu.tick();
    cpu.tick();
    cpu.tick();
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
    pc = cpu.get_registers().pc;
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 2);
    EXPECT_EQ(cpu.get_registers().pc, pc + 2);
    EXPECT_EQ(cpu.get_registers().a, 0xA5);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
}

TEST_F(CpuTest, Or_a_imm8) {
    uint16_t start_pc = cpu.get_registers().pc;

    std::vector<uint8_t> program = {
        // Test 1: OR A, imm8 (Zero: 0x00 | 0x00 = 0x00)
        0x3E, 0x00,       // LD A, 0x00
        0xF6, 0x00,       // OR A, 0x00

        // Test 2: OR A, imm8 (N, H and C are cleared: 0x50 | 0x05 = 0x55)
        0x3E, 0x10,       // LD A, 0x10
        0x06, 0x21,       // LD B, 0x21
        0xB8,             // CP A, B (N = 1, H = 1, C = 1)
        0x3E, 0x50,       // LD A, 0x50
        0xF6, 0x05        // OR A, 0x05
    };
    for (size_t i = 0; i < program.size(); ++i) mmu.write(start_pc + i, program[i]);

    // Test 1
    cpu.tick();
    uint16_t pc = cpu.get_registers().pc;
    uint8_t cycles = cpu.tick();
    EXPECT_EQ(cycles, 2);
    EXPECT_EQ(cpu.get_registers().pc, pc + 2);
    EXPECT_EQ(cpu.get_registers().a, 0x00);
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 2
    cpu.tick();
    cpu.tick();
    cpu.tick();
    cpu.tick();
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
    pc = cpu.get_registers().pc;
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 2);
    EXPECT_EQ(cpu.get_registers().pc, pc + 2);
    EXPECT_EQ(cpu.get_registers().a, 0x55);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
}

TEST_F(CpuTest, Cp_a_imm8) {
    uint16_t start_pc = cpu.get_registers().pc;

    std::vector<uint8_t> program = {
        // Test 1: CP A, imm8 (A < imm8: Half-borrow, Borrow, A is unchanged)
        0x3E, 0x42,       // LD A, 0x42
        0xFE, 0x43,       // CP A, 0x43

        // Test 2: CP A, imm8 (A == imm8: Zero, H and C from Test 1 are cleared, A is still 0x42)
        0xFE, 0x42        // CP A, 0x42
    };
    for (size_t i = 0; i < program.size(); ++i) mmu.write(start_pc + i, program[i]);

    // Test 1
    cpu.tick();
    uint16_t pc = cpu.get_registers().pc;
    uint8_t cycles = cpu.tick();
    EXPECT_EQ(cycles, 2);
    EXPECT_EQ(cpu.get_registers().pc, pc + 2);
    EXPECT_EQ(cpu.get_registers().a, 0x42);
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));

    // Test 2
    pc = cpu.get_registers().pc;
    cycles = cpu.tick();
    EXPECT_EQ(cycles, 2);
    EXPECT_EQ(cpu.get_registers().pc, pc + 2);
    EXPECT_EQ(cpu.get_registers().a, 0x42);
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::Z));
    EXPECT_TRUE(cpu.get_registers().get_flag(Cpu::Registers::Flag::N));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::H));
    EXPECT_FALSE(cpu.get_registers().get_flag(Cpu::Registers::Flag::C));
}
