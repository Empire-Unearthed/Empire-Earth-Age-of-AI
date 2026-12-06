// THE OPERATING SYSTEM: the services every part asks of it - locks, atomics, the clock, threads, events, files and
// folders, the ini files, the environment - by names of the DLL's own (included after lang.h, before every part -
// eeaimod.c). On Windows each name is the Win32 call itself, word for word (a macro: the retail DLL's machine code is
// what it was, scripts/build/code_same.py); on Linux and macOS (OpenEE64's builds there, EE_MOD_NATIVE) each is the
// POSIX way to the same meaning, below. What has no meaning off Windows - the DLL's Win32 dialogs and windows, its
// Direct3D renderer, patching the retail exe, the crash handler - stays Win32 in its own file, under #ifdef _WIN32.
// A path's separator is OS_SEP ("\\" on Windows, "/" elsewhere), a char OS_SEP_C: "ageofai" OS_SEP "ageofai.ini".

// a game object deleted by its virtual destructor (its class's first virtual function): Microsoft's C++ ABI gives
// it slot 0, with 1 for "free it too"; Itanium's (Linux, macOS) slot 1 is the one that frees, slot 0 only
// destroys. The object is named twice: pass a variable.
#ifdef _WIN32
#define OBJ_DELETE(p) ((void (__thiscall *)(void *, int))(*(void ***)p)[0])(p, 1)
#else
#define OBJ_DELETE(p) ((void (*)(void *))(*(void ***)p)[1])(p)
#endif

#ifdef _WIN32

#define OS_SEP "\\"
#define OS_SEP_C '\\'

// a lock a thread may take again while it holds it (a critical section)
typedef CRITICAL_SECTION os_lock;
#define os_lock_init(l) InitializeCriticalSection(l)
#define os_lock_enter(l) EnterCriticalSection(l)
#define os_lock_leave(l) LeaveCriticalSection(l)

// atomics on a volatile LONG (the 64 ones on a LONG64): inc/dec/add64 give the new value, the others the old
#define os_atomic_inc(p) InterlockedIncrement(p)
#define os_atomic_dec(p) InterlockedDecrement(p)
#define os_atomic_xchg(p, v) InterlockedExchange(p, v)
#define os_atomic_cas(p, v, cmp) InterlockedCompareExchange(p, v, cmp)   // v stored when *p was cmp; the old *p
#define os_atomic_add(p, v) InterlockedExchangeAdd(p, v)
#define os_atomic_or(p, v) InterlockedOr(p, v)
#define os_atomic_and(p, v) InterlockedAnd(p, v)
#define os_atomic_add64(p, v) InterlockedAdd64(p, v)
#define os_atomic_xadd64(p, v) InterlockedExchangeAdd64(p, v)
#define os_atomic_xchg64(p, v) InterlockedExchange64(p, v)
#define os_barrier() MemoryBarrier()
#define os_pause() YieldProcessor()

// the clock: milliseconds since the PC started (wraps after 49 days), a nap, the fine counter and its rate a second,
// the local date and time
#define os_ticks() GetTickCount()
#define os_sleep(ms) Sleep(ms)
#define os_perf_count(li) QueryPerformanceCounter(li)
#define os_perf_freq(li) QueryPerformanceFrequency(li)
#define os_local_time(st) GetLocalTime(st)

// threads: OS_THREAD(name, arg) heads a thread's function (it returns 0); one started (a stack of its own size: the
// bytes reserved), waited for, let go
typedef HANDLE os_thread;
#define OS_THREAD(name, arg) DWORD WINAPI name(LPVOID arg)
#define os_thread_new(fn, arg) CreateThread(NULL, 0, fn, arg, 0, NULL)
#define os_thread_new_stack(fn, arg, bytes) CreateThread(NULL, bytes, fn, arg, STACK_SIZE_PARAM_IS_A_RESERVATION, NULL)
#define os_thread_wait(t) WaitForSingleObject(t, INFINITE)
#define os_thread_close(t) CloseHandle(t)
#define os_thread_id() GetCurrentThreadId()

