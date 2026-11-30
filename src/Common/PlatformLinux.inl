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
typedef const char* PCSTR;
typedef unsigned char* LPBYTE;
typedef unsigned char* PBYTE;
typedef short* LPWORD;
typedef unsigned short* LPWORD_;
typedef int* LPDWORD;
typedef int* LPBOOL;
typedef void* LPVOID;
typedef void* PVOID;
typedef const void* LPCVOID;
typedef wchar_t* LPWSTR;
typedef const wchar_t* LPCWSTR;
typedef char* PSTR;typedef char* PSTR;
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
// XR_MONOLITH_PORT: макрос NONE убран — он конфликтует со значением
// перечисления NONE в game_sv_artefacthunt.h.
#define CONST const

typedef dirent DirEntryType;

#define _O_WRONLY O_WRONLY
#define _O_RDONLY O_RDONLY
#define _O_TRUNC O_TRUNC
#define _O_CREAT O_CREAT
#define _S_IWRITE S_IWRITE
#define _S_IREAD S_IREAD
#define _O_BINARY 0
#define _SH_DENYNO 0 // MSVC share-mode; на POSIX не используется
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

    // XR_MONOLITH_PORT: нельзя читать source[i] после цикла, если i == end.
    // r_string() передаёт sz, равный длине последней строки до EOF, и
    // source[end] оказывается за границей буфера/страницы (SIGSEGV).
    for(i = 0; i < end && source[i]; i++)
        dest[i] = source[i];

    if(i < end || end == num)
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

// XR_MONOLITH_PORT: движковые пути внутри хранятся с обратными слэшами
// (Windows-наследие Monolith). На POSIX такие имена не открываются, поэтому
// все файловые вызовы прогоняют путь через convert_path_separators().
inline int xr_open_conv(const char* path, int flags, int mode = 0)
{
    if (!path)
    {
        errno = EFAULT;
        return -1;
    }
    char* conv_fn = strdup(path);
    convert_path_separators(conv_fn);
    const int result = ::open(conv_fn, flags, static_cast<mode_t>(mode));
    const int saved_errno = errno;
    free(conv_fn);
    errno = saved_errno;
    return result;
}

inline int xr_access_conv(const char* path, int mode)
{
    if (!path)
    {
        errno = EFAULT;
        return -1;
    }
    char* conv_fn = strdup(path);
    convert_path_separators(conv_fn);
    const int result = ::access(conv_fn, mode);
    const int saved_errno = errno;
    free(conv_fn);
    errno = saved_errno;
    return result;
}

inline int xr_utime_conv(const char* path, const utimbuf* times)
{
    if (!path)
    {
        errno = EFAULT;
        return -1;
    }
    char* conv_fn = strdup(path);
    convert_path_separators(conv_fn);
    const int result = ::utime(conv_fn, times);
    const int saved_errno = errno;
    free(conv_fn);
    errno = saved_errno;
    return result;
}

inline int xr_chdir_conv(const char* path)
{
    if (!path)
    {
        errno = EFAULT;
        return -1;
    }
    char* conv_fn = strdup(path);
    convert_path_separators(conv_fn);
    const int result = ::chdir(conv_fn);
    const int saved_errno = errno;
    free(conv_fn);
    errno = saved_errno;
    return result;
}

#define _access(...) xr_access_conv(__VA_ARGS__)
#define _open(...) xr_open_conv(__VA_ARGS__)
#define _sopen(...) xr_open_conv(__VA_ARGS__)
#define _utime(...) xr_utime_conv(__VA_ARGS__)
#define _chdir(...) xr_chdir_conv(__VA_ARGS__)
#define _close close
#define _utimbuf utimbuf
// XR_MONOLITH_PORT: MSVC-овский _sopen_s возвращает 0 при успехе и код
// ошибки при неудаче. Макрос-заглушка возвращал результат open(), то есть
// файловый дескриптор (всегда >= 3), и file_handle_internal() в FS.cpp
// считал любой успешно открытый файл ошибкой. На Android это валило старт
// на "Cannot open file fsgame.ltx".
// Путь обязательно прогоняем через xr_open_conv: движок хранит пути с
// обратными слэшами, а POSIX open() их не понимает.
inline int _sopen_s(int* handle, const char* filename, int oflag, int, int pmode)
{
	*handle = xr_open_conv(filename, oflag, pmode);
	return *handle >= 0 ? 0 : (errno ? errno : -1);
}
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
inline int _mkdir(const char *dir)
{
    char* conv_fn = strdup(dir);
    convert_path_separators(conv_fn);
    int result = mkdir(conv_fn, S_IRWXU);
    int saved_errno = errno;
    free(conv_fn);
    errno = saved_errno;
    return result;
}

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

