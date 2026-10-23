#ifndef xrDebug_macrosH
#define xrDebug_macrosH
#pragma once

//#define ANONYMOUS_BUILD

#ifndef __BORLANDC__
# ifndef ANONYMOUS_BUILD
# define DEBUG_INFO __FILE__,__LINE__,__FUNCTION__
# else // ANONYMOUS_BUILD
# define DEBUG_INFO "",__LINE__,""
# endif // ANONYMOUS_BUILD
#else // __BORLANDC__
# define DEBUG_INFO __FILE__,__LINE__,__FILE__
#endif // __BORLANDC__

#ifdef ANONYMOUS_BUILD
#define _TRE(arg) ""
#else
#define _TRE(arg) arg
#endif


# define CHECK_OR_EXIT(expr,message) do {if (!(expr)) ::Debug.do_exit(message);} while (0)

// XR_MONOLITH_PORT: макрос есть в монолите, в openxray — нет. Проверка с
// «лечащим» блоком: если условие не выполнено, выполняется блок (обычно
// return).
#ifndef R_ASSERT1_CURE
# define R_ASSERT1_CURE(expr, cure) do { if (!(expr)) { cure; } } while(0)
// XR_MONOLITH_PORT: вариант с сообщением (нужен портированным файлам openxray).
# define R_ASSERT2_CURE(expr, message, cure) \
//   do { if (!(expr)) { Msg("%s", message); cure; } } while(0)
#endif

# define R_ASSERT(expr) do {static bool ignore_always = false; if (!ignore_always && !(expr)) ::Debug.fail(_TRE(#expr),DEBUG_INFO,ignore_always);} while(0)
# define R_ASSERT2(expr,e2) do {static bool ignore_always = false; if (!ignore_always && !(expr)) ::Debug.fail(_TRE(#expr),_TRE(e2),DEBUG_INFO,ignore_always);} while(0)
# define R_ASSERT3(expr,e2,e3) do {static bool ignore_always = false; if (!ignore_always && !(expr)) ::Debug.fail(_TRE(#expr),_TRE(e2),_TRE(e3),DEBUG_INFO,ignore_always);} while(0)
# define R_ASSERT4(expr,e2,e3,e4) do {static bool ignore_always = false; if (!ignore_always && !(expr)) ::Debug.fail(_TRE(#expr),_TRE(e2),_TRE(e3),_TRE(e4),DEBUG_INFO,ignore_always);} while(0)
# define R_CHK(expr) do {static bool ignore_always = false; HRESULT hr = expr; if (!ignore_always && FAILED(hr)) ::Debug.error(hr,_TRE(#expr),DEBUG_INFO,ignore_always);} while(0)
# define R_CHK2(expr,e2) do {static bool ignore_always = false; HRESULT hr = expr; if (!ignore_always && FAILED(hr)) ::Debug.error(hr,_TRE(#expr),_TRE(e2),DEBUG_INFO,ignore_always);} while(0)
# define FATAL(description) Debug.fatal(DEBUG_INFO,description)

# ifdef VERIFY
# undef VERIFY
# endif // VERIFY

