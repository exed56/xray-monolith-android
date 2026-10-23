#include "stdafx.h"
#pragma hdrstop

// XR_MONOLITH_PORT: process.h/mmsystem.h — только MSVC.
#if defined(XR_PLATFORM_WINDOWS)
#include <process.h>
#define MMNOSOUND
#define MMNOMIDI
#define MMNOAUX
#define MMNOMIXER
#define MMNOJOY
#include <mmsystem.h>
#endif

#include "profiler.h"

// Initialized on startup
XRCORE_API Fmatrix Fidentity;
XRCORE_API Dmatrix Didentity;
XRCORE_API CRandom Random;

// XR_MONOLITH_PORT: весь блок ниже управляет точностью x87 (_control87 / fstcw).
// На AArch64 и любой не-x86 платформе его нет, а double и так IEEE-754 double —
// переключать нечего. Поэтому оставляем API, но как no-op.
#if !defined(XR_PLATFORM_POSIX)
#ifdef _M_AMD64
u16 getFPUsw() { return 0; }

namespace FPU
{
	XRCORE_API void m24(void)
	{
		_control87(_PC_64, MCW_PC);
		_control87(_RC_CHOP, MCW_RC);
	}

	XRCORE_API void m24r(void)
	{
		_control87(_PC_64, MCW_PC);
		_control87(_RC_NEAR, MCW_RC);
	}

	XRCORE_API void m53(void)
	{
		_control87(_PC_53, MCW_PC);
		_control87(_RC_CHOP, MCW_RC);
	}

	XRCORE_API void m53r(void)
	{
		_control87(_PC_53, MCW_PC);
		_control87(_RC_NEAR, MCW_RC);
	}

	XRCORE_API void m64(void)
	{
		_control87(_PC_64, MCW_PC);
		_control87(_RC_CHOP, MCW_RC);
	}

	XRCORE_API void m64r(void)
	{
		_control87(_PC_64, MCW_PC);
		_control87(_RC_NEAR, MCW_RC);
	}

	void initialize()
	{
	}
};
#else
u16 getFPUsw()
{
    u16 SW;
    __asm fstcw SW;
    return SW;
}

namespace FPU
{
u16 _24 = 0;
u16 _24r = 0;
u16 _53 = 0;
u16 _53r = 0;
u16 _64 = 0;
u16 _64r = 0;

XRCORE_API void m24()
{
    u16 p = _24;
    __asm fldcw p;
}
XRCORE_API void m24r()
{
    u16 p = _24r;
    __asm fldcw p;
}
XRCORE_API void m53()
{
    u16 p = _53;
    __asm fldcw p;
}
XRCORE_API void m53r()
{
    u16 p = _53r;
    __asm fldcw p;
}
XRCORE_API void m64()
{
    u16 p = _64;
    __asm fldcw p;
}
XRCORE_API void m64r()
{
    u16 p = _64r;
    __asm fldcw p;
}

void initialize()
{
    _clear87();

    _control87(_PC_64, MCW_PC);
    _control87(_RC_CHOP, MCW_RC);
    _24 = getFPUsw(); // 24, chop
    _control87(_RC_NEAR, MCW_RC);
    _24r = getFPUsw(); // 24, rounding

    _control87(_PC_53, MCW_PC);
    _control87(_RC_CHOP, MCW_RC);
    _53 = getFPUsw(); // 53, chop
    _control87(_RC_NEAR, MCW_RC);
    _53r = getFPUsw(); // 53, rounding

    _control87(_PC_64, MCW_PC);
    _control87(_RC_CHOP, MCW_RC);
    _64 = getFPUsw(); // 64, chop
    _control87(_RC_NEAR, MCW_RC);
    _64r = getFPUsw(); // 64, rounding

#ifndef XRCORE_STATIC

    m24r();

#endif //XRCORE_STATIC

    ::Random.seed(u32(CPU::GetCLK() % (1LL << 32LL)));
}
};
#endif // _M_AMD64
#endif // !XR_PLATFORM_POSIX

#if defined(XR_PLATFORM_POSIX)
// XR_MONOLITH_PORT: ARM/POSIX-заглушки FPU API. FTimer вызывает FPU::m24r() для
// управления точностью double — на AArch64 это не требуется.
u16 getFPUsw() { return 0; }