// XR_MONOLITH_PORT: игровые данные X-Ray собраны на Windows и регистрируются
// в реестре файлов в нижнем регистре. В конфигах при этом встречаются пути со
// смешанным регистром (#include "mp\SoundMessages\mp_snd_messages.ltx").
// Windows-ФС регистронезависима, а POSIX — нет, поэтому на Android повторяем
// поведение Windows: и регистрация, и поиск идут в нижнем регистре.
// (Раньше стоял do_nothing, из-за чего system.ltx не находил свои include.)
#define xr_fs_strlwr(str) xr_strlwr(str)
#define xr_fs_nostrlwr(str) do_nothing(str)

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

// XR_MONOLITH_PORT: соглашение о вызове. На Windows это __stdcall, на
// других платформах — пусто. Код движка печатает его в объявлениях методов
// (void _stdcall SendGameUpdateTo(IClient*)), и без определения clang
// не собирает.
#ifndef _stdcall
#define _stdcall
#endif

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
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>

// XR_MONOLITH_PORT: __int64/__uint64 — ключевые слова MSVC, в Bionic их нет.
// ВАЖНО: именно int64_t/uint64_t, а не long long — в xrCore/LocatorAPI.h:26
// monolith определяет __int64 через int64_t, а на LP64 это `long`, и два
// разных typedef с одним именем clang считает redefinition.
// Guard макросом: defined() проверяет макросы, а __int64 — это typedef,
// и PlatformLinux.inl включается более одного раза.
#ifndef XR_MONOLITH_CRT_SHIMS
#define XR_MONOLITH_CRT_SHIMS

// --- ключевые слова MSVC ----------------------------------------------------
// clang понимает __declspec через -fdeclspec (включён в NDK по умолчанию для
// Android), но не понимает __w64/__assume/__pragma. Движок использует их
// в xrCDB (ptrt), физике и в шаблонах.

#define __w64
#ifndef __forceinline
#define __forceinline inline __attribute__((always_inline))
#endif
#ifndef __assume
#define __assume(expr) do { if (!(expr)) __builtin_unreachable(); } while (0)
#endif
#ifndef __pragma
#define __pragma(x) _Pragma(#x)
#endif
#ifndef __int8
typedef signed char __int8;
#endif

// std::type_info: MSVC держит его в глобальном пространстве, libc++ — нет.
// luabind (ForserX-форк, src/3rd party/luabind) использует type_info без
// префикса std::, и на Android это даёт тысячи ошибок.
#include <typeinfo>
using std::type_info;

// ENGINE_API / DLL_API — маркеры экспорта Windows. На POSIX они пустые, но
// объявлены здесь, потому что заголовки движка используют их в классах
// (class ENGINE_API CFoo), а определены они только в xrEngine/stdafx.h,
// который в другие модули не попадает.
#ifndef ENGINE_API
#define ENGINE_API
#endif
#ifndef DLL_API
#define DLL_API
#endif
#ifndef ECORE_API
#define ECORE_API
#endif
// XR_MONOLITH_PORT: то же для XRPHYSICS_API — он определён в
// xrPhysics/xrPhysics.h, а файлы из xrPhysics/tri-colliderknoopc этот
// заголовок не включают.
#ifndef XRPHYSICS_API
#define XRPHYSICS_API
#endif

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

	// MSVC считает разделителем и '/', и '\\'. Внутренние пути FS движка
	// ($game_config$ и т.п.) используют '\\' (_DELIMITER), поэтому искать
	// нужно оба символа, иначе dir пустой, а fname захватывает весь путь.
	const char* slash = nullptr;
	for (const char* q = path; *q; ++q)
		if (*q == '/' || *q == '\\')
			slash = q;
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

// VOID/PVOID/BOOLEAN и прочие Win32-имена, которые движок использует как
// типы (xrCPU_Pipe/ttapi.h, физика, рендер). На Windows они из windows.h.
#ifndef VOID
typedef void VOID;
#endif
#ifndef PVOID
typedef void* PVOID;
#endif
#ifndef BOOLEAN
typedef unsigned char BOOLEAN;
#endif

// Константы форматов Windows Multimedia. Звуковой слой хранит формат
// сэмпла в WAVEFORMATEX, но значения тегов приходят из mmsystem.h.
#ifndef WAVE_FORMAT_PCM
#define WAVE_FORMAT_PCM        0x0001
#define WAVE_FORMAT_ADPCM      0x0002
#define WAVE_FORMAT_IEEE_FLOAT 0x0003
#define WAVE_FORMAT_ALAW       0x0006
#define WAVE_FORMAT_MULAW      0x0007
#define WAVE_FORMAT_EXTENSIBLE 0xFFFE
#endif

