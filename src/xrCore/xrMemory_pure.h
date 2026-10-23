#ifndef XRMEMORY_PURE_H
#define XRMEMORY_PURE_H

// XR_MONOLITH_PORT: на Android используем обычные malloc/free.
// libc++_shared.so не знает про пулы xrMemory и аллоцирует через свой
// operator new. При смешанных new/delete это приводило к чтению
// заголовка пула у указателя из malloc и падению в pthread_mutex_lock.
#if defined(XRCORE_STATIC) || defined(DEBUG) || defined(ANDROID) || defined(__ANDROID__) || defined(XR_PLATFORM_ANDROID)
#define PURE_ALLOC
#endif

#endif // XRMEMORY_PURE_H
