#!/usr/bin/env python3
"""Cross-build and run the pinned upstream Open POSIX suite inside MachOS.

This is an opt-in development suite, not a POSIX certification claim. Every
runnable test executes in the guest; compile-only tests stay on the host.
"""
import argparse
import collections
import concurrent.futures
import hashlib
import fcntl
import json
import os
from pathlib import Path
import re
import shutil
import signal
import struct
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parent.parent
REVISION = 'cad6177fa4557c2eefbc9c2bb554ded4d3fb8c02'
URL = 'https://github.com/linux-test-project/ltp'


def run(command, **kwargs):
    return subprocess.run([str(x) for x in command], check=True, cwd=ROOT, **kwargs)


def digest(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def fetch(source):
    # Reuse the same immutable-source rules as the native libc builder.
    from libc import fetch as fetch_source
    fetch_source('Open POSIX suite', {'url': URL, 'revision': REVISION,
                 'sparse': ['testcases/open_posix_testsuite']}, source)


def build(suite, output, profile):
    run([sys.executable, ROOT / 'tools/libc.py', '-p', profile])
    run([ROOT / 'tools/build.sh', profile])
    cc = ROOT / f'out/libc/{profile}/bin/x86_64-machos-cc'
    env = dict(os.environ, CC=str(cc))
    host = run(['cc', '-dumpmachine'], capture_output=True, text=True).stdout.strip()
    log = output / 'build.log'
    with log.open('w') as stream:
        subprocess.run(['./configure', '--host=x86_64-unknown-machos', '--build=' + host,
                        'CFLAGS=-O2', 'LDFLAGS=-Wl,-u,main'], cwd=suite, env=env,
                       stdout=stream, stderr=subprocess.STDOUT, check=True)
        subprocess.run(['make', 'clean'], cwd=suite, stdout=stream,
                       stderr=subprocess.STDOUT, check=True)
        result = subprocess.run(['make', '-k', 'all'], cwd=suite, env=env,
                                stdout=stream, stderr=subprocess.STDOUT)
    text = log.read_text(errors='replace')
    passed = len(re.findall(r' compile PASSED$', text, re.M))
    failed = len(re.findall(r' compile FAILED$', text, re.M))
    (output / 'build-results.json').write_text(json.dumps({
        'upstream_revision': REVISION, 'passed': passed, 'failed': failed,
        'make_exit_code': result.returncode}, indent=2) + '\n')
    print(f'Build checks: {passed} passed, {failed} failed ({log})', flush=True)
    if result.returncode or failed or not passed:
        raise RuntimeError('Upstream build checks failed; inspect build.log')


def previously_passing(reports):
    statuses = {}
    for path in reports:
        report = json.loads(path.read_text())
        if report['upstream_revision'] != REVISION:
            raise ValueError(f'Upstream revision mismatch in {path}')
        for case in report['results']:
            statuses[case['test']] = case['status']
    return {name for name, status in statuses.items() if status == 'pass'}


def stage(suite, output, interfaces, passing):
    destination = output / 'guest-suite'
    if destination.exists():
        shutil.rmtree(destination)
    shutil.copytree(suite, destination, symlinks=True)
    tests = []
    objects = 0
    for path in sorted(destination.rglob('*')):
        if path.suffix not in ('.run-test', '.test') or not path.is_file():
            continue
        with path.open('rb') as stream:
            header = stream.read(20)
        if header[:4] != b'\x7fELF':
            continue
        kind = struct.unpack_from('<H', header, 16)[0]
        if kind == 1:
            objects += 1
        elif kind == 2:
            relative = path.relative_to(destination).as_posix()
            if relative in passing:
                continue
            if interfaces and not any(name in relative.split('/') for name in interfaces):
                continue
            args = path.with_suffix('.args')
            arguments = args.read_text().strip() if args.exists() else ''
            if '\n' in arguments or '\t' in relative:
                raise RuntimeError('Invalid test manifest entry: ' + relative)
            tests.append({'index': len(tests) + 1, 'test': relative, 'arguments': arguments})
    if not tests:
        raise RuntimeError('No runnable ELF tests found; build the suite first')
    with concurrent.futures.ThreadPoolExecutor(max_workers=4) as pool:
        list(pool.map(lambda t: run(['strip', '--strip-unneeded', destination / t['test']],
                                   capture_output=True), tests))
    for test in tests:
        test['sha256'] = digest(destination / test['test'])
    (destination / 'manifest.tsv').write_text(''.join(
        t['test'] + '\t' + t['arguments'] + '\n' for t in tests))
    manifest = {'tests': tests, 'compile_only_checks': objects}
    (output / 'runtime-manifest.json').write_text(json.dumps(manifest, indent=2) + '\n')
    image = output / 'suite-base.img'
    with image.open('wb') as stream:
        stream.truncate(4 * 1024**3)
    run(['mke2fs', '-q', '-t', 'ext2', '-F', '-b', '4096', '-I', '128', '-N', '32768',
         '-m', '0', '-d', destination, image])
    return tests


def prepare(output, profile):
    cc = ROOT / f'out/libc/{profile}/bin/x86_64-machos-cc'
    runner = output / 'posix-runner'
    run([cc, ROOT / 'libc/tests/posix-runner.c', '-o', runner])
    image_root = output / 'system'
    env = dict(os.environ, MACHOS_PREBUILT_PROFILE=profile, MACHOS_IMAGE_ROOT=str(image_root))
    with (output / 'image.log').open('w') as stream:
        run([ROOT / 'tools/mkimage.sh', profile, '--fresh'], env=env,
            stdout=stream, stderr=subprocess.STDOUT)
    base = output / 'root-base.img'
    shutil.copyfile(image_root / profile / 'disk.img', base)
    run([ROOT / 'tools/put.sh', runner, '/bin/posix-runner', base])
    return {'kernel_sha256': digest(ROOT / f'kernel/out/kernel/{profile}/kernel.elf'),
            'libc_sha256': digest(ROOT / f'out/libc/{profile}/sysroot/usr/lib/libc.a'),
            'runner_sha256': digest(runner),
            'root_image_sha256': digest(base),
            'manifest_sha256': digest(output / 'runtime-manifest.json')}


def execute(output, tests, provenance, args):
    report = output / 'runtime-results.json'
    results = []
    configuration = {'upstream_revision': REVISION, 'timeout_seconds': args.timeout,
                     'qemu_arguments': args.qemu, 'provenance': provenance}
    if args.resume and report.exists():
        previous = json.loads(report.read_text())
        if any(previous.get(k) != v for k, v in configuration.items()):
            raise RuntimeError('Cannot resume: binaries, kernel, test selection or limits changed')
        results = previous['results']
    def save():
        counts = dict(collections.Counter(r['status'] for r in results))
        data = dict(configuration, total_runnable=len(tests), attempted=len(results),
                    counts=counts, results=results)
        temporary = report.with_suffix('.tmp')
        temporary.write_text(json.dumps(data, indent=2) + '\n')
        temporary.replace(report)
        print(f'{len(results)}/{len(tests)}: {counts}', flush=True)
    first = len(results) + 1
    vm = output / 'vm'
    vm.mkdir(exist_ok=True)
    serial = vm / 'serial-live.log'
    while first <= len(tests):
        last = min(first + 39, len(tests))
        for name in ('root', 'suite'):
            target = output / f'{name}-run.img'
            target.unlink(missing_ok=True)
            run(['cp', '--reflink=auto', output / f'{name}-base.img', target])
        serial.unlink(missing_ok=True)
        command = [sys.executable, ROOT / 'tools/headless.py', '--output', str(vm),
                   '--boot', str(output / 'root-run.img'), '--disk2', str(output / 'suite-run.img'),
                   '-t', str(60 + (last-first+1) * args.timeout)]
        for value in args.qemu:
            command.append('--qemu=' + value)
        command += ['login:root:posixtest',
                    'send:mkdir -p /opt/posix; mount /dev/sdb /opt/posix; '
                    f'posix-runner /opt/posix {first} {last} {args.timeout} manifest.tsv\\n',
                    'wait:POSIX_SUITE_DONE', 'send:shutdown\\n', 'shutdown:']
        seen = set()
        current = None
        progress = time.monotonic()
        problem = None
        log = output / f'vm-{first:04d}-{last:04d}.log'
        with log.open('wb') as stream:
            process = subprocess.Popen(command, cwd=ROOT, stdout=stream,
                                       stderr=subprocess.STDOUT, start_new_session=True)
            try:
                while process.poll() is None:
                    time.sleep(.25)
                    text = serial.read_text(errors='replace') if serial.exists() else ''
                    for number, name in re.findall(r'^POSIX_START\t(\d+)\t([^\r\n]+)\r?\n', text, re.M):
                        index = int(number)
                        if first <= index <= last:
                            if name != tests[index-1]['test']:
                                raise RuntimeError('Guest test identity mismatch')
                            if current is None or index > current:
                                current = index
                                progress = time.monotonic()
                    for match in re.finditer(r'^POSIX_RESULT\t(\d+)\t(\d+)\t(\d+)\t([^\t\r\n]+)\t([^\r\n]*)', text, re.M):
                        index, code, duration = map(int, match.group(1, 2, 3))
                        if not first <= index <= last or index in seen:
                            continue
                        if index != len(results)+1 or match[4] != tests[index-1]['test']:
                            raise RuntimeError('Guest test identity or ordering mismatch')
                        seen.add(index)
                        status = {0:'pass', 1:'fail', 2:'unresolved', 4:'unsupported',
                                  5:'untested', 124:'timeout'}.get(code, 'signaled' if code >= 128 else 'abnormal')
                        results.append({'index':index, 'test':match[4], 'exit_code':code,
                                        'milliseconds':duration, 'status':status, 'note':match[5]})
                        progress = time.monotonic()
                        save()
                    if time.monotonic()-progress > max(45, args.timeout+15):
                        problem = 'guest-watchdog'
                        break
            finally:
                if process.poll() is None:
                    process.send_signal(signal.SIGINT)
                    try:
                        process.wait(timeout=5)
                    except subprocess.TimeoutExpired:
                        os.killpg(process.pid, signal.SIGKILL)
                        process.wait()
        text = serial.read_text(errors='replace') if serial.exists() else ''
        log.with_suffix('.serial.log').write_text(text)
        if len(results) < last:
            stuck = len(results)+1
            if current != stuck:
                raise RuntimeError(f'VM failed between tests; inspect {log}')
            results.append({'index':stuck, 'test':tests[stuck-1]['test'], 'exit_code':None,
                            'status':'watchdog', 'note':problem or f'guest exited {process.returncode}'})
            save()
        first = len(results)+1
    save()
    return any(r['status'] not in ('pass', 'unsupported', 'untested') for r in results)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('-p', '--profile', choices=('debug', 'release'), default='release')
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--build-only', action='store_true')
    mode.add_argument('--run-only', action='store_true', help='use the existing suite, kernel and sysroot builds')
    parser.add_argument('--interface', action='append', default=[], help='run only this interface/directory; repeatable')
    parser.add_argument('--skip-passed', type=Path, action='append', default=[],
                        metavar='REPORT', help='skip passes from runtime reports, oldest first')
    parser.add_argument('--timeout', type=int, default=30, help='guest seconds per test (default: 30)')
    parser.add_argument('--resume', action='store_true', help='resume an unchanged prepared run')
    parser.add_argument('--qemu', action='append', default=[], help='extra QEMU argument; repeatable')
    args = parser.parse_args()
    if args.timeout < 1:
        parser.error('--timeout must be positive')
    if args.resume and (not args.run_only or args.interface or args.skip_passed):
        parser.error('--resume requires --run-only and uses the existing test selection')
    source = ROOT / 'out/openposix/source'
    output = ROOT / f'out/openposix/{args.profile}'
    output.mkdir(parents=True, exist_ok=True)
    lock = (ROOT / 'out/openposix/.lock').open('w')
    try:
        fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
    except BlockingIOError:
        raise RuntimeError('Another Open POSIX build or run is using this checkout') from None
    fetch(source)
    suite = source / 'testcases/open_posix_testsuite'
    if not args.run_only:
        build(suite, output, args.profile)
    if args.build_only:
        return 0
    if args.resume:
        tests = json.loads((output / 'runtime-manifest.json').read_text())['tests']
        provenance = json.loads((output / 'prepared.json').read_text())
        expected = {'kernel_sha256': ROOT / f'kernel/out/kernel/{args.profile}/kernel.elf',
                    'libc_sha256': ROOT / f'out/libc/{args.profile}/sysroot/usr/lib/libc.a',
                    'runner_sha256': output / 'posix-runner',
                    'root_image_sha256': output / 'root-base.img',
                    'manifest_sha256': output / 'runtime-manifest.json'}
        if any(digest(path) != provenance[key] for key, path in expected.items()):
            raise RuntimeError('Prepared artifacts changed; start a fresh run')
    else:
        tests = stage(suite, output, args.interface, previously_passing(args.skip_passed))
        provenance = prepare(output, args.profile)
        (output / 'prepared.json').write_text(json.dumps(provenance, indent=2) + '\n')
    return int(execute(output, tests, provenance, args))


if __name__ == '__main__':
    sys.exit(main())
