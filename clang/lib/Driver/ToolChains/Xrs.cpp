//===--- Xrs.cpp - xrs ToolChain Implementation -----------------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "Xrs.h"
#include "clang/Basic/DiagnosticDriver.h"
#include "clang/Driver/CommonArgs.h"
#include "clang/Driver/Compilation.h"
#include "clang/Driver/Driver.h"
#include "clang/Options/Options.h"
#include "llvm/Option/ArgList.h"
#include <string>

using namespace clang::driver;
using namespace clang::driver::toolchains;
using namespace clang;
using namespace llvm::opt;

void tools::xrs::Linker::ConstructJob(Compilation &C, const JobAction &JA,
                                      const InputInfo &Output,
                                      const InputInfoList &Inputs,
                                      const ArgList &Args,
                                      const char *LinkingOutput) const {
  const auto &TC = static_cast<const Generic_ELF &>(getToolChain());
  const Driver &D = TC.getDriver();
  const bool IsShared = Args.hasArg(options::OPT_shared);
  const bool IsRelocatable = Args.hasArg(options::OPT_r);
  // xrs runs no position independent programs: -static-pie is -static and
  // -pie is ignored.
  const bool IsStatic =
      Args.hasArg(options::OPT_static, options::OPT_static_pie);
  for (auto Opt : {options::OPT_pie, options::OPT_static_pie})
    if (const Arg *A = Args.getLastArg(Opt))
      D.Diag(diag::warn_drv_unsupported_option_for_target)
          << A->getAsString(Args) << TC.getTriple().str();
  Args.ClaimAllArgs(options::OPT_no_pie);
  Args.ClaimAllArgs(options::OPT_nopie);
  ArgStringList CmdArgs;

  if (!D.SysRoot.empty())
    CmdArgs.push_back(Args.MakeArgString("--sysroot=" + D.SysRoot));

  if (IsShared)
    CmdArgs.push_back("-shared");

  if (IsStatic) {
    CmdArgs.push_back("-static");
  } else if (!IsRelocatable) {
    if (Args.hasArg(options::OPT_rdynamic))
      CmdArgs.push_back("-export-dynamic");
    if (!IsShared) {
      CmdArgs.push_back("-dynamic-linker");
      CmdArgs.push_back(Args.MakeArgString(TC.getDynamicLinker(Args)));
    }
  }

  CmdArgs.push_back("--eh-frame-hdr");

  assert((Output.isFilename() || Output.isNothing()) && "Invalid output.");
  if (Output.isFilename()) {
    CmdArgs.push_back("-o");
    CmdArgs.push_back(Output.getFilename());
  }

  // The layout of a program: two segments, text at 0x20_0000_0000 and data,
  // given by the linker script of the C library unless the command names
  // one of its own.
  if (!IsShared && !IsRelocatable && !Args.hasArg(options::OPT_T)) {
    CmdArgs.push_back("-T");
    CmdArgs.push_back(
        Args.MakeArgString(TC.GetFilePath(IsStatic ? "xrs.ld" : "xrs-dyn.ld")));
  }

  const bool HasNoStdLib = Args.hasArg(options::OPT_nostdlib, options::OPT_r);
  const bool HasNoStdLibXX = Args.hasArg(options::OPT_nostdlibxx);
  const bool HasNoLibC = Args.hasArg(options::OPT_nolibc);
  const bool HasNoStartFiles = Args.hasArg(options::OPT_nostartfiles);
  const bool HasNoDefaultLibs = Args.hasArg(options::OPT_nodefaultlibs);

  const bool ShouldLinkStartFiles = !HasNoStartFiles && !HasNoStdLib;
  const bool ShouldLinkCompilerRuntime = !HasNoDefaultLibs && !HasNoStdLib;
  const bool ShouldLinkLibC = !HasNoLibC && !HasNoStdLib && !HasNoDefaultLibs;
  const bool ShouldLinkLibCXX =
      D.CCCIsCXX() && !HasNoStdLibXX && !HasNoStdLib && !HasNoDefaultLibs;

  // musl's start files: crt1.o starts a program, crti.o and crtn.o frame
  // the .init and .fini sections.
  if (ShouldLinkStartFiles) {
    if (!IsShared)
      CmdArgs.push_back(Args.MakeArgString(TC.GetFilePath("crt1.o")));
    CmdArgs.push_back(Args.MakeArgString(TC.GetFilePath("crti.o")));
  }

  Args.addAllArgs(CmdArgs, {options::OPT_L, options::OPT_u});

  TC.AddFilePathLibArgs(Args, CmdArgs);

  if (auto LTO = TC.getLTOMode(Args); LTO != LTOK_None)
    addLTOOptions(TC, Args, CmdArgs, Output, Inputs, LTO == LTOK_Thin);

  Args.addAllArgs(CmdArgs, {options::OPT_T_Group, options::OPT_s,
                            options::OPT_t, options::OPT_r});

  addLinkerCompressDebugSectionsOption(TC, Args, CmdArgs);

  AddLinkerInputs(TC, Inputs, Args, CmdArgs, JA);

  if (ShouldLinkLibCXX) {
    bool OnlyLibstdcxxStatic = Args.hasArg(options::OPT_static_libstdcxx) &&
                               !Args.hasArg(options::OPT_static);
    CmdArgs.push_back("--push-state");
    CmdArgs.push_back("--as-needed");
    if (OnlyLibstdcxxStatic)
      CmdArgs.push_back("-Bstatic");
    TC.AddCXXStdlibLibArgs(Args, CmdArgs);
    if (OnlyLibstdcxxStatic)
      CmdArgs.push_back("-Bdynamic");
    CmdArgs.push_back("--pop-state");
  }

  // Silence warnings when linking C code with a C++ '-stdlib' argument.
  Args.ClaimAllArgs(options::OPT_stdlib_EQ);

  if (ShouldLinkLibC)
    CmdArgs.push_back("-lc");

  // After the C library, which needs the compiler runtime too (128-bit
  // long double).
  if (ShouldLinkCompilerRuntime)
    AddRunTimeLibs(TC, D, CmdArgs, Args);

  if (ShouldLinkStartFiles)
    CmdArgs.push_back(Args.MakeArgString(TC.GetFilePath("crtn.o")));

  const char *Exec = Args.MakeArgString(TC.GetLinkerPath());
  C.addCommand(std::make_unique<Command>(JA, *this,
                                         ResponseFileSupport::AtFileCurCP(),
                                         Exec, CmdArgs, Inputs, Output));
}

