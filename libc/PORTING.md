# Native C and C++ on MachOS

This is the first native mlibc port: cross-compile static x86_64 ELF programs
on a Linux host and run them on MachOS. It does not provide Linux binary
compatibility or a compiler that runs inside MachOS.

## Build and use

The host needs Clang/Clang++ 19 or newer, Python 3.11+, Git, Meson 1.3+, Ninja and
CMake 3.24+. The normal MachOS/QEMU prerequisites are needed for guest tests.
Set `CC` and `CXX` to matching compiler versions (CI uses `clang-19` and
`clang++-19`). GCC 14 lacks builtins used by the pinned libc++ headers.
The first build downloads immutable revisions from `sources.toml`. Subsequent
builds reuse the sources under `out/libc/sources`.

The build applies `mlibc-posix-compat.patch` for missing POSIX declarations,
clock and thread integration, and the limits supported by the native adapters.
`mlibc-optional-recvfrom.patch` lets Clang accept an unavailable optional socket
hook. These patches and the sysdeps overlay are the maintained sources; files
under `out/` are disposable build products.

From the repository root:

```sh
CC=clang CXX=clang++ python3 tools/libc.py --examples
out/libc/debug/bin/x86_64-machos-cc hello.c -o hello
out/libc/debug/bin/x86_64-machos-c++ -std=c++20 hello.cpp -o hello-cxx
python3 tools/test.py mlibc socket-kernel socket-kernel-smp
```

Use `-p release` with the builder and test runner for optimized libraries and
examples. `--examples` builds mlibc, libc++, libc++abi, libunwind and both
regression programs. Without it, the default builds only mlibc; `--cxx` adds
the C++ runtime libraries. The generated `gcc`/`g++` aliases behave like the
`cc`/`c++` wrappers. They are host tools and refer to their checkout's absolute
paths; rebuild them after moving the checkout.

Use the kernel built from this checkout. The pthread, signal, message-queue,
scheduler and timer adapters need the matching native syscall implementations;
previously released kernels do not provide this development ABI.

Copy a resulting executable to a disposable development image with
`tools/put.sh hello /bin/hello IMAGE`, then run it in MachOS's shell. The libc
tests use isolated images and do not modify the interactive development disk.
Normal MachOS builds do not require the C/C++ toolchain or download these
dependencies. The base Mach userland remains built with mach.

For CMake projects, use the supplied toolchain file. A real consumer example
is included and can be built with:

```sh
cmake -S libc/tests -B out/libc-consumer -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/libc/machos-toolchain.cmake" \
  -DMACHOS_SYSROOT="$PWD/out/libc/debug/sysroot"
cmake --build out/libc-consumer
```

The wrappers select target headers before compiler resource headers, suppress
host libc/C++ libraries, identify the preprocessor target as `__machos__`
instead of `__linux__`, and link the target CRT and static runtime libraries.
They are a bootstrap toolchain, not a patched upstream GCC target. Autotools
projects may need `config.sub`/host recognition changes for MachOS.

## ABI and startup

The public C ABI uses mlibc's Linux ABI headers to obtain conventional POSIX
types, structure layouts and constants. These are library interfaces, not
the kernel ABI. `sysdeps/sysdeps.cpp` translates native errors, open flags,
stat records, argument vectors and return values; it calls MachOS's native
syscalls. `tools/libc.py` generates the private native constants/records from
`sdk/src/abi.mach`, with layout assertions. No Linux syscall emulation exists.

MachOS enters an executable with argc/argv/envp in registers. `crt1.S` and
`entry.cpp` construct the initial vector mlibc expects, supply ELF program
headers, page size, credentials, secure-execution state and kernel entropy,
then enter mlibc's static initialization. mlibc initializes TLS and constructors
before C/C++ main and handles exit functions and destructors afterward. The
kernel's existing executable startup convention is preserved.

mlibc's lock words are 32 bits. The kernel adds `FUTEX_WAIT32` (101) and
`FUTEX_WAKE32` (102), while the existing 64-bit syscalls retain their original
argument counts and semantics. The regression covers a four-byte word at the
end of a readable page, timeout/value mismatch and legacy callers with garbage
in unused argument registers. Futex timeout arithmetic rejects overflow.

## Upstream inputs and modifications

- mlibc 7.0.0 and its four build dependencies are pinned by full Git revisions
  in `sources.toml`. The builder adds one Meson OS selection and overlays the
  MachOS sysdeps; it does not edit an existing Mach dependency submodule.
- libc++, libc++abi and libunwind use LLVM 21.1.8 from one pinned revision.
  `llvm-machos.patch` selects the POSIX locale interface, disables unavailable
  message catalogs, obtains random bytes via `getentropy`, and makes libunwind
  use ELF program-header iteration instead of glibc's dynamic-symbol probe.
  This is essential for static executables without a dynamic symbol hash.
