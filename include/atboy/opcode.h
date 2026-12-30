/**
 * @file opcode.h
 *
 * @brief Exposes AtBoy's opcode extraction and execution functionality.
 */

#ifndef _ATBOY_OPCODE_H
#define _ATBOY_OPCODE_H

#include "atboy/system.h"

enum r8code {
    RCODE_NONE = -1,
    RCODE_B = 0,
    RCODE_C = 1,
    RCODE_D = 2,
    RCODE_E = 3,
    RCODE_H = 4,
    RCODE_L = 5,
    RCODE_HLIND = 6,
    RCODE_A = 7,
};

enum r16code {
    RRCODE_NONE = -1,
    RRCODE_BC = 0,
    RRCODE_DE = 1,
    RRCODE_HL = 2,
    RRCODE_SP = 3,
};

#define OPCODE_SRC_R8CODE(op) (enum r8code)((op & 0x38) >> 3)
#define OPCODE_DST_R8CODE(op) (enum r8code)((op & 0x07) >> 0)

/**
 * @brief Reads the next opcode and immediate arguments, if any
 *
 * @details Treats the u8 pointed to by pc as an executable opcode. Pc is
 * advanced once for this opcode, and once again for any additional argument as
 * denoted by the opcodes table.
 *
 * @param[in] atboy The gameboy context instance to use
 *
 * @param[out] atboy->opcode The opcode read
 * @param[out] atboy->args The immediate arguments read from the binary, if any
 */
extern void atboy_read_opcode(struct atboy_system *atboy);

/**
 * @brief HALTS the CPU, performing the HALT bug if needed
 *
 * @details See [this link](https://gbdev.io/pandocs/halt.html) and [this
 * link](https://github.com/nitro2k01/little-things-gb/tree/main/double-halt-cancel)
 * for more information on the HALT instruction and its bug. It is annoyingly
 * in-depth.
 *
 * @param[in] atboy The gameboy context instance to use
 * @param[out] atboy->halt The new halt state of the system
 */
extern void atboy_halt(struct atboy_system *atboy);

/**
 * @brief Executes the opcode in atboy->opcode.
 *
 * @details Executes the gameboy opcode. See the opcode
 * [matrix](https://gbdev.io/gb-opcodes/optables/) and opcode
 * [details](https://rgbds.gbdev.io/docs/v1.0.4/gbz80.7) for more information on
 * the specific opcode operation and its side effects.
 *
 * @param[in] atboy The gameboy context instance to use.
 */
extern void atboy_execute_opcode(struct atboy_system *atboy);

/* memload.c */
/**
 * @brief Loads the data from one 8-bit register to another
 *
 * @details Implementation of mnemonics `LD r8, r8` and `LD [HL], r8`.
 *
 * @param[in] atboy The gameboy context instance to use.
 * @param src The register to read from
 * @param dst The register to save to
 */
extern void atboy_write_r8_r8(struct atboy_system *atboy, enum r8code src,
                              enum r8code dst);

/**
 * @brief Loads a 16-bit register with 16-bit immediate data
 *
 * @details Reads 16-bit immediate, little-endian, and saves it to the 16-bit
 * register denoted by dst. Implementation of mnemonic `LD r16, i16`.
 *
 * @param[in] atboy The gameboy context instance to use.
 * @param dst The 16-bit register to load.
 */
extern void atboy_write_r16_i16(struct atboy_system *atboy, enum r16code dst);

/**
 * @brief Writes register A to the memory address stored in a 16-bit register.
 *
 * @details Implementation of mnemonic `LD [r16], A`.
 *
 * @note When using dst as r16code::RRCODE_HL, HL is used as the indirect, and
 * incremented.
 * @note When using dst as r16code::RRCODE_SP, HL is used as the indirect, and
 * decremented.
 *
 * @param[in] atboy The gameboy context instance to use.
 * @param dst The r16code to use as the indirect.
 */
extern void atboy_write_ind16(struct atboy_system *atboy, enum r16code dst);

/**
 * @brief Writes to register A from the memory address stored in a 16-bit
 * register.
 *
 * @details Implementation of mnemonic `LD A, [r16]`.
 *
 * @see atboy_write_ind16
 */
extern void atboy_load_ind16(struct atboy_system *atboy, enum r16code dst);

