#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
static unsigned long long milliseconds(void) {
    struct timespec t;if(clock_gettime(CLOCK_MONOTONIC,&t))_exit(125);
    return (unsigned long long)t.tv_sec*1000+t.tv_nsec/1000000;
}
int main(int argc,char **argv) {
    if(argc!=6)return 125;
    setvbuf(stdout,0,_IONBF,0);
    const char *root=argv[1];unsigned first=strtoul(argv[2],0,10),last=strtoul(argv[3],0,10),limit=strtoul(argv[4],0,10);
    char manifest[1024];snprintf(manifest,sizeof(manifest),"%s/%s",root,argv[5]);
    FILE *list=fopen(manifest,"r");if(!list){perror("manifest");return 125;}
    mkdir("/tmp/posix-results",0700);
    char *line=0;size_t cap=0;unsigned index=0;
    while(getline(&line,&cap,list)>=0) {
        index++;if(index<first)continue;if(index>last)break;
        line[strcspn(line,"\r\n")]=0;
        char *arguments=strchr(line,'\t');if(arguments)*arguments++=0;
        char path[2048],directory[2048],log[1024];
        snprintf(path,sizeof(path),"%s/%s",root,line);strcpy(directory,path);
        char *slash=strrchr(directory,'/');if(!slash)return 125;*slash=0;
        snprintf(log,sizeof(log),"/tmp/posix-results/%u.log",index);
        int fd=open(log,O_CREAT|O_TRUNC|O_RDWR,0600);if(fd<0){perror("log");return 125;}
        printf("POSIX_START\t%u\t%s\n",index,line);
        unsigned long long start=milliseconds();
        pid_t child=fork();if(child<0){perror("fork");close(fd);return 125;}
        if(!child) {
            setpgid(0,0);
            if(chdir(directory) || dup2(fd,1)<0 || dup2(fd,2)<0)_exit(125);
            close(fd);close(fileno(list));
            char *args[32]={path};unsigned n=1;
            if(arguments) for(char *a=strtok(arguments," \t");a && n<31;a=strtok(0," \t"))args[n++]=a;
            args[n]=0;execv(path,args);perror("exec");_exit(125);
        }
        setpgid(child,child);
        int status=0,timed=0,overflow=0;
        for(;;) {
            pid_t r=waitpid(child,&status,WNOHANG);
            if(r==child)break;
            if(r<0 && errno!=EINTR){status=125<<8;break;}
            struct stat st;if(!fstat(fd,&st) && st.st_size>1024*1024)overflow=1;
            if(milliseconds()-start>limit*1000ULL || overflow) {
                timed=1;kill(-child,SIGKILL);kill(child,SIGKILL);
                while(waitpid(child,&status,0)<0 && errno==EINTR){}break;
            }
            struct timespec nap={0,10000000};nanosleep(&nap,0);
        }
        kill(-child,SIGKILL);
        int code=WIFEXITED(status)?WEXITSTATUS(status):128+WTERMSIG(status);
        printf("POSIX_RESULT\t%u\t%d\t%llu\t%s\t%s\n",index,timed?124:code,milliseconds()-start,line,overflow?"output-limit":"");
        if(code!=0 || timed) {
            lseek(fd,0,SEEK_SET);char b[1024];ssize_t n=read(fd,b,sizeof(b)-1);
            if(n>0){b[n]=0;printf("POSIX_DIAGNOSTIC\t%u\n%s\n",index,b);}
        }
        close(fd);unlink(log);
    }
    free(line);fclose(list);puts("POSIX_SUITE_DONE");return 0;
}
