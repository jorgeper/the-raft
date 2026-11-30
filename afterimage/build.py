"""Build the Windows x64 intro with Python 3 and Zig 0.13.0 and UPX 5 on PATH."""
import json
from pathlib import Path
import subprocess
import tempfile

project = Path(__file__).resolve().parent
zig_lib = Path(json.loads(subprocess.check_output(["zig", "env"]))["lib_dir"])
with tempfile.TemporaryDirectory() as temp:
    directory = Path(temp)
    exports = directory / "crt.def"
    exports.write_text("LIBRARY msvcrt.dll\nEXPORTS\n sin\n exp\n pow\n atan2\n memset\n memcpy\n")
    library = directory / "math.lib"
    subprocess.run(["zig", "dlltool", "-m", "i386:x86-64", "-d", exports, "-l", library], check=True)
    executable = directory / "Afterimage.exe"
    subprocess.run([
        "zig", "cc", "-target", "x86_64-windows-gnu", "-isystem",
        zig_lib / "libc/include/any-windows-any", "-Os", "-msse4.1", "-ffast-math",
        "-ffreestanding", "-fno-stack-protector", "-nostdlib", "-Wl,--entry,start",
        "-Wl,--subsystem,windows", "-s", project / "intro.c", library,
        "-o", executable, "-lwinmm", "-lgdi32", "-luser32", "-lkernel32",
    ], check=True)
    raw_size = executable.stat().st_size
    subprocess.run(["upx", "--best", "--lzma", executable], check=True)
    subprocess.run(["upx", "-t", executable], check=True)
    size = executable.stat().st_size
    if size > 32000:
        raise SystemExit(f"Executable exceeds the 32 KB limit ({size} bytes)")
    (project / "Afterimage.exe").write_bytes(executable.read_bytes())
    print(f"{raw_size:,} bytes before packing, {size:,} bytes delivered")
