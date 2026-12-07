// tsee.S
// Reference T-SEE (Test Supervisor Execution Environment): M-mode boot, the handoff to
// the S-mode program at tsee_smode_entry_point, and the M-mode trap handler that serves
// the T-SBI. See "T-SEE Handoff to S-mode" and "Traps to M-mode" in the CTP.
//
// This file is assembled as its own unit and linked with a test that boots to S-mode or
// U-mode. Its code and data go in .text.tsee and .data.tsee, which the linker script places
// in the T-SEE region. It reaches the S-mode program only through tsee_smode_entry_point.
// It serves no ACT call: it forwards an ACT call from HS-mode to the S-mode program.
//
// SPDX-License-Identifier: BSD-3-Clause

#define RVTEST_TSEE_BUILD
// Transitional: forward ACT calls from HS-mode to the S-mode program until every HS-mode call site
// uses RVTEST_GOTO_*_FROM_HS. Leave undefined to end the test on them, as the spec requires.
#ifndef RVTEST_TSEE_STRICT
  #define RVTEST_TSEE_FORWARD_ACT_CALLS
#endif
#undef RVTEST_TSEE_SPLIT              // that describes the test this unit is linked with
#include "riscv_arch_test.h"

.section .text.tsee, "ax", @progbits
.option push
.option norelax

.global tsee_entry_point
tsee_entry_point:
  #ifdef RVMODEL_BOOT
    RVMODEL_BOOT
  #endif
  #ifdef RVMODEL_IO_INIT
    RVMODEL_IO_INIT(T1, T2, T3)
  #endif

  // M-mode CSR initialization and the M-mode trap handler
  RVTEST_BOOT_TO_MMODE

  // Delegation for the S-mode program
  LI(t0, RVTEST_TSEE_MEDELEG)
  csrw medeleg, t0
  LI(t0, RVTEST_TSEE_MIDELEG)
  csrw mideleg, t0

  // Enter the S-mode program in S-mode (HS-mode with H). Leaving M-mode clears medeleg[2]
  // when invisible-trap emulation needs illegal instructions to reach M-mode first; the
  // macro does that only while MPP still holds M, as it does for a GOTO call.
  LI(T4, MSTATUS_MPP)
  csrs mstatus, T4
  LA(sp, Mtramptbl_sv)
  RVTEST_PREPARE_MEDELEG_FOR_LOWER sp, T2, T4
  LI(T4, MSTATUS_MPP)
  csrc mstatus, T4
  LI(T4, MPP_SMODE)
  csrs mstatus, T4
  LA(T1, tsee_smode_entry_point)
  csrw mepc, T1
  mret

  RVTEST_TRAP_HANDLER M

  #ifdef RVTEST_INVISIBLE_TRAP_HANDLER
    RVTEST_INVISIBLE_TRAP_HANDLER_CODE
  #endif

// The T-SEE's own expansions of the RVMODEL macros it uses. These labels are local to this
// unit, so the test's own expansions under the same names do not conflict.
rvmodel_io_write_str:
  // a0 = string pointer; T1-T3 are scratch. Clobbers ra.
  RVMODEL_IO_WRITE_STR(T1, T2, T3, a0)
  ret

rvmodel_halt_pass:
  RVMODEL_HALT_PASS
  j .

rvmodel_halt_fail:
  RVMODEL_HALT_FAIL
  j .

// Print the string at a0 and halt: a failure that the T-SEE finds outside a trap,
// such as an mtvec it cannot install.
tsee_fail_str:
  call rvmodel_io_write_str
  call rvmodel_halt_fail

.option pop

.section .data.tsee, "aw", @progbits
  RVTEST_TRAP_SAVEAREA M
  RVMODEL_DATA_SECTION
trap_vector_overlap_str:     .string "T-SEE: the fixed mtvec target overlaps the image\n"
trap_vector_copy_failed_str: .string "T-SEE: cannot install the trap vector at the fixed mtvec target\n"
