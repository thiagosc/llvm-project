// UNSUPPORTED: system-windows

/// The default header paths.
// RUN: %clang -### %s --target=riscv64-unknown-xrs --sysroot=%S/Inputs/basic_xrs_tree \
// RUN:   -resource-dir=%S/Inputs/resource_dir \
// RUN:   2>&1 | FileCheck %s --check-prefix=PATHS
// PATHS:      "-cc1" "-triple" "riscv64-unknown-xrs"
// PATHS-SAME: "-resource-dir" "[[RESOURCE:[^"]+]]"
// PATHS-SAME: "-isysroot" "[[SYSROOT:[^"]+]]"
// PATHS-SAME: "-internal-isystem" "[[RESOURCE]]/include"
// PATHS-SAME: "-internal-isystem" "[[SYSROOT]]/usr/local/include"
// PATHS-SAME: "-internal-isystem" "[[SYSROOT]]/usr/include"
// PATHS:      "-L[[SYSROOT]]/usr/lib"
// PATHS-SAME: "-L[[SYSROOT]]/lib"

/// libc++ headers for C++.
// RUN: %clangxx -### %s --target=riscv64-unknown-xrs --sysroot=%S/Inputs/basic_xrs_tree \
// RUN:   -resource-dir=%S/Inputs/resource_dir \
// RUN:   2>&1 | FileCheck %s --check-prefix=CXX
// CXX:      "-isysroot" "[[SYSROOT:[^"]+]]"
// CXX-SAME: "-internal-isystem" "[[SYSROOT]]/usr/include/c++/v1"
// CXX:      ld.lld"
// CXX-SAME: "-lc++"
// CXX-SAME: "-lc"

/// rv64gc, lp64d, not position independent; the medium code model is the
/// default of the target (no -mcmodel).
// RUN: %clang -### -c %s --target=riscv64-unknown-xrs 2>&1 \
// RUN:   | FileCheck %s --check-prefix=CC1
// CC1:      "-cc1" "-triple" "riscv64-unknown-xrs"
// CC1-SAME: "-mrelocation-model" "static"
// CC1-NOT:  "-pic-is-pie"
// CC1-NOT:  "-mcmodel=
// CC1-SAME: "-funwind-tables=2"
// CC1-SAME: "-target-feature" "+m"
// CC1-SAME: "-target-feature" "+a"
// CC1-SAME: "-target-feature" "+f"
// CC1-SAME: "-target-feature" "+d"
// CC1-SAME: "-target-feature" "+c"
// CC1-SAME: "-target-abi" "lp64d"

/// A dynamically linked program by default.
// RUN: %clang -### %s --target=riscv64-unknown-xrs --sysroot=%S/Inputs/basic_xrs_tree \
// RUN:   -resource-dir=%S/Inputs/resource_dir_with_per_target_subdir \
// RUN:   2>&1 | FileCheck %s --check-prefix=DYNAMIC
// DYNAMIC:      "-isysroot" "[[SYSROOT:[^"]+]]"
// DYNAMIC:      ld.lld"
// DYNAMIC-SAME: "--sysroot=[[SYSROOT]]"
// DYNAMIC-NOT:  "-pie"
// DYNAMIC-SAME: "-dynamic-linker" "/lib/ld-musl-riscv64.so.1" "--eh-frame-hdr"
// DYNAMIC-SAME: "-o" "a.out"
// DYNAMIC-SAME: "-T" "[[SYSROOT]]/usr/lib/xrs-dyn.ld"
// DYNAMIC-SAME: "[[SYSROOT]]/usr/lib/crt1.o" "[[SYSROOT]]/usr/lib/crti.o"
// DYNAMIC-SAME: "-lc"
// DYNAMIC-SAME: libclang_rt.builtins
// DYNAMIC-SAME: "--as-needed" "-lunwind" "--no-as-needed"
// DYNAMIC-SAME: "[[SYSROOT]]/usr/lib/crtn.o"

