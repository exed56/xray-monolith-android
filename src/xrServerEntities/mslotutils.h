#pragma once
#include "../xrCore/xr_ini.h"

#if XRGAME_EXPORTS | XRSE_FACTORY_EXPORTS
#	define	_memcpy CopyMemory
#	define	_memset Memory.mem_fill
#	define	_strlen xr_strlen
#else
#	define	_memcpy memcpy
#	define	_memset memset
#	define	_strlen strlen
#endif


// ---------------------------------------------------------------------------
// XR_MONOLITH_PORT: Mailslots — это IPC средства Windows (CreateMailslot,
// CreateFile по имени сокета и т.п.). На Android их нет, а удалённый отладчик
// Lua через mailslot на телефоне смысла не имеет. Поэтому на не-Windows
// оставляем тот же API, но все вызовы возвращают «неудачу»: вызывающий код
// (script_debugger.cpp) корректно откатывается в обычный локальный режим.
// ---------------------------------------------------------------------------

class CMailSlotMsg
{
	char m_buff [2048];
	DWORD m_len;
	int m_pos;

	inline void Read(void* dst, int sz)
	{
		_memcpy(dst, (void*)(&m_buff[0]+m_pos), sz);
		m_pos += sz;
	};

	inline void Write(const void* src, int sz)
	{
		_memcpy((void*)(&m_buff[0]+m_pos), src, sz);
		m_pos += sz;
		m_len = m_pos;
	};

public:
	CMailSlotMsg() { Reset(); };

	inline void Reset()
	{
		m_len = 0;
		m_pos = 0;
		_memset(m_buff, 0, 2048);
	};

	inline void SetBuffer(const char* b, int sz)
	{
		Reset();
		_memcpy(m_buff, b, sz);
		m_len = sz;
		m_pos = 0;
	};
	inline void* GetBuffer() { return m_buff; };
	inline void SetLen(DWORD l) { m_len = l; };
	inline DWORD GetLen() const { return m_len; };

	inline BOOL r_string(char* dst)
	{
		int sz;
		r_int(sz);
		Read(dst, sz + 1);
		return TRUE;
	};

	inline BOOL w_string(const char* dst)
	{
		size_t sz = _strlen(dst);
		w_int((int)sz);
		Write(dst, (int)(sz + 1));
		return TRUE;
	};

	inline BOOL r_float(float& dst)
	{
		Read(&dst, sizeof(float));
		return TRUE;
	};

	inline BOOL w_float(const float src)
	{
		Write(&src, sizeof(float));
		return TRUE;
	};

	inline BOOL r_int(int& dst)
	{
		Read(&dst, sizeof(int));
		return TRUE;
	};

	inline BOOL w_int(const int src)
	{
		Write(&src, sizeof(int));
		return TRUE;
	};

	inline BOOL r_buff(void* dst, int sz)
	{
		Read(dst, sz);
		return TRUE;
	};

	inline BOOL w_buff(void* src, int sz)
	{
		Write(src, sz);
		return TRUE;
	};
};

// XR_MONOLITH_PORT: Mailslots — это IPC средства Windows (CreateMailslot).
// На Android их нет, а удалённый отладчик Lua через mailslot на телефоне
// не имеет смысла. Функции оставлены, но всегда возвращают «неудачу» —
// вызывающий код (script_debugger.cpp) корректно откатится в обычный режим.
#if defined(XR_PLATFORM_WINDOWS)

#else // !XR_PLATFORM_WINDOWS

// Заглушки: тот же интерфейс, но всегда «ничего не работает».
inline HANDLE CreateMailSlotByName(LPSTR slotName)
{
	(void)slotName;
	return (HANDLE)0;
}

inline BOOL CheckExisting(LPSTR slotName)
{
	(void)slotName;
	return FALSE;
}

inline BOOL SendMailslotMessage(LPSTR slotName, CMailSlotMsg& msg)
{
	(void)slotName; (void)msg;
	return FALSE;
}

inline BOOL CheckMailslotMessage(HANDLE hSlot, CMailSlotMsg& msg)
{
	(void)hSlot; (void)msg;
	return FALSE;
}

#endif // XR_PLATFORM_WINDOWS