/**
 * @brief Writes an 8-bit immediate to an 8-bit register
 *
 * @details Implementation of mnemonic `LD r8, i8`.
 *
 * @note When `high` = 0, `dst` will choose r8 from the following: <br>
 * r16code::RRCODE_BC => B <br>
 * r16code::RRCODE_DE => D <br>
 * r16code::RRCODE_HL => H <br>
 * r16code::RRCODE_SP => [HL] Indirect
 *
 * @note When `high` = 1, `dst` will choose r8 from the following: <br>
 * r16code::RRCODE_BC => C <br>
 * r16code::RRCODE_DE => E <br>
 * r16code::RRCODE_HL => L <br>
 * r16code::RRCODE_SP => A
 *
 * @param[in] atboy The gameboy context instance to use.
 * @param[in] atboy->args The 8-bit immediate to load.
 * @param dst The register to choose.
 * @param high Whether the "high" instruction is used.
 */
extern void atboy_write_r8_i8(struct atboy_system *atboy, enum r16code dst,
                              int high);

/* stack.c */
extern void atboy_push8(struct atboy_system *atboy, uint8_t v);
extern uint8_t atboy_pop8(struct atboy_system *atboy);
extern void atboy_jump(struct atboy_system *atboy);

/**
 * @brief Calls the subroutine at 16-bit absolute address
 *
 * @details Implementation of mnemonic `CALL i16`. Will push the current
 * value of pc onto the stack. No other action is taken, the next CPU step
 * will pull the next opcode from PC.
 *
 * @param[in] atboy The gameboy context instance to use.
 * @param[in] atboy->args The 16-bit immediate address to invoke.
 * @param[in|out] atboy->cpu.regs.sp Decremented twice for both PC bytes.
 * @param[out] atboy->cpu.regs.pc The new PC, always atboy->args.
 */
extern void atboy_call(struct atboy_system *atboy);

/**
 * @brief Retrieves the caller's address from stack into PC
 *
 * @details Implementation of mnemonic `RET`. Will pop the current
 * 16-bit value pointed to by SP into PC.
 *
 * @param[in] atboy The gameboy context instance to use.
 * @param[in|out] atboy->cpu.regs.sp Incrememnted twice for both PC bytes.
 * @param[out] atboy->cpu.regs.pc The new PC, always atboy->args.
 *
 * @see atboy_call
 */
extern void atboy_return(struct atboy_system *atboy);

/* math.c */
extern void atboy_add_r16(struct atboy_system *atboy, enum r16code src);

/**
 * @brief Adds r8 to A
 *
 * @details Uses r8 to add to A. Stores results in A.
 * Calculates A = A + r8
 *
 * @param[in] atboy The gameboy context instance to use.
 * @param[in|out] atboy->cpu.regs.a A, left hand side
 * @param src The r8 of the equation
 *
 * @note Flags Affected: Z N=0 H C
 */
extern void atboy_add_r8(struct atboy_system *atboy, enum r8code src);

/**
 * @brief Adds r8 + Cf to A
 *
 * @details Uses the carry flag and r8 to add to A. Stores results in A.
 * Calculates A = A + (r8 + Cf)
 *
 * @param[in] atboy The gameboy context instance to use.
 * @param[in|out] atboy->cpu.regs.a A, left hand side
 * @param[in] atboy->cpu.regs.f Adds carry flag, if present
 * @param src The r8 of the equation
 *
 * @note Flags Affected: Z N=0 H C
 */
extern void atboy_add_carry_r8(struct atboy_system *atboy, enum r8code src);

/**
 * @brief Subtracts r8 from A
 *
 * @details Uses r8 to subtract from A. Stores results in A.
 * Calculates A = A - r8
 *
 * @param[in] atboy The gameboy context instance to use.
 * @param[in|out] atboy->cpu.regs.a A, left hand side
 * @param src The r8 of the equation
 *
 * @note Flags Affected: Z N=1 H C
 */
extern void atboy_sub_r8(struct atboy_system *atboy, enum r8code src);

/**
 * @brief Subtracts r8 + Cf from A
 *
 * @details Uses the carry flag and r8 to subtract from A. Stores results in A.
 * Calculates A = A - (r8 + Cf)
 *
 * @param[in] atboy The gameboy context instance to use.
 * @param[in|out] atboy->cpu.regs.a A, left hand side
 * @param[in] atboy->cpu.regs.f Subtracts carry flag, if present
 * @param src The r8 of the equation
 *
 * @note Flags Affected: Z N=1 H C
 */
extern void atboy_sub_carry_r8(struct atboy_system *atboy, enum r8code src);

