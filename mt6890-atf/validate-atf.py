#!/usr/bin/env python3
"""Validate offline MT6890 CPE ATF build artifacts.

Usage:
    validate-atf.py OUT_DIR

The checks verify the vendor image layout, the exact MT6890 development
markers from source-fix 0005, and the BL31 ELF architecture. They do not
prove hardware behavior or certificate-chain acceptance on a device.
"""

from pathlib import Path
import hashlib
import struct
import sys


MTK_IMAGE_MAGIC = 0x58881688
MTK_SECONDARY_HEADER_OFFSET = 0x30
MTK_SECONDARY_HEADER_MAGIC = 0x58891689
MTK_IMAGE_HEADER_SIZE = 0x200
MTK_IMAGE_NAME = b"atf"
TEE_SIGN_HEADER_SIZE = 0x240
TEE_SIGN_MAGIC = b"EET KTM "
REQUIRED_MARKERS = (
    b"MT6890_TRNG_POLL_EXHAUSTED",
    b"R52_EMI_MAIN_VERIFIED",
    b"R52_EMI_TOPOLOGY_REJECT",
    b"R49_EMI_READBACK bank=EMI",
    b"MT6890_EMI_CLEAR_READBACK_FAILED",
)
FORBIDDEN_MARKERS = (b"R49_EMI_READBACK bank=SUB_EMI",)
IDENTICAL_TEE_ARTIFACTS = (
    "tee.img",
    "trustzone/bin/tee.img",
    "trustzone/bin/mt6890_atf.img",
    "trustzone/bin/mkimg_sram_atf.img",
)
REQUIRED_ARTIFACTS = (
    "tee.img",
    "trustzone/ATF_OBJ/debug/bl31.bin",
    "trustzone/ATF_OBJ/debug/bl31/bl31.elf",
    "trustzone/bin/sram_atf.img",
    "trustzone/bin/mt6890_atf_debug_pad.img",
    "trustzone/bin/mt6890_atf_debug_signed.img",
) + IDENTICAL_TEE_ARTIFACTS[1:]


def fail(message):
    raise SystemExit(f"ATF_VALIDATION_FAILED: {message}")


def read_artifact(out_dir, rel_path):
    path = out_dir / rel_path
    if path.is_symlink() or not path.is_file() or path.stat().st_size == 0:
        fail(f"missing, empty, or symlink artifact: {path}")
    return path.read_bytes()


def sha256(data):
    return hashlib.sha256(data).hexdigest()


def parse_mtk_image(tee):
    if len(tee) < MTK_IMAGE_HEADER_SIZE:
        fail("tee.img is shorter than the MTK image header")
    magic, payload_size = struct.unpack_from("<II", tee, 0)
    name = tee[8:40].split(b"\0", 1)[0]
    load_addr, mode = struct.unpack_from("<II", tee, 0x28)
    if magic != MTK_IMAGE_MAGIC:
        fail(f"unexpected MTK image magic 0x{magic:08x}")
    secondary_magic = struct.unpack_from(
        "<I", tee, MTK_SECONDARY_HEADER_OFFSET
    )[0]
    if secondary_magic != MTK_SECONDARY_HEADER_MAGIC:
        fail(f"unexpected secondary MTK header magic 0x{secondary_magic:08x}")
    if name != MTK_IMAGE_NAME:
        fail(f"unexpected MTK image name {name!r}")
    if payload_size != len(tee) - MTK_IMAGE_HEADER_SIZE:
        fail("MTK image payload size does not match file length")
    if len(tee) % 512:
        fail("tee.img length is not 512-byte aligned")
    return payload_size, load_addr, mode


def validate_elf(elf):
    if len(elf) < 0x40 or elf[:4] != b"\x7fELF":
        fail("bl31.elf is not an ELF file")
    if elf[4] != 2 or elf[5] != 1:
        fail("bl31.elf is not a little-endian ELF64 image")
    elf_type, machine = struct.unpack_from("<HH", elf, 16)
    entry = struct.unpack_from("<Q", elf, 24)[0]
    if elf_type != 2 or machine != 183:
        fail(f"unexpected ELF type/machine {elf_type}/{machine}")
    phoff = struct.unpack_from("<Q", elf, 32)[0]
    phentsize, phnum = struct.unpack_from("<HH", elf, 54)
    if phentsize != 56 or not phnum:
        fail("invalid BL31 ELF program header table")
    loads = []
    for index in range(phnum):
        offset = phoff + index * phentsize
        if offset + phentsize > len(elf):
            fail("BL31 ELF program header outside file")
        p_type, p_flags, p_offset, p_vaddr, p_paddr, p_filesz, p_memsz, p_align = (
            struct.unpack_from("<IIQQQQQQ", elf, offset)
        )
        if p_type == 1:
            loads.append((p_offset, p_vaddr, p_paddr, p_filesz, p_memsz, p_flags))
    if not loads:
        fail("BL31 ELF has no loadable segments")
    if not any(p_vaddr <= entry < p_vaddr + p_memsz for _, p_vaddr, _, _, p_memsz, _ in loads):
        fail("BL31 ELF entry point is outside loadable segments")
    return entry, loads


