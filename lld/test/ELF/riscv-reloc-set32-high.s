# REQUIRES: riscv
# RUN: llvm-mc -filetype=obj -triple=riscv64 -mattr=+relax %s -o %t.o
# RUN: ld.lld -Ttext=0x2000000000 %t.o -o %t
# RUN: llvm-readelf -x .rodata %t | FileCheck %s

# CHECK:      section '.rodata':
# CHECK-NEXT: 0x{{[0-9a-f]+}} 04000000

## An R_RISCV_SET32 and R_RISCV_SUB32 pair measures the distance between two
## labels (the assembler emits it for DW_CFA_advance_loc4 in .eh_frame). The
## address R_RISCV_SET32 sets first does not fit in 32 bits when the code is
## above 4 GiB, but the difference does: no out of range error.

.section .text.f0,"ax",@progbits
.globl _start
_start:
.L0:
  ret

.section .text.f1,"ax",@progbits
.L1:
  ret

.rodata
.reloc ., R_RISCV_SET32, .L1
.reloc ., R_RISCV_SUB32, .L0
.word 0
