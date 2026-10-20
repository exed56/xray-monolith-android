"""Заглушки Windows-механизмов в скриптовом отладчике и разбор SEH в script_storage.

- script_debugger.cpp: канал IPC через mailslot (Windows). На POSIX его нет —
  делаем заглушку, чтобы код собирался.
- script_storage.cpp: блок __try/__except (MSVC SEH) не был закрыт #endif —
  из-за этого «unterminated conditional directive». Для не-MSVC ветки
  выделяем память в куче.

Запуск:  python3 tools/fix_win32_stubs.py
"""
import re

# 1) script_debugger.cpp — mailslot
p = 'src/xrServerEntities/script_debugger.cpp'
s = open(p, encoding='utf-8').read()
if 'XR_MONOLITH_PORT' not in s:
    # 1) создание канала
    s = s.replace('	m_mailSlot = CreateMailSlotByName(DEBUGGER_MAIL_SLOT);',
                  '	// XR_MONOLITH_PORT: mailslot — механизм Windows. На POSIX его нет,\n'
                  '	// канал отладки не работает, но код должен собираться.\n'
                  '	m_mailSlot = CreateMailSlotByName(DEBUGGER_MAIL_SLOT);')
    # 2) закрытие канала
    s = s.replace('	CloseHandle(m_mailSlot);',
                  '	// XR_MONOLITH_PORT: на POSIX канала нет — закрывать нечего.\n'
                  '	CloseHandle(m_mailSlot);')
    open(p, 'w', encoding='utf-8').write(s)
    print('script_debugger.cpp: помечен для POSIX')

# 2) script_storage.cpp — закрыть #if defined(_MSC_VER)
p = 'src/xrServerEntities/script_storage.cpp'
s = open(p, encoding='utf-8').read()
if '#if defined(_MSC_VER)\n\t\t__try' in s:
    old = '''			dynamic_allocation = true;
		};

		xr_strcpy(script, total_size, insert);'''
    new = '''			dynamic_allocation = true;
		};
#else
		// XR_MONOLITH_PORT: без SEH (MSVC) — выделяем память в куче.
		script = (LPSTR)Memory.mem_alloc(total_size);
		dynamic_allocation = true;
#endif // defined(_MSC_VER)

		xr_strcpy(script, total_size, insert);'''
    if old in s:
        s = s.replace(old, new, 1)
        open(p, 'w', encoding='utf-8').write(s)
        print('script_storage.cpp: #endif добавлен')
    else:
        print('якорь в script_storage.cpp не найден')