// WAVEFORMATEX — структура формата PCM-семпла. Звуковой слой monolith
// (src/xrSound) работает через OpenAL, но формат сэмпла хранит именно в ней.
// На Windows она приходит из mmsystem.h.
#ifndef WAVEFORMATEX
struct WAVEFORMATEX
{
	WORD wFormatTag;
	WORD nChannels;
	DWORD nSamplesPerSec;
	DWORD nAvgBytesPerSec;
	WORD nBlockAlign;
	WORD wBitsPerSample;
	WORD cbSize;
};
#endif

// Дескрипторы GDI/окон. На Android ничего из этого не работает, но имена
// нужны для компиляции (указатели в структурах, проверки на NULL).
#ifndef HDC
typedef void* HDC;
#endif
#ifndef HGDIOBJ
typedef void* HGDIOBJ;
#endif
#ifndef HBRUSH
typedef void* HBRUSH;
#endif
#ifndef HFONT
typedef void* HFONT;
#endif
#ifndef HPEN
typedef void* HPEN;
#endif
#ifndef HCURSOR
typedef void* HCURSOR;
#endif
#ifndef HICON
typedef void* HICON;
#endif
#ifndef HMENU
typedef void* HMENU;
#endif
#ifndef HPALETTE
typedef void* HPALETTE;
#endif
#ifndef HRGN
typedef void* HRGN;
#endif
#ifndef HHOOK
typedef void* HHOOK;
#endif
#ifndef HMONITOR
typedef void* HMONITOR;
#endif
#ifndef HINSTANCE
typedef void* HINSTANCE;
#endif
#ifndef HMODULE
typedef void* HMODULE;
#endif
#ifndef HWND
typedef void* HWND;
#endif
#ifndef HLOCAL
typedef void* HLOCAL;
#endif

// Фиксированной ширины алиасы D3D — их тоже ожидает код рендера.
#ifndef UINT8
typedef uint8_t UINT8;
#endif
#ifndef UINT16
typedef uint16_t UINT16;
#endif
#ifndef UINT32
typedef uint32_t UINT32;
#endif
#ifndef INT32
typedef int32_t INT32;
#endif

// MSVC-only: __interface — «чисто виртуальный интерфейс» без关键字 class.
#ifndef __interface
#define __interface struct
#endif

// --- POSIX-замена устаревших MSVC CRT ---------------------------------------

// _fpclass возвращает вектор состояний FPU в MSVC. В Bionic нет ни FPU-регистров,
// ни функции; _controlfp аналогично отсутствует, а код, её использующий, на ARM
// не исполняется (ветки FPU заведены в no-op). Поэтому заглушка.
#ifndef _fpclass
inline int _fpclass(double)
{
	return 0;
}
#endif

// Битовые классы FP-значений, которые MSVC отдаёт в _fpclass. Используются в
// ode/src/util.h. На POSIX FPU-регистров нет, поэтому _fpclass всегда 0 и
// набор констант нужен только ради компиляции.
#ifndef _FPCLASS_SNAN
#define _FPCLASS_SNAN   0x00000001
#define _FPCLASS_QNAN   0x00000002
#define _FPCLASS_NINF   0x00000004
#define _FPCLASS_PINF   0x00000008
#define _FPCLASS_NZERO  0x00000010
#define _FPCLASS_PZERO  0x00000020
#define _FPCLASS_ND     0x00000040
#define _FPCLASS_PD     0x00000080
#define _FPCLASS_NORM   0x00000100
#define _FPCLASS_RESERVED3 0x00000200
#define _FPCLASS_RESERVED4 0x00000400
#define _FPCLASS_RESERVED5 0x00000800
#define _FPCLASS_RESERVED6 0x00001000
#define _FPCLASS_RESERVED7 0x00002000
#define _FPCLASS_RESERVED8 0x00004000
#define _FPCLASS_RESERVED9 0x00008000
#define _FPCLASS_UBNAN  (-1)
#endif

// Макрос D3DCOLOR_XRGB — конструирует цвет из компонент. Идёт из d3d9types.h,
// который в Android-сборке подменён, но xr_area_raypick.cpp его использует.
#ifndef D3DCOLOR_XRGB
#define D3DCOLOR_XRGB(r, g, b) 	((DWORD)(((DWORD)(r) << 16) | ((DWORD)(g) << 8) | (DWORD)(b)))
#endif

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
	const int n = snprintf(tmp, sizeof(tmp), "%llu", value);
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

// --- строки времени и CRT-строки -------------------------------------------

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
inline char* _strdate(char* buffer)
{
	return _strdate(buffer, 64);
}

