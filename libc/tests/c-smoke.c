#define _GNU_SOURCE
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static _Thread_local int tls_value = 23;
static int initialized;
__attribute__((constructor)) static void construct(void) { initialized = 42; }
static void finished(void) { puts("mlibc C: exit handlers passed"); }

int main(int argc, char **argv) {
    if (argc == 2 && !strcmp(argv[1], "--exec-child")) {
        assert(!strcmp(getenv("MLIBC_CHILD"), "present"));
        return 37;
    }
    assert(argc == 3 && !strcmp(argv[1], "one") && !strcmp(argv[2], "two"));
    assert(initialized == 42 && tls_value == 23);
    tls_value = 91;
    assert(atexit(finished) == 0);
    assert(setenv("MLIBC_CHILD", "present", 1) == 0);
    assert(!strcmp(getenv("MLIBC_CHILD"), "present"));
    char *memory = calloc(4096, 1);
    assert(memory && memory[4095] == 0);
    strcpy(memory, "native libc");
    memory = realloc(memory, 65536);
    assert(memory && !strcmp(memory, "native libc"));
    free(memory);
    assert(open("/no-such-mlibc-file", O_RDONLY) == -1 && errno == ENOENT);
    assert(close(-1) == -1 && errno == EBADF);
    assert(mkdir("/tmp/mlibc-check", 0700) == 0);
    FILE *file = fopen("/tmp/mlibc-check/text", "w+");
    assert(file && fprintf(file, "%s %d\n", "hello", 42) == 9);
    assert(fflush(file) == 0 && fseek(file, 0, SEEK_SET) == 0);
    char text[32];
    assert(fgets(text, sizeof(text), file) && !strcmp(text, "hello 42\n"));
    struct stat st;
    assert(fstat(fileno(file), &st) == 0 && S_ISREG(st.st_mode) && st.st_size == 9 && st.st_nlink == 1);
    assert(fclose(file) == 0);
    int fd = open("/tmp/mlibc-check/text", O_WRONLY | O_APPEND);
    assert(fd >= 0 && write(fd, "!", 1) == 1 && close(fd) == 0);
    assert(stat("/tmp/mlibc-check/text", &st) == 0 && st.st_size == 10);
    assert(unlink("/tmp/mlibc-check/text") == 0 && rmdir("/tmp/mlibc-check") == 0);
    void *mapping = mmap(NULL, 8192, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    assert(mapping != MAP_FAILED);
    memset(mapping, 7, 8192);
    assert(mprotect(mapping, 4096, PROT_READ) == 0 && munmap(mapping, 8192) == 0);
    struct timespec before, after, pause = {.tv_nsec = 1000000};
    assert(clock_gettime(CLOCK_MONOTONIC, &before) == 0);
    assert(nanosleep(&pause, NULL) == 0);
    assert(clock_gettime(CLOCK_MONOTONIC, &after) == 0);
    assert(after.tv_sec > before.tv_sec || after.tv_nsec >= before.tv_nsec);
    unsigned char random[16];
    assert(getentropy(random, sizeof(random)) == 0);
    int ends[2];
    assert(pipe(ends) == 0);
    pid_t child = fork();
    assert(child >= 0);
    if (!child) { close(ends[0]); assert(write(ends[1], "pipe", 4) == 4); _exit(17); }
    close(ends[1]);
    assert(read(ends[0], text, 4) == 4 && !memcmp(text, "pipe", 4));
    close(ends[0]);
    int status;
    assert(waitpid(child, &status, 0) == child && WIFEXITED(status) && WEXITSTATUS(status) == 17);
    assert(tls_value == 91);
    child = fork();
    assert(child >= 0);
    if (!child) { execl("/bin/mlibc-c", argv[0], "--exec-child", (char *)NULL); _exit(99); }
    assert(waitpid(child, &status, 0) == child && WIFEXITED(status) && WEXITSTATUS(status) == 37);
    printf("mlibc C: args, constructors, TLS, allocation, files, errno, memory, clock, random, fork and exec passed\n");
    return 0;
}
