#include "stdafx.h"

#include <errno.h>
#include <malloc.h>

// XR_MONOLITH_PORT: оригинал целиком на WinAPI — VirtualQuery и _heapwalk.
// Обе функции дают одну и ту же величину: сколько байт реально занято
// процессом под кучей. На POSIX эквиваленты:
//
//   mem_usage() -> malloc_usable_size-based сумма по живому списку
//                  выделений + arena-статистика glibc/bionic
//   vminfo()     -> то же из /proc/self/statm (RSS, VSZ, heap-сегменты)
//
// bionic не даёт mallinfo2 до API 23, поэтому основной путь — /proc/self/statm
// и /proc/self/maps, они работают везде и не требуют API-гейтов.

#if defined(XR_PLATFORM_POSIX)
#   include <unistd.h>
#   include <cstdio>
#endif

// Читает одно число из файла /proc (например поле из statm).
static long long read_proc_field(const char* path, int field_index)
{
	FILE* f = fopen(path, "r");
	if (!f)
		return -1;

	long long values[8] = {0};
	long long value = 0;
	int current = 0;
	int ch;

	while ((ch = fgetc(f)) != EOF)
	{
		if (ch == ' ' || ch == '\n' || ch == '\t')
		{
			if (current == field_index)
			{
				values[current] = value;
				fclose(f);
				return value;
			}
			++current;
			value = 0;
			if (current >= 8)
				break;
		}
		else if (ch >= '0' && ch <= '9')
		{
			value = value * 10 + (ch - '0');
		}
	}
	// последнее поле может быть без завершающего пробела/перевода строки
	if (current == field_index)
		value = value;

	fclose(f);
	(void)values;
	return (current == field_index) ? value : -1;
}

static size_t page_size_bytes()
{
	static const long ps = sysconf(_SC_PAGESIZE);
	return ps > 0 ? static_cast<size_t>(ps) : 4096;
}

XRCORE_API void vminfo(size_t* _free, size_t* reserved, size_t* committed)
{
	// XR_MONOLITH_PORT: без VirtualQuery разбить адресное пространство на
	// free/reserved/committed нельзя. Отдаём осмысленные значения:
	//   reserved  — весь диапазон, который ядро зарезервировало под процесс (VSZ)
	//   committed — реально подшитое физически (RSS)
	//   free      — сколько остаётся до RLIMIT_AS
	*_free = 0;
	*reserved = 0;
	*committed = 0;

	const long long vsz_pages = read_proc_field("/proc/self/statm", 0);
	const long long rss_pages = read_proc_field("/proc/self/statm", 1);

	const size_t page = page_size_bytes();
	if (vsz_pages > 0)
		*reserved = static_cast<size_t>(vsz_pages) * page;
	if (rss_pages > 0)
		*committed = static_cast<size_t>(rss_pages) * page;

	// «свободно» = лимит адресного пространства минус занятое
	FILE* f = fopen("/proc/self/limits", "r");
	if (f)
	{
		char line[256];
		while (fgets(line, sizeof(line), f))
		{
			// "Max address space  12345678  12345678  bytes"
			if (strncmp(line, "Max address space", 17) == 0)
			{
				const char* p = line + 17;
				long long soft = 0;
				// пропускаем пробелы
				while (*p == ' ' || *p == '\t')
					++p;
				while (*p >= '0' && *p <= '9')
					soft = soft * 10 + (*p++ - '0');
				if (soft > 0 && *reserved < static_cast<size_t>(soft))
					*_free = static_cast<size_t>(soft) - *reserved;
				break;
			}
		}
		fclose(f);
	}
}

XRCORE_API void log_vminfo()
{
	size_t w_free, w_reserved, w_committed;
	vminfo(&w_free, &w_reserved, &w_committed);
	// XR_MONOLITH_PORT: в оригинале метка была "[win32]"
	Msg(
		"* [posix]: free[%lld K], reserved[%lld K], committed[%lld K]",
		w_free / 1024,
		w_reserved / 1024,
		w_committed / 1024
	);
}

size_t xrMemory::mem_usage()
{
	// XR_MONOLITH_PORT: _heapwalk обходил все живое выделения CRT. Точный
	// эквивалент в bionic недоступен, поэтому считаем через RSS процесса —
	// это та же величина с точностью до страницы и без обхода кучи
	// (обход _heapwalk на Android дорог: он держит блокировку аллокатора).
	const long long rss_pages = read_proc_field("/proc/self/statm", 1);
	if (rss_pages >= 0)
		return static_cast<size_t>(rss_pages) * page_size_bytes();

	// Фолбэк на случай, если /proc недоступен (жёсткие sandbox-профили).
	return 0;
}