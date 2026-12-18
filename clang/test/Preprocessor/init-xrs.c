// RUN: %clang_cc1 -triple riscv64-unknown-xrs -E -dM < /dev/null \
// RUN:   | FileCheck -match-full-lines -check-prefix XRS %s
// XRS: #define __ELF__ 1
// XRS: #define __WINT_UNSIGNED__ 1
// XRS: #define __riscv_cmodel_medany 1
// XRS: #define __unix 1
// XRS: #define __unix__ 1
// XRS: #define __xrs__ 1

// RUN: %clang_cc1 -triple riscv64-unknown-xrs -E -dM < /dev/null \
// RUN:   | FileCheck -check-prefix XRS-NOT-LINUX %s
// XRS-NOT-LINUX-NOT: linux

// RUN: %clang_cc1 -triple riscv64-unknown-xrs -x c++ -E -dM < /dev/null \
// RUN:   | FileCheck -match-full-lines -check-prefix XRS-CXX %s
// XRS-CXX: #define _GNU_SOURCE 1

// RUN: %clang_cc1 -triple riscv64-unknown-xrs -pthread -E -dM < /dev/null \
// RUN:   | FileCheck -match-full-lines -check-prefix XRS-PTHREAD %s
// XRS-PTHREAD: #define _REENTRANT 1
