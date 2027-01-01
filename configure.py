#!/usr/bin/env python3

###
# Generates build files for the project.
# This file also includes the project configuration,
# such as compiler flags and the object matching status.
#
# Usage:
#   python3 configure.py
#   ninja
#
# Append --help to see available options.
###

import argparse
import sys
from pathlib import Path
from typing import Any, Dict, List

from tools.project import (
    Object,
    ProgressCategory,
    ProjectConfig,
    calculate_progress,
    generate_build,
    is_windows,
)

# Game versions
DEFAULT_VERSION = 0
VERSIONS = [
    "S2UE41",  # 0: USA (En, Fr, Es), Rev 0
]

parser = argparse.ArgumentParser()
parser.add_argument(
    "mode",
    choices=["configure", "progress"],
    default="configure",
    help="script mode (default: configure)",
    nargs="?",
)
parser.add_argument(
    "-v",
    "--version",
    choices=VERSIONS,
    type=str.upper,
    default=VERSIONS[DEFAULT_VERSION],
    help="version to build",
)
parser.add_argument(
    "--build-dir",
    metavar="DIR",
    type=Path,
    default=Path("build"),
    help="base build directory (default: build)",
)
parser.add_argument(
    "--binutils",
    metavar="BINARY",
    type=Path,
    help="path to binutils (optional)",
)
parser.add_argument(
    "--compilers",
    metavar="DIR",
    type=Path,
    help="path to compilers (optional)",
)
parser.add_argument(
    "--map",
    action="store_true",
    help="generate map file(s)",
)
parser.add_argument(
    "--debug",
    action="store_true",
    help="build with debug info (non-matching)",
)
if not is_windows():
    parser.add_argument(
        "--wrapper",
        metavar="BINARY",
        type=Path,
        help="path to wibo or wine (optional)",
    )
parser.add_argument(
    "--dtk",
    metavar="BINARY | DIR",
    type=Path,
    help="path to decomp-toolkit binary or source (optional)",
)
parser.add_argument(
    "--objdiff",
    metavar="BINARY | DIR",
    type=Path,
    help="path to objdiff-cli binary or source (optional)",
)
parser.add_argument(
    "--sjiswrap",
    metavar="EXE",
    type=Path,
    help="path to sjiswrap.exe (optional)",
)
parser.add_argument(
    "--ninja",
    metavar="BINARY",
    type=Path,
    help="path to ninja binary (optional)",
)
parser.add_argument(
    "--verbose",
    action="store_true",
    help="print verbose output",
)
parser.add_argument(
    "--non-matching",
    dest="non_matching",
    action="store_true",
    help="builds equivalent (but non-matching) or modded objects",
)
parser.add_argument(
    "--warn",
    dest="warn",
    type=str,
    choices=["all", "off", "error"],
    help="how to handle warnings",
)
parser.add_argument(
    "--no-progress",
    dest="progress",
    action="store_false",
    help="disable progress calculation",
)
args = parser.parse_args()

config = ProjectConfig()
config.version = str(args.version)
version_num = VERSIONS.index(config.version)

# Apply arguments
config.build_dir = args.build_dir
config.dtk_path = args.dtk
config.objdiff_path = args.objdiff
config.binutils_path = args.binutils
config.compilers_path = args.compilers
config.generate_map = args.map
config.non_matching = args.non_matching
config.sjiswrap_path = args.sjiswrap
config.ninja_path = args.ninja
config.progress = args.progress
if not is_windows():
    config.wrapper = args.wrapper
# Don't build asm unless we're --non-matching
if not config.non_matching:
    config.asm_dir = None

# Tool versions
config.binutils_tag = "2.42-2"
config.compilers_tag = "20251118"
config.dtk_tag = "v1.9.1"
config.objdiff_tag = "v3.8.3"
config.sjiswrap_tag = "v1.2.2"
config.wibo_tag = "1.0.3"

# Project
config.config_path = Path("config") / config.version / "config.yml"
config.check_sha_path = Path("config") / config.version / "build.sha1"
config.asflags = [
    "-mgekko",
    "--strip-local-absolute",
    "-I include",
    f"-I build/{config.version}/include",
    f"--defsym BUILD_VERSION={version_num}",
]
config.ldflags = [
    "-fp hardware",
    "-nodefaults",
    # The game calls one shared copy of functions that are identical in several files
    "-code_merging all,aggressive",
]
if args.debug:
    config.ldflags.append("-gdwarf-2")
if args.map:
    config.ldflags.append("-mapunused")
    config.ldflags.append("-listclosure")

# Use for any additional files that should cause a re-configure when modified
config.reconfig_deps = []

# Optional numeric ID for decomp.me preset
# Can be overridden in libraries or objects
config.scratch_preset_id = None

# Base flags, common to most GC/Wii games.
# Generally leave untouched, with overrides added below.
cflags_base = [
    "-nodefaults",
    "-proc gekko",
    "-align powerpc",
    "-enum int",
    "-fp hardware",
    "-Cpp_exceptions off",
    "-O4,p",
    "-inline auto",
    '-pragma "cats off"',
    '-pragma "warn_notinlined off"',
    "-maxerrors 1",
    "-nosyspath",
    "-RTTI off",
    "-fp_contract on",
    "-str reuse",
    "-enc SJIS",
    "-i include",
    f"-i build/{config.version}/include",
    f"-DBUILD_VERSION={version_num}",
    f"-DVERSION_{config.version}",
]

# Debug flags
if args.debug:
    cflags_base.extend(["-sym dwarf-2", "-DDEBUG=1"])
else:
    cflags_base.append("-DNDEBUG=1")

# Warning flags
if args.warn == "all":
    cflags_base.append("-W all")
elif args.warn == "off":
    cflags_base.append("-W off")
elif args.warn == "error":
    cflags_base.append("-W error")

# Metrowerks library flags
cflags_runtime = [
    *cflags_base,
    "-use_lmw_stmw on",
    "-str reuse,pool,readonly",
    "-gccinc",
    "-common off",
    "-inline auto",
    "-func_align 4",
]

# REL flags
cflags_rel = [
    *cflags_base,
    "-sdata 0",
    "-sdata2 0",
]

# Headers shared by the Wii SDK, MSL and MetroTRK sources
cflags_sdk_includes = [
    "-i include/revolution",
    "-i src/PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Include",
    "-i src/PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Include",
    "-i src/PowerPC_EABI_Support/MSL/MSL_C/PPC_EABI/Include",
    "-i src/PowerPC_EABI_Support/MSL/MSL_C++/MSL_Common/Include",
    "-i src/PowerPC_EABI_Support/Runtime/Inc",
    "-i src/PowerPC_EABI_Support/MetroTRK",
    "-ir src/revolution",
    "-D__GEKKO__",
    "-D__REVOLUTION_SDK__",
    "-DSDK_AUG2010",  # The game uses the August 2010 SDK
    "-DVERSION=11",  # Selects the matching code paths in sources from zeldaret/tp
]

# Wii SDK flags
cflags_revolution = [
    *cflags_base,
    *cflags_sdk_includes,
    # Turns off part of the optimizer in functions that contain inline assembly
    '-pragma "optimizewithasm off"',
    "-fp_contract off",
    "-ipa file",
]

