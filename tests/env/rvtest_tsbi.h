// rvtest_tsbi.h
// ACT macros that make T-SBI calls and ACT calls from assembly tests.
//
// Copyright (c) 2020-2023. RISC-V International. All rights reserved.
// SPDX-License-Identifier: BSD-3-Clause

#ifndef RVTEST_TSBI_H
#define RVTEST_TSBI_H

#include "tsbi.h"

//==============================================================================
// T-SBI CALLER MACROS FOR ASSEMBLY TESTS
//
// These macros set a0 to the operation code from tsbi.h and ecall. They are ACT
// conveniences, not part of the abstraction-layer interface: a DUT's
// rvmodel_macros.h makes T-SBI calls with li and ecall instead.
//
// Usage in tests:
//   RVTEST_TSBI_GOTO_MMODE              // switch to M-mode, clobbers a0
//   RVTEST_TSBI_GOTO_UMODE              // switch to U-mode, clobbers a0
//   RVTEST_TSBI_ECALL_TEST              // ecall recorded in the trap signature, xEPC in a0
//   RVTEST_TSBI_CSR_ACCESS 0x30002573   // read mstatus into a0
//
// CLOBBERS: a0 (operation code / return value), and a1 in RVTEST_TSBI_CSR_SET/CLEAR/WRITE,
//           which load their imm argument into a1, and in RVTEST_TSBI_GOTO_*, which pass the
//           resume address in a1 (CTP "Mode Switches")
// PRESERVES: all other registers
// PRECONDITION: a0 must be non-zero (it always is during normal test execution)
//==============================================================================

// Switch to M-mode via T-SBI.
// After this macro, the processor is in M-mode and a0 is undefined.
// The S-mode handler forwards a GOTO_MMODE from U, VS or VU to M-mode and then
// resumes here in M-mode with jr a0, which sets ELP when mseccfg.MLPE=1 (Zicfilp).
// So the instruction after the ecall is a 4-byte-aligned lpad 0, which is a no-op
// when the handler returns here with mret instead.
.macro RVTEST_TSBI_GOTO_MMODE
  .option push
  .p2align 2                                     // align the lpad below (c.nop padding if needed)
  .option norvc                                  // ensure consistent code size
  auipc a1, 0                                    // a1 = resume address: the instruction after the ecall
  addi  a1, a1, 16
  li   a0, TSBI_GOTO_MMODE                      // a0 = 1 (GOTO_MMODE operation code)
  ecall                                          // trap to handler; handler sets MPP=M, mrets
  auipc x0, 0                                    // lpad 0: landing pad for the forwarded jr a0
  .option pop
  .set rvtest_body_mode, TSBI_GOTO_MMODE   // the mode the code after this call runs in
.endm

// Switch to S-mode via T-SBI.
// After this macro, the processor is in S-mode and a0 is undefined.
.macro RVTEST_TSBI_GOTO_SMODE
  .option push
  .option norvc                                  // ensure consistent code size
  auipc a1, 0                                    // a1 = resume address: the instruction after the ecall
  addi  a1, a1, 16
  li   a0, TSBI_GOTO_SMODE                      // a0 = 2 (GOTO_SMODE operation code)
  ecall                                          // trap to handler; handler sets MPP=S, mrets
  .option pop
  .set rvtest_body_mode, TSBI_GOTO_SMODE   // the mode the code after this call runs in
.endm

// Switch to U-mode via T-SBI.
// After this macro, the processor is in U-mode and a0 is undefined.
.macro RVTEST_TSBI_GOTO_UMODE
  .option push
  .option norvc                                  // ensure consistent code size
  auipc a1, 0                                    // a1 = resume address: the instruction after the ecall
  addi  a1, a1, 16
  li   a0, TSBI_GOTO_UMODE                      // a0 = 3 (GOTO_UMODE operation code)
  ecall                                          // trap to handler; handler sets MPP=U, mrets
  .option pop
  .set rvtest_body_mode, TSBI_GOTO_UMODE   // the mode the code after this call runs in
.endm

// Test the ecall trap path via T-SBI. The handler records the ecall in the trap
// signature and returns past it. After this macro, a0 contains the address of the
// ecall instruction itself.
.macro RVTEST_TSBI_ECALL_TEST
  .option push
  .option norvc                                  // ensure consistent code size
  li   a0, TSBI_ECALL_TEST                      // a0 = 0x73 (ECALL_TEST operation code)
  ecall                                          // trap to handler; handler records it and reads xEPC into a0
  // a0 now contains the address of the ecall instruction above
  .option pop
