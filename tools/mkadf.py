#!/usr/bin/env python3
"""Join boot block and game image into a bootable 880 KB .adf disk image."""
import struct
import sys

ADF_SIZE = 80 * 2 * 11 * 512


def checksum(block):
    total = 0
    for (word,) in struct.iter_unpack(">I", block):
        total += word
        if total > 0xFFFFFFFF:
            total = (total + 1) & 0xFFFFFFFF
    return total ^ 0xFFFFFFFF


def main():
    boot, image, out = sys.argv[1:4]
    boot = open(boot, "rb").read()
    image = open(image, "rb").read()
    if len(boot) > 1024:
        sys.exit(f"boot block is {len(boot)} bytes, the limit is 1024")
    boot = bytearray(boot.ljust(1024, b"\0"))
    boot[4:8] = bytes(4)
    boot[4:8] = struct.pack(">I", checksum(boot))
    disk = bytes(boot) + image
    if len(disk) > ADF_SIZE - 2 * 11 * 512:     # the last cylinder holds the saved game
        sys.exit("the game does not fit on a disk")
    open(out, "wb").write(disk.ljust(ADF_SIZE, b"\0"))
    print(f"{out}: boot {len(boot)} + image {len(image)} bytes, "
          f"{ADF_SIZE - len(disk)} free")


main()