# Home Button Menu library flags
cflags_homebutton = [
    *cflags_revolution,
    '-pragma "optimizewithasm on"',
    "-cwd include",
    "-RTTI on",
    "-sdata 0",
    "-sdata2 0",
    "-DHBM_REVISION=2",
]

# Metrowerks standard library flags
cflags_msl = [
    *cflags_base,
    *cflags_sdk_includes,
    "-use_lmw_stmw on",
    "-str reuse,pool,readonly",
    "-common off",
    "-char signed",
    "-func_align 4",
    "-DMSL_USE_INLINES=1",
    "-ipa file",
    "-fp_contract off",
]

# MetroTRK debugger flags
cflags_trk = [
    *cflags_base,
    *cflags_sdk_includes,
    "-use_lmw_stmw on",
    "-str reuse,pool",
    "-gccinc",
    "-common off",
    "-inline auto",
    "-char signed",
    "-func_align 4",
    "-sdata 8",
    "-sdata2 8",
]

# Third-party library flags
cflags_thirdparty = [
    *cflags_base,
    "-O4,s",
    "-opt nopeephole",
    "-use_lmw_stmw on",
    "-str reuse,pool,readonly",
    "-func_align 4",
    "-i include/libc",
    *cflags_sdk_includes,
]

# zlib 1.2.3 flags
cflags_zlib = [
    *cflags_thirdparty,
    "-i src/zlib",
]

# libpng 1.6.2 flags
cflags_libpng = [
    *cflags_thirdparty,
    "-i src/libpng",
    "-i src/zlib",
]

# libjpeg 6 flags
cflags_libjpeg = [
    *cflags_thirdparty,
    "-i src/libjpeg",
    "-lang=c++",
]

# libwebm flags
cflags_libwebm = [
    *cflags_thirdparty,
    "-i src/libwebm",
    "-lang=c++",
]

# libvpx 1.2.0 flags
cflags_engine = [
    *cflags_thirdparty,
    "-i src/engine",
    "-i src/videodecoder",
    "-lang=c++",
    # Only functions marked with ALWAYS_INLINE are inlined
    '-pragma "inline_max_size(0)"',
]

# The engine's core files are optimized for speed, with normal inlining
cflags_engine_core = [
    *["-O4,p" if f == "-O4,s" else f for f in cflags_engine if "inline_max_size" not in f],
]

cflags_md5 = [
    *cflags_engine_core,
    "-i src/md5",
]

cflags_videodecoder = [
    *cflags_thirdparty,
    "-i src/videodecoder",
    # Every copy of a template function has its own strings
    "-iso_templates off",
    "-i src/libwebm",
    "-i src/libvpx",
    "-i src/libvpx/vpx",
    "-i src/libvpx/compat",
    "-i src/libogg/include",
    "-i src/libvorbis/include",
    "-lang=c++",
]

cflags_libvpx = [
    # "-O4,p" has to come before "-opt nopeephole"
    *("-O4,p" if flag == "-O4,s" else flag for flag in cflags_thirdparty),
    "-i src/libvpx",
    "-i src/libvpx/vp8",
    "-i src/libvpx/vp8/common",
    "-i src/libvpx/vp8/decoder",
    "-i src/libvpx/vp8/encoder",
    "-i src/libvpx/vpx",
    "-i src/libvpx/vpx/internal",
    "-i src/libvpx/vpx/src",
    "-i src/libvpx/vpx_mem",
    "-i src/libvpx/vpx_scale",
    "-i src/libvpx/compat",
]

# libvorbis 1.3.3 and libogg 1.3.0 flags
cflags_libvorbis = [
    # First, so that "os.h" is not the Revolution SDK's
    "-i src/libvorbis/lib",
    "-i src/libvorbis/include",
    "-i src/libogg/include",
    *cflags_thirdparty,
    "-DHAVE_ALLOCA_H",
    "-include math_const.h",
]

config.linker_version = "Wii/1.7"


# Helper function for Wii SDK libraries
def RevolutionLib(lib_name: str, objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": "Wii/1.0",
        "cflags": cflags_revolution,
        "progress_category": "sdk",
        "objects": objects,
    }


Matching = True                   # Object matches and should be linked
NonMatching = False               # Object does not match and should not be linked
Equivalent = config.non_matching  # Object should be linked when configured with --non-matching


# Object is only matching for specific versions
def MatchingFor(*versions):
    return config.version in versions


