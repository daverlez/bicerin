#pragma once
#include <cstdint>
#include <array>
#include <stdexcept>
#include <iostream>

#include <mmu/mmu.h>

class Cpu {
public:
    struct Registers {
        uint8_t a{0x00};
        uint8_t b{0x00};
        uint8_t c{0x00};
        uint8_t d{0x00};
        uint8_t e{0x00};
        uint8_t f{0x00};
        uint8_t h{0x00};
        uint8_t l{0x00};
        uint16_t sp{0x0000};
        uint16_t pc{0x0000};

        [[nodiscard]] uint16_t get_af() const { return (a << 8) | f; }
        [[nodiscard]] uint16_t get_bc() const { return (b << 8) | c; }
        [[nodiscard]] uint16_t get_de() const { return (d << 8) | e; }
        [[nodiscard]] uint16_t get_hl() const { return (h << 8) | l; }
        [[nodiscard]] uint16_t get_sp() const { return sp; }

        void set_af(uint16_t val) { a = (val & 0xFF00) >> 8; f = (val & 0x00F0); }
        void set_bc(uint16_t val) { b = (val & 0xFF00) >> 8; c = (val & 0x00FF); }
        void set_de(uint16_t val) { d = (val & 0xFF00) >> 8; e = (val & 0x00FF); }
        void set_hl(uint16_t val) { h = (val & 0xFF00) >> 8; l = (val & 0x00FF); }
        void set_sp(uint16_t val) { sp = val; }

        enum Flag : uint8_t {
            Z = 1 << 7,
            N = 1 << 6,
            H = 1 << 5,
            C = 1 << 4
        };

        bool get_flag(Flag flag) const {
            return (f & flag) != 0;
        }

        void set_flag(Flag flag, bool value) {
            if (value)
                f |= flag;
            else
                f &= ~flag;
        }
    };

    enum class BootMode { BootRom, SkipBootRom };

    Cpu(Mmu& mmu);
    ~Cpu() = default;

    void reset(BootMode mode);
    uint8_t tick();

    [[nodiscard]] Registers get_registers() const {return registers_; };
    void set_registers(const Registers& registers) { registers_ = registers; }

private:
    Registers registers_;
    Mmu& mmu_;

    uint8_t  fetch8();
    uint16_t fetch16();

    using InstructionHandler = uint8_t (Cpu::*)();
    std::array<InstructionHandler, 256> instructions_;

    uint8_t unimplemented_instruction();
    void build_instruction_table();

    /**************************
     * Block 0 (see Pan Docs) *
     **************************/

                                            uint8_t nop();
    template <void (Cpu::Registers::*Setter)(uint16_t)>
                                            uint8_t ld_r16_imm16();
    template <uint16_t (Cpu::Registers::*Getter)() const>
                                            uint8_t ld_r16mem_a();
                                            uint8_t ld_hli_a();
                                            uint8_t ld_hld_a();
    template <uint16_t (Cpu::Registers::*Getter)() const>
                                            uint8_t ld_a_r16mem();
                                            uint8_t ld_a_hli();
                                            uint8_t ld_a_hld();
                                            uint8_t ld_imm16_sp();
    template <uint16_t (Cpu::Registers::*Getter)() const,
              void (Cpu::Registers::*Setter)(uint16_t)>
                                            uint8_t inc_r16();
    template <uint16_t (Cpu::Registers::*Getter)() const,
              void (Cpu::Registers::*Setter)(uint16_t)>
                                            uint8_t dec_r16();
    template <uint16_t (Cpu::Registers::*Getter)() const>
                                            uint8_t add_hl_r16();
    template <uint8_t Cpu::Registers::*Reg> uint8_t inc_r8();
                                            uint8_t inc_hl();
    template <uint8_t Cpu::Registers::*Reg> uint8_t dec_r8();
                                            uint8_t dec_hl();
    template <uint8_t Cpu::Registers::*Reg> uint8_t ld_r8_imm8();
                                            uint8_t ld_hl_imm8();
                                            uint8_t rlca();
                                            uint8_t rrca();
                                            uint8_t rla();
                                            uint8_t rra();
                                            uint8_t daa();
                                            uint8_t cpl();
                                            uint8_t scf();
                                            uint8_t ccf();
                                            uint8_t jr_imm8();
    template <Cpu::Registers::Flag Flag, bool ExpectedState>
                                            uint8_t jr_cond_imm8();

    /**************************
     * Block 1 (see Pan Docs) *
     **************************/

    template <uint8_t Cpu::Registers::*Dst,
              uint8_t Cpu::Registers::*Src> uint8_t ld_r8_r8();
    template <uint8_t Cpu::Registers::*Dst> uint8_t ld_r8_hl();
    template <uint8_t Cpu::Registers::*Src> uint8_t ld_hl_r8();

    /*******************************************
     * ALU on A (Blocks 2 and 3, see Pan Docs) *
     *******************************************/

    // The operation is a free function in cpu.cpp, the template says where the operand comes from
    using AluOp = void (*)(Registers&, uint8_t);
    template <AluOp Op, uint8_t Cpu::Registers::*Reg>
                                            uint8_t alu_a_r8();
    template <AluOp Op>                     uint8_t alu_a_hl();
    template <AluOp Op>                     uint8_t alu_a_imm8();

    /**************************
     * Block 2 (see Pan Docs) *
     **************************/

    template <uint8_t Cpu::Registers::*Reg> uint8_t sub_a_r8();
                                            uint8_t sub_a_hl();
    template <uint8_t Cpu::Registers::*Reg> uint8_t sbc_a_r8();
                                            uint8_t sbc_a_hl();
    template <uint8_t Cpu::Registers::*Reg> uint8_t and_a_r8();
                                            uint8_t and_a_hl();
    template <uint8_t Cpu::Registers::*Reg> uint8_t xor_a_r8();
                                            uint8_t xor_a_hl();
    template <uint8_t Cpu::Registers::*Reg> uint8_t or_a_r8();
                                            uint8_t or_a_hl();
    template <uint8_t Cpu::Registers::*Reg> uint8_t cp_a_r8();
                                            uint8_t cp_a_hl();

    /**************************
     * Block 3 (see Pan Docs) *
     **************************/
                                            uint8_t sub_a_imm8();
                                            uint8_t sbc_a_imm8();
                                            uint8_t and_a_imm8();
                                            uint8_t xor_a_imm8();
                                            uint8_t or_a_imm8();
                                            uint8_t cp_a_imm8();
};


