"""Retarget Blood 0.0.22's 32-bit user IR with local LLVM 21 and ESP rust-lld."""

import ctypes as c
import os
import re
import subprocess
import sys
from pathlib import Path

root = Path(
    os.environ.get("BLOOD_ESP_TOOLS", Path(__file__).resolve().parents[1] / ".local")
)
host = "aarch64-unknown-linux-gnu"
llvm = c.CDLL(
    str(root / f"rust/toolchains/1.93.0-{host}/lib/libLLVM.so.21.1-rust-1.93.0-stable")
)
lld = root / f"esp/lib/rustlib/{host}/bin/rust-lld"
binutils = root / "packages/xtensa-esp32s3-elf/bin"
ptr, strp, num = c.c_void_p, c.c_char_p, c.c_int


def api(name, result, *args):
    fn = getattr(llvm, "LLVM" + name)
    fn.argtypes, fn.restype = args, result
    return fn


def single_thread(data):
    # The firmware has a single execution context, no allocator or tasks.
    # Preserve the compiler's FFI argument checks and runtime traps. Supply
    # zeroed per-module storage for the arena and call-context fields.
    for name, ty, init in [
        ("__blood_arena_base", "ptr", "null"),
        ("__blood_arena_wm", "i64", "0"),
        ("__blood_rt_tls", "[512 x i8]", "zeroinitializer"),
    ]:
        data = re.sub(
            "@"
            + name
            + r" = external (?:hidden )?thread_local global "
            + re.escape(ty)
            + ",",
            f"@{name} = internal global {ty} {init},",
            data,
        )
        data = data.replace(
            f"call ptr @llvm.threadlocal.address.p0(ptr @{name})",
            f"getelementptr i8, ptr @{name}, i32 0",
        )
    if "thread_local global" in data or "call ptr @llvm.threadlocal" in data:
        raise ValueError("Unexpected thread-local operation")
    return data


def draw_refills(data, seen):
    """Cooperative board-only DMA service. Do not change the WASM renderer."""
    if "@audio_refill" in data:
        raise ValueError("Unexpected existing audio_refill reference")
    changed = False
    for name in ("gfx_image", "gfx_label_box"):
        # Blood 0.0.22 emits ordinary nounwind helpers with one entry block.
        pattern = (r'(?m)^define hidden fastcc i8 @blood\$trainer_trainer\.' + name +
                   r'\$[0-9a-f]{32}\([^\n]+\) align 64 #0 \{\nentry_alloca:\n')
        data, count = re.subn(pattern, r"\g<0>  call void @audio_refill()\n", data)
        if count:
            if count != 1 or name in seen or "attributes #0 = { nounwind " not in data:
                raise ValueError(f"Unexpected Xtensa draw helper: {name}")
            seen.add(name)
            changed = True
    if changed:
        data += "\ndeclare void @audio_refill() nounwind\n"
    return data


