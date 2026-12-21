#include <nl_types.h>
#include <errno.h>
#include <fcntl.h>
#include <locale.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

namespace {
struct Catalog { uint32_t magic; size_t length, count, strings; unsigned char data[]; };
constexpr uint32_t handle_magic = 0x4d434154;
uint32_t word(const unsigned char *p, bool big=false) {
    if (big) return uint32_t(p[0])<<24 | uint32_t(p[1])<<16 | uint32_t(p[2])<<8 | p[3];
    return uint32_t(p[3])<<24 | uint32_t(p[2])<<16 | uint32_t(p[1])<<8 | p[0];
}
Catalog *load_catalog(const char *path) {
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) return nullptr;
    struct stat st{};
    if (fstat(fd, &st) || !S_ISREG(st.st_mode) || st.st_size < 12 || st.st_size > 64*1024*1024) {
        close(fd); errno = EINVAL; return nullptr;
    }
    auto c = static_cast<Catalog *>(malloc(sizeof(Catalog)+st.st_size));
    if (!c) { close(fd); return nullptr; }
    c->length = st.st_size;
    size_t read_bytes=0;
    while (read_bytes<c->length) {
        auto n=read(fd,c->data+read_bytes,c->length-read_bytes);
        if (n<0 && errno==EINTR) continue;
        if (n<=0) { close(fd); free(c); errno=EINVAL; return nullptr; }
        read_bytes+=n;
    }
    close(fd);
    bool big=word(c->data)!=0x960408de;
    uint32_t width=word(c->data+4,big), depth=word(c->data+8,big);
    if (word(c->data,big)!=0x960408de || !width || !depth || width>(c->length-12)/24/depth) {
        free(c); errno=EINVAL; return nullptr;
    }
    c->count=size_t(width)*depth; c->strings=12+c->count*24;
    // Normalize the first table so catgets can be independent of host byte order.
    if (big) for (size_t i=0;i<c->count*3;i++) {
        uint32_t v=word(c->data+12+i*4,true);
        memcpy(c->data+12+i*4,&v,4);
    }
    c->magic=handle_magic;
    return c;
}
}
extern "C" nl_catd catopen(const char *name,int flag) {
    if (!name || !*name || (flag!=0 && flag!=NL_CAT_LOCALE)) { errno=EINVAL; return reinterpret_cast<nl_catd>(-1); }
    if (strchr(name,'/')) { auto c=load_catalog(name); return c ? c : reinterpret_cast<nl_catd>(-1); }
    const char *locale=nullptr;
    if (flag==NL_CAT_LOCALE) locale=setlocale(LC_MESSAGES,nullptr);
    else locale=getenv("LANG");
    if (!locale || !*locale) locale="C";
    const char *paths=getenv("NLSPATH");
    if (!paths || !*paths) paths="/usr/share/locale/%L/LC_MESSAGES/%N";
    const char *territory=strchr(locale,'_'), *codeset=strchr(locale,'.');
    size_t language_len=strcspn(locale,"_.@");
    for (const char *at=paths;;) {
        const char *end=strchr(at,':'); if (!end) end=at+strlen(at);
        char path[4096]; size_t used=0; bool overflow=false;
        for (const char *p=at;p<end;p++) {
            const char *part=p; size_t length=1;
            if (*p=='%' && p+1<end) {
                switch (*++p) {
                    case 'N': part=name; length=strlen(part); break;
                    case 'L': part=locale; length=strlen(part); break;
                    case 'l': part=locale; length=language_len; break;
                    case 't': part=territory?territory+1:""; length=strcspn(part,".@"); break;
                    case 'c': part=codeset?codeset+1:""; length=strcspn(part,"@"); break;
                    case '%': part="%"; length=1; break;
                    default: part=""; length=0; break;
                }
            }
            if (length>sizeof(path)-1-used) { overflow=true; break; }
            memcpy(path+used,part,length); used+=length;
        }
        if (at==end) { size_t n=strlen(name); if(n<sizeof(path)) {memcpy(path,name,n);used=n;} else overflow=true; }
        if (!overflow) { path[used]=0; if (auto c=load_catalog(path)) return c; }
        if (!*end) break;
        at=end+1;
    }
    errno=ENOENT; return reinterpret_cast<nl_catd>(-1);
}
extern "C" char *catgets(nl_catd descriptor,int set,int message,const char *fallback) {
    auto c=static_cast<Catalog *>(descriptor);
    if (!c || descriptor==reinterpret_cast<nl_catd>(-1) || c->magic!=handle_magic) { errno=EBADF; return const_cast<char *>(fallback); }
    if (set<1 || message<1) { errno=ENOMSG; return const_cast<char *>(fallback); }
    for(size_t i=0;i<c->count;i++) {
        auto entry=c->data+12+i*12;
        if(word(entry)!=uint32_t(set)+1 || word(entry+4)!=uint32_t(message)) continue;
        uint32_t offset=word(entry+8);
        if(offset>=c->length-c->strings || !memchr(c->data+c->strings+offset,0,c->length-c->strings-offset)) break;
        return reinterpret_cast<char *>(c->data+c->strings+offset);
    }
    errno=ENOMSG; return const_cast<char *>(fallback);
}
extern "C" int catclose(nl_catd descriptor) {
    auto c=static_cast<Catalog *>(descriptor);
    if (!c || descriptor==reinterpret_cast<nl_catd>(-1) || c->magic!=handle_magic) { errno=EBADF; return -1; }
    c->magic=0; free(c); return 0;
}
extern "C" { int getdate_err; }
extern "C" struct tm *getdate(const char *text) {
    static struct tm result;
    const char *mask=getenv("DATEMSK");
    if(!mask || !*mask) {getdate_err=1;return nullptr;}
    FILE *file=fopen(mask,"r");
    if(!file) {getdate_err=2;return nullptr;}
    struct stat st{};
    if(fstat(fileno(file),&st)) {fclose(file);getdate_err=3;return nullptr;}
    if(!S_ISREG(st.st_mode)) {fclose(file);getdate_err=4;return nullptr;}
    time_t now=time(nullptr); struct tm current{};
    if(!localtime_r(&now,&current)) {fclose(file);getdate_err=8;return nullptr;}
    char *line=nullptr; size_t capacity=0; bool invalid=false;
    while(getline(&line,&capacity,file)>=0) {
        line[strcspn(line,"\r\n")]=0;
        struct tm parsed{};
        parsed.tm_year=INT_MIN;parsed.tm_mon=parsed.tm_mday=-1;
        parsed.tm_hour=parsed.tm_min=parsed.tm_sec=parsed.tm_wday=-1;
        parsed.tm_isdst=-1;
        char *end=strptime(text,line,&parsed);
        if(!end) continue;
        while(*end==' ' || *end=='\t') end++;
        if(*end) continue;
        bool year=parsed.tm_year!=INT_MIN, month=parsed.tm_mon>=0, day=parsed.tm_mday>=0;
        bool clock=parsed.tm_hour>=0 || parsed.tm_min>=0 || parsed.tm_sec>=0;
        int weekday=parsed.tm_wday;
        if(!year) parsed.tm_year=current.tm_year;
        if(!month) parsed.tm_mon=current.tm_mon;
        if(!day) parsed.tm_mday=month?1:current.tm_mday;
        if(parsed.tm_hour<0) parsed.tm_hour=current.tm_hour;
        if(parsed.tm_min<0) parsed.tm_min=clock?0:current.tm_min;
        if(parsed.tm_sec<0) parsed.tm_sec=clock?0:current.tm_sec;
        if(!year && month && parsed.tm_mon<current.tm_mon) parsed.tm_year++;
        if(!year && !month && day && parsed.tm_mday<current.tm_mday) parsed.tm_mon++;
        if(!year && !month && !day && weekday<0 && clock && parsed.tm_hour<current.tm_hour) parsed.tm_mday++;
        if(!day && weekday>=0) parsed.tm_mday+=(weekday-current.tm_wday+7)%7;
        struct tm requested=parsed;
        time_t value=mktime(&parsed);
        if((year && parsed.tm_year!=requested.tm_year) || (month && parsed.tm_mon!=requested.tm_mon) || (day && parsed.tm_mday!=requested.tm_mday)) {invalid=true;continue;}
        if(value==time_t(-1)) {invalid=true;continue;}
        result=parsed;free(line);fclose(file);getdate_err=0;return &result;
    }
    getdate_err=ferror(file)?(errno==ENOMEM?6:5):invalid?8:7;
    free(line);fclose(file);return nullptr;
}
