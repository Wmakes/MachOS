#!/usr/bin/env python3
"""Build the pinned native mlibc port and a self-contained MachOS sysroot."""
import argparse
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tomllib

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / 'out/libc'
CC = os.environ.get('CC', 'gcc')
CXX = os.environ.get('CXX', 'g++')


def run(args, **kwargs):
    return subprocess.run([str(x) for x in args], check=True, **kwargs)


def write_changed(path, contents):
    if not path.exists() or path.read_text() != contents:
        path.write_text(contents)


def install_licenses(source, name, sysroot):
    destination = sysroot / 'usr/share/licenses' / name
    for pattern in ('LICENSE*', 'COPYING*', 'COPYRIGHT*'):
        for path in source.glob(pattern):
            if path.is_file():
                destination.mkdir(parents=True, exist_ok=True)
                shutil.copy2(path, destination / path.name)


def fetch(name, spec, destination):
    if not (destination / '.git').exists():
        destination.mkdir(parents=True, exist_ok=True)
        run(['git', 'init', '-q', destination])
        run(['git', '-C', destination, 'remote', 'add', 'origin', spec['url']])
    if spec.get('sparse'):
        run(['git', '-C', destination, 'sparse-checkout', 'set', *spec['sparse']])
    head = subprocess.run(['git', '-C', destination, 'rev-parse', '--verify', 'HEAD'],
                          text=True, capture_output=True)
    actual = head.stdout.strip() if head.returncode == 0 else ''
    if actual != spec['revision']:
        if actual:
            raise RuntimeError(f'{name}: unexpected cached revision {actual}; use a fresh output directory')
        run(['git', '-C', destination, 'fetch', '--depth', '1',
             *(['--filter=blob:none'] if spec.get('sparse') else []), 'origin', spec['revision']])
        run(['git', '-C', destination, '-c', 'advice.detachedHead=false', 'checkout', '--detach', 'FETCH_HEAD'])


def generate_abi(destination):
    """Translate the SDK's literal constants and simple records, without eval."""
    source = (ROOT / 'sdk/src/abi.mach').read_text()
    constants = re.findall(r'pub val (\w+):\s*\w+\s*=\s*(0x[\da-fA-F]+|0o[0-7]+|\d+)\s*;', source)
    header = ['/* Generated from sdk/src/abi.mach; do not edit. */', '#pragma once', '#include <stdint.h>']
    for name, value in constants:
        header.append(f'#define MC_{name} UINT64_C({int(value, 0) if value.startswith("0") and len(value) > 1 else int(value)})')
    # These records are the kernel boundary, not the public POSIX ABI.
    types = {'u64': ('uint64_t', 8), 'u32': ('uint32_t', 4), 'u16': ('uint16_t', 2), 'u8': ('uint8_t', 1)}
    for name in ('Stat', 'Timespec', 'Termios'):
        body = re.search(r'pub rec ' + name + r'\s*\{([^}]+)\}', source)[1]
        header.append(f'typedef struct Mc{name} {{')
        size = 0
        for line in body.splitlines():
            line = line.split('#')[0].strip()
            if not line:
                continue
            field = re.fullmatch(r'(\w+):\s*(u64|u32|u16|u8)\s*;', line)
            if not field:
                raise RuntimeError(f'unsupported ABI field: {line}')
            ctype, alignment = types[field[2]]
            size = (size + alignment - 1) // alignment * alignment + alignment
            header.append(f'    {ctype} {field[1]};')
        header.append(f'}} Mc{name};')
        header += ['#ifdef __cplusplus', f'static_assert(sizeof(Mc{name}) == {size});', '#endif']
    destination.mkdir(parents=True, exist_ok=True)
    write_changed(destination / 'abi.h', '\n'.join(header) + '\n')
    write_changed(destination / 'errors.inc', ''.join(
        f'case MC_{name}: return E{name[2:]};\n' for name, _ in constants if name.startswith('E_')))