.endm

// Execute sfence.vma x0, x0 via T-SBI, for a U-mode test that has set satp through
// TSBI_CSR_WRITE and cannot execute sfence.vma itself. Runs in the S-mode handler when
// one exists, otherwise in the M-mode handler. Clobbers a0.
.macro RVTEST_TSBI_SFENCE_VMA
  .option push
  .option norvc
  li   a0, TSBI_SFENCE_VMA
  ecall
  .option pop
.endm                                         // trap to handler; handler executes sfence.vma
.macro RVTEST_TSBI_LW
  .option push
  .option norvc                                  // ensure consistent code size
  li   a0, TSBI_LW                               // code for lw a0, 0(a1)
  ecall                                          // T-SBI call
  .option pop
.endm

.macro RVTEST_TSBI_LWP4
  .option push
  .option norvc                                  // ensure consistent code size
  li   a0, TSBI_LWP4                             // code for lw a0, 4(a1)
  ecall                                          // T-SBI call
  .option pop
.endm

.macro RVTEST_TSBI_LD
  .option push
  .option norvc                                  // ensure consistent code size
  li   a0, TSBI_LD                               // code for ld a0, 0(a1)
  ecall                                          // T-SBI call
  .option pop
.endm

.macro RVTEST_TSBI_SW
  .option push
  .option norvc                                  // ensure consistent code size
  li   a0, TSBI_SW                               // code for sw a2, 0(a1)
  ecall                                          // T-SBI call
  .option pop
.endm

.macro RVTEST_TSBI_SWP4
  .option push
  .option norvc                                  // ensure consistent code size
  li   a0, TSBI_SWP4                             // code for sw a2, 4(a1)
  ecall                                          // T-SBI call
  .option pop
.endm

.macro RVTEST_TSBI_SD
  .option push
  .option norvc                                  // ensure consistent code size
  li   a0, TSBI_SD                               // code for sd a2, 0(a1)
  ecall                                          // T-SBI call
  .option pop
.endm

// Access a CSR via T-SBI (read, write, or read-modify-write).
//
// Parameters:
//   encoding: the 32-bit RISC-V CSR instruction encoding to execute.
//             The rd field MUST be a0 (x10, register 10) for reads.
//             The rs1 field SHOULD be a1 (x11, register 11) for writes.
//   a1 holds the rs1 value for csrrs/csrrc/csrrw; the caller loads it before the macro.
//
// After this macro, a0 contains the CSR read result (if rd==a0 in encoding).
//
// Example: Read mstatus (CSR 0x300) via csrrs a0, mstatus, x0
//   Encoding: imm[31:20]=0x300, rs1[19:15]=0, funct3[14:12]=010, rd[11:7]=01010, opcode=1110011
//   Binary:   0011_0000_0000_00000_010_01010_1110011 = 0x30002573
//   Usage:    RVTEST_TSBI_CSR_ACCESS 0x30002573
//
// Example: Set mstatus.TVM via csrrs x0, mstatus, a1 (a1 has bit 20 set)
//   Encoding: imm=0x300, rs1=01011(a1), funct3=010, rd=00000(x0), opcode=1110011
//   Binary:   0011_0000_0000_01011_010_00000_1110011 = 0x3005A073
//   Usage:    li a1, (1 << 20)
//             RVTEST_TSBI_CSR_ACCESS 0x3005A073
.macro RVTEST_TSBI_CSR_ACCESS encoding
  .option push
  .option norvc                                  // ensure consistent code size
  li a0, \encoding                               // a0 = CSR instruction encoding (32-bit value)
  ecall                                          // trap to handler; handler executes the matching CSR instr from its table
  // a0 now contains the CSR read result (if rd==a0 in the encoding)
  .option pop
.endm

// CSR access by CSR number: csr is a 12-bit CSR number such as CSR_MIP from encoding.h,
// imm is a constant loaded into a1 with li before the call.
#define RVTEST_TSBI_CSR_SET(csr, imm)    li a1, imm; RVTEST_TSBI_CSR_ACCESS TSBI_CSR_SET(csr)
#define RVTEST_TSBI_CSR_CLEAR(csr, imm)  li a1, imm; RVTEST_TSBI_CSR_ACCESS TSBI_CSR_CLEAR(csr)
#define RVTEST_TSBI_CSR_WRITE(csr, imm)  li a1, imm; RVTEST_TSBI_CSR_ACCESS TSBI_CSR_WRITE(csr)
// write value in a1 to CSR
#define RVTEST_TSBI_CSR_WRITE_A1(csr)       RVTEST_TSBI_CSR_ACCESS TSBI_CSR_WRITE(csr)
// read value from CSR into a0
#define RVTEST_TSBI_CSR_READ(csr)        RVTEST_TSBI_CSR_ACCESS TSBI_CSR_READ(csr)

