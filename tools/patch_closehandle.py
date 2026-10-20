import re

p = 'src/Common/PlatformLinux.inl'
s = open(p, encoding='utf-8').read()

if 'define CloseHandle' not in s:
    s = s.replace('''#ifndef INVALID_HANDLE_VALUE
#define INVALID_HANDLE_VALUE (-1)''','''#ifndef INVALID_HANDLE_VALUE
#define INVALID_HANDLE_VALUE (-1)

// XR_MONOLITH_PORT: CloseHandle — Windows-API. В POSIX эквивалент — close(),
// но дескрипторы в движке не всегда файловые, поэтому ограничиваемся
// заглушкой: реальные вызовы идут только из Windows-специфичного кода
// ( mailslot в отладчике скриптов), который на Android не используется.
#ifndef CloseHandle
#define CloseHandle(handle) ((void)(handle))
#endif''')
    open(p, 'w', encoding='utf-8').write(s)
    print('PlatformLinux.inl: добавлена заглушка CloseHandle')