// events: set wakes the waiters (a manual one stays set until reset); wait gives WAIT_OBJECT_0, else WAIT_TIMEOUT
typedef HANDLE os_event;
#define os_event_new(manual, set) CreateEventA(NULL, manual, set, NULL)
#define os_event_set(e) SetEvent(e)
#define os_event_reset(e) ResetEvent(e)
#define os_event_wait(e, ms) WaitForSingleObject(e, ms)
#define os_event_close(e) CloseHandle(e)

// text: the Windows meanings (strcpyn copies at most cap - 1 characters and ends them; strlen of NULL is 0;
// sprintf has no floats)
#define os_strcpyn(d, s, cap) lstrcpynA(d, s, cap)
#define os_strcpy(d, s) lstrcpyA(d, s)
#define os_strcat(d, s) lstrcatA(d, s)
#define os_strlen(s) lstrlenA(s)
#define os_strcmp(a, b) lstrcmpA(a, b)
#define os_strcmpi(a, b) lstrcmpiA(a, b)
#define os_sprintf wsprintfA
#define os_stricmp(a, b) _stricmp(a, b)
#define os_strnicmp(a, b, n) _strnicmp(a, b, n)
#define os_strdup(s) _strdup(s)

// files and folders: GetFileAttributesA's bits (INVALID_FILE_ATTRIBUTES: none there), a folder made, a file deleted,
// copied (fail: not over one there), moved over one there, its size and time (WIN32_FILE_ATTRIBUTE_DATA's fields),
// a path made whole
#define os_file_attr(p) GetFileAttributesA(p)
#define os_mkdir(p) CreateDirectoryA(p, NULL)
#define os_file_delete(p) DeleteFileA(p)
#define os_file_copy(from, to, fail) CopyFileA(from, to, fail)
#define os_file_move(from, to) MoveFileExA(from, to, MOVEFILE_REPLACE_EXISTING)
typedef WIN32_FILE_ATTRIBUTE_DATA os_file_data;
#define os_file_info(p, fa) GetFileAttributesExA(p, GetFileExInfoStandard, fa)
#define os_full_path(p, cap, out) GetFullPathNameA(p, cap, out, NULL)

// a folder's files: a pattern ("dir\\*.eeai"), the first one (INVALID_HANDLE_VALUE: none), the next (0: no more)
typedef WIN32_FIND_DATAA os_find_data;
typedef HANDLE os_find;
#define os_find_first(pat, fd) FindFirstFileA(pat, fd)
#define os_find_next(h, fd) FindNextFileA(h, fd)
#define os_find_close(h) FindClose(h)

// the ini files: a key's text (sec or key NULL: the names, each ended, the list ended twice), a whole number, a key
// written (val NULL: deleted)
#define os_ini_get(sec, key, def, out, cap, file) GetPrivateProfileStringA(sec, key, def, out, cap, file)
#define os_ini_int(sec, key, def, file) GetPrivateProfileIntA(sec, key, def, file)
#define os_ini_set(sec, key, val, file) WritePrivateProfileStringA(sec, key, val, file)

// the environment, the command line, the program's end now
#define os_getenv(name, out, cap) GetEnvironmentVariableA(name, out, cap)
#define os_setenv(name, val) SetEnvironmentVariableA(name, val)
#define os_command_line() GetCommandLineA()
#define os_exit_now(code) TerminateProcess(GetCurrentProcess(), code)

#else   // Linux, macOS

#include <stdlib.h>
#include <ctype.h>
#include <limits.h>
#include <wchar.h>
#include <strings.h>
#include <errno.h>
#include <time.h>
#include <pthread.h>
#include <sched.h>
#include <unistd.h>
#include <dirent.h>
#include <fnmatch.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/time.h>

#define OS_SEP "/"
#define OS_SEP_C '/'

#define __thiscall   // (Windows' x86 convention: none on x64 and arm64)
#ifndef WHEEL_DELTA
#define WHEEL_DELTA 120   // a mouse wheel's notch, in Windows' units
#endif
#ifndef IDOK
#define IDOK 1   // a dialog's answer "go on", Win32's (engine/mapgen_dialog.c's stand-in gives it)
#endif