config.warn_missing_config = True
config.warn_missing_source = False
config.libs = [
    {
        "lib": "Runtime.PPCEABI.H",
        "mw_version": config.linker_version,
        "cflags": cflags_runtime,
        "progress_category": "sdk",  # str | List[str]
        "objects": [
            Object(Matching, "Runtime.PPCEABI.H/global_destructor_chain.c"),
            Object(Matching, "Runtime.PPCEABI.H/__init_cpp_exceptions.cpp"),
        ],
    },
    {
        "lib": "MSL_C",
        "mw_version": "Wii/1.7",
        "cflags": cflags_msl,
        "progress_category": "sdk",
        "objects": [
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/FILE_POS.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/ansi_files.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/arith.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/buffer_io.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/direct_io.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/extras.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/file_io.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/math_api.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/mbstring.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/mem.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/mem_funcs.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/misc_io.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/printf.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/scanf.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/signal.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/string.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/strtold.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/strtoul.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/wchar_io.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/wmem.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/wprintf.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/wstring.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_acos.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_atan2.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_exp.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_fmod.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_log10.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_pow.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_rem_pio2.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_sqrt.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/k_cos.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/k_sin.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/k_tan.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_atan.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_ceil.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_copysign.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_cos.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_floor.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_frexp.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_ldexp.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_sin.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_tan.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Src/ansi_fp.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Src/math_sun.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/PPC_EABI/Src/uart_console_io_gcn.c"),
        ],
    },
    {
        "lib": "Runtime",
        "mw_version": "Wii/1.7",
        "cflags": cflags_msl,
        "progress_category": "sdk",
        "objects": [
            Object(Matching, "PowerPC_EABI_Support/Runtime/Src/NMWException.cp", extra_cflags=["-ipa off", "-Cpp_exceptions on"]),
            Object(Matching, "PowerPC_EABI_Support/Runtime/Src/__mem.c"),
            Object(Matching, "PowerPC_EABI_Support/Runtime/Src/__va_arg.c"),
            Object(Matching, "PowerPC_EABI_Support/Runtime/Src/runtime.c"),
        ],
    },
    RevolutionLib(
        "ai",
        [
            Object(Matching, "revolution/ai/ai.c"),
        ],
    ),
    RevolutionLib(
        "arc",
        [
            Object(Matching, "revolution/arc/arc.c"),
        ],
    ),
    RevolutionLib(
        "ax",
        [
            Object(Matching, "revolution/ax/AX.c"),
            Object(Matching, "revolution/ax/AXAlloc.c"),
            Object(Matching, "revolution/ax/AXAux.c"),
            Object(Matching, "revolution/ax/AXCL.c"),
            Object(Matching, "revolution/ax/AXOut.c"),
            Object(Matching, "revolution/ax/AXSPB.c"),
            Object(Matching, "revolution/ax/AXVPB.c"),
            Object(Matching, "revolution/ax/AXProf.c"),
        ],
    ),
    RevolutionLib(
        "axfx",
        [
            Object(Matching, "revolution/axfx/AXFXReverbHi.c"),
            Object(Matching, "revolution/axfx/AXFXReverbHiExp.c"),
            Object(Matching, "revolution/axfx/AXFXHooks.c"),
        ],
    ),
    RevolutionLib(
        "base",
        [
            Object(Matching, "revolution/base/PPCArch.c"),
        ],
    ),
    RevolutionLib(
        "dsp",
        [
            Object(Matching, "revolution/dsp/dsp.c"),
            Object(Matching, "revolution/dsp/dsp_debug.c"),
            Object(Matching, "revolution/dsp/dsp_task.c"),
        ],
    ),
    RevolutionLib(
        "dvd",
        [
            Object(Matching, "revolution/dvd/dvd.c"),
            Object(Matching, "revolution/dvd/dvdDeviceError.c"),
            Object(Matching, "revolution/dvd/dvdFatal.c"),
            Object(Matching, "revolution/dvd/dvd_broadway.c"),
            Object(Matching, "revolution/dvd/dvderror.c"),
            Object(Matching, "revolution/dvd/dvdfs.c"),
            Object(Matching, "revolution/dvd/dvdidutils.c"),
        ],
    ),
    RevolutionLib(
        "esp",
        [
            Object(Matching, "revolution/esp/esp.c"),
        ],
    ),
    RevolutionLib(
        "euart",
        [
            Object(Matching, "revolution/euart/euart.c"),
        ],
    ),
    RevolutionLib(
        "exi",
        [
            Object(Matching, "revolution/exi/EXIBios.c", extra_cflags=["-opt noschedule"]),
            Object(Matching, "revolution/exi/EXICommon.c"),
            Object(Matching, "revolution/exi/EXIUart.c"),
        ],
    ),
    RevolutionLib(
        "fs",
        [
            Object(Matching, "revolution/fs/fs.c"),
        ],
    ),
    RevolutionLib(
        "gd",
        [
            Object(NonMatching, "revolution/gd/GDBase.c"),
        ],
    ),
    RevolutionLib(
        "gx",
        [
            Object(Matching, "revolution/gx/GXAttr.c"),
            Object(Matching, "revolution/gx/GXBump.c"),
            Object(Matching, "revolution/gx/GXDisplayList.c"),
            Object(Matching, "revolution/gx/GXFifo.c"),
            Object(Matching, "revolution/gx/GXFrameBuf.c"),
            Object(Matching, "revolution/gx/GXGeometry.c"),
            Object(Matching, "revolution/gx/GXInit.c"),
            Object(Matching, "revolution/gx/GXLight.c"),
            Object(Matching, "revolution/gx/GXMisc.c"),
            Object(Matching, "revolution/gx/GXPerf.c"),
            Object(Matching, "revolution/gx/GXPixel.c"),
            Object(Matching, "revolution/gx/GXTev.c"),
            Object(NonMatching, "revolution/gx/GXTexture.c"),
            Object(Matching, "revolution/gx/GXTransform.c"),
        ],
    ),
    RevolutionLib(
        "ipc",
        [
            Object(Matching, "revolution/ipc/ipcMain.c"),
            Object(Matching, "revolution/ipc/ipcclt.c"),
            Object(Matching, "revolution/ipc/memory.c"),
        ],
    ),
    RevolutionLib(
        "mem",
        [
            Object(Matching, "revolution/mem/mem_allocator.c"),
            Object(Matching, "revolution/mem/mem_expHeap.c"),
            Object(Matching, "revolution/mem/mem_heapCommon.c"),
            Object(Matching, "revolution/mem/mem_list.c"),
        ],
    ),
    RevolutionLib(
        "mtx",
        [
            Object(Matching, "revolution/mtx/mtx.c", extra_cflags=['-pragma "optimizewithasm on"']),
            Object(Matching, "revolution/mtx/mtx44.c"),
            Object(Matching, "revolution/mtx/mtxvec.c"),
        ],
    ),
    RevolutionLib(
        "nand",
        [
            Object(Matching, "revolution/nand/NANDCheck.c"),
            Object(Matching, "revolution/nand/NANDCore.c"),
            Object(Matching, "revolution/nand/NANDLogging.c"),
            Object(Matching, "revolution/nand/NANDOpenClose.c"),
            Object(Matching, "revolution/nand/nand.c"),
        ],
    ),
    RevolutionLib(
        "os",
        [
            Object(Matching, "revolution/os/OS.c"),
            Object(Matching, "revolution/os/OSAlarm.c"),
            Object(Matching, "revolution/os/OSAlloc.c"),
            Object(Matching, "revolution/os/OSArena.c"),
            Object(Matching, "revolution/os/OSAudioSystem.c"),
            Object(Matching, "revolution/os/OSCache.c"),
            Object(Matching, "revolution/os/OSContext.c"),
            Object(Matching, "revolution/os/OSError.c"),
            Object(Matching, "revolution/os/OSExec.c"),
            Object(Matching, "revolution/os/OSFatal.c"),
            Object(Matching, "revolution/os/OSFont.c"),
            Object(Matching, "revolution/os/OSInterrupt.c"),
            Object(Matching, "revolution/os/OSIpc.c"),
            Object(Matching, "revolution/os/OSLaunch.c"),
            Object(Matching, "revolution/os/OSLink.c"),
            Object(Matching, "revolution/os/OSMemory.c"),
            Object(Matching, "revolution/os/OSMessage.c"),
            Object(Matching, "revolution/os/OSMutex.c"),
            Object(Matching, "revolution/os/OSNandbootInfo.c"),
            Object(Matching, "revolution/os/OSNet.c"),
            Object(Matching, "revolution/os/OSPlayRecord.c"),
            Object(Matching, "revolution/os/OSPlayTime.c"),
            Object(Matching, "revolution/os/OSReboot.c"),
            Object(Matching, "revolution/os/OSReset.c"),
            Object(Matching, "revolution/os/OSRtc.c"),
            Object(Matching, "revolution/os/OSStateFlags.c"),
            Object(Matching, "revolution/os/OSStateTM.c"),
            Object(Matching, "revolution/os/OSSemaphore.c"),
            Object(Matching, "revolution/os/OSSync.c"),
            Object(Matching, "revolution/os/OSThread.c"),
            Object(Matching, "revolution/os/OSTime.c"),
            Object(Matching, "revolution/os/OSUtf.c"),
            Object(Matching, "revolution/os/__ppc_eabi_init.cpp", extra_cflags=["-ipa off"]),
            Object(Matching, "revolution/os/__start.c"),
        ],
    ),
    RevolutionLib(
        "pad",
        [
            Object(Matching, "revolution/pad/Pad.c"),
        ],
    ),
    RevolutionLib(
        "sc",
        [
            Object(Matching, "revolution/sc/scapi.c"),
            Object(Matching, "revolution/sc/scapi_prdinfo.c"),
            Object(Matching, "revolution/sc/scsystem.c"),
        ],
    ),
    RevolutionLib(
        "si",
        [
            Object(Matching, "revolution/si/SIBios.c"),
            Object(Matching, "revolution/si/SISamplingRate.c"),
        ],
    ),
    RevolutionLib(
        "tpl",
        [
            Object(Matching, "revolution/tpl/TPL.c"),
        ],
    ),
    RevolutionLib(
        "usb",
        [
            Object(Matching, "revolution/usb/usb.c"),
        ],
    ),
    RevolutionLib(
        "vi",
        [
            Object(Matching, "revolution/vi/i2c.c"),
            Object(Matching, "revolution/vi/vi.c"),
            Object(Matching, "revolution/vi/vi3in1.c"),
        ],
    ),
    RevolutionLib(
        "enc",
        [
            Object(Matching, "revolution/enc/encutility.c"),
            Object(Matching, "revolution/enc/encunicode.c"),
        ],
    ),
    RevolutionLib(
        "wpad",
        [
            Object(Matching, "revolution/wpad/WPAD.c"),
            Object(Matching, "revolution/wpad/WPADHIDParser.c"),
            Object(Matching, "revolution/wpad/WPADEncrypt.c"),
            Object(Matching, "revolution/wpad/WPADMem.c"),
            Object(NonMatching, "revolution/wpad/lint.c"),
        ],
    ),
    RevolutionLib(
        "wud",
        [
            Object(Matching, "revolution/wud/WUD.c"),
            Object(Matching, "revolution/wud/WUDHidHost.c"),
        ],
    ),
    {
        "lib": "bte",
        # Broadcom's own part of the stack was built with an older compiler than the rest of the SDK
        "mw_version": "Wii/1.0",
        "cflags": [*cflags_revolution, "-i include/revolution/bte"],
        "progress_category": "sdk",
        "objects": [
            Object(Matching, "revolution/bte/gki_buffer.c"),
            Object(Matching, "revolution/bte/gki_time.c"),
            Object(Matching, "revolution/bte/gki_ppc.c"),
            Object(Matching, "revolution/bte/hcisu_h2.c"),
            Object(Matching, "revolution/bte/uusb_ppc.c"),
            Object(Matching, "revolution/bte/bta_dm_cfg.c"),
            Object(Matching, "revolution/bte/bta_hh_cfg.c"),
            Object(Matching, "revolution/bte/bta_sys_cfg.c"),
            Object(Matching, "revolution/bte/bte_hcisu.c"),
            Object(Matching, "revolution/bte/bte_init.c"),
            Object(Matching, "revolution/bte/bte_logmsg.c"),
            Object(Matching, "revolution/bte/bte_main.c"),
            Object(Matching, "revolution/bte/btu_task1.c"),
            Object(Matching, "revolution/bte/bd.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/bta_sys_conn.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/bta_sys_main.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/ptim.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/utl.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/bta_dm_act.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/bta_dm_api.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/bta_dm_main.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/bta_dm_pm.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/bta_hh_act.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/bta_hh_api.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/bta_hh_main.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/bta_hh_utils.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/btm_acl.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/btm_dev.c", mw_version="GC/3.0a5.2"),
            Object(NonMatching, "revolution/bte/btm_devctl.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/btm_discovery.c", mw_version="GC/3.0a5.2"),
            Object(NonMatching, "revolution/bte/btm_inq.c", mw_version="GC/3.0a5.2"),
            Object(NonMatching, "revolution/bte/btm_main.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/btm_pm.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/btm_sco.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/btm_sec.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/btu_hcif.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/btu_init.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/wbt_ext.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/gap_api.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/gap_conn.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/gap_utils.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/hcicmds.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/hidd_api.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/hidd_conn.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/hidd_mgmt.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/hidd_pm.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/hidh_api.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/hidh_conn.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/l2c_api.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/l2c_csm.c", mw_version="GC/3.0a5.2"),
            Object(NonMatching, "revolution/bte/l2c_link.c", mw_version="GC/3.0a5.2"),
            Object(NonMatching, "revolution/bte/l2c_main.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/l2c_utils.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/port_api.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/port_rfc.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/port_utils.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/rfc_l2cap_if.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/rfc_mx_fsm.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/rfc_port_fsm.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/rfc_port_if.c", mw_version="GC/3.0a5.2"),
            Object(NonMatching, "revolution/bte/rfc_ts_frames.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/rfc_utils.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/sdp_api.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/sdp_db.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/sdp_discovery.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/sdp_main.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/sdp_server.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "revolution/bte/sdp_utils.c", mw_version="GC/3.0a5.2"),
        ],
    },
    {
        "lib": "NdevExi2A",
        "mw_version": "GC/3.0a3",
        "cflags": [*cflags_revolution, "-func_align 4"],
        "progress_category": "sdk",
        "objects": [
            Object(Matching, "NdevExi2A/DebuggerDriver.c"),
            Object(Matching, "NdevExi2A/exi2.c"),
        ],
    },
    {
        "lib": "TRK_MINNOW_DOLPHIN",
        "mw_version": "Wii/1.0",
        "cflags": cflags_trk,
        "progress_category": "sdk",
        "objects": [
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Export/mslsupp.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Os/dolphin/dolphin_trk.c"),
            Object(NonMatching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Os/dolphin/dolphin_trk_glue.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Os/dolphin/targcont.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Portable/main_TRK.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Portable/mainloop.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Portable/mem_TRK.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Portable/dispatch.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Portable/notify.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Portable/nubinit.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Portable/serpoll.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Portable/support.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Processor/ppc/Generic/mpc_7xx_603e.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Portable/msg.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Portable/msgbuf.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Portable/msghndlr.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Portable/nubevent.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Portable/string_TRK.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Processor/ppc/Generic/flush_cache.c"),
            Object(NonMatching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Processor/ppc/Generic/targimpl.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/gamedev/cust_connection/utils/common/CircleBuffer.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/gamedev/cust_connection/utils/gc/MWCriticalSection_gc.c"),
            Object(NonMatching, "TRK_MINNOW_DOLPHIN/gamedev/cust_connection/utils/gc/cc_gdev.c"),
        ],
    },
    {
        "lib": "zlib",
        "mw_version": "Wii/1.7",
        "cflags": cflags_zlib,
        "progress_category": "thirdparty",
        "objects": [
            Object(Matching, "zlib/adler32.c"),
            Object(Matching, "zlib/crc32.c"),
            Object(Matching, "zlib/deflate.c"),
            Object(Matching, "zlib/gzio.c"),
            Object(Matching, "zlib/inffast.c"),
            Object(Matching, "zlib/inflate.c"),
            Object(Matching, "zlib/inftrees.c"),
            Object(Matching, "zlib/trees.c"),
            Object(Matching, "zlib/uncompr.c"),
            Object(Matching, "zlib/zutil.c"),
        ],
    },
    {
        "lib": "libpng",
        "mw_version": "Wii/1.7",
        "cflags": cflags_libpng,
        "progress_category": "thirdparty",
        "objects": [
            Object(Matching, "libpng/png.c"),
            Object(Matching, "libpng/pngerror.c"),
            Object(Matching, "libpng/pngget.c"),
            Object(Matching, "libpng/pngmem.c"),
            Object(Matching, "libpng/pngread.c"),
            Object(Matching, "libpng/pngrio.c"),
            Object(Matching, "libpng/pngrtran.c"),
            Object(Matching, "libpng/pngrutil.c"),
            Object(Matching, "libpng/pngset.c"),
            Object(Matching, "libpng/pngtrans.c"),
        ],
    },
    {
        "lib": "homebuttonLib",
        "mw_version": "Wii/1.0",
        "cflags": cflags_homebutton,
        "progress_category": "sdk",
        "objects": [
            Object(Matching, "homebuttonLib/HBMFrameController.cpp"),
            Object(Matching, "homebuttonLib/HBMAnmController.cpp"),
            Object(Matching, "homebuttonLib/HBMGUIManager.cpp"),
            Object(Matching, "homebuttonLib/HBMController.cpp"),
            Object(Matching, "homebuttonLib/HBMRemoteSpk.cpp"),
            Object(Matching, "homebuttonLib/HBMAxSound.cpp"),
            Object(Matching, "homebuttonLib/HBMCommon.cpp"),
            Object(Matching, "homebuttonLib/HBMBase.cpp"),
            Object(Matching, "homebuttonLib/nw4hbm/lyt/lyt_animation.cpp"),
            Object(Matching, "homebuttonLib/nw4hbm/lyt/lyt_arcResourceAccessor.cpp"),
            Object(Matching, "homebuttonLib/nw4hbm/lyt/lyt_bounding.cpp"),
            Object(Matching, "homebuttonLib/nw4hbm/lyt/lyt_common.cpp"),
            Object(Matching, "homebuttonLib/nw4hbm/lyt/lyt_drawInfo.cpp"),
            Object(Matching, "homebuttonLib/nw4hbm/lyt/lyt_group.cpp"),
            Object(Matching, "homebuttonLib/nw4hbm/lyt/lyt_layout.cpp"),
            Object(Matching, "homebuttonLib/nw4hbm/lyt/lyt_material.cpp"),
            Object(Matching, "homebuttonLib/nw4hbm/lyt/lyt_pane.cpp"),
            Object(Matching, "homebuttonLib/nw4hbm/lyt/lyt_picture.cpp"),
            Object(Matching, "homebuttonLib/nw4hbm/lyt/lyt_resourceAccessor.cpp"),
            Object(Matching, "homebuttonLib/nw4hbm/lyt/lyt_textBox.cpp"),
            Object(Matching, "homebuttonLib/nw4hbm/lyt/lyt_window.cpp"),
            Object(Matching, "homebuttonLib/nw4hbm/math/math_triangular.cpp"),
            Object(Matching, "homebuttonLib/nw4hbm/ut/ut_binaryFileFormat.cpp"),
            Object(Matching, "homebuttonLib/nw4hbm/ut/ut_CharStrmReader.cpp"),
            Object(Matching, "homebuttonLib/nw4hbm/ut/ut_CharWriter.cpp"),
            Object(Matching, "homebuttonLib/nw4hbm/ut/ut_Font.cpp"),
            Object(Matching, "homebuttonLib/nw4hbm/ut/ut_LinkList.cpp"),
            Object(Matching, "homebuttonLib/nw4hbm/ut/ut_list.cpp"),
            Object(Matching, "homebuttonLib/nw4hbm/ut/ut_ResFont.cpp"),
            Object(Matching, "homebuttonLib/nw4hbm/ut/ut_ResFontBase.cpp"),
            Object(Matching, "homebuttonLib/nw4hbm/ut/ut_TagProcessorBase.cpp"),
            Object(Matching, "homebuttonLib/nw4hbm/ut/ut_TextWriterBase.cpp"),
            Object(Matching, "homebuttonLib/sound/mix.cpp"),
            Object(Matching, "homebuttonLib/sound/syn.cpp"),
            Object(Matching, "homebuttonLib/sound/synctrl.cpp"),
            Object(Matching, "homebuttonLib/sound/synenv.cpp"),
            Object(Matching, "homebuttonLib/sound/synmix.cpp"),
            Object(Matching, "homebuttonLib/sound/synpitch.cpp"),
            Object(Matching, "homebuttonLib/sound/synsample.cpp"),
            Object(Matching, "homebuttonLib/sound/synvoice.cpp"),
            Object(Matching, "homebuttonLib/sound/seq.cpp"),
        ],
    },
    {
        "lib": "libvpx",
        "mw_version": "Wii/1.7",
        "cflags": cflags_libvpx,
        "progress_category": "thirdparty",
        "objects": [
            Object(Matching, "libvpx/vp8/common/alloccommon.c"),
            Object(Matching, "libvpx/vp8/common/dequantize.c"),
            Object(Matching, "libvpx/vp8/common/entropy.c"),
            Object(Matching, "libvpx/vp8/common/entropymode.c"),
            Object(Matching, "libvpx/vp8/common/entropymv.c"),
            Object(Matching, "libvpx/vp8/common/extend.c"),
            Object(Matching, "libvpx/vp8/common/filter.c"),
            Object(Matching, "libvpx/vp8/common/findnearmv.c"),
            Object(NonMatching, "libvpx/vp8/common/idctllm.c"),
            Object(Matching, "libvpx/vp8/common/loopfilter.c"),
            Object(Matching, "libvpx/vp8/common/loopfilter_filters.c"),
            Object(Matching, "libvpx/vp8/common/mbpitch.c"),
            Object(Matching, "libvpx/vp8/common/mfqe.c"),
            Object(Matching, "libvpx/vp8/common/modecont.c"),
            Object(Matching, "libvpx/vp8/common/postproc.c"),
            Object(Matching, "libvpx/vp8/common/quant_common.c"),
            Object(Matching, "libvpx/vp8/common/reconinter.c"),
            Object(Matching, "libvpx/vp8/common/reconintra.c"),
            Object(Matching, "libvpx/vp8/common/reconintra4x4.c"),
            Object(Matching, "libvpx/vp8/common/rtcd.c"),
            Object(Matching, "libvpx/vp8/common/sad_c.c"),
            Object(Matching, "libvpx/vp8/common/setupintrarecon.c"),
            Object(Matching, "libvpx/vp8/common/variance_c.c"),
            Object(NonMatching, "libvpx/vp8/common/wii/reconintra_wii.c"),
            Object(Matching, "libvpx/vp8/common/wii/subpixel_wii.c"),
            Object(Matching, "libvpx/vp8/common/idct_blk.c"),
            Object(Matching, "libvpx/vp8/common/wii/copy_wii.c"),
            Object(NonMatching, "libvpx/vp8/decoder/decodemv.c"),
            Object(Matching, "libvpx/vp8/decoder/decodframe.c"),
            Object(Matching, "libvpx/vp8/decoder/detokenize.c"),
            Object(Matching, "libvpx/vp8/decoder/onyxd_if.c"),
            Object(Matching, "libvpx/vp8/encoder/dct.c"),
            Object(Matching, "libvpx/vp8/encoder/denoising.c"),
            Object(Matching, "libvpx/vp8/encoder/encodemb.c"),
            Object(Matching, "libvpx/vp8/encoder/mcomp.c"),
            Object(Matching, "libvpx/vp8/encoder/pickinter.c"),
            Object(Matching, "libvpx/vp8/encoder/quantize.c"),
            Object(Matching, "libvpx/vp8/encoder/rdopt.c"),
            Object(Matching, "libvpx/vp8/encoder/temporal_filter.c"),
            Object(Matching, "libvpx/vp8/vp8_dx_iface.c"),
            Object(Matching, "libvpx/vpx/src/vpx_codec.c"),
            Object(Matching, "libvpx/vpx/src/vpx_decoder.c"),
            Object(Matching, "libvpx/vpx_mem/vpx_mem.c"),
            Object(Matching, "libvpx/vpx_scale/generic/yv12config.c"),
            Object(Matching, "libvpx/vpx_scale/generic/yv12extend.c"),
        ],
    },
    {
        "lib": "engine",
        "mw_version": "Wii/1.7",
        "cflags": cflags_engine,
        "progress_category": "game",
        "objects": [
            Object(Matching, "engine/ApplicationFramework.cpp"),
            Object(Matching, "engine/ApplicationFramework_Draw.cpp"),
            Object(Matching, "engine/WiiApplication.cpp"),
            Object(Matching, "engine/main.cpp"),
            Object(Matching, "engine/Memory.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/SystemAdapter.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/Archive.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/CommandArgs.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/LogWriter.cpp", cflags=[*cflags_engine_core, "-i src/zlib"]),
            Object(Matching, "engine/Synchronization.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/ThreadInfo.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/Thread.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/Tree.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/SmallVector.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/File.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MemoryFile.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/LogEvents.cpp", cflags=[*cflags_engine_core, "-i src/zlib"]),
            Object(Matching, "engine/LogHeader.cpp", cflags=[*cflags_engine_core, "-i src/zlib"]),
            Object(Matching, "engine/GameLog.cpp", cflags=[*cflags_engine_core, "-i src/zlib"]),
            Object(Matching, "engine/FileManager.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/BlockStream.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/Heap.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/MemoryManager.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/Path.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/FileCache.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/WiiFile.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/ReadBuffer.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/DiscFile.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/RfpFile.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/PackFile.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/NandFile.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/PackStorage.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/Pack.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/HandleTable.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/Lzo.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/Curve.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/BezierCurveFloat.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/FloatMath.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/Triangulate.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/Floor.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/Plane.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/Matrix44.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/Quaternion.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/Spline.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/Vec2Triple.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/Transform2.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/Vec2.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/Vec3.cpp", cflags=cflags_engine_core),
            Object(Matching, "md5/md5.c", cflags=cflags_md5),
            Object(Matching, "engine/ObjectPath.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/Platform.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/ObjectFactory.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MemoryPosition.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/ObjectMemory.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/BlockSerializer.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/Serializer.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/BinarySerializer.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/Timer.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/String8.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/StringReplacer.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/StringId.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/MemoryCopy.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/SystemTime.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/Utf8.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/FileListLoader.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/BaseObject.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/Actor.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/ActorBinding.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/ActorComponent.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/AFXPostProcessComponent.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/AnimatedComponent.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/AnimLightComponent.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/AnimMeshVertexComponent.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/AtlasAnimationComponent.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/BaseCameraComponent.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/Camera3DComponent.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/CameraControllerManager.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/CameraModifierComponent.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/CameraShakeConfig.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/SoundSequence.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/SoundDescriptor.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/StreamResource.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/StreamInstance.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/CurveParams.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/FixedCameraComponent.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/CameraModifier.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/CameraGraphicComponent.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/CameraSettingsComponent.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/MusicComponent.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/MusicControllerComponent.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/MusicTrackComponent.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/ParticleGeneratorComponent.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/PleoComponent.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/PleoTextureGraphicComponent.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/ReflectionComponent.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/SoundComponent.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/TextureGraphicComponent.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/TexturePatcherComponent.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/ObjectStates.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/ContextIconsManager.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/FeedbackFXManager.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/LinkManager.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/UITextManager.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/SubSceneActor.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/CameraFeed.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/Vertex.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/GfxAdapter.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/RenderTarget.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/VideoManager.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/FileVideoStream.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/VideoChannel.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/VideoChannels.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/VideoProfiler.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/VideoLogger.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/VideoMemory.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MoveGestureResource.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/Brick.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/BrickProviderLibrary.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MusicPlayable.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/PleoPlayable.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/AlphaClipPlayer.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/AnimationClipPlayer.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/InputDevices.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/InputDevice.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/Variant.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/ClipPlayerPool.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/ClipPlayer.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/ClipPlayerWithActor.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/ColorClipPlayer.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/FXBaseClipPlayer.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/FXClipPlayer.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/GameplayEventClipPlayer.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MarkerClipPlayer.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MaterialGraphicClipPlayer.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MaterialGraphicDiffuseAlphaClipPlayer.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MaterialGraphicDiffuseColorClipPlayer.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MaterialGraphicEnableLayerClipPlayer.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MaterialGraphicUVAnimRotationClipPlayer.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MaterialGraphicUVRotationClipPlayer.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MaterialGraphicUVScaleClipPlayer.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MaterialGraphicUVScrollClipPlayer.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MaterialGraphicUVTranslationClipPlayer.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/PivotClipPlayer.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/ProportionClipPlayer.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/RotationClipPlayer.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/ScaleClipPlayer.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/SoundSetClipPlayer.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/SpawnActorClipPlayer.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/TapeLauncherClipPlayer.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/TapeReferenceClipPlayer.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/TextClipPlayer.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/TranslationClipPlayer.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/AlphaClip.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/AnimationClip.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/Clip.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/ClipWithActor.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/ColorClip.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/FXBaseClip.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/FXClip.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/GameplayEventClip.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MarkerClip.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MaterialGraphicClip.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MaterialGraphicDiffuseAlphaClip.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MaterialGraphicDiffuseColorClip.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MaterialGraphicEnableLayerClip.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MaterialGraphicUVAnimRotationClip.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MaterialGraphicUVRotationClip.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MaterialGraphicUVScaleClip.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MaterialGraphicUVScrollClip.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MaterialGraphicUVTranslationClip.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/PivotClip.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/ProportionClip.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/RotationClip.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/ScaleClip.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/SoundSetClip.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/SpawnActorClip.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/TapeLauncherClip.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/TapeReferenceClip.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/TextClip.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/TranslationClip.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/TapeCaseComponent.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/TapeCaseTemplate.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/CurveValues.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/SceneActorProvider.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/ChildActorProvider.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/UIActorProvider.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/SimpleActorProvider.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/Tape.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/TapeUnk6671DFCF.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/TapePlayer.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/TapeTrack.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/TapeTime.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/TapeRegistry.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/TapePlayerList.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/TapeObjects.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/TapePlayable.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/PlayTape.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/SceneDataManager.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/EventBrickProvider.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/ProviderPlayable.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/BrickPlayer.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MusicVideoClock.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/VideoClock.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/VideoConsumer.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/CreateVideoConsumer.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/VideoTextures.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/VideoPlayer.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/VideoThreads.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/WiiVideoConsumer.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/Resource.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/Scene.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/SceneLink.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/ObjectSearch.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/World.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/SceneLoader.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/SceneRequests.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/SceneLoaderThread.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/WorldManager.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/CellTree.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/TaskManager.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/Engine.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/BaseSoundInstance.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/VoiceInstance.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/SoundInstances.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/SoundCategories.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/Metronome.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MetronomeManager.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/Music.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MusicInstance.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MusicManager.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MusicPartResource.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MusicPartSet.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MusicPart.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MusicVoices.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MusicSetPlayer.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MusicTrackData.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MusicTrackStream.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/MusicTrackPlayer.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MusicTrackPlayers.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MusicPosition.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/MusicTrackStart.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MusicTrackStarts.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/SoundResource.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MusicTrack.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MusicSequencer.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/SoundPlayer.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/SoundPlayers.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/ResourceSet.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/ResourceFactory.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/ResourceLoader.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/ResourceLoaders.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/Resources.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/InputActionMap.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/InputActionMaps.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/InputAction.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/VideoSound.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/FadeCurves.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MusicStream.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/SoundSystem.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/SoundPlatform.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/SoundFileReader.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/PhysShape.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/PolyLine.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/PickableFactory.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/View.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/AutoEventListener.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/EventSender.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/GameEvent.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/StreamSource.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/SoundFileWriter.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/Sound.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/SoundSettings.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/NamedSoundBus.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/SoundConfig.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/SoundHandle.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/SoundInstance.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/SoundManager.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/SoundModifiers.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/VideoParams.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/OnlineVideoStream.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/LoadedVideoStream.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/DownloadVideoStream.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/CacheVideoStream.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/ResourceVideoStream.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/VideoStreamCreator.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/InputEvents.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/ShaderManager.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/VertexBuffer.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/ClearColorComponent.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/FogBoxComponent.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/Frise.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/FriseBuild.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/FriseEdges.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/FriseEdgesFit.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/FriseFill.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/FriseSides.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/FriseNarrowSides.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/FriseShape.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/FriseEnds.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/FriseHalves.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/FriseFluid.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/FriseWideSides.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/FriseSingle.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/FriseFullSides.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/FriseJoints.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/FriseDirections.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/FriseTools.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/FriseMovingMesh.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/FriseOverlayMesh.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/FriseStillMesh.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/FriseLines.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/FriseOverlay.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/FriseLengths.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/FluidSurface.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/FriseConfig.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/Frustum.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/FxDescriptor.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/RenderPass.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/SerializedVec4.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/RenderList.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/LightList.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MaskResolver.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/GFXMaterialShader_Template.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/Material.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MaterialShaderList.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MaterialTextures.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/FxBankComponent.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/GraphicComponent.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/AnimationTask.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/AnimationResources.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/AnimationFile.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/Animation3DResource.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/Animation3DDescription.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/Animation3DList.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/Animation3DPlayer.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/PlayedAnimation3D.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/Animation3DSet.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/Skeleton3DResource.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/Animation3DTree.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/Animation3DTreeNodePlayAnim.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/Animation3DTreeNodeSequence.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/Animation3DTreeResult.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/AnimTree.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/AnimTreeNodeBranchTransition.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/AnimTreeNodeTwoBranches.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/AnimTreeNodePlayAnim.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/AnimTreeNodePlayAnimInterpolateCursor.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/AnimTreeNodePlayAnimProceduralSmooth.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/AnimTreeNodePlayOnOff.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/AnimTreeNodeRandomBranch.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/AnimTreeNodeSequence.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MusicTree.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MusicTreeBlock.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MusicTreeBlockRandom.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MusicTreeBlockSequence.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MusicTreeNode.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/MusicTreeNodeBlocks.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MusicTreeNodePlayMusic.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MusicTreeNodeRandom.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/MusicTreeNodeSequence.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/AnimTreeResult.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/ActorInput.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/WiiAnimation3DPlayer.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/QuadList.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/Camera.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/FogBoxes.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/FontTemplate.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/FontText.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/Mesh3DResource.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/ModelData.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/PleoDashAdaptationSet.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/PleoDashMpd.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/PleoDashMpdResource.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/PleoDashPeriod.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/PleoDashRepresentation.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/VideoHttpResource.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/Texture.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/TextureHermesCache.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/TextureHttp.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/TextureF780863F.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/LinkComponent.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/MaskResolverComponent.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/MaterialGraphicComponent.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/Mesh3DComponent.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/AfterFxComponent.cpp", cflags=cflags_engine_core),
            Object(NonMatching, "engine/Aabb.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/Color.cpp", cflags=cflags_engine_core),
            Object(Matching, "engine/DataVersion.cpp", cflags=cflags_engine_core),
        ],
    },
    {
        "lib": "videodecoder",
        "mw_version": "Wii/1.7",
        "cflags": cflags_videodecoder,
        "progress_category": "game",
        "objects": [
            Object(Matching, "videodecoder/ConsumerImpl.cpp"),
            Object(Matching, "videodecoder/Decoder.cpp"),
            Object(Matching, "videodecoder/DecoderCommandExecutor.cpp"),
            Object(Matching, "videodecoder/DecoderList.cpp"),
            Object(Matching, "videodecoder/DecoderManager.cpp"),
            Object(Matching, "videodecoder/InStream_MPD.cpp"),
            Object(NonMatching, "videodecoder/Decoder_WebM.cpp"),
            Object(Matching, "videodecoder/Decoder_WebM_Codec_vorbis.cpp"),
            Object(Matching, "videodecoder/Decoder_WebM_Codec_vp8.cpp"),
            Object(Matching, "videodecoder/Decoder_WebM_Memory.cpp"),
            Object(Matching, "videodecoder/Decoder_WebM_MkvReaderCache.cpp"),
            Object(Matching, "videodecoder/Decoder_WebM_MkvReaderCacheAdaptive.cpp"),
            Object(Matching, "videodecoder/Decoder_WebM_Parser.cpp"),
            Object(Matching, "videodecoder/Decoder_WebM_ParsingState.cpp"),
            Object(NonMatching, "videodecoder/Decoder_WebM_StreamAdaptive.cpp"),
            Object(NonMatching, "videodecoder/Decoder_WebM_StreamAdaptiveFile.cpp"),
            Object(Matching, "videodecoder/Decoder_WebM_StreamAdaptiveFileAsyncInitializer.cpp"),
            Object(NonMatching, "videodecoder/Decoder_WebM_StreamAdaptivePlaylist.cpp"),
            Object(Matching, "videodecoder/Decoder_WebM_StreamClassic.cpp"),
            Object(Matching, "videodecoder/Decoder_WebM_Streamer.cpp"),
            Object(Matching, "videodecoder/FacadeImpl.cpp"),
            Object(Matching, "videodecoder/Factory.cpp"),
            Object(Matching, "videodecoder/Memory.cpp"),
            Object(Matching, "videodecoder/Thread.cpp"),
            Object(Matching, "videodecoder/VideoClip.cpp"),
            Object(Matching, "videodecoder/VideoClipDirector.cpp"),
            Object(Matching, "videodecoder/VideoClipStreamingControl.cpp"),
            Object(Matching, "videodecoder/AudioFormat.cpp"),
            Object(Matching, "videodecoder/ClientProfiler.cpp"),
            Object(Matching, "videodecoder/Consumer.cpp"),
            Object(Matching, "videodecoder/InStreamCreator_MPD.cpp"),
            Object(Matching, "videodecoder/Facade.cpp"),
            Object(Matching, "videodecoder/FBuff.cpp"),
            Object(Matching, "videodecoder/ImageFormat.cpp"),
        ],
    },
    {
        "lib": "libwebm",
        "mw_version": "Wii/1.7",
        "cflags": cflags_libwebm,
        "progress_category": "thirdparty",
        "objects": [
            Object(Matching, "libwebm/audiotrack.cpp"),
            Object(Matching, "libwebm/block.cpp"),
            Object(Matching, "libwebm/blockentry.cpp"),
            Object(Matching, "libwebm/blockgroup.cpp"),
            Object(Matching, "libwebm/cluster.cpp"),
            Object(Matching, "libwebm/clustercache.cpp"),
            Object(Matching, "libwebm/contentencoding.cpp"),
            Object(Matching, "libwebm/cuepoint.cpp"),
            Object(Matching, "libwebm/cues.cpp"),
            Object(Matching, "libwebm/elementheader.cpp"),
            Object(Matching, "libwebm/ebmlheader.cpp"),
            Object(Matching, "libwebm/mkvparser.cpp"),
            Object(Matching, "libwebm/mkvmemory.cpp"),
            Object(Matching, "libwebm/seekhead.cpp"),
            Object(Matching, "libwebm/segment.cpp"),
            Object(Matching, "libwebm/segmentinfo.cpp"),
            Object(Matching, "libwebm/simpleblock.cpp"),
            Object(Matching, "libwebm/track.cpp"),
            Object(Matching, "libwebm/tracks.cpp"),
            Object(Matching, "libwebm/videotrack.cpp"),
        ],
    },
    {
        "lib": "libjpeg",
        "mw_version": "Wii/1.7",
        "cflags": cflags_libjpeg,
        "progress_category": "thirdparty",
        "objects": [
            Object(Matching, "libjpeg/jcomapi.c"),
            Object(Matching, "libjpeg/jdapimin.c"),
            Object(Matching, "libjpeg/jdapistd.c"),
            Object(Matching, "libjpeg/jdatasrc.c"),
            Object(Matching, "libjpeg/jdcoefct.c"),
            Object(Matching, "libjpeg/jdcolor.c"),
            Object(Matching, "libjpeg/jddctmgr.c"),
            Object(Matching, "libjpeg/jdhuff.c"),
            Object(Matching, "libjpeg/jdinput.c"),
            Object(Matching, "libjpeg/jdmainct.c"),
            Object(Matching, "libjpeg/jdmarker.c"),
            Object(Matching, "libjpeg/jdmaster.c"),
            Object(Matching, "libjpeg/jdmerge.c"),
            Object(Matching, "libjpeg/jdphuff.c"),
            Object(Matching, "libjpeg/jdpostct.c"),
            Object(Matching, "libjpeg/jdsample.c"),
            Object(Matching, "libjpeg/jerror.c"),
            Object(Matching, "libjpeg/jidctflt.c"),
            Object(Matching, "libjpeg/jidctfst.c"),
            Object(Matching, "libjpeg/jidctint.c"),
            Object(Matching, "libjpeg/jidctred.c"),
            Object(Matching, "libjpeg/jmemmgr.c"),
            Object(Matching, "libjpeg/jmemnobs.c"),
            Object(Matching, "libjpeg/jquant1.c"),
            Object(Matching, "libjpeg/jquant2.c"),
            Object(Matching, "libjpeg/jutils.c"),
        ],
    },
    {
        "lib": "libogg",
        "mw_version": "Wii/1.7",
        "cflags": cflags_libvorbis,
        "progress_category": "thirdparty",
        "objects": [
            Object(Matching, "libogg/src/bitwise.c"),
        ],
    },
    {
        "lib": "libvorbis",
        "mw_version": "Wii/1.7",
        "cflags": cflags_libvorbis,
        "progress_category": "thirdparty",
        "objects": [
            Object(Matching, "libvorbis/lib/bitrate.c"),
            Object(Matching, "libvorbis/lib/block.c"),
            Object(Matching, "libvorbis/lib/codebook.c"),
            Object(Matching, "libvorbis/lib/envelope.c"),
            Object(Matching, "libvorbis/lib/floor0.c"),
            Object(Matching, "libvorbis/lib/floor1.c"),
            Object(Matching, "libvorbis/lib/info.c"),
            Object(Matching, "libvorbis/lib/lsp.c"),
            Object(Matching, "libvorbis/lib/mapping0.c"),
            Object(Matching, "libvorbis/lib/mdct.c"),
            Object(Matching, "libvorbis/lib/psy.c"),
            Object(Matching, "libvorbis/lib/registry.c"),
            Object(Matching, "libvorbis/lib/res0.c"),
            Object(Matching, "libvorbis/lib/sharedbook.c"),
            Object(Matching, "libvorbis/lib/smallft.c"),
            Object(Matching, "libvorbis/lib/synthesis.c"),
            Object(Matching, "libvorbis/lib/window.c"),
        ],
    },
]


# Optional callback to adjust link order. This can be used to add, remove, or reorder objects.
# This is called once per module, with the module ID and the current link order.
#
# For example, this adds "dummy.c" to the end of the DOL link order if configured with --non-matching.
# "dummy.c" *must* be configured as a Matching (or Equivalent) object in order to be linked.
def link_order_callback(module_id: int, objects: List[str]) -> List[str]:
    # Don't modify the link order for matching builds
    if not config.non_matching:
        return objects
    if module_id == 0:  # DOL
        return objects + ["dummy.c"]
    return objects


# Uncomment to enable the link order callback.
# config.link_order_callback = link_order_callback


# Optional extra categories for progress tracking
# Adjust as desired for your project
config.progress_categories = [
    ProgressCategory("game", "Game Code"),
    ProgressCategory("sdk", "SDK Code"),
    ProgressCategory("thirdparty", "Third-Party Code"),
]
# Code without a source file yet counts as the game's
config.progress_default_category = "game"
config.progress_each_module = args.verbose
# Optional extra arguments to `objdiff-cli report generate`
config.progress_report_args = [
    # Marks relocations as mismatching if the target value is different
    # Default is "functionRelocDiffs=none", which is most lenient
    # "--config functionRelocDiffs=data_value",
]

if args.mode == "configure":
    # Write build.ninja and objdiff.json
    generate_build(config)
elif args.mode == "progress":
    # Print progress information
    calculate_progress(config)
else:
    sys.exit("Unknown mode: " + args.mode)
