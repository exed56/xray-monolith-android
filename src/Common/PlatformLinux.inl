#include <stdio.h>
#include <cstring>
#include <stdlib.h> // for malloc
#include <unistd.h> // for rmdir
#ifndef __HAIKU__
#include <sys/fcntl.h>
#endif
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/param.h>
#include <errno.h>
#include <stdarg.h>
#include <ctype.h>
#include <limits.h> // for PAGESIZE...
#include <math.h>
#include <sched.h>

#include <algorithm> // for min max

#include <string>
#include <alloca.h>
#include <pthread.h>
#include <fcntl.h>
#include <sys/mman.h> // for mmap / munmap
#include <dirent.h>
#include <utime.h>
#include <ctime>

#define _LINUX // for GameSpy

#define MAX_PATH PATH_MAX + 1

#define WINAPI

#define _copysign copysign

#define _cdecl //__attribute__((cdecl))

#define __cdecl _cdecl
#define __stdcall
#define __fastcall

#define __pragma(...) _Pragma(#__VA_ARGS__)
#define CALLBACK

#define __except(X) catch(X)

#define GetCurrentProcessId getpid

inline void Sleep(int ms)
{
    usleep(ms * 1000);
}

inline void _splitpath(const char* path, // Path Input
        char* drive, // Drive     : Output
        char* dir, // Directory : Output
        char* fname, // Filename  : Output
        char* ext // Extension : Output
        )
{
    if(!path)
        return;

    const char *p, *end;

    if(drive)
        strcpy(drive, "");

    end = NULL;
    for(p = path; *p; p++)
        if(*p == '/' || *p == '\\')
            end = p + 1;

    if(end)
    {
        if(dir)
        {
            memcpy(dir, path, end - path);
            dir[end - path] = 0;
        }
        path = end;
    }
    else if(dir)
        dir[0] = 0;

    end = strchr(path, '.');

    if(!end)
        end = p;

    if(fname)
    {
        memcpy(fname, path, end - path);
        fname[end - path] = 0;
    }

    if(ext)
        strcpy(ext, end);
}

#include <iostream>
inline void OutputDebugString(const char *str) // for linux debugger
{
    std::cerr << str;
}

inline unsigned long GetLastError()
{
    return 0;
}

inline int GetExceptionCode()
{
    return 0;
}

inline void convert_path_separators(char * path);

#include <inttypes.h>
typedef int32_t BOOL;
typedef uint16_t WORD;
typedef uint8_t BYTE; // недостающий в наборе (используется _color.h и др.)
typedef uint32_t DWORD;
typedef int32_t LONG;
#ifndef _LIBRAW_TYPES_H
typedef int64_t INT64;
typedef uint64_t UINT64;
#endif

typedef char* LPSTR;
typedef char* PSTR;
typedef char* LPTSTR;
typedef const char* LPCSTR;
typedef const char* LPCTSTR;
typedef unsigned int UINT;
typedef long long int LARGE_INTEGER;
typedef unsigned long long int ULARGE_INTEGER;

typedef struct _EXCEPTION_POINTERS {
} EXCEPTION_POINTERS, *PEXCEPTION_POINTERS;

#if defined(XR_ARCHITECTURE_X64) || defined(XR_ARCHITECTURE_ARM64) || defined(XR_ARCHITECTURE_E2K)
typedef int64_t INT_PTR;
typedef uint64_t UINT_PTR;
typedef int64_t LONG_PTR;
#else
typedef int INT_PTR;
typedef unsigned int UINT_PTR;
typedef long LONG_PTR;
#endif

typedef void* HANDLE;
typedef void* HMODULE;
typedef void* PVOID;
typedef void* LPVOID;
#if defined(XR_ARCHITECTURE_PPC64)
typedef LONG_PTR WPARAM;
#else
typedef UINT_PTR WPARAM;
#endif
typedef LONG_PTR LPARAM;
typedef long HRESULT;
typedef long LRESULT;
typedef void* HWND;
typedef void* HDC;

typedef struct _RECT {
    long left;
    long top;
    long right;
    long bottom;
} RECT, *PRECT;

typedef struct tagPOINT {
    long x;
    long y;
} POINT, *PPOINT, *LPPOINT;