typedef int64_t LONG64;
typedef uint64_t UINT64;
#ifndef INVALID_FILE_ATTRIBUTES
#define INVALID_FILE_ATTRIBUTES ((DWORD)-1)
#endif
#ifndef FILE_ATTRIBUTE_DIRECTORY
#define FILE_ATTRIBUTE_DIRECTORY 0x10
#define FILE_ATTRIBUTE_NORMAL 0x80
#endif
#ifndef WAIT_OBJECT_0
#define WAIT_OBJECT_0 0u
#define WAIT_TIMEOUT 258u
#endif
#ifndef INVALID_HANDLE_VALUE
#define INVALID_HANDLE_VALUE ((HANDLE)(intptr_t)-1)
#endif

typedef pthread_mutex_t os_lock;
internal inline void os_lock_init(os_lock *l) {
    pthread_mutexattr_t a;
    pthread_mutexattr_init(&a);
    pthread_mutexattr_settype(&a, PTHREAD_MUTEX_RECURSIVE);   // a critical section's: its holder may take it again
    pthread_mutex_init(l, &a);
    pthread_mutexattr_destroy(&a);
}
#define os_lock_enter(l) pthread_mutex_lock(l)
#define os_lock_leave(l) pthread_mutex_unlock(l)

#define os_atomic_inc(p) __atomic_add_fetch(p, 1, __ATOMIC_SEQ_CST)
#define os_atomic_dec(p) __atomic_sub_fetch(p, 1, __ATOMIC_SEQ_CST)
#define os_atomic_xchg(p, v) __atomic_exchange_n(p, v, __ATOMIC_SEQ_CST)
#define os_atomic_cas(p, v, cmp) __extension__({ __typeof__(*(p) + 0) os_old_ = (cmp); \
    __atomic_compare_exchange_n(p, &os_old_, v, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST); os_old_; })
#define os_atomic_add(p, v) __atomic_fetch_add(p, v, __ATOMIC_SEQ_CST)
#define os_atomic_or(p, v) __atomic_fetch_or(p, v, __ATOMIC_SEQ_CST)
#define os_atomic_and(p, v) __atomic_fetch_and(p, v, __ATOMIC_SEQ_CST)
#define os_atomic_add64(p, v) __atomic_add_fetch(p, v, __ATOMIC_SEQ_CST)
#define os_atomic_xadd64(p, v) __atomic_fetch_add(p, v, __ATOMIC_SEQ_CST)
#define os_atomic_xchg64(p, v) __atomic_exchange_n(p, v, __ATOMIC_SEQ_CST)
#define os_barrier() __atomic_thread_fence(__ATOMIC_SEQ_CST)
#if defined(__x86_64__) || defined(__i386__)
#define os_pause() __builtin_ia32_pause()
#elif defined(__aarch64__)
#define os_pause() __asm__ volatile ("yield")
#else
#define os_pause() ((void)0)
#endif

internal inline DWORD os_ticks(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (DWORD)((uint64_t)t.tv_sec * 1000u + (uint64_t)t.tv_nsec / 1000000u);
}
internal inline void os_sleep(DWORD ms) {
    struct timespec t = { (time_t)(ms / 1000u), (long)(ms % 1000u) * 1000000L };
    while (nanosleep(&t, &t) && errno == EINTR) {}
}
internal inline BOOL os_perf_count(LARGE_INTEGER *li) {   // nanoseconds
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    li->QuadPart = (LONGLONG)t.tv_sec * 1000000000LL + t.tv_nsec;
    return 1;
}
internal inline BOOL os_perf_freq(LARGE_INTEGER *li) { li->QuadPart = 1000000000LL; return 1; }
internal inline void os_local_time(SYSTEMTIME *st) {
    struct timeval tv;
    struct tm tm;
    gettimeofday(&tv, NULL);
    time_t s = tv.tv_sec;
    localtime_r(&s, &tm);
    st->wYear = (WORD)(tm.tm_year + 1900);
    st->wMonth = (WORD)(tm.tm_mon + 1);
    st->wDayOfWeek = (WORD)tm.tm_wday;
    st->wDay = (WORD)tm.tm_mday;
    st->wHour = (WORD)tm.tm_hour;
    st->wMinute = (WORD)tm.tm_min;
    st->wSecond = (WORD)tm.tm_sec;
    st->wMilliseconds = (WORD)(tv.tv_usec / 1000);
}

