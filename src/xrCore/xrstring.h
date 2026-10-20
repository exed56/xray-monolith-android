#ifndef xrstringH
#define xrstringH
#pragma once
#include "./xrstring.h"

#ifndef CP_UTF8
#define CP_UTF8 65001
#endif

#pragma pack(push,4)
//////////////////////////////////////////////////////////////////////////
typedef const char* str_c;

//////////////////////////////////////////////////////////////////////////
#pragma warning(push)
#pragma warning(disable : 4200)
struct XRCORE_API str_value
{
	u32 dwReference;
	u32 dwLength;
	u32 dwCRC;
	str_value* next;
	char value[];
};

struct XRCORE_API str_value_cmp
{
	// less
	IC bool operator ()(const str_value* A, const str_value* B) const { return A->dwCRC < B->dwCRC; };
};

struct XRCORE_API str_hash_function
{
	IC u32 operator ()(str_value const* const value) const { return value->dwCRC; };
};

#pragma warning(pop)

struct str_container_impl;
class IWriter;

//////////////////////////////////////////////////////////////////////////
class XRCORE_API str_container
{
private:
	xrCriticalSection cs;
	str_container_impl* impl;
public:
	str_container();
	~str_container();

	str_value* dock(str_c value);
	void clean();
	void dump();
	void dump(IWriter* W);
	void verify();
	u32 stat_economy(u32& count);
#ifdef PROFILE_CRITICAL_SECTIONS
    str_container ():cs(MUTEX_PROFILE_ID(str_container)) {}
#endif // PROFILE_CRITICAL_SECTIONS
};

XRCORE_API extern str_container* g_pStringContainer;

//////////////////////////////////////////////////////////////////////////
class shared_str
{
private:
	str_value* p_;
protected:
	// ref-counting
	void _dec()
	{
		if (0 == p_) return;
		p_->dwReference--;
		if (0 == p_->dwReference) p_ = 0;
	}

public:
	void _set(str_c rhs)
	{
		str_value* v = g_pStringContainer->dock(rhs);
		if (0 != v) v->dwReference++;
		_dec();
		p_ = v;
	}

	void _set(shared_str const& rhs)
	{
		str_value* v = rhs.p_;
		if (0 != v) v->dwReference++;
		_dec();
		p_ = v;
	}

	// void _set (shared_str const &rhs) { str_value* v = g_pStringContainer->dock(rhs.c_str()); if (0!=v) v->dwReference++; _dec(); p_ = v; }


	const str_value* _get() const { return p_; }
public:
	// construction
	shared_str() { p_ = 0; }

	shared_str(str_c rhs)
	{
		p_ = 0;
		_set(rhs);
	}

	shared_str(shared_str const& rhs)
	{
		p_ = 0;
		_set(rhs);
	}

	~shared_str() { _dec(); }

	// assignment & accessors
	shared_str& operator=(str_c rhs)
	{
		_set(rhs);
		return (shared_str&)*this;
	}

	shared_str& operator=(shared_str const& rhs)
	{
		_set(rhs);
		return (shared_str&)*this;
	}

	str_c operator*() const { return p_ ? p_->value : 0; }
	bool operator!() const { return p_ == 0; }
	char operator[](size_t id) { return p_->value[id]; }
	str_c c_str() const { return p_ ? p_->value : 0; }

	// misc func
	u32 size() const
	{
		if (0 == p_) return 0;
		else return p_->dwLength;
	}

	void swap(shared_str& rhs)
	{
		str_value* tmp = p_;
		p_ = rhs.p_;
		rhs.p_ = tmp;
	}

	bool equal(const shared_str& rhs) const { return (p_ == rhs.p_); }

	shared_str& __cdecl printf(const char* format, ...)
	{
		string4096 buf;
		va_list p;
		va_start(p, format);
		int vs_sz = _vsnprintf(buf, sizeof(buf) - 1, format, p);
		buf[sizeof(buf) - 1] = 0;
		va_end(p);
		if (vs_sz) _set(buf);
		return (shared_str&)*this;
	}
};