#define WM_USER 0x0400

#define TRUE true
#define FALSE false
#define NONE 0
#define CONST const

typedef dirent DirEntryType;

#define _O_WRONLY O_WRONLY
#define _O_RDONLY O_RDONLY
#define _O_TRUNC O_TRUNC
#define _O_CREAT O_CREAT
#define _S_IWRITE S_IWRITE
#define _S_IREAD S_IREAD
#define _O_BINARY 0
#define O_BINARY 0
#define O_SEQUENTIAL 0
#define SH_DENYWR S_IRUSR | S_IWUSR // Windows share-mode не нужен; 3-й аргумент open() = mode при O_CREAT

#if __has_include(<SDL_stdinc.h>)
#include <SDL_stdinc.h>
#define itoa SDL_itoa
#define _itoa_s SDL_itoa
#else
#define itoa(...) do { static_assert(false, "SDL_stdinc.h is missing"); } while (false)
#define _itoa_s(...) do { static_assert(false, "SDL_stdinc.h is missing"); } while (false)
#endif

#define _stricmp stricmp
#define strcmpi stricmp
#define lstrcpy strcpy
#define stricmp strcasecmp
#define strupr SDL_strupr
// error code numbers from original MS strcpy_s return value
inline int strcpy_s(char *dest, size_t num, const char *source)
{
    if(!dest)
        return EINVAL;

    if(0 == num)
    {
        dest[0] = '\0';
        return ERANGE;
    }

    if(!source)
    {
        dest[0] = '\0';
        return EINVAL;
    }

    size_t i;
    for(i = 0; i < num; i++)
    {
        if((dest[i] = source[i]) == '\0')
            return 0;
    }
    dest[0] = '\0';
    return ERANGE;
}

template <size_t num>
inline int strcpy_s(char (&dest)[num], const char *source) { return strcpy_s(dest, num, source); }

inline int strncpy_s(char * dest, size_t dst_size, const char * source, size_t num)
{
    if (!dest || (0 == dst_size))
        return EINVAL;

    if(0 == num)
    {
        dest[0] = '\0';
        return 0;
    }

    if (!source)
    {
        dest[0] = '\0';
        return EINVAL;
    }

    size_t i, end;
    if(num < dst_size)
        end = num;
    else
        end = dst_size - 1;

    for(i = 0; i < end && source[i]; i++)
        dest[i] = source[i];

    if(!source[i] || end == num)
    {
        dest[i] = '\0';
        return 0;
    }

    dest[0] = '\0';

    return EINVAL;
}

template <size_t dst_sz>
inline int strncpy_s(char (&dest)[dst_sz], const char * source, size_t num) { return strncpy_s(dest, dst_sz, source, num); }

inline int strcat_s(char * dest, size_t num, const char * source)
{
    if(!dest)
        return EINVAL;

    if(!source)
    {
        dest[0] = '\0';
        return EINVAL;
    }

    size_t i, j;
    for(i = 0; i < num; i++)
    {
        if(dest[i] == '\0')
        {
            for(j = 0; (j + i) < num; j++)
            {
                if((dest[j + i] = source[j]) == '\0')
                    return 0;
            }
        }
    }

    dest[0] = '\0';
    return ERANGE;
}

inline int strncat_s(char * dest, size_t num, const char * source, size_t count)
{
    if (!dest || !source)
        return EINVAL;

    size_t i, j;
    for(i = 0; i < num; i++)
    {
        if(dest[i] == '\0')
        {
            for(j = 0; (j + i) < num; j++)
            {
                if(j == count || (dest[j + i] = source[j]) == '\0')
                {
                    dest[j + i] = '\0';
                    return 0;
                }
            }
        }
    }

    return ERANGE;
}