inline char* _strtime(char* buffer)
{
	return _strtime(buffer, 64);
}

// DPNSEND_GUARANTEED — флаг DirectPlay (гарантированная доставка пакета).
// На Android/Posix DirectPlay нет, но код multiplayer-части на него
// ссылается, поэтому объявляем константу с тем же значением.
#ifndef DPNSEND_GUARANTEED
#define DPNSEND_GUARANTEED 1
#endif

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
// Идентификатор текущего потока. Движок использует его для проверки, что
// объект трогается из потока-владельца (xr_object_list.h).
inline DWORD GetCurrentThreadId()
{
	return static_cast<DWORD>(::gettid());
}

inline void timeBeginPeriod(DWORD ms) { (void)ms; }
inline void timeEndPeriod(DWORD ms) { (void)ms; }

#endif // XR_MONOLITH_CRT_SHIMS

// XR_MONOLITH_PORT: значение «недействительный дескриптор». На Windows это
// (HANDLE)(LONG_PTR)-1, на других платформах — -1.
#ifndef INVALID_HANDLE_VALUE
#define INVALID_HANDLE_VALUE (-1)

// XR_MONOLITH_PORT: CloseHandle — Windows-API. В POSIX эквивалент — close(),
// но дескрипторы в движке не всегда файловые, поэтому ограничиваемся
// заглушкой: реальные вызовы идут только из Windows-специфичного кода
// ( mailslot в отладчике скриптов), который на Android не используется.
#ifndef CloseHandle
#define CloseHandle(handle) ((void)(handle))
#endif
#endif

// XR_MONOLITH_PORT: «interface» — ключевое слово MSVC, в коде движка
// используется как объявление чистого интерфейса (объявление без
// реализации). На других платформах заменяем на struct.
#ifndef interface
#define interface struct
#endif

// XR_MONOLITH_PORT: _localtime64 — CRT MSVC. На других платформах —
// localtime_r с 64-битным временем.
#include <ctime>
inline struct tm* _localtime64(const long long* timep)
{
    time_t t = (time_t)*timep;
    return localtime(&t);
}

// перегрузка для time_t* (в коде встречается такой вызов)
inline struct tm* _localtime64(const time_t* timep)
{
    return localtime(timep);
}

// XR_MONOLITH_PORT: SYSTEMTIME — структура времени Windows. Используется в
// коде сетевой части (game_cl_mp.h).
#ifndef SYSTEMTIME
typedef struct _SYSTEMTIME
{
    WORD wYear;
    WORD wMonth;
    WORD wDayOfWeek;
    WORD wDay;
    WORD wHour;
    WORD wMinute;
    WORD wSecond;
    WORD wMilliseconds;
} SYSTEMTIME;
#endif

// XR_MONOLITH_PORT: «boolean» — тип Windows (в MSVC — typedef int).
// Используется в коде телепортов и консоли.
#ifndef boolean
typedef int boolean;
#endif

// HBITMAP — дескриптор растрового изображения Windows.
#ifndef HBITMAP
typedef void* HBITMAP;
#endif

// XR_MONOLITH_PORT: GetTickCount/GetTickCount64 — счётчик миллисекунд
// в Windows. Здесь — на основе CLOCK_MONOTONIC.
#include <ctime>
inline unsigned long GetTickCount()
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (unsigned long)(ts.tv_sec * 1000ULL + ts.tv_nsec / 1000000ULL);
}
inline unsigned long long GetTickCount64()
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (unsigned long long)ts.tv_sec * 1000ULL + ts.tv_nsec / 1000000ULL;
}

// XR_MONOLITH_PORT: константы и типы Windows, которые использует код движка.
#ifndef CP_ACP
#define CP_ACP 0
#endif
#ifndef CP_UTF8
#define CP_UTF8 65001
#endif
#ifndef _TRUNCATE
#define _TRUNCATE ((size_t)-1)
#endif
#ifndef INT
#define INT int
#endif
#ifndef INT_MAX
#define INT_MAX 2147483647
#endif
#ifndef BITMAPINFOHEADER
typedef struct _BITMAPINFOHEADER
{
    unsigned long biSize;
    long biWidth;
    long biHeight;
    unsigned short biPlanes;
    unsigned short biBitCount;
    unsigned long biCompression;
    unsigned long biSizeImage;
    long biXPelsPerMeter;
    long biYPelsPerMeter;
    unsigned long biClrUsed;
    unsigned long biClrImportant;
} BITMAPINFOHEADER;
#endif
#ifndef CLSCTX_INPROC_SERVER
#define CLSCTX_INPROC_SERVER 1
#endif
#ifndef CLSCTX_ALL
#define CLSCTX_ALL 23
#endif