def prepare():
    specs = tomllib.loads((ROOT / 'libc/sources.toml').read_text())
    source = OUT / 'sources/mlibc'
    for name, spec in specs.items():
        if name == 'llvm':
            continue
        dest = source if name == 'mlibc' else source / 'subprojects' / name
        fetch(name, spec, dest)
        patch = source / 'subprojects/packagefiles' / name
        if name != 'mlibc' and patch.is_dir():
            shutil.copytree(patch, dest, dirs_exist_ok=True)
    compatibility = ROOT / 'libc/mlibc-posix-compat.patch'
    applied = subprocess.run(['git', '-C', source, 'apply', '--reverse', '--check', compatibility],
                             stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    if applied.returncode:
        run(['git', '-C', source, 'apply', '--check', compatibility])
        run(['git', '-C', source, 'apply', compatibility])
    port = source / 'sysdeps/machos'
    shutil.copytree(ROOT / 'libc/sysdeps', port, dirs_exist_ok=True)
    generate_abi(port / 'include/machos')
    bits = port / 'include/abi-bits'
    bits.mkdir(parents=True, exist_ok=True)
    for header in (source / 'abis/linux').glob('*.h'):
        shutil.copy2(header, bits / header.name)
    upstream = subprocess.check_output(['git', '-C', source, 'show', 'HEAD:meson.build'], text=True)
    marker = "if host_machine.system() == 'linux'"
    assert upstream.count(marker) == 1
    write_changed(source / 'meson.build', upstream.replace(marker,
        "if host_machine.system() == 'machos'\n\tsubdir('sysdeps/machos')\nelif host_machine.system() == 'linux'"))
    # Clang 19 instantiates the missing-sysdep diagnostic even in the discarded
    # non-template if-constexpr branch. Keep recvfrom's recvmsg fallback intact.
    patch = ROOT / 'libc/mlibc-optional-recvfrom.patch'
    applied = subprocess.run(['git', '-C', source, 'apply', '--reverse', '--check', patch],
                             stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    if applied.returncode:
        run(['git', '-C', source, 'apply', '--check', patch])
        run(['git', '-C', source, 'apply', patch])
    return source


def build(profile):
    source = prepare()
    output = OUT / profile
    output.mkdir(parents=True, exist_ok=True)
    sysroot = output / 'sysroot'
    cross = output / 'mlibc.cross'
    compiler_headers = subprocess.check_output([CC, '-print-file-name=include'], text=True).strip()
    write_changed(cross, '''[binaries]
c = @CC@
cpp = @CXX@
ar = 'ar'
strip = 'strip'
[host_machine]
system = 'machos'
cpu_family = 'x86_64'
cpu = 'x86_64'
endian = 'little'
[properties]
needs_exe_wrapper = true
[built-in options]
c_args = ['-fno-stack-protector', '-fno-pie', '-D__machos__=1', '-U__linux__', '-U__linux', '-Ulinux', '-U__gnu_linux__', '-idirafter@COMPILER_HEADERS@']
cpp_args = ['-fno-stack-protector', '-fno-pie', '-D__machos__=1', '-U__linux__', '-U__linux', '-Ulinux', '-U__gnu_linux__', '-idirafter@COMPILER_HEADERS@']
'''.replace('@COMPILER_HEADERS@', compiler_headers).replace('@CC@', repr(CC)).replace('@CXX@', repr(CXX)))
    directory = output / 'build'
    setup = ['meson', 'setup', directory, source, '--cross-file', cross,
             '--prefix=/usr', '--libdir=lib', '--default-library=static',
             '--buildtype=' + ('debug' if profile == 'debug' else 'release'),
             '-Duse_freestnd_hdrs=enabled', '-Dposix_option=enabled',
             '-Dlinux_option=disabled', '-Dglibc_option=enabled', '-Dbsd_option=disabled',
             '--wrap-mode=nodownload']
    compile_args = ['-fno-stack-protector', '-fno-pie', '-D__machos__=1', '-U__linux__', '-U__linux', '-Ulinux', '-U__gnu_linux__', '-idirafter' + compiler_headers]
    setup += ['-Dc_args=' + repr(compile_args), '-Dcpp_args=' + repr(compile_args)]
    if (directory / 'build.ninja').exists():
        setup.append('--reconfigure')
    run(setup)
    run(['ninja', '-C', directory, '-j', str(min(os.cpu_count() or 2, 8))])
    run(['meson', 'install', '-C', directory, '--destdir', sysroot], stdout=subprocess.DEVNULL)
    install_licenses(source, 'mlibc', sysroot)
    for dependency in ('frigg', 'libsmarter', 'freestnd-c-hdrs', 'freestnd-cxx-hdrs'):
        install_licenses(source / 'subprojects' / dependency, dependency, sysroot)
    wrappers = output / 'bin'
    wrappers.mkdir(exist_ok=True)
    for name in ('cc', 'gcc', 'c++', 'g++'):
        extra = ['--cxx'] if name in ('c++', 'g++') else []
        command = [sys.executable, str(ROOT / 'tools/machos_cc.py'), '--sysroot', str(sysroot),
                   '--cc', CC, '--cxx-compiler', CXX, *extra, '--']
        wrapper = wrappers / ('x86_64-machos-' + name)
        write_changed(wrapper, '#!/usr/bin/env python3\nimport os, sys\nos.execv(' + repr(sys.executable) + ', ' + repr(command) + ' + sys.argv[1:])\n')
        wrapper.chmod(0o755)
    print(sysroot)
    return sysroot


def build_cxx(profile, sysroot):
    spec = tomllib.loads((ROOT / 'libc/sources.toml').read_text())['llvm']
    source = OUT / 'sources/llvm-runtime'
    fetch('llvm', spec, source)
    patch = ROOT / 'libc/llvm-machos.patch'
    applied = subprocess.run(['git', '-C', source, 'apply', '--reverse', '--check', patch],
                             stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    if applied.returncode:
        run(['git', '-C', source, 'apply', '--check', patch])
        run(['git', '-C', source, 'apply', patch])
    directory = OUT / profile / 'cxx-build'
    resources = subprocess.check_output([CC, '-print-file-name=include'], text=True).strip()
    flags = f'-ffreestanding -fno-stack-protector -fno-pie -D__machos__=1 -U__linux__ -U__linux -Ulinux -U__gnu_linux__ -nostdinc -isystem {sysroot}/usr/include -isystem {resources}'
    run(['cmake', '--fresh', '-S', source / 'runtimes', '-B', directory, '-G', 'Ninja',
         '-DCMAKE_SYSTEM_NAME=MachOS', '-DCMAKE_SYSTEM_PROCESSOR=x86_64',
         '-DCMAKE_MODULE_PATH=' + str(ROOT / 'libc/cmake'),
         '-DCMAKE_C_COMPILER=' + CC, '-DCMAKE_CXX_COMPILER=' + CXX,
         '-DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY',
         '-DCMAKE_BUILD_TYPE=' + ('Debug' if profile == 'debug' else 'Release'),
         '-DCMAKE_C_FLAGS=' + flags, '-DCMAKE_CXX_FLAGS=' + flags + ' -nostdinc++',
         '-DCMAKE_INSTALL_PREFIX=' + str(sysroot / 'usr'),
         '-DLLVM_ENABLE_RUNTIMES=libunwind;libcxxabi;libcxx',
         '-DLLVM_INCLUDE_TESTS=OFF', '-DLLVM_ENABLE_PER_TARGET_RUNTIME_DIR=OFF',
         '-DLIBCXX_ENABLE_SHARED=OFF', '-DLIBCXX_ENABLE_STATIC=ON',
         '-DLIBCXXABI_ENABLE_SHARED=OFF', '-DLIBCXXABI_ENABLE_STATIC=ON',
         '-DLIBUNWIND_ENABLE_SHARED=OFF', '-DLIBUNWIND_ENABLE_STATIC=ON',
         '-DLIBCXX_INCLUDE_TESTS=OFF', '-DLIBCXXABI_INCLUDE_TESTS=OFF', '-DLIBUNWIND_INCLUDE_TESTS=OFF',
         '-DLIBCXX_INCLUDE_BENCHMARKS=OFF', '-DLIBCXXABI_USE_LLVM_UNWINDER=ON',
         '-DLIBCXX_HAS_MUSL_LIBC=OFF',
         '-DLIBCXX_HAS_PTHREAD_API=ON',
         '-DLIBCXX_EXTRA_SITE_DEFINES=_LIBCPP_PROVIDES_DEFAULT_RUNE_TABLE'])
    run(['cmake', '--build', directory, '-j', str(min(os.cpu_count() or 2, 8))])
    run(['cmake', '--install', directory], stdout=subprocess.DEVNULL)
    install_licenses(source, 'llvm', sysroot)
    for component in ('libcxx', 'libcxxabi', 'libunwind'):
        install_licenses(source / component, component, sysroot)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('-p', '--profile', choices=('debug', 'release'), default='debug')
    parser.add_argument('--cxx', action='store_true', help='also build libc++, libc++abi and libunwind')
    parser.add_argument('--examples', action='store_true', help='build the C and C++ guest regression programs')
    args = parser.parse_args()
    sysroot = build(args.profile)
    if args.cxx or args.examples:
        build_cxx(args.profile, sysroot)
    if args.examples:
        examples = OUT / args.profile / 'examples'
        run(['cmake', '-S', ROOT / 'libc/tests', '-B', examples, '-G', 'Ninja',
             '-DCMAKE_TOOLCHAIN_FILE=' + str(ROOT / 'libc/machos-toolchain.cmake'),
             '-DMACHOS_SYSROOT=' + str(sysroot),
             '-DCMAKE_BUILD_TYPE=' + ('Debug' if args.profile == 'debug' else 'Release')])
        run(['cmake', '--build', examples])
        for source, output in [('mlibc-c', 'c-smoke'), ('mlibc-cxx', 'cxx-smoke')]:
            shutil.copy2(examples / source, OUT / args.profile / output)


if __name__ == '__main__':
    main()