#define _vsnprintf vsnprintf
inline int vsnprintf_s(char* buffer, size_t size, size_t, const char* format, va_list list)
{
    //TODO add bound check
    return vsnprintf(buffer, size, format, list);
}
template <size_t N>
inline int vsprintf_s(char (&buf)[N], const char* fmt, va_list args) { return vsnprintf(buf, N, fmt, args); }
inline int vsprintf_s(char* buf, size_t sz, const char* fmt, va_list args) { return vsnprintf(buf, sz, fmt, args); }
#define _snprintf snprintf
#define sprintf_s(buffer, buffer_size, stringbuffer, ...) sprintf(buffer, stringbuffer, ##__VA_ARGS__)
//#define GetProcAddress(handle, name) dlsym(handle, name)
#define _chdir chdir
#define _strnicmp strnicmp
#define strnicmp strncasecmp
#define _getcwd getcwd
#define _snwprintf swprintf
#define swprintf_s swprintf
#define wcsicmp _wcsicmp
#define _wcsicmp wcscmp
#define _tempnam tempnam
#define _access access
#define _open open
#define _close close
#define _sopen open
#define _utime utime
#define _utimbuf utimbuf
#define _sopen_s(handle, filename, ...) open(filename, O_RDONLY)
inline int filelength(int fd)
{
	struct stat file_info;
	::fstat(fd, &file_info);
	return file_info.st_size;
}
inline int _filelength(int fd)
{
    struct stat file_info;
    ::fstat(fd, &file_info);
    return file_info.st_size;
}
#define _fdopen fdopen
inline int _rmdir(const char *path)
{
    char* conv_fn = strdup(path);
    convert_path_separators(conv_fn);
    int result = rmdir(conv_fn);
    free(conv_fn);
    return result;
}
#define _write write
#define _strupr strupr
#define _read xr_read
#define _set_new_handler std::set_new_handler
#define _finite isfinite
inline int _mkdir(const char *dir) { return mkdir(dir, S_IRWXU); }

#define _wtoi(arg) wcstol(arg, NULL, 10)
#define _wtoi64(arg) wcstoll(arg, NULL, 10)
#undef min
#undef max
#define __max(a, b) std::max(a, b)
#define __min(a, b) std::min(a, b)

#define _locale_t locale_t
#define _isalpha_l isalpha_l
#define _create_locale(category, arg) newlocale(category, arg, (locale_t) 0)

#define ZeroMemory(p, sz) memset((p), 0, (sz))
#define CopyMemory(d, s, n) memcpy(d, s, n)

#define RGB(r,g,b) ( ((DWORD)(uint8_t)r)|((DWORD)((uint8_t)g)<<8)|((DWORD)((uint8_t)b)<<16) )
#define SUCCEEDED(hr) (((HRESULT)(hr)) >= 0)
#define FAILED(hr) (((HRESULT)(hr)) < 0)
#define S_OK 0x00000000
#define S_FALSE 0x10000000
#define E_FAIL 0x80004005

#define _MAX_DRIVE	3
#define _MAX_DIR	256
#define _MAX_FNAME	256
#define _MAX_EXT	256

typedef DWORD           FOURCC;

typedef struct _AVIINDEXENTRY {
    DWORD	ckid;
    DWORD	dwFlags;
    DWORD	dwChunkOffset;
    DWORD	dwChunkLength;
} AVIINDEXENTRY;

typedef void *HIC;

inline BOOL SwitchToThread() { return (0 == sched_yield()); }

template <typename T>
decltype(auto) do_nothing(const T& obj)
{
    return obj;
}

#define xr_fs_strlwr(str) do_nothing(str)
#define xr_fs_nostrlwr(str) xr_strlwr(str)

/// For backward compability of FS, for real filesystem delimiter set to back
inline void restore_path_separators(char * path)
{
    while (char* sep = strchr(path, '/')) *sep = '\\'; //
}

inline void convert_path_separators(char * path)
{
    while (char* sep = strchr(path, '\\')) *sep = '/';
}

inline int xr_unlink(const char *path)
{
    char* conv_fn = strdup(path);
    convert_path_separators(conv_fn);
    int result = unlink(conv_fn);
    free(conv_fn);
    return result;
}

inline tm* localtime_safe(const time_t *time, struct tm* result){ return localtime_r(time, result); }

#define xr_strerror(errno, buffer, bufferSize) strerror_r(errno, buffer, sizeof(buffer))

using xrpid_t = pid_t;

