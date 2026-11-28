#!/usr/bin/env python3
"""Sanitize clang-only asm symbol labels in GCC-generated assembly.

The WIP Kernel (modules-wip/Kernel/include/interPoint.hpp) renames
Rinegine::LinkTest::Kernel::ERROR_likely_you_forgot_to_link_lrg_kernel via
__asm__("...") to a string containing ANSI escape sequences and emoji.
Clang's integrated assembler accepts such symbol names; GNU as (used by
GCC) rejects them. This script rewrites every occurrence of that asm
symbol in a .s file to the plain Itanium-mangled name, so the exact same
framework sources can be built with GCC without any modification.

Usage: sanitize_asm.py file.s [file2.s ...]   (edits files in place)
"""
import re
import sys

PLAIN = b"_ZN8Rinegine8LinkTest6Kernel42ERROR_likely_you_forgot_to_link_lrg_kernelEv"
# The asm name starts with "\n\n\033[1;31m" and ends with "\033[0m\n\n".
PATTERN = re.compile(rb"\n\n\x1b\[1;31m.*?\x1b\[0m\n\n", re.DOTALL)


def main() -> int:
    if len(sys.argv) < 2:
        print(__doc__)
        return 2
    for path in sys.argv[1:]:
        with open(path, "rb") as f:
            data = f.read()
        sanitized = PATTERN.sub(PLAIN, data)
        if sanitized != data:
            with open(path, "wb") as f:
                f.write(sanitized)
    return 0


if __name__ == "__main__":
    sys.exit(main())