def main():
    if len(sys.argv) != 2:
        raise SystemExit("usage: validate-atf.py OUT_DIR")
    out_dir = Path(sys.argv[1]).resolve()
    if not out_dir.is_dir():
        fail(f"missing output directory: {out_dir}")

    blobs = {rel_path: read_artifact(out_dir, rel_path) for rel_path in REQUIRED_ARTIFACTS}
    for rel_path in REQUIRED_ARTIFACTS:
        print(f"{rel_path}: size={len(blobs[rel_path])} sha256={sha256(blobs[rel_path])}")

    raw = blobs["trustzone/ATF_OBJ/debug/bl31.bin"]
    sram = blobs["trustzone/bin/sram_atf.img"]
    pad = blobs["trustzone/bin/mt6890_atf_debug_pad.img"]
    signed = blobs["trustzone/bin/mt6890_atf_debug_signed.img"]
    tee = blobs["tee.img"]

    if raw != sram:
        fail("sram_atf.img does not equal bl31.bin")
    for rel_path in IDENTICAL_TEE_ARTIFACTS[1:]:
        if blobs[rel_path] != tee:
            fail(f"{rel_path} does not equal tee.img")

    payload_size, load_addr, mode = parse_mtk_image(tee)
    if payload_size != len(signed):
        fail("tee.img payload size does not equal signed image size")
    if tee[MTK_IMAGE_HEADER_SIZE:] != signed:
        fail("tee.img payload does not exactly equal mt6890_atf_debug_signed.img")

    if not pad.startswith(raw):
        fail("padding image does not start with raw BL31")
    if len(pad) - len(raw) > 512 or set(pad[len(raw):]) - {0}:
        fail("padding image tail is not zero padding up to 512 bytes")

    if len(signed) != TEE_SIGN_HEADER_SIZE + len(pad):
        fail("signed image does not contain exactly one TEE sign header and padding")
    if signed[: len(TEE_SIGN_MAGIC)] != TEE_SIGN_MAGIC:
        fail("signed image does not start with the expected TEE sign header magic")
    sign_header_size = struct.unpack_from("<I", signed, 8)[0]
    if sign_header_size != TEE_SIGN_HEADER_SIZE:
        fail(f"unexpected TEE sign header size 0x{sign_header_size:x}")
    if signed[TEE_SIGN_HEADER_SIZE:] != pad:
        fail("signed image payload does not exactly equal the padded BL31 image")
    if len(signed) % 512:
        fail("signed image length is not 512-byte aligned")

    if tee.count(raw) != 1 or signed.count(raw) != 1:
        fail("raw BL31 bytes must occur exactly once in signed and packaged images")

    for marker in REQUIRED_MARKERS:
        if marker not in raw:
            fail(f"required marker missing from BL31: {marker.decode()}")
        print(f"marker present: {marker.decode()}")
    for marker in FORBIDDEN_MARKERS:
        if marker in raw:
            fail(f"forbidden marker present in BL31: {marker.decode()}")
        print(f"marker absent: {marker.decode()}")

    entry, loads = validate_elf(blobs["trustzone/ATF_OBJ/debug/bl31/bl31.elf"])
    print(f"BL31 ELF: AArch64 EXEC entry=0x{entry:016x} load_segments={len(loads)}")
    for p_offset, p_vaddr, p_paddr, p_filesz, p_memsz, p_flags in loads:
        print(
            f"  LOAD off=0x{p_offset:x} vaddr=0x{p_vaddr:x} paddr=0x{p_paddr:x} "
            f"filesz=0x{p_filesz:x} memsz=0x{p_memsz:x} flags=0x{p_flags:x}"
        )

    print(
        f"MTK image header: magic=0x{MTK_IMAGE_MAGIC:08x} "
        f"payload=0x{payload_size:x} load_addr=0x{load_addr:08x} mode=0x{mode:08x}"
    )
    print("ATF_VALIDATION_PASS; offline candidate only, not a hardware qualification")


if __name__ == "__main__":
    main()
