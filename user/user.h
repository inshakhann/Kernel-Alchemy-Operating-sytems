#define SBRK_ERROR ((char *)-1)

struct stat;

// system calls
int fork(void);
int exit(int) __attribute__((noreturn));
int wait(int *);
int pipe(int *);
int write(int, const void *, int);
int read(int, void *, int);
int close(int);
int kill(int);
int exec(const char *, char **);
int open(const char *, int);
int mknod(const char *, short, short);
int unlink(const char *);
int fstat(int fd, struct stat *);
int link(const char *, const char *);
int mkdir(const char *);
int chdir(const char *);
int dup(int);
int getpid(void);
char *sys_sbrk(int, int);
int pause(int);
int uptime(void);
int sync(void);
// KALCHEMY[F1] custom syscall prototypes
int hello(void);
int getprocs(void);
struct procinfo;
int getprocinfo(struct procinfo*, int);
int trace(uint64); // KALCHEMY[F7] Include syscall 32.
int setpriority(int, int); // KALCHEMY[F5] setpriority(pid, 0..9)
int klog(int);             // KALCHEMY[F4] set kernel log flags, returns old flags

struct logentry;
int dmesg(struct logentry *, int); // KALCHEMY[F7]

int consmode(int); // KALCHEMY[F8]

struct meminfo;
int meminfo(struct meminfo *); // KALCHEMY[F10]

struct sample;
int getsched(struct sample *, int); // KALCHEMY[F11]

// ulib.c
int stat(const char *, struct stat *);
char *strcpy(char *, const char *);
void *memmove(void *, const void *, int);
char *strchr(const char *, char c);
int strcmp(const char *, const char *);
char *gets(char *, int max);
uint strlen(const char *);
void *memset(void *, int, uint);
int atoi(const char *);
int memcmp(const void *, const void *, uint);
void *memcpy(void *, const void *, uint);
char *sbrk(int);
char *sbrklazy(int);

// printf.c
void fprintf(int, const char *, ...) __attribute__((format(printf, 2, 3)));
void printf(const char *, ...) __attribute__((format(printf, 1, 2)));

// umalloc.c
void *malloc(uint);
void free(void *);
