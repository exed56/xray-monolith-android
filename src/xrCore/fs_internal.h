#ifndef FS_internalH
#define FS_internalH
#pragma once

#include "lzhuf.h"
#include <string.h>
#if defined(XR_PLATFORM_WINDOWS)
#include <io.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <share.h>
#else // POSIX: _open/_read/_write/_close из Common/Platform.hpp (PlatformLinux.inl)
#include <fcntl.h>
#include <sys/stat.h>
#endif

void* FileDownload(LPCSTR fn, u32* pdwSize = NULL);
void FileCompress(const char* fn, const char* sign, void* data, u32 size);
void* FileDecompress(const char* fn, const char* sign, u32* size = NULL);

class CFileWriter : public IWriter
{
private:
	FILE* hf;
public:
	CFileWriter(const char* name, bool exclusive)
	{
		R_ASSERT(name && name[0]);
		fName = name;
		VerifyPath(fName.c_str());
		// XR_MONOLITH_PORT: fopen()/chmod() не проходят через POSIX-шимы
		// платформы, поэтому путь с обратными слэшами конвертируем здесь.
		char* conv_name = xr_strdup(fName.c_str());
		convert_path_separators(conv_name);
		if (exclusive)
		{
			int handle = _sopen(conv_name,_O_WRONLY | _O_TRUNC | _O_CREAT | _O_BINARY,SH_DENYWR);
            if (handle==-1)
                Msg("!Can't create file: '%s'. Error: '%s'.", fName.c_str(), strerror(errno));
			hf = _fdopen(handle, "wb");
		}
		else
		{
			hf = fopen(conv_name, "wb");
			if (hf == 0)
				Msg("!Can't write file: '%s'. Error: '%s'.", fName.c_str(), strerror(errno));
		}
		xr_free(conv_name);
	}

	virtual ~CFileWriter()
	{
		if (0 != hf)
		{
			fclose(hf);
			// release RO attrib
#if defined(XR_PLATFORM_WINDOWS)
			DWORD dwAttr = GetFileAttributes(fName.c_str());
			if ((dwAttr != u32(-1)) && (dwAttr & FILE_ATTRIBUTE_READONLY))
			{
				dwAttr &= ~FILE_ATTRIBUTE_READONLY;
				SetFileAttributes(fName.c_str(), dwAttr);
			}
#else
			char* conv_name = xr_strdup(fName.c_str());
			convert_path_separators(conv_name);
			::chmod(conv_name, S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP | S_IROTH);
			xr_free(conv_name);
#endif
		}
	}

	// kernel
	virtual void w(const void* _ptr, u32 count)
	{
		if ((0 != hf) && (0 != count))
		{
			const u32 mb_sz = 0x1000000;
			u8* ptr = (u8*)_ptr;
			int req_size;
			for (req_size = count; req_size > mb_sz; req_size -= mb_sz, ptr += mb_sz)
			{
				size_t W = fwrite(ptr, mb_sz, 1, hf);
				R_ASSERT3(W == 1, "Can't write mem block to file. Disk maybe full.", strerror(errno));
			}
			if (req_size)
			{
				size_t W = fwrite(ptr, req_size, 1, hf);
				R_ASSERT3(W == 1, "Can't write mem block to file. Disk maybe full.", strerror(errno));
			}
		}
	};
	virtual void seek(u32 pos) { if (0 != hf) fseek(hf, pos, SEEK_SET); };
	virtual u32 tell() { return (0 != hf) ? ftell(hf) : 0; };
	virtual bool valid() { return (0 != hf); }
	virtual void flush() { if (hf) fflush(hf); };
};

// It automatically frees memory after destruction
class CTempReader : public IReader
{
public:
	CTempReader(void* _data, int _size, int _iterpos) : IReader(_data, _size, _iterpos)
	{
	}

	virtual ~CTempReader();
};

class CPackReader : public IReader
{
	void* base_address;
public:
	CPackReader(void* _base, void* _data, int _size) : IReader(_data, _size) { base_address = _base; }
	virtual ~CPackReader();
};

class XRCORE_API CFileReader : public IReader
{
public:
	CFileReader(const char* name);
	virtual ~CFileReader();
};

class CCompressedReader : public IReader
{
public:
	CCompressedReader(const char* name, const char* sign);
	virtual ~CCompressedReader();
};

class CVirtualFileReader : public IReader
{
private:
	void *hSrcFile, *hSrcMap;
public:
	CVirtualFileReader(const char* cFileName);
	virtual ~CVirtualFileReader();
};

#endif
