#!/usr/bin/env python3
"""Compile/link native static MachOS C or C++ programs against a built sysroot."""
import argparse
from pathlib import Path
import subprocess
import sys


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--sysroot', required=True, type=Path)
    parser.add_argument('--cxx', action='store_true')
    parser.add_argument('--cc', default='gcc')
    parser.add_argument('--cxx-compiler', default='g++')
    args, rest = parser.parse_known_args()
    if rest and rest[0] == '--':
        rest = rest[1:]
    root = args.sysroot.resolve()
    compiler = args.cxx_compiler if args.cxx else args.cc
    resources = subprocess.check_output([args.cc, '-print-file-name=include'], text=True).strip()
    if rest == ['-dumpmachine']:
        print('x86_64-unknown-machos')
        return
    if any(arg in rest for arg in ('-shared', '--shared', '-pie', '-m32', '-mx32')):
        parser.error('this port currently supports static x86_64 executables only')
    # Applications have a hosted libc, including C++'s special main linkage.
    # Startup objects and libraries are still supplied explicitly below.
    command = [compiler, '-fhosted', '-fno-stack-protector', '-fno-pie', '-D__machos__=1', '-U__linux__', '-U__linux', '-Ulinux', '-U__gnu_linux__',
               '-nostdinc']
    if args.cxx:
        command += ['-nostdinc++', '-isystem', str(root / 'usr/include/c++/v1')]
    command += ['-isystem', str(root / 'usr/include'), '-isystem', resources]
    if not any(arg in rest for arg in ('-c', '-S', '-E', '-fsyntax-only', '--version', '-dumpmachine')):
        command += ['-nostdlib', '-static', '-no-pie', '-Wl,--eh-frame-hdr', '-Wl,-u,main', str(root / 'usr/lib/crt1.o')]
        command += rest + ['-L' + str(root / 'usr/lib'), '-Wl,--start-group']
        if args.cxx:
            command += ['-lc++', '-lc++abi', '-lunwind']
        command += ['-lc', '-lm', '-lgcc', '-Wl,--end-group']
    else:
        command += rest
    raise SystemExit(subprocess.run(command).returncode)


if __name__ == '__main__':
    main()
