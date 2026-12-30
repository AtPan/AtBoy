#include "atboy/opcode.h"
#include "atboy/cpu.h"
#include "atboy/system.h"
#include <stdio.h>

#define INVALID_OPX ((uint8_t)0xffu)
#define REG_MOVE(rg, n) atboy->cpu.regs.rg = (typeof(atbpy->cpu.regs.rg))n

/*
 * static const uint8_t opargs[256]
 *
 * Contains the number of extra operand bytes required by opcode x.
 * Usually indicative of immediate data passed as an argument encoded
 * within the binary itself.
 */
static const uint8_t opargs[] = {
    1, 3, 1, 1,   1,   1, 2, 1, 3, 1, 1, 1,   1,   1,   2, 1,
    1, 3, 1, 1,   1,   1, 2, 1, 2, 1, 1, 1,   1,   1,   2, 1,
    2, 3, 1, 1,   1,   1, 2, 1, 2, 1, 1, 1,   1,   1,   2, 1,
    2, 3, 1, 1,   1,   1, 2, 1, 2, 1, 1, 1,   1,   1,   2, 1,

    1, 1, 1, 1,   1,   1, 1, 1, 1, 1, 1, 1,   1,   1,   1, 1,
    1, 1, 1, 1,   1,   1, 1, 1, 1, 1, 1, 1,   1,   1,   1, 1,
    1, 1, 1, 1,   1,   1, 1, 1, 1, 1, 1, 1,   1,   1,   1, 1,
    1, 1, 1, 1,   1,   1, 1, 1, 1, 1, 1, 1,   1,   1,   1, 1,

    1, 1, 1, 1,   1,   1, 1, 1, 1, 1, 1, 1,   1,   1,   1, 1,
    1, 1, 1, 1,   1,   1, 1, 1, 1, 1, 1, 1,   1,   1,   1, 1,
    1, 1, 1, 1,   1,   1, 1, 1, 1, 1, 1, 1,   1,   1,   1, 1,
    1, 1, 1, 1,   1,   1, 1, 1, 1, 1, 1, 1,   1,   1,   1, 1,

    1, 1, 3, 3,   3,   1, 2, 1, 1, 1, 3, 1,   3,   3,   2, 1,
    1, 1, 3, 255, 3,   1, 2, 1, 1, 1, 3, 255, 3,   255, 2, 1,
    2, 1, 1, 255, 255, 1, 2, 1, 2, 1, 3, 255, 255, 255, 2, 1,
    2, 1, 1, 1,   255, 1, 2, 1, 2, 1, 3, 1,   255, 255, 2, 1,
};

void atboy_read_opcode(struct atboy_system *atboy) {
    atboy->bus.A = atboy->cpu.regs.pc;
    atboy_read_u8(&atboy->bus);
    uint8_t op = atboy->bus.D;
    uint8_t args = opargs[op];

    atboy->opcode = op;
    atboy->args = 0;

    // HALT BUG
    if (!atboy->cpu.holdpc)
        atboy->cpu.regs.pc++;
    else
        atboy->cpu.holdpc = 0;

    for (unsigned int i = 0; i < args - 1u; i++) {
        atboy->bus.A = atboy->cpu.regs.pc;
        atboy_read_u8(&atboy->bus);
        atboy->args |= (uint16_t)(atboy->bus.D << (8 * i));
        atboy->cpu.regs.pc++;
    }
}

#define WRITE8(a, v)                                                           \
    do {                                                                       \
        atboy->bus.A = (uint16_t)(a);                                          \
        atboy->bus.D = (uint8_t)(v);                                           \
        atboy_write_u8(&atboy->bus);                                           \
    } while (0)

#define READ8(a)                                                               \
    ({                                                                         \
        uint8_t __tmp;                                                         \
        atboy->bus.A = (uint16_t)(a);                                          \
        atboy_read_u8(&atboy->bus);                                            \
        __tmp = atboy->bus.D;                                                  \
        __tmp;                                                                 \
    })

#define REG(r) (atboy->cpu.regs.r)