namespace std
{
	template<>
	class hash<shared_str>
	{
	public:
		size_t operator()(const shared_str& s) const
		{
			return xr_hash<str_value*>()(const_cast<str_value*>(s._get()));
		}
	};
}

// res_ptr == res_ptr
// res_ptr != res_ptr
// const res_ptr == ptr
// const res_ptr != ptr
// ptr == const res_ptr
// ptr != const res_ptr
// res_ptr < res_ptr
// res_ptr > res_ptr
IC bool operator ==(shared_str const& a, shared_str const& b) { return a._get() == b._get(); }
IC bool operator !=(shared_str const& a, shared_str const& b) { return a._get() != b._get(); }
IC bool operator <(shared_str const& a, shared_str const& b) { return a._get() < b._get(); }
IC bool operator >(shared_str const& a, shared_str const& b) { return a._get() > b._get(); }

// externally visible standart functionality
IC void swap(shared_str& lhs, shared_str& rhs) { lhs.swap(rhs); }
IC u32 xr_strlen(shared_str& a) { return a.size(); }
IC int xr_strcmp(const shared_str& a, const char* b) { return xr_strcmp(*a, b); }
IC int xr_strcmp(const char* a, const shared_str& b) { return xr_strcmp(a, *b); }
IC int xr_strcmp(const shared_str& a, const shared_str& b)
{
	if (a.equal(b)) return 0;
	else return xr_strcmp(*a, *b);
}

IC void xr_strlwr(xr_string& src)
{
	for (xr_string::iterator it = src.begin(); it != src.end(); ++it) *it = xr_string::value_type(tolower(*it));
}

IC void xr_strlwr(shared_str& src)
{
	if (*src)
	{
		LPSTR lp = xr_strdup(*src);
		xr_strlwr(lp);
		src = lp;
		xr_free(lp);
	}
}

IC bool IsUTF8(const char* string)
{
	if (!string)
		return true;

	const unsigned char* bytes = (const unsigned char*)string;
	int num;
	while (*bytes != 0x00)
	{
		if ((*bytes & 0x80) == 0x00)
		{
			// U+0000 to U+007F
			num = 1;
		}
		else if ((*bytes & 0xE0) == 0xC0)
		{
			// U+0080 to U+07FF
			num = 2;
		}
		else if ((*bytes & 0xF0) == 0xE0)
		{
			// U+0800 to U+FFFF
			num = 3;
		}
		else if ((*bytes & 0xF8) == 0xF0)
		{
			// U+10000 to U+10FFFF
			num = 4;
		}
		else
			return false;
		bytes += 1;
		for (int i = 1; i < num; ++i)
		{
			if ((*bytes & 0xC0) != 0x80)
				return false;
			bytes += 1;
		}
	}
	return true;
}

// XR_MONOLITH_PORT: WinAPI конвертация UTF8/CP1251 недоступна на POSIX;
// эквиваленты поверх tables (wchar_t на Android — UTF-32).
#ifndef _WIN32
#include <string.h>