/**
 * @brief Performs A = A & r8
 *
 * @details Calculates bitwose-AND between A and r8, storing the result in A.
 *
 * @param[in] atboy The gameboy context instance to use.
 * @param[in|out] atboy->cpu.regs.a A, left hand side
 * @param src The r8 of the equation
 *
 * @note Flags Affected: Z N=0 H=1 C=0
 */
extern void atboy_and_r8(struct atboy_system *atboy, enum r8code src);

/**
 * @brief Performs A = A ^ r8
 *
 * @details Calculates bitwose-XOR between A and r8, storing the result in A.
 *
 * @param[in] atboy The gameboy context instance to use.
 * @param[in|out] atboy->cpu.regs.a A, left hand side
 * @param src The r8 of the equation
 *
 * @note Flags Affected: Z N=0 H=0 C=0
 */
extern void atboy_xor_r8(struct atboy_system *atboy, enum r8code src);

/**
 * @brief Performs A = A | R8
 *
 * @details Calculates bitwose-OR between A and r8, storing the result in A.
 *
 * @param[in] atboy The gameboy context instance to use.
 * @param[in|out] atboy->cpu.regs.a A, left hand side
 * @param src The r8 of the equation
 *
 * @note Flags Affected: Z N=0 H=0 C=0
 */
extern void atboy_or_r8(struct atboy_system *atboy, enum r8code src);

/**
 * @brief Compares A to r8
 *
 * @details Compares A to r8 by performing A - r8. The result is not stored in
 * A, but the flags are updated as if the subtraction occured.
 *
 * @param[in] atboy The gameboy context instance to use.
 * @param[in|out] atboy->cpu.regs.a A, left hand side
 * @param src The r8 of the equation
 *
 * @note Flags Affected: Z N=1 H C
 * @see atboy_sub_r8
 */
extern void atboy_cp_r8(struct atboy_system *atboy, enum r8code src);

extern void atboy_inc_r16(struct atboy_system *atboy, enum r16code dst);
extern void atboy_dec_r16(struct atboy_system *atboy, enum r16code dst);
extern void atboy_inc_r8(struct atboy_system *atboy, enum r16code dst,
                         int high);
extern void atboy_dec_r8(struct atboy_system *atboy, enum r16code dst,
                         int high);

/* shift.c */
extern void atboy_rlca(struct atboy_system *atboy);
extern void atboy_rrca(struct atboy_system *atboy);

/**
 * @brief Rotates 9-bit C|A structure left by 1
 *
 * @details Rotates 8-bit register A by 1, through C (carry flag).
 * Bit-7 of A rotates into C, and C rotates into bit-0 of A.
 *
 * [C] <═ [b7 <═ b6 <═ ... <═ b1 <═ b0]
 *  ║                                ║
 *  ╚═════> ══════════════════> ═════╝
 *
 * @param[in] atboy->cpu.regs.a 8-bit Register A
 * @param[in] atboy->cpu.regs.f Carry flag
 *
 * @param[out] atboy->cpu.regs.a Result of left-shift by 1
 *
 * @note Flags Affected: Z=0 N=0 H=0 C
 */
extern void atboy_rla(struct atboy_system *atboy);

/**
 * @brief Rotates 9-bit C|A structure right by 1
 *
 * @details Rotates 8-bit register A by 1, through C (carry flag).
 * Bit-0 of A rotates into C, and C rotates into bit-7 of A.
 *
 * [C] ═> [b7 ═> b6 ═> ... ═> b1 ═> b0]
 *  ║                                ║
 *  ╚═════ <══════════════════ <═════╝
 *
 * @param[in] atboy->cpu.regs.a 8-bit Register A
 * @param[in] atboy->cpu.regs.f Carry flag
 *
 * @param[out] atboy->cpu.regs.a Result of right-shift by 1
 *
 * @note Flags Affected: Z=0 N=0 H=0 C
 */
extern void atboy_rra(struct atboy_system *atboy);

/**
 * @brief Adjusts register A to BCD
 *
 * @details Adjusts result of arithmetic expression (which started in BCD) back
 * into BCD.
 *
 * @param[in] atboy->cpu.regs.a Result of arithmetic from BCD operands
 * @param[out] atboy->cpu.regs.a Register value in BCD
 *
 * @note Flags Affected: Z H=0 C
 */
extern void atboy_daa(struct atboy_system *atboy);

#endif