def lower(folder, out, display=True):
    inputs = sorted(folder.glob("*-shard_[0-9]*.ll"))
    if not inputs:
        raise ValueError("Expected at least one user IR shard")
    ctx = api("ContextCreate", ptr)()
    module, msg = None, strp()
    exported = set()
    refills = set()
    for path in inputs:
        data = path.read_text()
        if 'target triple = "wasm32-unknown-unknown"' not in data:
            raise ValueError("Expected wasm32-unknown-unknown")
        data = re.sub(
            r"(?m)^target datalayout = .*$",
            'target datalayout = "e-m:e-p:32:32-v1:8:8-i64:64-i128:128-n32"',
            data,
        )
        data = data.replace(
            'target triple = "wasm32-unknown-unknown"',
            'target triple = "xtensa-none-elf"',
        )
        data = re.sub(
            r' "target-cpu"="generic" "target-features"="[^"]+"',
            ' "target-cpu"="esp32s3"',
            data,
        )
        exported.update(re.findall(r'"wasm-export-name"="([^"]+)"', data))
        data = re.sub(r' "wasm-export-name"="[^"]+"', "", data)
        if "wasm" in data or '"target-cpu"="esp32s3"' not in data:
            raise ValueError("Unsupported target-specific IR")
        if display:
            data = draw_refills(single_thread(data), refills)
            # Xtensa windowed calls use a7 for argument six. A non-leaf frame
            # pointer in this backend overwrites it before renderer entry.
            data = data.replace('"frame-pointer"="non-leaf"', '"frame-pointer"="none"')
        data = data.encode()
        buf = api("CreateMemoryBufferWithMemoryRangeCopy", ptr, strp, c.c_size_t, strp)(
            data, len(data), b"blood"
        )
        chunk = ptr()
        if api("ParseIRInContext", num, ptr, ptr, c.POINTER(ptr), c.POINTER(strp))(
            ctx, buf, c.byref(chunk), c.byref(msg)
        ):
            raise ValueError(msg.value)
        if module is None:
            module = chunk
        elif api("LinkModules2", num, ptr, ptr)(module, chunk):
            raise ValueError("IR link error")
    if display and refills != {"gfx_image", "gfx_label_box"}:
        raise ValueError("Missing Xtensa renderer DMA checkpoint")
    if not exported:
        raise ValueError("No reachable exports")
    options = api("CreatePassBuilderOptions", ptr)()
    err = api("RunPasses", ptr, ptr, strp, ptr, ptr)(
        module,
        b"verify,internalize,globaldce,strip-dead-prototypes,verify",
        None,
        options,
    )
    if err:
        raise RuntimeError(api("GetErrorMessage", strp, ptr)(err))
    api("DisposePassBuilderOptions", None, ptr)(options)
    if api("WriteBitcodeToFile", num, ptr, strp)(module, bytes(out.with_suffix(".bc"))):
        raise OSError("LLVM bitcode write failed")
    if api("PrintModuleToFile", num, ptr, strp, c.POINTER(strp))(
        module, bytes(out.with_suffix(".ll")), c.byref(msg)
    ):
        raise OSError(msg.value)
    api("DisposeModule", None, ptr)(module)
    api("ContextDispose", None, ptr)(ctx)
    subprocess.run(
        [
            lld,
            "-flavor",
            "gnu",
            "-r",
            "--lto-O2",
            "--lto-obj-path=" + str(out),
            "-o",
            out.with_suffix(".linked.o"),
            out.with_suffix(".bc"),
        ],
        check=True,
    )
    listing = subprocess.check_output(
        [binutils / "xtensa-esp32s3-elf-nm", "-g", out], text=True
    )
    print(listing, end="")
    defined = set(re.findall(r"(?m)^\w+ T (\w+)$", listing))
    expected = {"bj_draw","bj_step","bj_colors","bj_boot","bj_focus","bj_study"}
    external = set(re.findall(r"(?m)^\s+U (\S+)$", listing))
    if (
        defined != exported
        or exported != expected
        or display != ("audio_refill" in external)
        or external
        - {
            "__blood_trap_integer_overflow_id",
            "__blood_trap_assertion_failed_id",
            "__blood_trap_bounds_check_id",
            "__blood_trap_division_by_zero_id",
            "__blood_trap_shift_out_of_bounds_id",
            "memcpy", "memset", "memmove", "audio_refill",
            "__adddf3","__divdf3","__fixdfsi","__gedf2","__gtdf2","__ledf2",
            "__ltdf2","__muldf3","__subdf3","__unorddf2","__floatsidf","__eqdf2",
            "__floatunsidf","__fixunsdfsi","__nedf2","__divdi3","__moddi3",
            "__udivdi3","__umoddi3","__muldi3","__floatdidf","__floatundidf","__fixdfdi",
            "__blood_export_enter",
            "__blood_export_leave",
        }
    ):
        raise ValueError("Check exports and external runtime requirements")
    return exported


if __name__ == "__main__":
    lower(Path(sys.argv[1]), Path(sys.argv[2]))
