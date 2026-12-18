# POSIX conformance development

MachOS uses the Open POSIX Test Suite from LTP to exercise native C interfaces.
The runner pins LTP revision `cad6177fa4557c2eefbc9c2bb554ded4d3fb8c02`.
It cross-compiles on the host and runs static MachOS executables inside QEMU.
It never runs them as Linux programs. This is a development check, not POSIX
certification or Linux binary compatibility.

## Build and run

Install the [native C/C++ prerequisites](../libc/PORTING.md), the normal MachOS
build tools, GNU make, Autoconf, a host C compiler, binutils (`strip`), QEMU and
OVMF. The runner also needs `mke2fs`, `debugfs` and `sgdisk`, as normal disk-image
assembly does. Allow several GiB for the upstream binaries and disposable
images. Root privileges are not required for image assembly or guest tests.

From the checkout root:

```sh
CC=clang CXX=clang++ python3 tools/posix.py
```

The default is release. This builds the matching kernel and native libc,
configures and rebuilds every upstream check, prepares disposable system and
test disks, then executes the runnable tests. Compile-only checks are counted
separately. The upstream source is cached under `out/openposix/source`;
profile-specific logs, manifests and reports are under `out/openposix/release`.

To stop after building:

```sh
CC=clang CXX=clang++ python3 tools/posix.py --build-only
```

After building, run an individual interface or several selected interfaces:

```sh
python3 tools/posix.py --run-only --interface mq_open --interface mq_notify
python3 tools/posix.py --run-only --interface timer_settime --timeout 120
```

`--run-only` uses the existing upstream executables, kernel and sysroot. Rebuild
after changing the libc adapters; static executables contain their linked libc.
Do not rebuild the sysroot or upstream source while a suite build is using it.
The runner refuses another simultaneous invocation in the same checkout.

Each test has a default 30-second guest limit. Some stress or timing cases
need longer. A separate host watchdog recovers when the guest stops making
progress, including tests that starve the dispatcher with realtime priority.
Run such cases again with suitable limits before interpreting a timeout as a
conformance failure. Tests can alter the guest clock, credentials and files;
use these disposable images for testing.

A stopped run can resume when its prepared artifacts and settings match:

```sh
python3 tools/posix.py --run-only --resume
```

Use the same timeout and QEMU arguments on resume. For two CPUs:

```sh
python3 tools/posix.py --run-only --qemu=-smp --qemu=2
```

## Reports

`build-results.json` records upstream compilation results. `make` can report
success even when individual checks fail, so the runner also checks upstream
`compile FAILED` markers. `runtime-manifest.json` identifies every selected
executable and its SHA-256 digest. `prepared.json` records the kernel, libc,
runner, root image and manifest digests for the run.

`runtime-results.json` retains each test's identity, exit code, elapsed time,
and status. Serial logs for each batch include failing-test diagnostics.
The runner validates the reported test name and index against the manifest.
Each batch starts from fresh copies of the prepared images. A completed run
returns nonzero if it contains failures, unresolved prerequisites, abnormal
exits, timeouts, signals or watchdog recoveries.

| Status | Meaning |
| --- | --- |
| `pass` | Upstream test returned success. |
| `fail` | Upstream test reported a failed assertion. |
| `unresolved` | A prerequisite or setup operation failed; inspect diagnostics. |
| `unsupported` / `untested` | Upstream explicitly reported this result. |
| `timeout` | Guest time limit or diagnostic-output limit reached. |
| `signaled` / `abnormal` | Test ended with a signal or another exit code. |
| `watchdog` | Guest stopped progressing; remaining tests resume in a new VM. |

Use `--skip-passed` with a report from an earlier run to focus on cases which
still need work. Pass multiple reports in chronological order to use the most
recent result for each case.

```sh
python3 tools/posix.py --run-only --skip-passed out/openposix/previous-results.json
```

RAM-backed shared mappings, shared futexes, named and process-shared
semaphores, memory locking, POSIX timers, and FIFO, round robin, sporadic and
process-scope scheduling have native implementations. The default `nobody`
account is locked and permits tests to exercise nonprivileged credentials on
fresh installations.

The stock suite includes manual checks, optional-feature probes and cases
that assume a specific platform or initial scheduling policy. For example,
the message catalogue fork test accepts a catalogue generated beforehand with
`gencat`, and a queue exhaustion test needs enough simultaneous outstanding
requests to exhaust the implementation's resources. Record the setup used
for targeted runs along with their results. Priority mutex protocols and
shared mappings of disk-backed files remain areas of development.