/// -static: no dynamic linker, the static linker script.
// RUN: %clang -### %s --target=riscv64-unknown-xrs --sysroot=%S/Inputs/basic_xrs_tree \
// RUN:   -static 2>&1 | FileCheck %s --check-prefix=STATIC
// STATIC:      "-isysroot" "[[SYSROOT:[^"]+]]"
// STATIC:      "-static"
// STATIC-NOT:  "-dynamic-linker"
// STATIC-SAME: "-T" "[[SYSROOT]]/usr/lib/xrs.ld"
// STATIC-SAME: "[[SYSROOT]]/usr/lib/crt1.o" "[[SYSROOT]]/usr/lib/crti.o"
// STATIC-SAME: "-lc"
// STATIC-SAME: "-l:libunwind.a"
// STATIC-SAME: "[[SYSROOT]]/usr/lib/crtn.o"

/// -pie and -static-pie are ignored, with a warning: xrs runs no position
/// independent programs.
// RUN: %clang -### %s --target=riscv64-unknown-xrs --sysroot=%S/Inputs/basic_xrs_tree \
// RUN:   -pie 2>&1 | FileCheck %s --check-prefix=PIE
// PIE:      warning: ignoring '-pie' option as it is not currently supported for target 'riscv64-unknown-xrs'
// PIE:      ld.lld"
// PIE-NOT:  "-pie"
// PIE-SAME: "-dynamic-linker"
// RUN: %clang -### %s --target=riscv64-unknown-xrs --sysroot=%S/Inputs/basic_xrs_tree \
// RUN:   -static-pie 2>&1 | FileCheck %s --check-prefix=STATIC-PIE
// STATIC-PIE:      warning: ignoring '-static-pie' option
// STATIC-PIE:      ld.lld"
// STATIC-PIE-SAME: "-static"
// STATIC-PIE-NOT:  "-pie"
// STATIC-PIE-SAME: "-T" "{{.*}}xrs.ld"
// RUN: %clang -### %s --target=riscv64-unknown-xrs --sysroot=%S/Inputs/basic_xrs_tree \
// RUN:   -no-pie 2>&1 | FileCheck %s --check-prefix=NO-PIE
// NO-PIE-NOT: warning

/// -shared: no crt1.o, dynamic linker or linker script.
// RUN: %clang -### %s --target=riscv64-unknown-xrs --sysroot=%S/Inputs/basic_xrs_tree \
// RUN:   -shared 2>&1 | FileCheck %s --check-prefix=SHARED
// SHARED:      ld.lld"
// SHARED-SAME: "-shared"
// SHARED-NOT:  "-dynamic-linker"
// SHARED-NOT:  "-T"
// SHARED-NOT:  crt1.o
// SHARED-SAME: crti.o"
// SHARED-SAME: "-lc"
// SHARED-SAME: crtn.o"

/// A linker script of the command replaces the default one.
// RUN: %clang -### %s --target=riscv64-unknown-xrs --sysroot=%S/Inputs/basic_xrs_tree \
// RUN:   -T mine.ld 2>&1 | FileCheck %s --check-prefix=SCRIPT
// SCRIPT:     ld.lld"
// SCRIPT-NOT: xrs-dyn.ld
// SCRIPT:     "-T" "mine.ld"

/// -nostdlib: no start files, no libraries.
// RUN: %clang -### %s --target=riscv64-unknown-xrs --sysroot=%S/Inputs/basic_xrs_tree \
// RUN:   -nostdlib 2>&1 | FileCheck %s --check-prefix=NOSTDLIB
// NOSTDLIB:     ld.lld"
// NOSTDLIB-NOT: crt{{[^./]+}}.o
// NOSTDLIB-NOT: "-l
// NOSTDLIB-NOT: libclang_rt.builtins

/// -r: no dynamic linker, linker script, start files or libraries.
// RUN: %clang -### %s --target=riscv64-unknown-xrs --sysroot=%S/Inputs/basic_xrs_tree \
// RUN:   -r 2>&1 | FileCheck %s --check-prefix=RELOCATABLE
// RELOCATABLE:     ld.lld"
// RELOCATABLE-NOT: "-dynamic-linker"
// RELOCATABLE-NOT: "-T"
// RELOCATABLE-NOT: crt{{[^./]+}}.o
// RELOCATABLE-NOT: "-l
