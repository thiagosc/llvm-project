//===--- Xrs.h - xrs ToolChain Implementation -------------------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_CLANG_LIB_DRIVER_TOOLCHAINS_XRS_H
#define LLVM_CLANG_LIB_DRIVER_TOOLCHAINS_XRS_H

#include "Gnu.h"
#include "clang/Basic/LangOptions.h"
#include "clang/Driver/Tool.h"
#include "clang/Driver/ToolChain.h"

namespace clang {
namespace driver {
namespace tools {
namespace xrs {

class LLVM_LIBRARY_VISIBILITY Linker final : public Tool {
public:
  Linker(const ToolChain &TC) : Tool("xrs::Linker", "linker", TC) {}

  bool hasIntegratedCPP() const override { return false; }
  bool isLinkJob() const override { return true; }

  void ConstructJob(Compilation &C, const JobAction &JA,
                    const InputInfo &Output, const InputInfoList &Inputs,
                    const llvm::opt::ArgList &TCArgs,
                    const char *LinkingOutput) const override;
};

} // end namespace xrs
} // end namespace tools

namespace toolchains {

/// xrs: a POSIX system on a RISC-V microkernel, with musl as its C library.
///
/// Its program loader runs no position independent programs: a program is
/// linked at a fixed address (0x20_0000_0000) with the linker script the C
/// library installs (xrs.ld for static programs, xrs-dyn.ld for dynamically
/// linked ones), and compiled with the medium code model.
class LLVM_LIBRARY_VISIBILITY Xrs final : public Generic_ELF {
public:
  Xrs(const Driver &D, const llvm::Triple &Triple,
      const llvm::opt::ArgList &Args);

  void
  AddClangSystemIncludeArgs(const llvm::opt::ArgList &DriverArgs,
                            llvm::opt::ArgStringList &CC1Args) const override;

  RuntimeLibType GetDefaultRuntimeLibType() const override {
    return ToolChain::RLT_CompilerRT;
  }

  CXXStdlibType GetDefaultCXXStdlibType() const override {
    return ToolChain::CST_Libcxx;
  }

  const char *getDefaultLinker() const override { return "ld.lld"; }

  std::string getDynamicLinker(const llvm::opt::ArgList &Args) const override;

  bool HasNativeLLVMSupport() const override { return true; }

  bool isPICDefault() const override { return false; }
  bool isPIEDefault(const llvm::opt::ArgList &) const override {
    return false;
  }
  bool isPICDefaultForced() const override { return false; }

  bool IsMathErrnoDefault() const override { return false; }

  UnwindTableLevel
  getDefaultUnwindTableLevel(const llvm::opt::ArgList &Args) const override {
    return UnwindTableLevel::Asynchronous;
  }

protected:
  Tool *buildLinker() const override;
};

} // end namespace toolchains
} // end namespace driver
} // end namespace clang

#endif // LLVM_CLANG_LIB_DRIVER_TOOLCHAINS_XRS_H