- `cmake/Platform/MachOS.cmake` reuses Unix ELF build conventions. Target code
  is compiled with Linux platform macros undefined, so libc++ does not issue
  Linux futex syscalls behind the port's back.
- Upstream license notices are installed under the sysroot's
  `usr/share/licenses/`; preserve them when distributing libraries/binaries.

The source caches are build products. Edit the tracked overlay or patch rather
than files under `out/`. A cached checkout at a different revision is refused;
use a fresh output directory when updating pins or changing the host compiler.

## Tested surface and current limits

The C guest regression exercises arguments/environment, constructors, static
TLS, calloc/realloc/free, stdio, open/append, stat, errno translation, files and
directories, memory mappings/protection, clocks/sleep, random bytes, pipes,
fork/wait and exec. The C++ regression exercises vectors, strings, algorithms,
streams, filesystem queries/removal, static and thread-local initialization,
local-static guards, virtual destructors, exceptions/unwinding, random_device
and process-exit destructors. The same cases run against debug and release
libraries. Existing kernel, POSIX and Mach std tests check compatibility.

This is a working initial port, not full POSIX compatibility:

- Static ET_EXEC executables only. Shared libraries, PIE, dlopen/dlsym and
  dynamic loading are not supported by this toolchain milestone.
- Native pthread creation, per-thread TLS, exit, join, mutexes and condition
  variables work in focused guest tests. Scheduling, signal-mask and affinity
  attributes are applied before a new thread runs. Joined and detached thread
  resources are reclaimed, and deferred cancellation is supported. Priority
  inheritance and protection mutex protocols still need work.
- Mach std and mlibc currently have separate process runtimes/TLS contracts;
  mixing both runtimes in one executable is outside this milestone.
- Connected local stream and datagram socket pairs support read/write,
  nonblocking descriptors, shutdown and descriptor inheritance. General socket
  adapters, directory iteration, full termios, polling and relative-dirfd
  operations remain incomplete. Native
  fsync/fdatasync flush the block cache; O_SYNC/O_DSYNC writes use the same
  stronger flush. These operations do not yet supply per-file writeback.
  Supported fcntl operations are intentionally limited. Unsupported features
  return ENOSYS/ENOTSUP or the upstream library's documented failure behavior.
- RAM-backed files support shared writable mappings, sparse growth and
  truncation, including invalidation of mappings past the new end of file.
  Shared mappings of disk files and nonzero disk-file resizing still need
  implementation. Anonymous MAP_SHARED mappings retain physical sharing
  across fork. Shared futexes, named semaphores and unnamed process-shared
  semaphores are supported.
- stat timestamps/allocated-block counts are limited by the native record.
  unlink/rmdir type checking uses a separate stat because native REMOVE has
  one operation for both; it does not supply atomic POSIX type checking under
  concurrent replacement.
- CMake consumer builds and the guest regressions cover the first supported
  use cases. Building the libraries does not imply every exported libc/C++
  function works. Host-side native compilers and arbitrary third-party
  packages are separate milestones.

The development adapters also provide named priority message queues, signal
handlers/masks/waits and realtime queuing, alternate signal stacks, interval
and POSIX timers, CPU clocks, GNU message catalogues, DATEMSK parsing, and a
bounded asynchronous file-I/O pool with request priority ordering. Native
scheduling supports FIFO, round robin and sporadic servers. Process-scope
threads share a kernel scheduling context with a separate local priority
queue. Sporadic server execution is accounted using the monotonic clock and
budgets are enforced at scheduling and timer interrupt boundaries (the timer
interval is 10 ms). For non-sporadic policies, `sched_getparam` supplies a
default sporadic period, budget and low priority that applications can
replace before choosing `SCHED_SPORADIC`. RLIMIT_NOFILE, RLIMIT_AS, RLIMIT_DATA and RLIMIT_MEMLOCK
are enforced, and memory locking covers mapped RAM regions. Focused guest
checks exercise these paths on one and two CPUs.

The priority mutex protocols, disk-backed shared mappings and some resource
limits and error cases remain areas of work.

## Upstream POSIX suite

See [the POSIX testing guide](../docs/posix-testing.md) for the pinned Open
POSIX suite, cross-build commands, individual interface reruns and result
interpretation. Building every check and executing every runnable test are
separate results. Runtime failures and unresolved prerequisites are retained
in the report rather than converted to skips or successful stubs.

Next: use those runtime failures to complete resource management, shared
memory and the remaining thread/signal semantics. Dynamic linking and native
compiler hosting are separate milestones.

For direct stock GCC/Clang commands and the CMake configuration, see
[native C and C++ applications](COMPILING.md).