namespace FPU
{
void m24(void) {}
void m24r(void) {}
void m53(void) {}
void m53r(void) {}
void m64(void) {}
void m64r(void) {}
void initialize()
{
    ::Random.seed(u32(CPU::GetCLK() % (1LL << 32LL)));
}
};
#endif // XR_PLATFORM_POSIX

namespace CPU
{
	// XR_MONOLITH_PORT: признаки поддержки SIMD (в openxray — там же).
	bool HasSSE = true;
	bool HasSSE2 = true;
	bool HasSSE42 = true;
	bool HasAVX = false;
	bool HasAVX2 = false;
	bool HasAVX512F = false;

	XRCORE_API u64 clk_per_second;
	XRCORE_API u64 clk_per_milisec;
	XRCORE_API u64 clk_per_microsec;
	XRCORE_API u64 clk_overhead;
	XRCORE_API float clk_to_seconds;
	XRCORE_API float clk_to_milisec;
	XRCORE_API float clk_to_microsec;
	XRCORE_API u64 qpc_freq = 0;
	XRCORE_API u64 qpc_overhead = 0;
	XRCORE_API u32 qpc_counter = 0;

	XRCORE_API _processor_info ID;

	XRCORE_API u64 QPC()
	{
		u64 _dest;
		QueryPerformanceCounter((PLARGE_INTEGER)&_dest);
		qpc_counter++;
		return _dest;
	}

#ifdef M_BORLAND
u64 __fastcall GetCLK(void)
{
    _asm db 0x0F;
    _asm db 0x31;
}
#endif

void Detect()
{
	// 1. General CPU identification
#if defined(XR_PLATFORM_POSIX)
	// XR_MONOLITH_PORT: на ARM/POSIX реализация _cpuid() в cpuid.cpp заполняет
	// _processor_info (имя, число ядер), но возвращает 0 — битов MMX/SSE/SSE4.2
	// у ARM нет, и выставлять их нельзя: по этим битам движок выбирает
	// x86-ветки кода и проверяет поддержку CRC32C. Раньше Detect() трактовал
	// 0 как «cpuid не сработал» и вызывал abort() — из-за этого падал старт
	// на телефоне. Здесь успех определяется самим фактом заполнения структуры.
	_cpuid(&ID);
#else
	if (!_cpuid(&ID))
	{
		abort();
	}
#endif

	// 2. Use QueryPerformanceFrequency as the stable frequency reference
	// QPC is constant even if the CPU frequency boosts or throttles.
	QueryPerformanceFrequency((PLARGE_INTEGER)&qpc_freq);

	// 3. Detect clk_per_second (RDTSC Frequency)
	// We time this for 100ms instead of 1000ms to avoid long startup hangs
	// while still getting a very accurate calibration.
	u64 start_qpc = QPC();
	u64 start_clk = GetCLK();

	// Busy-wait for 100ms using QPC
	u64 wait_ticks = qpc_freq / 10;
	while (QPC() - start_qpc < wait_ticks);

	u64 end_qpc = QPC();
	u64 end_clk = GetCLK();

	// Calculate cycles per second based on the stable QPC reference
	double time_elapsed = double(end_qpc - start_qpc) / double(qpc_freq);
	clk_per_second = u64(double(end_clk - start_clk) / time_elapsed);

	// 4. Detect RDTSC Overhead (Keep for compatibility)
	// We do this without changing priority; modern CPUs have very stable RDTSC latencies.
	clk_overhead = 0;
	for (int i = 0; i < 256; i++)
	{
		u64 start = GetCLK();
		clk_overhead += (GetCLK() - start);
	}
	clk_overhead /= 256;

	// 5. Detect QPC Overhead (Keep for compatibility)
	qpc_overhead = 0;
	for (int i = 0; i < 256; i++)
	{
		u64 start = QPC();
		qpc_overhead += (QPC() - start);
	}
	qpc_overhead /= 256;

	// 6. Calculate derived timings
	clk_per_second -= clk_overhead;
	clk_per_milisec = clk_per_second / 1000;
	clk_per_microsec = clk_per_milisec / 1000;

	// Setup conversion factors for high-precision doubles
	double a = 1.0;
	double b = double(clk_per_second);
	clk_to_seconds = float(a / b);

	a = 1000.0;
	clk_to_milisec = float(a / b);

	a = 1000000.0;
	clk_to_microsec = float(a / b);

	// Ensure the OS timer resolution is set to 1ms globally for the engine
	timeBeginPeriod(1);
}
};

