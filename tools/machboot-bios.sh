#!/bin/sh
# Build MachBoot's real-mode entry and the freestanding Mach payload.
set -eu
cd "$(dirname "$0")/.."
OUT=machboot/out/bios/release
mach build machboot -t bios -p release
ENTRY=$(readelf -h "$OUT/machboot.elf" | awk '/Entry point address:/ {print $4}')
objcopy -O binary "$OUT/machboot.elf" "$OUT/machboot.bin"
# Check the complete memory extent, including uninitialized globals.
python3 - "$OUT/machboot.elf" <<'PY'
import struct, sys
with open(sys.argv[1], 'rb') as f:
    data = f.read()
phoff = struct.unpack_from('<Q', data, 32)[0]
phsize, phnum = struct.unpack_from('<HH', data, 54)
for i in range(phnum):
    kind, _, _, va, _, _, size, _ = struct.unpack_from('<IIQQQQQQ', data, phoff + i * phsize)
    if kind == 1 and (va < 0x10000 or va + size > 0x48000):
        raise SystemExit('MachBoot BIOS payload exceeds conventional memory layout')
PY
# The real-mode bridge and boot sectors are Mach too. Flat outputs end with a
# build-id note, so cut each one to its fixed size.
mach build machboot -t bios-bridge -p release
mach build machboot -t bios-sector -p release
cp machboot/out/bios-bridge/release/entry.bin "$OUT/entry.bin"
cp machboot/out/bios-sector/release/mbr.bin "$OUT/mbr.bin"
cp machboot/out/bios-sector/release/cd.bin "$OUT/cd.bin"
truncate -s 32768 "$OUT/entry.bin"
truncate -s 440 "$OUT/mbr.bin"
truncate -s 2048 "$OUT/cd.bin"
# The payload calls the bridge at fixed offsets; an encoding change must not move them.
python3 - "$OUT/entry.bin" <<'PY'
import sys
b = open(sys.argv[1], 'rb').read()
if b[8] != 0xe9 or b[16] != 0xe9 or b[24:31] != b'MACBIO1':
    raise SystemExit('MachBoot BIOS bridge layout moved')
PY
python3 -c 'import struct,sys; f=open(sys.argv[1],"r+b"); f.seek(32); f.write(struct.pack("<I",int(sys.argv[2],16)))' "$OUT/entry.bin" "$ENTRY"
cat "$OUT/entry.bin" "$OUT/machboot.bin" > "$OUT/payload.bin"
truncate -s 262144 "$OUT/payload.bin"
cat "$OUT/cd.bin" "$OUT/payload.bin" > "$OUT/biosboot.img"
# The installed image includes the MBR code followed by a sector-aligned
# payload. Its header also identifies the compatible runtime reload entry.
cp "$OUT/mbr.bin" "$OUT/machboot-bios.img"
truncate -s 512 "$OUT/machboot-bios.img"
cat "$OUT/payload.bin" >> "$OUT/machboot-bios.img"
python3 - "$OUT/machboot-bios.img" <<'PYCRC'
import pathlib, struct, sys, zlib
path = pathlib.Path(sys.argv[1])
image = bytearray(path.read_bytes())
struct.pack_into('<I', image, 552, zlib.crc32(image))
path.write_bytes(image)
PYCRC