typedef pthread_t os_thread;
#define OS_THREAD(name, arg) void *name(void *arg)
internal inline os_thread os_thread_new_stack(void *(*fn)(void *), void *arg, size_t bytes) {
    pthread_t t;
    pthread_attr_t a;
    pthread_attr_init(&a);
    if (bytes) pthread_attr_setstacksize(&a, bytes);
    int bad = pthread_create(&t, &a, fn, arg);
    pthread_attr_destroy(&a);
    return bad ? (os_thread)0 : t;
}
#define os_thread_new(fn, arg) os_thread_new_stack(fn, arg, 0)
#define os_thread_wait(t) pthread_join(t, NULL)
#define os_thread_close(t) pthread_detach(t)
internal inline DWORD os_thread_id(void) {
    static __thread DWORD id;
    static DWORD next;
    if (!id) id = __atomic_add_fetch(&next, 1, __ATOMIC_SEQ_CST);   // a number of its own for each thread, never 0
    return id;
}

struct os_event_posix { pthread_mutex_t m; pthread_cond_t c; int manual, set; };
typedef struct os_event_posix *os_event;
internal inline os_event os_event_new(int manual, int set) {
    os_event e = (os_event)calloc(1, sizeof *e);
    if (!e) return NULL;
    pthread_mutex_init(&e->m, NULL);
    pthread_cond_init(&e->c, NULL);
    e->manual = manual;
    e->set = set;
    return e;
}
internal inline BOOL os_event_set(os_event e) {
    pthread_mutex_lock(&e->m);
    e->set = 1;
    pthread_cond_broadcast(&e->c);
    pthread_mutex_unlock(&e->m);
    return 1;
}
internal inline BOOL os_event_reset(os_event e) {
    pthread_mutex_lock(&e->m);
    e->set = 0;
    pthread_mutex_unlock(&e->m);
    return 1;
}
internal inline DWORD os_event_wait(os_event e, DWORD ms) {
    struct timespec until;
    clock_gettime(CLOCK_REALTIME, &until);
    until.tv_sec += ms / 1000u;
    until.tv_nsec += (long)(ms % 1000u) * 1000000L;
    if (until.tv_nsec >= 1000000000L) { until.tv_sec++; until.tv_nsec -= 1000000000L; }
    int late = 0;
    pthread_mutex_lock(&e->m);
    while (!e->set && !late)
        late = ms == INFINITE ? pthread_cond_wait(&e->c, &e->m) != 0
                              : pthread_cond_timedwait(&e->c, &e->m, &until) != 0;
    int got = e->set;
    if (got && !e->manual) e->set = 0;   // an auto-reset event wakes one wait
    pthread_mutex_unlock(&e->m);
    return got ? WAIT_OBJECT_0 : WAIT_TIMEOUT;
}
internal inline BOOL os_event_close(os_event e) {
    if (!e) return 0;
    pthread_cond_destroy(&e->c);
    pthread_mutex_destroy(&e->m);
    free(e);
    return 1;
}

internal inline char *os_strcpyn(char *d, const char *s, int cap) {
    if (cap <= 0) return d;
    int i = 0;
    for (; i < cap - 1 && s[i]; i++) d[i] = s[i];
    d[i] = 0;
    return d;
}
#define os_strcpy(d, s) strcpy(d, s)
#define os_strcat(d, s) strcat(d, s)
#define os_strlen(s) __extension__({ const char *os_s_ = (s); os_s_ ? (int)strlen(os_s_) : 0; })
#define os_strcmp(a, b) strcmp(a, b)
#define os_strcmpi(a, b) strcasecmp(a, b)
#define os_sprintf sprintf
#define os_stricmp(a, b) strcasecmp(a, b)
#define os_strnicmp(a, b, n) strncasecmp(a, b, n)
#define os_strdup(s) strdup(s)