bool g_initialize_cpu_called = false;

//------------------------------------------------------------------------------------
void _initialize_cpu(void)
{
	Msg("* Detected CPU: %s [%s], F%d/M%d/S%d, %.2f mhz, %d-clk 'rdtsc'",
	    CPU::ID.model_name, CPU::ID.v_name,
	    CPU::ID.family, CPU::ID.model, CPU::ID.stepping,
	    float(CPU::clk_per_second / u64(1000000)),
	    u32(CPU::clk_overhead)
	);

	// DUMP_PHASE;

	if (strstr(Core.Params, "-x86"))
	{
		CPU::ID.feature &= ~_CPU_FEATURE_MMX;
		CPU::ID.feature &= ~_CPU_FEATURE_3DNOW;
		CPU::ID.feature &= ~_CPU_FEATURE_SSE;
		CPU::ID.feature &= ~_CPU_FEATURE_SSE2;
		CPU::ID.feature &= ~_CPU_FEATURE_SSE3;
		CPU::ID.feature &= ~_CPU_FEATURE_SSSE3;
		CPU::ID.feature &= ~_CPU_FEATURE_SSE4_1;
		CPU::ID.feature &= ~_CPU_FEATURE_SSE4_2;
	};

	string256 features;
	xr_strcpy(features, sizeof(features), "RDTSC");
	if (CPU::ID.feature & _CPU_FEATURE_MMX) xr_strcat(features, ", MMX");
	if (CPU::ID.feature & _CPU_FEATURE_3DNOW) xr_strcat(features, ", 3DNow!");
	if (CPU::ID.feature & _CPU_FEATURE_SSE) xr_strcat(features, ", SSE");
	if (CPU::ID.feature & _CPU_FEATURE_SSE2) xr_strcat(features, ", SSE2");
	if (CPU::ID.feature & _CPU_FEATURE_SSE3) xr_strcat(features, ", SSE3");
	if (CPU::ID.feature & _CPU_FEATURE_SSSE3) xr_strcat(features, ", SSSE3");
	if (CPU::ID.feature & _CPU_FEATURE_SSE4_1)xr_strcat(features, ", SSE4.1");
	if (CPU::ID.feature & _CPU_FEATURE_SSE4_2)xr_strcat(features, ", SSE4.2");
	if (CPU::ID.feature & _CPU_FEATURE_HTT) xr_strcat(features, ", HTT");

	Msg("* CPU features: %s", features);
	Msg("* CPU cores/threads: %d/%d\n", CPU::ID.n_cores, CPU::ID.n_threads);

	Fidentity.identity(); // Identity matrix
	Didentity.identity(); // Identity matrix
	pvInitializeStatics(); // Lookup table for compressed normals
	FPU::initialize();
	_initialize_cpu_thread();

	g_initialize_cpu_called = true;
}

#ifdef M_BORLAND
void _initialize_cpu_thread()
{
}
#else
// XR_MONOLITH_PORT: ветка x86. На ARM/Posix здесь нет ни MMX/SSE-заголовков,
// ни SEH-фильтра (__try/__except) — обе сущности MSVC. На AArch64 режимы
// denormals-are-zero и flush-to-zero в FPCR выставляются только при явной
// необходимости, по умолчанию ARM ведёт себя корректно, поэтому здесь no-op.
#if defined(XR_PLATFORM_POSIX)
#   include <sys/prctl.h> // PR_SET_NAME — именование потоков вместо RaiseException
#   include <cstring>     // strncpy
#endif

