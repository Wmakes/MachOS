sysdep_supported_options = {'posix': true, 'glibc': true}
libc_sources += files('entry.cpp', 'sysdeps.cpp', 'threads.cpp', 'posix.cpp', 'catalog.cpp', 'signals.cpp', 'scheduling.cpp', 'aio.cpp', 'timers.cpp', 'poll.cpp', 'fork.cpp')
rtld_sources += files('sysdeps.cpp')
libc_include_dirs += include_directories('include')
rtld_include_dirs += include_directories('include')

if not no_headers
    install_subdir('include/abi-bits', install_dir: get_option('includedir'), follow_symlinks: true)
    install_headers('include/machos/abi.h', subdir: 'machos')
endif

if not headers_only
    custom_target('crt1', build_by_default: true,
        command: c_compiler.cmd_array() + ['-c', '-o', '@OUTPUT@', '@INPUT@'],
        input: 'crt1.S', output: 'crt1.o', install: true,
        install_dir: get_option('libdir'))
endif