// This is a drop-in replacement for calls to linux 'read' function. We use this because unlike other OSes
// Linux 'read' function can return less then the requested number of bytes and might need to be called multiple times.
// Apart from this, it behaves exactly as you would expect and matches the other OSes implementation.
// See also: https://www.man7.org/linux/man-pages/man2/read.2.html
inline ssize_t xr_read(int file_handle, void *buffer, size_t count)
{
    ssize_t total_r_bytes = 0;
    do
    {
        const ssize_t r_bytes =
            read(file_handle, reinterpret_cast<unsigned char*>(buffer) + total_r_bytes, count - total_r_bytes);

        // Check for error
        if (r_bytes == -1)
            return -1;

        // Check for EOF otherwise we would loop indefinitely
        if (r_bytes == 0)
            return total_r_bytes;

        total_r_bytes += r_bytes;
    } while (static_cast<size_t>(total_r_bytes) < count);

    return total_r_bytes;
}

// XR_MONOLITH_PORT: Windows-примитивы синхронизации (используются xrSyncronize/ttapi)
// на POSIX синтезируются через pthread.
#include <pthread.h>
#include <time.h>

struct _XR_CS_T { pthread_mutex_t mutex; };
typedef _XR_CS_T CRITICAL_SECTION;

inline void InitializeCriticalSection(CRITICAL_SECTION* cs)
{
	pthread_mutexattr_t attr;
	pthread_mutexattr_init(&attr);
	pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE); // Windows CS рекурсивный
	pthread_mutex_init(&cs->mutex, &attr);
	pthread_mutexattr_destroy(&attr);
}
inline void DeleteCriticalSection(CRITICAL_SECTION* cs) { pthread_mutex_destroy(&cs->mutex); }
inline void EnterCriticalSection(CRITICAL_SECTION* cs) { pthread_mutex_lock(&cs->mutex); }
inline void LeaveCriticalSection(CRITICAL_SECTION* cs) { pthread_mutex_unlock(&cs->mutex); }
inline BOOL TryEnterCriticalSection(CRITICAL_SECTION* cs)
{
	return pthread_mutex_trylock(&cs->mutex) == 0 ? TRUE : FALSE;
}

struct _XR_SRW_T { pthread_rwlock_t rwlock; };
typedef _XR_SRW_T SRWLOCK;

inline void InitializeSRWLock(SRWLOCK* l) { pthread_rwlock_init(&l->rwlock, nullptr); }
inline void AcquireSRWLockExclusive(SRWLOCK* l) { pthread_rwlock_wrlock(&l->rwlock); }
inline void ReleaseSRWLockExclusive(SRWLOCK* l) { pthread_rwlock_unlock(&l->rwlock); }
inline void AcquireSRWLockShared(SRWLOCK* l) { pthread_rwlock_rdlock(&l->rwlock); }
inline void ReleaseSRWLockShared(SRWLOCK* l) { pthread_rwlock_unlock(&l->rwlock); }
inline BOOL TryAcquireSRWLockExclusive(SRWLOCK* l)
{
	return pthread_rwlock_trywrlock(&l->rwlock) == 0 ? TRUE : FALSE;
}
inline BOOL TryAcquireSRWLockShared(SRWLOCK* l)
{
	return pthread_rwlock_tryrdlock(&l->rwlock) == 0 ? TRUE : FALSE;
}

// XR_MONOLITH_PORT: openxray задаёт это из CMake (Linux-пути); на Android не используется
#ifndef CMAKE_INSTALL_FULL_DATAROOTDIR
#define CMAKE_INSTALL_FULL_DATAROOTDIR "./share"
#endif

// ---------------------------------------------------------------------------
// XR_MONOLITH_PORT: CRT-шимы MSVC -> Bionic.
//
// monolith напичкан underscore-API из MSVC CRT (_strlwr, _splitpath_s, _i64toa_s,
// _alloca, _msize...). Bionic их не предоставляет. Ниже — POSIX-реализации с
// той же семантикой, включая порядок аргументов MSVC (он отличается от
// стандартных POSIX-аналогов в _i64toa_s / _ui64toa_s / _splitpath_s).
// ---------------------------------------------------------------------------

#include <alloca.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <malloc.h>

