import struct
import zlib
import sys

MAGIC_NUMBER = 0x1F2E3D4C
HEADER_VERSION = 1

def pack_binary(binary):
    app = open(binary, "rb").read()
    header = struct.pack(
        "<4I", #little-endian; 4 32-bit words
        MAGIC_NUMBER,
        HEADER_VERSION,
        len(app), #Size of the app
        zlib.crc32(app), #CRC32 of app
    )

    header = header.ljust(0x200, b"\xFF") #Pad header to 512 bytes with flash-erased value

    packed_app = header + app
    open(f"{sys.argv[2]}/final_image.bin", "wb").write(packed_app)

if __name__ == "__main__":
    pack_binary(sys.argv[1])

#Usage: python pack_image.py <app_binary> <out_path>