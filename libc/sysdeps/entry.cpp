#include <stdint.h>
#include <stdlib.h>
#include <elf.h>
#include <mlibc/elf/startup.h>
#include <machos/syscall.hpp>

extern "C" void __dlapi_enter(uintptr_t *);
extern "C" int main(int, char **, char **);
extern "C" char **environ;
extern "C" char __ehdr_start[];
extern "C" { void *__dso_handle = &__dso_handle; }

// mlibc retains this vector until exit. Argument/environment bytes remain on
// the original stack; only their pointers are repacked into the ELF ABI layout.
extern "C" [[noreturn]] void __machos_entry(size_t argc, char **argv, char **envp) {
    size_t envc = 0;
    while (envp[envc]) ++envc;
    size_t bytes = (argc + envc + 3 + 32) * sizeof(uintptr_t);
    auto result = machos::call(MC_MMAP, 0, bytes,
        MC_PROT_READ | MC_PROT_WRITE | ((MC_MAP_PRIVATE | MC_MAP_ANONYMOUS) << 8));
    if (machos::failed(result)) { machos::call(MC_EXIT, 127); __builtin_trap(); }
    auto stack = reinterpret_cast<uintptr_t *>(result);
    size_t n = 0;
    stack[n++] = argc;
    for (size_t i = 0; i < argc; ++i) stack[n++] = reinterpret_cast<uintptr_t>(argv[i]);
    stack[n++] = 0;
    for (size_t i = 0; i < envc; ++i) stack[n++] = reinterpret_cast<uintptr_t>(envp[i]);
    stack[n++] = 0;
    unsigned char random[16];
    if (machos::call(MC_GETRANDOM, reinterpret_cast<uintptr_t>(random), sizeof(random)) != sizeof(random)) {
        machos::call(MC_EXIT, 127); __builtin_trap();
    }
    auto ehdr = reinterpret_cast<const Elf64_Ehdr *>(__ehdr_start);
    auto uid = machos::call(MC_GETUID), euid = machos::call(MC_GETEUID);
    auto gid = machos::call(MC_GETGID), egid = machos::call(MC_GETEGID);
    const uintptr_t aux[][2] = {
        {AT_PAGESZ, 4096},
        {AT_PHDR, reinterpret_cast<uintptr_t>(__ehdr_start) + ehdr->e_phoff},
        {AT_PHENT, ehdr->e_phentsize}, {AT_PHNUM, ehdr->e_phnum},
        {AT_ENTRY, ehdr->e_entry},
        {AT_UID, uid}, {AT_EUID, euid}, {AT_GID, gid}, {AT_EGID, egid},
        {AT_SECURE, uid != euid || gid != egid},
        {AT_EXECFN, reinterpret_cast<uintptr_t>(argc ? argv[0] : "")},
    };
    for (const auto &pair : aux) { stack[n++] = pair[0]; stack[n++] = pair[1]; }
    // AT_RANDOM is consumed during initialization. Its source is still live.
    stack[n++] = AT_RANDOM; stack[n++] = reinterpret_cast<uintptr_t>(random);
    stack[n++] = AT_NULL; stack[n++] = 0;
    __dlapi_enter(stack);
    exit(main(mlibc::entry_stack.argc, mlibc::entry_stack.argv, environ));
}