Xrs::Xrs(const Driver &D, const llvm::Triple &Triple, const ArgList &Args)
    : Generic_ELF(D, Triple, Args) {
  getFilePaths().push_back(concat(getDriver().SysRoot, "/usr/lib"));
  getFilePaths().push_back(concat(getDriver().SysRoot, "/lib"));
}

std::string Xrs::getDynamicLinker(const ArgList &) const {
  // musl's dynamic linker, a link to libc.so.
  return ("/lib/ld-musl-" + getTriple().getArchName() + ".so.1").str();
}

Tool *Xrs::buildLinker() const { return new tools::xrs::Linker(*this); }

void Xrs::AddClangSystemIncludeArgs(const ArgList &DriverArgs,
                                    ArgStringList &CC1Args) const {
  const Driver &D = getDriver();

  if (DriverArgs.hasArg(options::OPT_nostdinc))
    return;

  if (!DriverArgs.hasArg(options::OPT_nobuiltininc))
    addSystemInclude(DriverArgs, CC1Args, concat(D.ResourceDir, "/include"));

  if (DriverArgs.hasArg(options::OPT_nostdlibinc))
    return;

  addSystemInclude(DriverArgs, CC1Args,
                   concat(D.SysRoot, "/usr/local/include"));
  addSystemInclude(DriverArgs, CC1Args, concat(D.SysRoot, "/usr/include"));
}