namespace xrstring_utf
{
// cp1251 sparse-символы (0x80..0xBF)
struct cp1251_pair
{
	char byte;
	u32 uni;
};
constexpr cp1251_pair sparse_table[] = {
	{char(0x80), 0x0402}, {char(0x81), 0x0403}, {char(0x82), 0x201A}, {char(0x83), 0x0453},
	{char(0x84), 0x201E}, {char(0x85), 0x2026}, {char(0x86), 0x2020}, {char(0x87), 0x2021},
	{char(0x88), 0x20AC}, {char(0x89), 0x2030}, {char(0x8A), 0x0409}, {char(0x8B), 0x2039},
	{char(0x8C), 0x040A}, {char(0x8D), 0x040C}, {char(0x8E), 0x040B}, {char(0x8F), 0x040F},
	{char(0x90), 0x0452}, {char(0x91), 0x2018}, {char(0x92), 0x2019}, {char(0x93), 0x201C},
	{char(0x94), 0x201D}, {char(0x95), 0x2022}, {char(0x96), 0x2013}, {char(0x97), 0x2014},
	{char(0x99), 0x2122}, {char(0x9A), 0x0459}, {char(0x9B), 0x203A}, {char(0x9C), 0x045A},
	{char(0x9D), 0x045C}, {char(0x9E), 0x045B}, {char(0x9F), 0x045F}, {char(0xA0), 0x00A0},
	{char(0xA1), 0x040E}, {char(0xA2), 0x045E}, {char(0xA3), 0x0408}, {char(0xA4), 0x00A4},
	{char(0xA5), 0x0490}, {char(0xA6), 0x00A6}, {char(0xA7), 0x00A7}, {char(0xA8), 0x0401},
	{char(0xA9), 0x00A9}, {char(0xAA), 0x0404}, {char(0xAB), 0x00AB}, {char(0xAC), 0x00AC},
	{char(0xAD), 0x00AD}, {char(0xAE), 0x00AE}, {char(0xAF), 0x0407}, {char(0xB0), 0x00B0},
	{char(0xB1), 0x00B1}, {char(0xB2), 0x0406}, {char(0xB3), 0x0491}, {char(0xB4), 0x00B4},
	{char(0xB5), 0x00B5}, {char(0xB6), 0x00B6}, {char(0xB7), 0x00B7}, {char(0xB8), 0x0451},
	{char(0xB9), 0x2116}, {char(0xBA), 0x0454}, {char(0xBB), 0x00BB}, {char(0xBC), 0x0458},
	{char(0xBD), 0x0455}, {char(0xBE), 0x0457}, {char(0xBF), 0x00BF},
};

inline u32 cp1251_to_unicode(unsigned char b)
{
	if (b < 0x80)
		return b;
	if (b >= 0xC0)
		return 0x0410u + (u32)(b - 0xC0); // А..я
	if (b == 0x98)
		return 0xFFFD;
	for (const auto& e : sparse_table)
		if (e.byte == (char)b)
			return e.uni;
	return 0xFFFD;
}

inline int unicode_to_cp1251(u32 uni)
{
	if (uni < 0x80)
		return (int)uni;
	if (uni >= 0x0410 && uni <= 0x044F)
		return (int)(0xC0 + (uni - 0x0410));
	// малые кириллические вне базовой линии: U+045x/U+0491 & комп.
	switch (uni)
	{
	case 0x0401: return 0xA8; case 0x0451: return 0xB8;
	case 0x0402: return 0x80; case 0x0452: return 0x90;
	case 0x0403: return 0x81; case 0x0453: return 0x83;
	case 0x0404: return 0xAA; case 0x0454: return 0xBA;
	case 0x0406: return 0xB2; case 0x0456: return 0xB3;
	case 0x0407: return 0xAF; case 0x0457: return 0xBE;
	case 0x0408: return 0xA3; case 0x0458: return 0xBC;
	case 0x0409: return 0x8A; case 0x0459: return 0x9A;
	case 0x040A: return 0x8C; case 0x045A: return 0x9C;
	case 0x040B: return 0x8E; case 0x045B: return 0x9E;
	case 0x040C: return 0x8D; case 0x045C: return 0x9D;
	case 0x040E: return 0xA1; case 0x045E: return 0xA2;
	case 0x040F: return 0x8F; case 0x045F: return 0x9F;
	case 0x0490: return 0xA5; case 0x0491: return 0xB3;
	case 0x2013: return 0x96; case 0x2014: return 0x97;
	case 0x2018: return 0x91; case 0x2019: return 0x92;
	case 0x201A: return 0x82; case 0x201C: return 0x93;
	case 0x201D: return 0x94; case 0x201E: return 0x84;
	case 0x2020: return 0x86; case 0x2021: return 0x87;
	case 0x2022: return 0x95; case 0x2026: return 0x85;
	case 0x2030: return 0x89; case 0x2039: return 0x8B;
	case 0x203A: return 0x9B; case 0x20AC: return 0x88;
	case 0x2116: return 0xB9; case 0x2122: return 0x99;
	case 0x00A0: return 0xA0; case 0x00A4: return 0xA4;
	case 0x00A6: return 0xA6; case 0x00A7: return 0xA7;
	case 0x00A9: return 0xA9; case 0x00AB: return 0xAB;
	case 0x00AC: return 0xAC; case 0x00AD: return 0xAD;
	case 0x00AE: return 0xAE; case 0x00BB: return 0xBB;
	case 0x00B0: return 0xB0; case 0x00B1: return 0xB1;
	case 0x00B4: return 0xB4; case 0x00B5: return 0xB5;
	case 0x00B6: return 0xB6; case 0x00B7: return 0xB7;
	case 0x00BF: return 0xBF;
	}
	return '?';
}
} // namespace xrstring_utf