internal inline DWORD os_file_attr(const char *p) {
    struct stat s;
    if (stat(p, &s)) return INVALID_FILE_ATTRIBUTES;
    return S_ISDIR(s.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
}
#define os_mkdir(p) (mkdir(p, 0777) == 0)
#define os_file_delete(p) (unlink(p) == 0)
internal inline BOOL os_file_copy(const char *from, const char *to, BOOL fail) {
    if (fail && !access(to, F_OK)) return 0;
    FILE *a = fopen(from, "rb"), *b = a ? fopen(to, "wb") : NULL;
    char buf[65536];
    size_t n;
    int ok = a && b;
    while (ok && (n = fread(buf, 1, sizeof buf, a)) > 0) ok = fwrite(buf, 1, n, b) == n;
    if (a) fclose(a);
    if (b && fclose(b)) ok = 0;
    return ok;
}
#define os_file_move(from, to) (rename(from, to) == 0)
typedef struct { DWORD dwFileAttributes; FILETIME ftLastWriteTime; DWORD nFileSizeHigh, nFileSizeLow; } os_file_data;
internal inline BOOL os_file_info(const char *p, os_file_data *fa) {
    struct stat s;
    if (stat(p, &s)) return 0;
    fa->dwFileAttributes = S_ISDIR(s.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
    uint64_t t = ((uint64_t)s.st_mtime + 11644473600ull) * 10000000ull;   // FILETIME's: 100 ns since 1601
    fa->ftLastWriteTime.dwLowDateTime = (DWORD)t;
    fa->ftLastWriteTime.dwHighDateTime = (DWORD)(t >> 32);
    fa->nFileSizeHigh = (DWORD)((uint64_t)s.st_size >> 32);
    fa->nFileSizeLow = (DWORD)s.st_size;
    return 1;
}
// a path made whole: from the working folder when relative, "." and ".." taken out (the file need not be there)
internal inline DWORD os_full_path(const char *p, DWORD cap, char *out) {
    char w[PATH_MAX * 2] = "";
    if (p[0] != '/' && (!getcwd(w, PATH_MAX) || strlen(w) + 1 >= sizeof w)) return 0;
    char *seg[256];
    int n = 0;
    strncat(w, "/", sizeof w - strlen(w) - 1);
    strncat(w, p, sizeof w - strlen(w) - 1);
    for (char *s = strtok(w, "/"); s && n < 256; s = strtok(NULL, "/")) {
        if (!strcmp(s, ".")) continue;
        if (!strcmp(s, "..")) { if (n) n--; continue; }
        seg[n++] = s;
    }
    char r[PATH_MAX * 2] = "";
    size_t len = strlen(p);
    for (int i = 0; i < n; i++) {
        strncat(r, "/", sizeof r - strlen(r) - 1);
        strncat(r, seg[i], sizeof r - strlen(r) - 1);
    }
    if (!n) strcpy(r, "/");
    else if (len && p[len - 1] == '/') strncat(r, "/", sizeof r - strlen(r) - 1);
    if (strlen(r) + 1 > cap) return (DWORD)strlen(r) + 1;
    strcpy(out, r);
    return (DWORD)strlen(r);
}

// a folder's files in NTFS's order, as Windows lists them: by their names in upper case (what is listed is hashed and
// loaded in that order - the personalities - so every PC of a game must list alike); a pattern's names in any case
typedef struct { DWORD dwFileAttributes; char cFileName[MAX_PATH]; } os_find_data;
struct os_find_posix { char dir[MAX_PATH]; char (*names)[MAX_PATH]; int n, at; };
typedef struct os_find_posix *os_find;
internal int os_find_order(const void *a, const void *b) {
    const unsigned char *x = (const unsigned char *)a, *y = (const unsigned char *)b;
    for (; *x && toupper(*x) == toupper(*y); x++, y++) {}
    return toupper(*x) - toupper(*y);
}
internal inline BOOL os_find_next(os_find h, os_find_data *fd) {
    if (!h || h == (os_find)INVALID_HANDLE_VALUE || h->at >= h->n) return 0;
    const char *name = h->names[h->at++];
    char full[MAX_PATH * 2];
    snprintf(full, sizeof full, "%s/%s", h->dir, name);
    fd->dwFileAttributes = os_file_attr(full);
    os_strcpyn(fd->cFileName, name, MAX_PATH);
    return 1;
}
internal inline os_find os_find_first(const char *pat, os_find_data *fd) {
    os_find h = (os_find)calloc(1, sizeof *h);
    if (!h) return (os_find)INVALID_HANDLE_VALUE;
    char want[MAX_PATH], low[MAX_PATH];
    const char *cut = strrchr(pat, '/');
    os_strcpyn(h->dir, cut ? pat : ".", cut ? (int)(cut - pat) + 1 : 2);
    if (cut == pat) strcpy(h->dir, "/");
    os_strcpyn(want, cut ? cut + 1 : pat, MAX_PATH);
    if (!strcmp(want, "*.*")) strcpy(want, "*");
    for (char *c = want; *c; c++) *c = (char)tolower((unsigned char)*c);
    DIR *d = opendir(h->dir);
    int cap = 0;
    for (struct dirent *e; d && (e = readdir(d)); ) {
        os_strcpyn(low, e->d_name, MAX_PATH);
        for (char *c = low; *c; c++) *c = (char)tolower((unsigned char)*c);
        if (fnmatch(want, low, 0)) continue;
        if (h->n == cap) {
            void *more = realloc(h->names, (size_t)(cap = cap ? cap * 2 : 64) * MAX_PATH);
            if (!more) break;
            h->names = (char (*)[MAX_PATH])more;
        }
        os_strcpyn(h->names[h->n++], e->d_name, MAX_PATH);
    }
    if (d) closedir(d);
    qsort(h->names, (size_t)h->n, MAX_PATH, os_find_order);
    if (!os_find_next(h, fd)) {
        free(h->names);
        free(h);
        return (os_find)INVALID_HANDLE_VALUE;
    }
    return h;
}
internal inline BOOL os_find_close(os_find h) {
    if (!h || h == (os_find)INVALID_HANDLE_VALUE) return 0;
    free(h->names);
    free(h);
    return 1;
}

// the ini files as Windows reads them: [section] and key=value, both names in any case, a value's blanks around it
// and one pair of quotes round it taken off, ; and # lines comments; a write keeps the file's other lines
internal char *os_ini_load(const char *file, long *len) {
    FILE *f = fopen(file, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *t = (char *)malloc((size_t)(n > 0 ? n : 0) + 2);
    if (t) { n = n > 0 ? (long)fread(t, 1, (size_t)n, f) : 0; t[n] = 0; t[n + 1] = 0; if (len) *len = n; }
    fclose(f);
    return t;
}
// the line's name (its section's when it is one): [a, b) trimmed; 1 a section, 2 a key, 0 neither
internal int os_ini_line(const char *l, const char *end, const char **a, const char **b, const char **val) {
    while (l < end && (*l == ' ' || *l == '\t')) l++;
    if (l >= end || *l == ';' || *l == '#') return 0;
    if (*l == '[') {
        const char *c = memchr(l, ']', (size_t)(end - l));
        if (!c) return 0;
        *a = l + 1; *b = c;
        return 1;
    }
    const char *eq = memchr(l, '=', (size_t)(end - l));
    if (!eq) return 0;
    const char *e = eq;
    while (e > l && (e[-1] == ' ' || e[-1] == '\t')) e--;
    *a = l; *b = e; *val = eq + 1;
    return 2;
}
internal int os_ini_is(const char *a, const char *b, const char *name) {
    size_t n = strlen(name);
    return (size_t)(b - a) == n && !strncasecmp(a, name, n);
}
internal void os_ini_name(char *out, DWORD *o, DWORD cap, const char *a, const char *b) {   // a list's next name
    if (*o + (DWORD)(b - a) + 2 > cap) return;
    memcpy(out + *o, a, (size_t)(b - a));
    *o += (DWORD)(b - a);
    out[(*o)++] = 0;
}
internal DWORD os_ini_get(const char *sec, const char *key, const char *def, char *out, DWORD cap, const char *file) {
    if (!cap) return 0;
    char *t = os_ini_load(file, NULL);
    DWORD o = 0;
    int in = 0, found = 0;
    for (char *l = t; l && *l; ) {
        char *end = l + strcspn(l, "\r\n");
        const char *a, *b, *v = NULL;
        int k = os_ini_line(l, end, &a, &b, &v);
        if (k == 1) {
            in = sec && os_ini_is(a, b, sec);
            if (!sec) os_ini_name(out, &o, cap, a, b);
        } else if (k == 2 && in) {
            if (!key) {
                os_ini_name(out, &o, cap, a, b);
            } else if (os_ini_is(a, b, key)) {
                while (v < end && (*v == ' ' || *v == '\t')) v++;
                const char *ve = end;
                while (ve > v && (ve[-1] == ' ' || ve[-1] == '\t')) ve--;
                if (ve - v >= 2 && (*v == '"' || *v == '\'') && ve[-1] == *v) { v++; ve--; }
                size_t n = (size_t)(ve - v) < cap - 1 ? (size_t)(ve - v) : cap - 1;
                memcpy(out, v, n);
                out[n] = 0;
                o = (DWORD)n;
                found = 1;
                break;
            }
        }
        l = end + strspn(end, "\r\n");
    }
    free(t);
    if (!sec || !key) {   // a list: each name ended, the list ended twice
        if (o + 1 > cap) o = cap - 1;
        out[o] = 0;
        if (o + 1 < cap) out[o + 1] = 0;
        return o;
    }
    if (!found) { os_strcpyn(out, def ? def : "", (int)cap); o = (DWORD)strlen(out); }
    return o;
}
internal UINT os_ini_int(const char *sec, const char *key, int def, const char *file) {
    char v[64];
    os_ini_get(sec, key, "", v, sizeof v, file);
    return v[0] ? (UINT)strtol(v, NULL, 10) : (UINT)def;
}
internal BOOL os_ini_set(const char *sec, const char *key, const char *val, const char *file) {
    long n = 0;
    char *t = os_ini_load(file, &n);
    FILE *f = fopen(file, "wb");
    if (!f) { free(t); return 0; }
    int in = 0, done = 0, seen = 0;
    for (char *l = t; l && *l; ) {
        char *end = l + strcspn(l, "\r\n"), *next = end + strspn(end, "\r\n");
        const char *a, *b, *v = NULL;
        int k = os_ini_line(l, end, &a, &b, &v);
        if (k == 1) {
            if (in && !done && val) {   // the key new: at its section's end
                fprintf(f, "%s=%s\n", key, val);
                done = 1;
            }
            in = os_ini_is(a, b, sec);
            seen |= in;
        } else if (k == 2 && in && key && os_ini_is(a, b, key)) {
            if (val && !done) fprintf(f, "%s=%s\n", key, val);
            done = 1;
            l = next;
            continue;
        }
        if (!(in && !key)) fwrite(l, 1, (size_t)(next - l), f);
        if (next == end && *end == 0 && end > l) fputc('\n', f);
        l = next;
    }
    if (!done && key && val) {
        if (!seen) fprintf(f, "[%s]\n", sec);
        fprintf(f, "%s=%s\n", key, val);
    }
    free(t);
    return fclose(f) == 0;
}

internal inline DWORD os_getenv(const char *name, char *out, DWORD cap) {
    const char *v = getenv(name);
    if (!v) { if (cap) out[0] = 0; return 0; }
    size_t n = strlen(v);
    if (n + 1 > cap) return (DWORD)n + 1;
    memcpy(out, v, n + 1);
    return (DWORD)n;
}
#define os_setenv(name, val) ((val) ? setenv(name, val, 1) == 0 : unsetenv(name) == 0)
#define os_command_line() ""
#define os_exit_now(code) _exit(code)

#endif