#if defined(XR_PLATFORM_WINDOWS) || defined(XR_ARCHITECTURE_X86) || defined(XR_ARCHITECTURE_X64)
// per-thread initialization
#include <xmmintrin.h>
#define _MM_DENORMALS_ZERO_MASK 0x0040
#define _MM_DENORMALS_ZERO_ON 0x0040
#define _MM_FLUSH_ZERO_MASK 0x8000
#define _MM_FLUSH_ZERO_ON 0x8000
#define _MM_SET_FLUSH_ZERO_MODE(mode) _mm_setcsr((_mm_getcsr() & ~_MM_FLUSH_ZERO_MASK) | (mode))
#define _MM_SET_DENORMALS_ZERO_MODE(mode) _mm_setcsr((_mm_getcsr() & ~_MM_DENORMALS_ZERO_MASK) | (mode))
static BOOL _denormals_are_zero_supported = TRUE;
#endif

extern void __cdecl _terminate();
void debug_on_thread_spawn();

void _initialize_cpu_thread()
{
	debug_on_thread_spawn();
#ifndef XRCORE_STATIC
	// fpu & sse
	FPU::m64r(); // set 64 bit mode
#endif // XRCORE_STATIC
#if defined(XR_PLATFORM_WINDOWS) || defined(XR_ARCHITECTURE_X86) || defined(XR_ARCHITECTURE_X64)
	if (CPU::ID.feature & _CPU_FEATURE_SSE)
	{
		//_mm_setcsr ( _mm_getcsr() | (_MM_FLUSH_ZERO_ON+_MM_DENORMALS_ZERO_ON) );
		_MM_SET_FLUSH_ZERO_MODE(_MM_FLUSH_ZERO_ON);
		if (_denormals_are_zero_supported)
		{
			__try
			{
				_MM_SET_DENORMALS_ZERO_MODE(_MM_DENORMALS_ZERO_ON);
			}
			__except (EXCEPTION_EXECUTE_HANDLER)
			{
				_denormals_are_zero_supported = FALSE;
			}
		}
	}
#endif
}
#endif
// threading API
#pragma pack(push,8)
struct THREAD_NAME
{
	DWORD dwType;
	LPCSTR szName;
	DWORD dwThreadID;
	DWORD dwFlags;
};

void thread_name(const char* name)
{
	// XR_MONOLITH_PORT: этот вызов — чистый Windows-трюк для именования потоков
	// в отладчике (0x406D1388 = MS_VC_EXCEPTION). На POSIX используется
	// prctl(PR_SET_NAME), см. ветку ниже.
#if defined(XR_PLATFORM_WINDOWS)
	THREAD_NAME tn;
	tn.dwType = 0x1000;
	tn.szName = name;
	tn.dwThreadID = DWORD(-1);
	tn.dwFlags = 0;
	__try
	{
		RaiseException(0x406D1388, 0, sizeof(tn) / sizeof(DWORD), (ULONG_PTR *)&tn);
	}
	__except (EXCEPTION_CONTINUE_EXECUTION)
	{
	}
#else
	if (name)
	{
		// prctl режет до 15 символов + NUL — ровно какlimits в Windows
		char buf[16];
		strncpy(buf, name, sizeof(buf) - 1);
		buf[sizeof(buf) - 1] = '\0';
		prctl(PR_SET_NAME, buf, 0, 0, 0);
	}
#endif
}
#pragma pack(pop)

struct THREAD_STARTUP
{
	thread_t* entry;
	char* name;
	void* args;
};

void __cdecl thread_entry(void* _params)
{
	// initialize
	THREAD_STARTUP* startup = (THREAD_STARTUP*)_params;
	thread_name(startup->name);
	thread_t* entry = startup->entry;
	void* arglist = startup->args;
	_initialize_cpu_thread();

	// emit profiler thread
	PROF_THREAD(startup->name);

	// clean up
	xr_delete(startup);

	// call
	entry(arglist);
}

#if defined(XR_PLATFORM_POSIX)
// pthread требует void*(*)(void*), а thread_entry — __cdecl void(*)(void*).
// На Windows обе CallingConvention совпадают, на POSIX это обёртка.
extern "C" void* thread_entry_trampoline(void* param)
{
	thread_entry(param);
	return nullptr;
}
#endif

