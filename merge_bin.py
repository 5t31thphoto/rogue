# PlatformIO post-build: one full-flash image (bootloader + partitions + boot_app0 + app at their offsets) for the
# web installer and for `esptool write_flash 0x0`. It fails the build loudly rather than leave a half image behind.
Import("env")
import os, subprocess
from os.path import join, isfile

def after_build(source, target, env):
    build_dir = env.subst("$BUILD_DIR")
    project_dir = env.subst("$PROJECT_DIR")
    out_bin = join(project_dir, "firmware_merged.bin")
    bootloader = join(build_dir, "bootloader.bin")
    partitions = join(build_dir, "partitions.bin")
    firmware = join(build_dir, "firmware.bin")
    boot_app0 = None
    for c in [join(env.subst("$PROJECT_PACKAGES_DIR"), "framework-arduinoespressif32", "tools", "partitions", "boot_app0.bin"),
              join(build_dir, "boot_app0.bin")]:
        if isfile(c):
            boot_app0 = c
            break
    for p in (bootloader, partitions, firmware):
        if not isfile(p):
            raise RuntimeError("[merge] missing " + p)
    parts = ["0x1000", bootloader, "0x8000", partitions]
    if boot_app0:
        parts += ["0xe000", boot_app0]
    parts += ["0x10000", firmware]
    py = env.subst("$PYTHONEXE")
    # esptool 5 spells it merge-bin / --flash-mode; older releases merge_bin / --flash_mode. Try the new, then the old.
    attempts = [
        [py, "-m", "esptool", "--chip", "esp32", "merge-bin", "-o", out_bin, "--flash-mode", "qio", "--flash-freq", "80m", "--flash-size", "16MB"] + parts,
        [py, "-m", "esptool", "--chip", "esp32", "merge_bin", "-o", out_bin, "--flash_mode", "qio", "--flash_freq", "80m", "--flash_size", "16MB"] + parts,
    ]
    if isfile(out_bin):
        os.remove(out_bin)
    for cmd in attempts:
        print("[merge]", " ".join(cmd))
        if subprocess.call(cmd) == 0 and isfile(out_bin) and os.path.getsize(out_bin) > 0:
            print("[merge] OK", out_bin, os.path.getsize(out_bin))
            return
    raise RuntimeError("[merge] esptool could not build firmware_merged.bin")

env.AddPostAction("$BUILD_DIR/firmware.bin", after_build)