# include "../build_config_defines.h"
# ifdef DEBUG
//AVO:
# ifdef NON_FATAL_VERIFY
# define NODEFAULT FATAL("nodefault reached")
# define VERIFY(expr) do {static bool ignore_always = false; if (!ignore_always && !(expr)) ::Debug.soft_fail(#expr,DEBUG_INFO);} while(0)
# define VERIFY2(expr,e2) do {static bool ignore_always = false; if (!ignore_always && !(expr)) ::Debug.soft_fail(#expr,e2,DEBUG_INFO);} while(0)
# define VERIFY3(expr,e2,e3) do {static bool ignore_always = false; if (!ignore_always && !(expr)) ::Debug.soft_fail(#expr,e2,e3,DEBUG_INFO);} while(0)
# define VERIFY4(expr,e2,e3,e4)do {static bool ignore_always = false; if (!ignore_always && !(expr)) ::Debug.soft_fail(#expr,e2,e3,e4,DEBUG_INFO);} while(0)
//# define CHK_DX(expr) do {static bool ignore_always = false; HRESULT hr = expr; if (!ignore_always && FAILED(hr)) ::Debug.soft_fail(/*hr,*/#expr,DEBUG_INFO);} while(0)
# define CHK_DX(a) a
# else
# define NODEFAULT FATAL("nodefault reached")
# define VERIFY(expr) do {static bool ignore_always = false; if (!ignore_always && !(expr)) ::Debug.fail(#expr,DEBUG_INFO,ignore_always);} while(0)
# define VERIFY2(expr,e2) do {static bool ignore_always = false; if (!ignore_always && !(expr)) ::Debug.fail(#expr,e2,DEBUG_INFO,ignore_always);} while(0)
# define VERIFY3(expr,e2,e3) do {static bool ignore_always = false; if (!ignore_always && !(expr)) ::Debug.fail(#expr,e2,e3,DEBUG_INFO,ignore_always);} while(0)
# define VERIFY4(expr,e2,e3,e4)do {static bool ignore_always = false; if (!ignore_always && !(expr)) ::Debug.fail(#expr,e2,e3,e4,DEBUG_INFO,ignore_always);} while(0)
# define CHK_DX(expr) do {static bool ignore_always = false; HRESULT hr = expr; if (!ignore_always && FAILED(hr)) ::Debug.error(hr,#expr,DEBUG_INFO,ignore_always);} while(0)
# endif // NON_FATAL_VERIFY
//-AVO
# else // DEBUG
# ifdef __BORLANDC__
# define NODEFAULT
# else
# define NODEFAULT __assume(0)
# endif
#ifdef USE_VERIFY_IN_RELEASE
# define VERIFY(expr) do {if (!(expr)) ::Debug.soft_fail(#expr,DEBUG_INFO);} while(0)
# define VERIFY2(expr,e2) do {if (!(expr)) ::Debug.soft_fail(#expr,e2,DEBUG_INFO);} while(0)
# define VERIFY3(expr,e2,e3) do {if (!(expr)) ::Debug.soft_fail(#expr,e2,e3,DEBUG_INFO);} while(0)
# define VERIFY4(expr,e2,e3,e4)do {if (!(expr)) ::Debug.soft_fail(#expr,e2,e3,e4,DEBUG_INFO);} while(0)
#else // USE_VERIFY_IN_RELEASE
# define VERIFY(expr) do {} while (0)
# define VERIFY2(expr, e2) do {} while (0)
# define VERIFY3(expr, e2, e3) do {} while (0)
# define VERIFY4(expr, e2, e3, e4)do {} while (0)
#endif // USE_VERIFY_IN_RELEASE
# define CHK_DX(a) a
# endif // DEBUG

//---------------------------------------------------------------------------------------------
// FIXMEs / TODOs / NOTE macros
//---------------------------------------------------------------------------------------------
#define _QUOTE(x) # x
#define QUOTE(x) _QUOTE(x)
#define __FILE__LINE__ __FILE__ "(" QUOTE(__LINE__) ") : "

#define NOTE( x ) message( x )
#define FILE_LINE message( __FILE__LINE__ )

#define TODO( x ) message( __FILE__LINE__"\n" \
 " ------------------------------------------------\n" \
 "| TODO : " #x "\n" \
 " -------------------------------------------------\n" )
#define FIXME( x ) message( __FILE__LINE__"\n" \
 " ------------------------------------------------\n" \
 "| FIXME : " #x "\n" \
 " -------------------------------------------------\n" )
#define todo( x ) message( __FILE__LINE__" TODO : " #x "\n" ) 
#define fixme( x ) message( __FILE__LINE__" FIXME: " #x "\n" ) 

// XR_MONOLITH_PORT: THROW/THROW2/THROW3 в движке монолита отсутствовали —
// код ALife (alife_abstract_registry_inline.h, alife_level_registry_inline.h,
// alife_object_registry_inline.h) на них ссылался, и на Windows это работало
// за счёт макросов из другой версии заголовка. Здесь реализация как в
// openxray: при нарушении условия собираем текст ошибки и выбрасываем его
// исключением (xrDebug::GatherInfo умеет формировать полный отчёт).
#ifndef THROW3
#define THROW3(expr, msg0, msg1)\
	if (!(expr))\
	{\
		string4096 assertionInfo;\
		xrDebug::GatherInfo(assertionInfo, sizeof(assertionInfo), DEBUG_INFO, #expr, msg0, msg1, nullptr);\
		throw assertionInfo;\
	}
#define THROW(expr) THROW3(expr, nullptr, nullptr)
#define THROW2(expr, msg0) THROW3(expr, msg0, nullptr)
#endif // THROW3

//--------- static assertion
template<bool> struct CompileTimeError;
template<> struct CompileTimeError<true> {};
#define STATIC_CHECK(expr, msg) \
{ \
 CompileTimeError<((expr) != 0)> ERROR_##msg; \
 (void)ERROR_##msg; \
}
#endif // xrDebug_macrosH
// XR_MONOLITH_PORT: проверка ошибок GL-вызовов. В openxray этот макрос есть
// в xrDebug_macros.h; слой рендера GL (src/Layers/xrRenderGL) его
// использует. Без проверки вызовы просто выполняются.
#ifndef CHK_GL
#define CHK_GL(expr) expr
#endif

// XR_MONOLITH_PORT: проверка состояния framebuffer'а. В openxray макрос есть
// в xrDebug_macros.h, его использует слой рендера GL.
#ifndef XR_GL_CHECK_FBO
#define XR_GL_CHECK_FBO() do {} while (false)
#endif