// Switch to VS-mode via T-SBI. Requires hypervisor extension.
// After this macro, the processor is in VS-mode and a0 is undefined.
.macro RVTEST_TSBI_GOTO_VSMODE
  .option push
  .option norvc                                  // ensure consistent code size
  auipc a1, 0                                    // a1 = resume address: the instruction after the ecall
  addi  a1, a1, 16
  li   a0, TSBI_GOTO_VSMODE                     // a0 = 4 (GOTO_VSMODE operation code)
  ecall                                          // trap to handler; handler sets MPP=S, MPV=1, mrets
  .option pop
  .set rvtest_body_mode, TSBI_GOTO_VSMODE   // the mode the code after this call runs in
.endm

// Switch to VU-mode via T-SBI. Requires hypervisor extension.
// After this macro, the processor is in VU-mode and a0 is undefined.
.macro RVTEST_TSBI_GOTO_VUMODE
  .option push
  .option norvc                                  // ensure consistent code size
  auipc a1, 0                                    // a1 = resume address: the instruction after the ecall
  addi  a1, a1, 16
  li   a0, TSBI_GOTO_VUMODE                     // a0 = 5 (GOTO_VUMODE operation code)
  ecall                                          // trap to handler; handler sets MPP=U, MPV=1, mrets
  .option pop
  .set rvtest_body_mode, TSBI_GOTO_VUMODE   // the mode the code after this call runs in
.endm


// Mode switches for a caller that is known to run in HS-mode (S-mode without H). In a test linked
// with the T-SEE (RVTEST_TSEE_SPLIT), ACT's S-mode runtime switches without a trap: the macro
// jumps to rvtest_goto_from_hs with the operation code in a0 and the resume address in a1, as an
// ecall would pass them. Without the T-SEE, it is the ecall form. Clobbers a0, a1 and a2.
.macro RVTEST_GOTO_SMODE_FROM_HS
#ifdef RVTEST_TSEE_SPLIT
  .option push
  .option norvc
  auipc a1, 0                                    // a1 = resume address: the instruction after the jump
  addi  a1, a1, 16
  li   a0, TSBI_GOTO_SMODE
  jal  x0, rvtest_goto_from_hs
  .option pop
  .set rvtest_body_mode, TSBI_GOTO_SMODE
#else
  RVTEST_TSBI_GOTO_SMODE
#endif
.endm

.macro RVTEST_GOTO_UMODE_FROM_HS
#ifdef RVTEST_TSEE_SPLIT
  .option push
  .option norvc
  auipc a1, 0                                    // a1 = resume address: the instruction after the jump
  addi  a1, a1, 16
  li   a0, TSBI_GOTO_UMODE
  jal  x0, rvtest_goto_from_hs
  .option pop
  .set rvtest_body_mode, TSBI_GOTO_UMODE
#else
  RVTEST_TSBI_GOTO_UMODE
#endif
.endm

.macro RVTEST_GOTO_VSMODE_FROM_HS
#ifdef RVTEST_TSEE_SPLIT
  .option push
  .option norvc
  auipc a1, 0                                    // a1 = resume address: the instruction after the jump
  addi  a1, a1, 16
  li   a0, TSBI_GOTO_VSMODE
  jal  x0, rvtest_goto_from_hs
  .option pop
  .set rvtest_body_mode, TSBI_GOTO_VSMODE
#else
  RVTEST_TSBI_GOTO_VSMODE
#endif
.endm

.macro RVTEST_GOTO_VUMODE_FROM_HS
#ifdef RVTEST_TSEE_SPLIT
  .option push
  .option norvc
  auipc a1, 0                                    // a1 = resume address: the instruction after the jump
  addi  a1, a1, 16
  li   a0, TSBI_GOTO_VUMODE
  jal  x0, rvtest_goto_from_hs
  .option pop
  .set rvtest_body_mode, TSBI_GOTO_VUMODE
#else
  RVTEST_TSBI_GOTO_VUMODE
#endif
.endm