void thread_spawn(thread_t* entry, const char* name, unsigned stack, void* arglist)
{
	Debug._initialize(false);

	THREAD_STARTUP* startup = xr_new<THREAD_STARTUP>();
	startup->entry = entry;
	startup->name = (char*)name;
	startup->args = arglist;
#if defined(XR_PLATFORM_WINDOWS)
	_beginthread(thread_entry, stack, startup);
#else
	// XR_MONOLITH_PORT: _beginthread — MSVC CRT. В POSIX эквивалент — pthread
	// с минимальным стеком и detached-атрибутом (как у _beginthread, который
	// не ждёт завершения). Поток сам себя освобождает в thread_entry.
	// Размер стека у MSVC указан в КБ, у pthread — в байтах.
	pthread_attr_t attr;
	pthread_attr_init(&attr);
	pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
	if (stack)
		pthread_attr_setstacksize(&attr, (size_t)stack * 1024);
	pthread_t tid;
	if (pthread_create(&tid, &attr, thread_entry_trampoline, startup) != 0)
	{
		// XR_MONOLITH_PORT: поток не создался — сообщаем и освобождаем,
		// иначе утечка. Пользователь этого почти не заметит.
		Msg("* [x-ray]: pthread_create failed for thread '%s'", name ? name : "?");
		xr_delete(startup);
	}
	pthread_attr_destroy(&attr);
#endif
}

//void spline1(float t, Fvector* p, Fvector* ret)
//{
//    float t2 = t * t;
//    float t3 = t2 * t;
//    float m[4];
//
//    ret->x = 0.0f;
//    ret->y = 0.0f;
//    ret->z = 0.0f;
//    m[0] = (0.5f * ((-1.0f * t3) + (2.0f * t2) + (-1.0f * t)));
//    m[1] = (0.5f * ((3.0f * t3) + (-5.0f * t2) + (0.0f * t) + 2.0f));
//    m[2] = (0.5f * ((-3.0f * t3) + (4.0f * t2) + (1.0f * t)));
//    m[3] = (0.5f * ((1.0f * t3) + (-1.0f * t2) + (0.0f * t)));
//
//    for (int i = 0; i < 4; i++)
//    {
//        ret->x += p[i].x * m[i];
//        ret->y += p[i].y * m[i];
//        ret->z += p[i].z * m[i];
//    }
//}

void spline2(float t, Fvector* p, Fvector* ret)
{
	float s = 1.0f - t;
	float t2 = t * t;
	float t3 = t2 * t;
	float m[4];

	m[0] = s * s * s;
	m[1] = 3.0f * t3 - 6.0f * t2 + 4.0f;
	m[2] = -3.0f * t3 + 3.0f * t2 + 3.0f * t + 1;
	m[3] = t3;

	ret->x = (p[0].x * m[0] + p[1].x * m[1] + p[2].x * m[2] + p[3].x * m[3]) / 6.0f;
	ret->y = (p[0].y * m[0] + p[1].y * m[1] + p[2].y * m[2] + p[3].y * m[3]) / 6.0f;
	ret->z = (p[0].z * m[0] + p[1].z * m[1] + p[2].z * m[2] + p[3].z * m[3]) / 6.0f;
}

#define beta1 1.0f
#define beta2 0.8f

void spline3(float t, Fvector* p, Fvector* ret)
{
	float s = 1.0f - t;
	float t2 = t * t;
	float t3 = t2 * t;
	float b12 = beta1 * beta2;
	float b13 = b12 * beta1;
	float delta = 2.0f - b13 + 4.0f * b12 + 4.0f * beta1 + beta2 + 2.0f;
	float d = 1.0f / delta;
	float b0 = 2.0f * b13 * d * s * s * s;
	float b3 = 2.0f * t3 * d;
	float b1 = d * (2 * b13 * t * (t2 - 3 * t + 3) + 2 * b12 * (t3 - 3 * t2 + 2) + 2 * beta1 * (t3 - 3 * t + 2) + beta2
		* (2 * t3 - 3 * t2 + 1));
	float b2 = d * (2 * b12 * t2 * (-t + 3) + 2 * beta1 * t * (-t2 + 3) + beta2 * t2 * (-2 * t + 3) + 2 * (-t3 + 1));

	ret->x = p[0].x * b0 + p[1].x * b1 + p[2].x * b2 + p[3].x * b3;
	ret->y = p[0].y * b0 + p[1].y * b1 + p[2].y * b2 + p[3].y * b3;
	ret->z = p[0].z * b0 + p[1].z * b1 + p[2].z * b2 + p[3].z * b3;
}