inline int MultiByteToWideChar(u32 codepage, u32, const char* src, int srclen, wchar_t* dst, int dstlen)
{
	if (codepage != CP_UTF8)
		return 0; // UTF-16 вход не поддерживаем (не нужен движку)
	// UTF-8 -> UTF-32 (wchar_t на POSIX 4 байта)
	int out = 0;
	const unsigned char* p = (const unsigned char*)src;
	for (int i = 0; i < srclen && (!dst || out < dstlen);)
	{
		u32 cp = 0xFFFD;
		int n = 1;
		unsigned char c = p[i];
		if (c < 0x80)
			{ cp = c; n = 1; }
		else if ((c & 0xE0) == 0xC0 && i + 1 < srclen)
			{ cp = ((c & 0x1F) << 6) | (p[i + 1] & 0x3F); n = 2; }
		else if ((c & 0xF0) == 0xE0 && i + 2 < srclen)
			{ cp = ((c & 0x0F) << 12) | ((p[i + 1] & 0x3F) << 6) | (p[i + 2] & 0x3F); n = 3; }
		else if ((c & 0xF8) == 0xF0 && i + 3 < srclen)
			{ cp = ((c & 0x07) << 18) | ((p[i + 1] & 0x3F) << 12) | ((p[i + 2] & 0x3F) << 6) | (p[i + 3] & 0x3F); n = 4; }
		else
			return 0xFFFD;
		i += n;
		if (dst)
			dst[out] = (wchar_t)cp;
		++out;
	}
	return out;
}

inline int WideCharToMultiByte(u32 codepage, u32, const wchar_t* src, int srclen, char* dst, int dstlen, const char*, void*)
{
	if (codepage != 1251)
		return 0;
	int out = 0;
	for (int i = 0; i < srclen && (!dst || out < dstlen); ++i)
	{
		int b = xrstring_utf::unicode_to_cp1251((u32)src[i]);
		if (dst)
			dst[out] = (char)b;
		++out;
	}
	return out;
}
#endif // !_WIN32

IC xr_string UTF8_to_CP1251(xr_string const& utf8)
{
	if (!utf8.empty() && IsUTF8(utf8.data()))
	{
		int wchlen = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), utf8.size(), nullptr, 0);
		if (wchlen > 0 && wchlen != 0xFFFD)
		{
			xr_vector<wchar_t> wbuf(wchlen);
			MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), utf8.size(), &wbuf[0], wchlen);
			xr_vector<char> buf(wchlen);
			WideCharToMultiByte(1251, 0, &wbuf[0], wchlen, &buf[0], wchlen, 0, 0);

			return xr_string(&buf[0], wchlen);
		}
	}

	return utf8;
}

#pragma pack(pop)

#endif
