"""consumer.c through the Python binding: the loaded library's detent_version(), then one line per
probe, "KEY[ hash=H][ switch=S]\tVALUE" or "KEY...\t!STATUS" (compat/cross_version.sh compares them).
    consumer.py STORE PUBLISHER_UID KEY[,hash=H][,switch=S]...
"""

import ctypes
import sys

import detent

version = ctypes.CDLL(detent.__file__).detent_version
version.restype = ctypes.c_char_p
print(version().decode())
reader = detent.Reader(sys.argv[1], int(sys.argv[2]))
for spec in sys.argv[3:]:
    key, *options = spec.split(",")
    named = dict(option.split("=", 1) for option in options)
    hash_, switch = named.get("hash"), named.get("switch")
    found = reader.lookup(key, 0, hash_, switch)
    label = key + (f" hash={hash_}" if hash_ else "") + (f" switch={switch}" if switch else "")
    print(f"{label}\t{found.value if found else '!' + found.status.name.lower()}")