// XR_MONOLITH_PORT: __int64/__uint64 — ключевые слова MSVC, в Bionic их нет.
// ВАЖНО: именно int64_t/uint64_t, а не long long — в xrCore/LocatorAPI.h:26
// monolith определяет __int64 через int64_t, а на LP64 это `long`, и два
// разных typedef с одним именем clang считает redefinition.
// Guard макросом: defined() проверяет макросы, а __int64 — это typedef,
// и PlatformLinux.inl включается более одного раза.
#ifndef XR_MONOLITH_CRT_SHIMS
#define XR_MONOLITH_CRT_SHIMS

typedef int64_t __int64;
typedef uint64_t __uint64;

#ifndef _alloca
#define _alloca(x) alloca(x)
#endif

// --- строки -----------------------------------------------------------------

inline char* _strlwr(char* str)
{
	if (!str)
		return str;
	for (char* p = str; *p; ++p)
		if (*p >= 'A' && *p <= 'Z')
			*p = static_cast<char>(*p - 'A' + 'a');
	return str;
}

inline char* _strupr(char* str)
{
	if (!str)
		return str;
	for (char* p = str; *p; ++p)
		if (*p >= 'a' && *p <= 'z')
			*p = static_cast<char>(*p - 'a' + 'A');
	return str;
}

// MSVC: int _splitpath_s(const char* path, char* drive, size_t driveSize,
//                        char* dir, size_t dirSize, char* fname, size_t fnameSize,
//                        char* ext, size_t extSize)
// Здесь drive всегда пустой (POSIX), ext — с ведущей точкой, как в MSVC.
inline int _splitpath_s(const char* path,
    char* drive, size_t driveSize,
    char* dir, size_t dirSize,
    char* fname, size_t fnameSize,
    char* ext, size_t extSize)
{
	if (drive && driveSize)
		drive[0] = '\0';

	if (!path)
		return -1;

	const char* slash = strrchr(path, '/');
	const char* base = slash ? slash + 1 : path;

	// расширение — последняя точка после последнего слэша, и не в начале имени
	const char* dot = strrchr(base, '.');
	if (dot && dot != base)
	{
		if (ext && extSize)
		{
			size_t n = strlen(dot);
			if (n + 1 > extSize)
				return -1;
			memcpy(ext, dot, n + 1);
		}
		if (fname && fnameSize)
		{
			size_t n = static_cast<size_t>(dot - base);
			if (n + 1 > fnameSize)
				return -1;
			memcpy(fname, base, n);
			fname[n] = '\0';
		}
	}
	else
	{
		if (ext && extSize)
			ext[0] = '\0';
		if (fname && fnameSize)
		{
			size_t n = strlen(base);
			if (n + 1 > fnameSize)
				return -1;
			memcpy(fname, base, n + 1);
		}
	}

	// каталог: вместе с завершающим слэшем
	if (dir && dirSize)
	{
		size_t n = slash ? static_cast<size_t>(slash - path + 1) : 0;
		if (n + 1 > dirSize)
			return -1;
		memcpy(dir, path, n);
		dir[n] = '\0';
	}

	return 0;
}

// --- целые числа ------------------------------------------------------------

inline unsigned long long _strtoui64(const char* str, char** endptr, int base)
{
	return strtoull(str, endptr, base);
}

inline long long _strtoi64(const char* str, char** endptr, int base)
{
	return strtoll(str, endptr, base);
}

inline long long _atoi64(const char* str)
{
	return strtoll(str, nullptr, 10);
}

// ВНИМАНИЕ: monolith вызывает эти функции в порядке MSVC-старых (VC6) сигнатур —
// значение первым: _i64toa_s(value, buffer, size, base). Именно этот порядок
// и нужен здесь, иначе не совпадёт с реальными вызовами в Xr_ini.cpp.
inline int _i64toa_s(long long value, char* buffer, size_t sizeOfBuffer, int base)
{
	if (!buffer || sizeOfBuffer == 0)
		return -1;
	char tmp[72];
	const int n = snprintf(tmp, sizeof(tmp), "%lld", value);
	if (n < 0 || static_cast<size_t>(n) >= sizeOfBuffer)
		return -1;
	memcpy(buffer, tmp, n + 1);
	(void)base; // base в MSVC тоже игнорируется для 64-битных вариантов
	return 0;
}