void atboy_execute_opcode(struct atboy_system *atboy) {
    uint8_t op = atboy->opcode;
    uint8_t low_nib = op & 0x0F;
    uint8_t high_nib = (uint8_t)((op & 0xF0u) >> 4);

    /*
     * Opcodes can be grouped into "families" by either their high or low
     * nibble.
     *
     * High Nibbles $4X-$7X are all load operations (mnemonic `LD r8,
     * r8`, or `LD [HL], r8`) with the exception of HALT ($76), which is handled
     * specifically by `atboy_write_r8_r8`.
     *
     * High Nibbles $8X-$BX are all math/bit-logic operations. This family holds
     * all addition, subtraction, bitwise-AND/OR/XOR, compare (which just
     * updates the flags as the subtraction operation, without saving the
     * result), and add+carry/sub+carry.
     *
     * High Nibbles $0X-$3X are tricky, as these are grouped by their Low Nibble
     * (mostly). Low Nibble $X1 is `LD r16, i16` for example. Low Nibbles
     * $X6/$XE is `LD r8, i8` and `LD [HL], i8`. The registers used are split
     * across both low nibbles. However, Low Nibble $X0 is completely unique,
     * with a NOP, STOP, and two conditional jumps.
     *
     * High Nibbles $CX-$FX are the trickies, as these have the least vertical
     * families and invalid opcodes. For example, opcode $D3 does not exist.
     */
    switch (high_nib) {
    case 0x00:
    case 0x01:
    case 0x02:
    case 0x03:
        switch (low_nib) {
        case 0x00: // To unique, handle independently
            // NOP
            if (op == 0x00) {
                return;
            }
            // STOP
            if (op == 0x10) {
                atboy->stop = ~atboy->stop;
                atboy->bus.ioregs.timer.DIV = 0;
                return;
            }
            // JR NZ, e8
            if (op == 0x20) {
                if ((atboy->cpu.regs.f & ATBOY_ZERO_FLAG) == 0) {
                    atboy_jump(atboy);
                }
                return;
            }
            // JR NC, e8
            if ((atboy->cpu.regs.f & ATBOY_CARRY_FLAG) == 0) {
                atboy_jump(atboy);
            }
            break;
        case 0x01: // LD (16-bit)
            atboy_write_r16_i16(atboy, high_nib);
            break;
        case 0x02: // LD [IND], A
            atboy_write_ind16(atboy, high_nib);
            break;
        case 0x03: // INC r16
            atboy_inc_r16(atboy, high_nib);
            break;
        case 0x04: // INC r8
        case 0x0C:
            atboy_inc_r8(atboy, high_nib, low_nib & 8);
            break;
        case 0x05: // DEC r8
        case 0x0D:
            atboy_dec_r8(atboy, high_nib, low_nib & 8);
            break;
        case 0x06: // LD r8, i8
        case 0x0E:
            atboy_write_r8_i8(atboy, high_nib, low_nib & 0x08);
            break;
        case 0x07: // Too unique, handle independently
            // RLCA
            if (op == 0x07) {
                atboy_rlca(atboy);
                return;
            }
            // RLA
            if (op == 0x17) {
                atboy_rla(atboy);
                return;
            }
            // DAA
            if (op == 0x27) {
                atboy_daa(atboy);
                return;
            }
            // SCF
            atboy->cpu.regs.f =
                ATBOY_CARRY_FLAG | (atboy->cpu.regs.f & ATBOY_ZERO_FLAG);
            return;
            break;
        case 0x08: // Too unique, handle, independently
            // LD [i16], SP
            if (op == 0x08) {
                atboy->bus.A = atboy->args;
                atboy->bus.D = (uint8_t)(atboy->cpu.regs.sp & 0x00ff);
                atboy_write_u8(&atboy->bus);
                atboy_read_u8(&atboy->bus);
                atboy->bus.A = atboy->args + 1;
                atboy->bus.D = (uint8_t)((atboy->cpu.regs.sp & 0xff00) >> 8);
                atboy_write_u8(&atboy->bus);
                return;
            }
            // JR e8
            if (op == 0x18) {
                atboy_jump(atboy);
                return;
            }
            // JR Z, e8
            if (op == 0x28 && (atboy->cpu.regs.f & ATBOY_ZERO_FLAG) != 0) {
                atboy_jump(atboy);
                return;
            }
            // JR C, e8
            if ((atboy->cpu.regs.f & ATBOY_CARRY_FLAG) != 0) {
                atboy_jump(atboy);
                return;
            }
            break;
        case 0x09: // ADD HL, r16
            atboy_add_r16(atboy, high_nib);
            break;
        case 0x0A: // LD A, [r16]
            atboy_load_ind16(atboy, high_nib);
            break;
        case 0x0B: // DEC r16
            atboy_dec_r16(atboy, high_nib);
            break;
        case 0x0F: // Too unique, handle independently
            if (op == 0x0F) {
                atboy_rrca(atboy);
                return;
            }
            if (op == 0x1F) {
                atboy_rra(atboy);
                return;
            }
            if (op == 0x2F) {
                atboy->cpu.regs.a = ~atboy->cpu.regs.a;
                atboy->cpu.regs.f |= ATBOY_HCARRY_FLAG | ATBOY_SUB_FLAG;
            }
            if (op == 0x3F) {
                atboy->cpu.regs.f ^= ATBOY_CARRY_FLAG;
                atboy->cpu.regs.f &=
                    (uint8_t)(~(ATBOY_HCARRY_FLAG | ATBOY_SUB_FLAG));
            }
            break;
        default:
            printf("WARNING: Opcode $%02x not supported\n", op);
            break;
        }
        break;
    case 0x04:
    case 0x05:
    case 0x06:
    case 0x07:
        atboy_write_r8_r8(atboy, OPCODE_DST_R8CODE(op), OPCODE_SRC_R8CODE(op));
        break;
    case 0x08:
        switch (low_nib & 0x08) {
        case 0x08:
            atboy_add_carry_r8(atboy, OPCODE_DST_R8CODE(op));
            break;
        default:
            atboy_add_r8(atboy, OPCODE_DST_R8CODE(op));
            break;
        }
        break;
    case 0x09:
        switch (low_nib & 0x08) {
        case 0x08:
            atboy_sub_carry_r8(atboy, OPCODE_DST_R8CODE(op));
            break;
        default:
            atboy_sub_r8(atboy, OPCODE_DST_R8CODE(op));
            break;
        }
        break;
    case 0x0A:
        switch (low_nib & 0x08) {
        case 0x08:
            atboy_xor_r8(atboy, OPCODE_DST_R8CODE(op));
            break;
        default:
            atboy_and_r8(atboy, OPCODE_DST_R8CODE(op));
            break;
        }
        break;
    case 0x0B:
        switch (low_nib & 0x08) {
        case 0x08:
            atboy_cp_r8(atboy, OPCODE_DST_R8CODE(op));
            break;
        default:
            atboy_or_r8(atboy, OPCODE_DST_R8CODE(op));
            break;
        }
        break;
    case 0x0C:
    case 0x0D:
    case 0x0E:
    case 0x0F:
        switch (low_nib) {
        case 0x00: // Too unique, handle independently
            // LDH [a16], A => LD [$FF00+i8], A
            if (op == 0xE0) {
                atboy->bus.A =
                    (uint16_t)0xFF00u + (uint8_t)(atboy->args & 0x00FF);
                atboy->bus.D = atboy->cpu.regs.a;
                atboy_write_u8(&atboy->bus);
                return;
            }
            // LDH A, [a16] => LD A, [$FF00+i8]
            if (op == 0xF0) {
                atboy->bus.A =
                    (uint16_t)0xFF00u + (uint8_t)(atboy->args & 0x00FF);
                atboy_read_u8(&atboy->bus);
                atboy->cpu.regs.a = atboy->bus.D;
                return;
            }
            break;
        case 0x02:
            // LDC [a16], A => LD [$FF00+C], A
            if (op == 0xE2) {
                atboy->bus.A = (uint16_t)0xFF00u + atboy->cpu.regs.c;
                atboy->bus.D = atboy->cpu.regs.a;
                atboy_write_u8(&atboy->bus);
                return;
            }
            // LDC A, [a16] => LD A, [$FF00+C]
            if (op == 0xF2) {
                atboy->bus.A = (uint16_t)0xFF00u + atboy->cpu.regs.c;
                atboy_read_u8(&atboy->bus);
                atboy->cpu.regs.a = atboy->bus.D;
                return;
            }
            break;
        case 0x06: {
            uint8_t c = atboy->cpu.regs.c;
            atboy->cpu.regs.c = (uint8_t)(atboy->args & 0x00FF);
            switch (high_nib) {
            case 0x0C:
                atboy_add_r8(atboy, RCODE_C);
                break;
            case 0x0D:
                atboy_sub_r8(atboy, RCODE_C);
                break;
            case 0x0E:
                atboy_and_r8(atboy, RCODE_C);
                break;
            case 0x0F:
                atboy_or_r8(atboy, RCODE_C);
                break;
            default:
                __builtin_unreachable();
            }
            atboy->cpu.regs.c = c;
            return;
        } break;
        case 0x0A:
            // LD [i16], A
            if (op == 0xEA) {
                atboy->bus.A = atboy->args;
                atboy->bus.D = atboy->cpu.regs.a;
                atboy_write_u8(&atboy->bus);
                return;
            }
            // LD A, [i16]
            if (op == 0xFA) {
                atboy->bus.A = atboy->args;
                atboy_read_u8(&atboy->bus);
                atboy->cpu.regs.a = atboy->bus.D;
                return;
            }
            break;
        case 0x0B:
            // EI
            if (op == 0xFB) {
                atboy->cpu.doubleint = atboy->cpu.regs.pc;
                atboy->cpu.regs.ime = 1;
            }
        case 0x0E: {
            uint8_t c = atboy->cpu.regs.c;
            atboy->cpu.regs.c = (uint8_t)(atboy->args & 0x00FF);
            switch (high_nib) {
            case 0x0C:
                atboy_add_carry_r8(atboy, RCODE_C);
                break;
            case 0x0D:
                atboy_sub_carry_r8(atboy, RCODE_C);
                break;
            case 0x0E:
                atboy_xor_r8(atboy, RCODE_C);
                break;
            case 0x0F:
                atboy_cp_r8(atboy, RCODE_C);
                break;
            default:
                __builtin_unreachable();
            }
            atboy->cpu.regs.c = c;
            return;
        } break;
        }
        break;
    }
}
