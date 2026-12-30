# C and C++ programs on MachOS

Cross-compile on an x86_64 Linux host with an installed, unmodified GCC or
Clang. Supply MachOS headers, startup code and libraries through the options
below. The output is a static x86_64 ELF executable using native MachOS
syscalls. Use a kernel built from the same development checkout as the sysroot.

## Build the target libraries

From the checkout root:

```sh
CC=clang CXX=clang++ python3 tools/libc.py -p release --cxx
```

This builds mlibc and the libc++, libc++abi and libunwind libraries. The
compiler executables are stock host tools. Building these target libraries is
separate from compiling applications; both GCC and Clang applications can use
this sysroot. See [the porting guide](PORTING.md) for host prerequisites.

## Compile C directly

Run in Bash from the checkout root. Choose `gcc` or `clang`:

```sh
sysroot="$PWD/out/libc/release/sysroot"
cc=gcc
compiler_headers="$($cc -print-file-name=include)"

"$cc" -m64 -fhosted -fno-stack-protector -fno-pie \
  -D__machos__=1 -U__linux__ -U__linux -Ulinux -U__gnu_linux__ -nostdinc \
  -isystem "$sysroot/usr/include" -isystem "$compiler_headers" \
  -std=c11 -O2 hello.c \
  -nostdlib -static -no-pie -Wl,--eh-frame-hdr -Wl,-u,main \
  "$sysroot/usr/lib/crt1.o" -L"$sysroot/usr/lib" \
  -Wl,--start-group -lc -lm -lgcc -Wl,--end-group -o hello
```

For example, `hello.c` can contain:

```c
#include <stdio.h>
int main(void) {
    puts("Hello from native MachOS C");
    return 0;
}
```

The header options select MachOS's C ABI. Clearing Linux macros prevents
application conditionals from selecting direct Linux system calls. Explicit
startup and libraries prevent the host's glibc startup from entering the
executable. `-Wl,-u,main` also supports programs whose main function lives in
an archive. For separate compilation, use the same compilation options with
`-c`; supply the startup and library options at the final link.

## Compile C++ directly

Choose `g++` or `clang++`. Use the target libc++ headers and libraries together;
the host's libstdc++ headers and binaries belong to its own operating system.

```sh
sysroot="$PWD/out/libc/release/sysroot"
cxx=g++
compiler_headers="$($cxx -print-file-name=include)"

"$cxx" -m64 -fno-stack-protector -fno-pie \
  -D__machos__=1 -U__linux__ -U__linux -Ulinux -U__gnu_linux__ -nostdinc -nostdinc++ \
  -isystem "$sysroot/usr/include/c++/v1" \
  -isystem "$sysroot/usr/include" -isystem "$compiler_headers" \
  -std=c++20 -O2 hello.cpp \
  -nostdlib -static -no-pie -Wl,--eh-frame-hdr -Wl,-u,main \
  "$sysroot/usr/lib/crt1.o" -L"$sysroot/usr/lib" \
  -Wl,--start-group -lc++ -lc++abi -lunwind -lc -lm -lgcc \
  -Wl,--end-group -o hello-cxx
```

For example, `hello.cpp` can contain:

```cpp
#include <iostream>
#include <vector>

int main() {
    std::vector<int> values{1, 2, 3};
    std::cout << "Hello from native MachOS C++: " << values.size() << '\n';
}
```

These are static executables. Shared libraries, PIE, dynamic loading and Linux
binaries need separate support. A program's POSIX API requirements must also
be implemented by the current MachOS kernel and libc; compiling successfully
alone does not establish that it will run correctly.

## CMake

The supplied configuration invokes stock compiler binaries directly:

```sh
cmake -S libc/tests -B out/my-c-and-cpp -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/libc/stock-toolchain.cmake" \
  -DMACHOS_SYSROOT="$PWD/out/libc/release/sysroot" \
  -DMACHOS_CC=gcc -DMACHOS_CXX=g++
cmake --build out/my-c-and-cpp
```

Substitute `clang` and `clang++` to use Clang. Use a separate build directory
when switching compiler families. For your own project, replace `libc/tests`
with its source directory and use ordinary `add_executable` targets.

## Copy and run

Build a disposable disk, copy the executable into it while QEMU is stopped,
then boot it:

```sh
tools/mkimage.sh release --fresh
tools/put.sh hello /bin/hello out/release/disk.img
tools/run.sh --boot out/release/disk.img
```

Inside MachOS, log in and run `hello`. `tools/put.sh` reads and writes the image
on the host; it is not an installed guest command. On an already running
system, transfer the binary through the available file-transfer tools and set
its execute permission with `chmod +x`.

The direct CMake configurations have been checked with GCC/G++ 16.2.1 and
Clang/Clang++ 23.1.5, including running both C and C++ outputs on MachOS.
Older compiler versions may need separate checks against the pinned libc++
headers.