//==============================================================================
// Mode blocks (CTP "Mode Blocks"). RVTEST_RUN_IN enters a block that runs in another mode, and
// RVTEST_RUN_END returns to the mode it was entered from, at the next instruction. The assembler
// tracks the mode of the code (rvtest_body_mode) and the open blocks, so each macro picks the
// mechanism statically: a switch the runtime makes from its own mode (entering a lower block from
// HS-mode, or ending a higher block back from HS-mode) jumps into the runtime without a trap; the
// other direction is an ecall to it. Clobbers a0, a1, a2 and ra.
//
// Prototype limits: blocks between HS-mode and U-mode or VS-mode only.
//==============================================================================
#define RVTEST_CALL_RUN_IN      0x00000080
#define RVTEST_CALL_RUN_END     0x00000084
#define RVTEST_CALL_RUN_END_TO  0x00000088

// Set rvtest_blk_target to the code of a mode name (MMODE 1, SMODE 2, UMODE 3, VSMODE 4, VUMODE 5).
.macro RVTEST_BLK_MODE_CODE mode
  .ifc \mode, MMODE
    .set rvtest_blk_target, TSBI_GOTO_MMODE
  .else
  .ifc \mode, SMODE
    .set rvtest_blk_target, TSBI_GOTO_SMODE
  .else
  .ifc \mode, UMODE
    .set rvtest_blk_target, TSBI_GOTO_UMODE
  .else
  .ifc \mode, VSMODE
    .set rvtest_blk_target, TSBI_GOTO_VSMODE
  .else
  .ifc \mode, VUMODE
    .set rvtest_blk_target, TSBI_GOTO_VUMODE
  .else
    .error "mode blocks take MMODE, SMODE, UMODE, VSMODE or VUMODE"
  .endif
  .endif
  .endif
  .endif
  .endif
.endm

.macro RVTEST_RUN_IN mode, entry
  RVTEST_BLK_MODE_CODE \mode
  .if rvtest_blk_open >= 3
    .error "RVTEST_RUN_IN: mode blocks nest at most three deep"
  .endif
  .if !((rvtest_body_mode == TSBI_GOTO_SMODE && (rvtest_blk_target == TSBI_GOTO_UMODE || rvtest_blk_target == TSBI_GOTO_VSMODE)) || (rvtest_body_mode == TSBI_GOTO_UMODE && rvtest_blk_target == TSBI_GOTO_SMODE))
    .error "RVTEST_RUN_IN: the prototype supports blocks between HS-mode and U-mode or VS-mode only"
  .endif
  .set rvtest_blk_open, rvtest_blk_open + 1
  .if rvtest_blk_open == 1
    .set rvtest_blk_outer1, rvtest_body_mode
  .elseif rvtest_blk_open == 2
    .set rvtest_blk_outer2, rvtest_body_mode
  .else
    .set rvtest_blk_outer3, rvtest_body_mode
  .endif
  .option push
  .option norvc
  .ifb \entry
  li   a2, 0                                     // the block's mode sees the body where the caller does
  .else
  lla  a2, \entry                                // the body as the block's mode sees it
  .endif
  li   a1, rvtest_blk_target
  li   a0, RVTEST_CALL_RUN_IN
  .if rvtest_body_mode == TSBI_GOTO_SMODE
  jal  ra, rvtest_s_call_from_hs                 // HS-mode runtime enters the lower block itself
  .else
  ecall                                          // a lower mode asks the runtime above it
  .endif
  .option pop
  .set rvtest_body_mode, rvtest_blk_target
.endm

.macro RVTEST_RUN_END
  .if rvtest_blk_open == 0
    .error "RVTEST_RUN_END without an open mode block"
  .endif
  .option push
  .option norvc
  li   a0, RVTEST_CALL_RUN_END
  .if rvtest_body_mode == TSBI_GOTO_SMODE
  jal  ra, rvtest_s_call_from_hs                 // the block runs in HS-mode: return down without a trap
  .else
  ecall                                          // return up to the runtime that entered the block
  .endif
  .option pop
  .if rvtest_blk_open == 1
    .set rvtest_body_mode, rvtest_blk_outer1
  .elseif rvtest_blk_open == 2
    .set rvtest_body_mode, rvtest_blk_outer2
  .else
    .set rvtest_body_mode, rvtest_blk_outer3
  .endif
  .set rvtest_blk_open, rvtest_blk_open - 1
.endm

#endif // RVTEST_TSBI_H