inline int _ui64toa_s(unsigned long long value, char* buffer, size_t sizeOfBuffer, int base)
{
	if (!buffer || sizeOfBuffer == 0)
		return -1;
	char tmp[72];
	const int n = snprintf(tmp, sizeof(tmp), "%llu", static_cast<unsigned long long>(value));
	if (n < 0 || static_cast<size_t>(n) >= sizeOfBuffer)
		return -1;
	memcpy(buffer, tmp, n + 1);
	(void)base;
	return 0;
}

// --- память -----------------------------------------------------------------

// MSVC _msize возвращает размер блока; для блоков от malloc/strdup этого
// достаточно (xrMemory_align.cpp использует её именно для таких блоков).
inline size_t _msize(void* ptr)
{
	return ptr ? malloc_usable_size(ptr) : 0;
}

// MSVC _expand перевыделяет блок; 0 = успех, -1 = нехватка памяти.
// Если size <= текущего размера — MSVC ничего не делает и возвращает 0.
inline int _expand(void* ptr, size_t size)
{
	if (!ptr)
		return -1;
	if (size <= _msize(ptr))
		return 0;
	return realloc(ptr, size) ? 0 : -1;
}

// --- время ------------------------------------------------------------------

inline void _tzset()
{
	tzset();
}

// MSVC формат _strdate: "mm/dd/yy"
inline char* _strdate(char* buffer, size_t sizeOfBuffer)
{
	if (!buffer || sizeOfBuffer == 0)
		return nullptr;
	const time_t now = time(nullptr);
	struct tm tm_buf;
	localtime_r(&now, &tm_buf);
	if (strftime(buffer, sizeOfBuffer, "%m/%d/%y", &tm_buf) == 0)
		return nullptr;
	return buffer;
}

// MSVC формат _strtime: "hh:mm:ss"
inline char* _strtime(char* buffer, size_t sizeOfBuffer)
{
	if (!buffer || sizeOfBuffer == 0)
		return nullptr;
	const time_t now = time(nullptr);
	struct tm tm_buf;
	localtime_r(&now, &tm_buf);
	if (strftime(buffer, sizeOfBuffer, "%H:%M:%S", &tm_buf) == 0)
		return nullptr;
	return buffer;
}

// Устаревшие одноаргументные перегрузки (MSVC _CRT_SECURE_NO_WARNINGS).
// monolith зовёт именно _strdate(temp) / _strtime(temp).
inline char* _strdate(char* buffer)
{
	return _strdate(buffer, 64);
}

inline char* _strtime(char* buffer)
{
	return _strtime(buffer, 64);
}

// --- таймеры Windows --------------------------------------------------------

// XR_MONOLITH_PORT: monolith меряет игровое время через QueryPerformanceCounter
// (_math.cpp: CPU::QPC/Detect, FTimer). В Bionic этого нет — источник тот же
// по смыслу, монотонный счётчик, только в наносекундах.
#if !defined(QPF_NANOSEC)
#define QPF_NANOSEC 1000000000ULL
#endif

typedef int64_t XR_LARGE_INTEGER;
typedef XR_LARGE_INTEGER* PLARGE_INTEGER;

inline BOOL QueryPerformanceCounter(PLARGE_INTEGER counter)
{
	struct timespec ts;
	if (counter == nullptr || clock_gettime(CLOCK_MONOTONIC, &ts) != 0)
		return FALSE;
	*counter = static_cast<int64_t>(ts.tv_sec) * QPF_NANOSEC + ts.tv_nsec;
	return TRUE;
}

inline BOOL QueryPerformanceFrequency(PLARGE_INTEGER frequency)
{
	if (frequency == nullptr)
		return FALSE;
	*frequency = static_cast<int64_t>(QPF_NANOSEC);
	return TRUE;
}

// Windows-таймер сглаживания системных прерываний. На POSIX аналога нет и не
// нужно: Linux/Android и так дают планировщику нормальный таймер.
inline void timeBeginPeriod(DWORD ms) { (void)ms; }
inline void timeEndPeriod(DWORD ms) { (void)ms; }

#endif // XR_MONOLITH_CRT_SHIMS
