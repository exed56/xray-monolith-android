#pragma once

// XR_MONOLITH_PORT: заглушка DirectPlay 8 (dplay8.h).
//
// Сетевой слой X-Ray (xrNetServer) построен на DirectPlay 8 — это COM-API
// только для Windows. На Android его нет и не будет: мультиплеера в
// Android-порте Anomaly нет в принципе, а на телефоне DirectPlay-сервер
// всё равно не поднять.
//
// Но заголовки и классы должны существовать, чтобы xrNetServer и связанный
// код компилировались. Ниже — минимальная поверхность API, которую реально
// использует движок, с теми же именами и порядком полей. Все функции
// возвращают ошибку и ничего не делают: сетевой код на этой платформе просто
// нерабочий, но не роняет сборку и не падает на старте.
//
// Если понадобится настоящий мультиплеер — смотреть в сторону ENet/Steam и
// переписывать NET_Client/NET_Server.

#include <cstddef>
#include <cstring>
#include <cstdint>

// XR_MONOLITH_PORT: базовые типы берём из платформенного слоя движка
// (xrCore/xr_types.h), а не определяем свои — иначе они конфликтуют с
// определениями из _types.h (DWORD: unsigned long vs uint32_t).
#include "../../src/xrCore/xr_types.h"

#ifndef WCHAR
typedef wchar_t WCHAR;
#endif

#ifndef _MSC_VER
#define STDMETHODCALLTYPE
#define STDMETHODIMP HRESULT STDMETHODCALLTYPE
#endif

#define DP_OK ((HRESULT)0L)
#define DP_FAILED(hr) ((HRESULT)(hr) < 0)

#define DPNSVR_ERROR_USER 0x80004005L

// --- GUID ------------------------------------------------------------------
struct GUID
{
	unsigned long Data1;
	unsigned short Data2;
	unsigned short Data3;
	unsigned char  Data4[8];
};

inline bool operator==(const GUID& a, const GUID& b)
{
	return memcmp(&a, &b, sizeof(GUID)) == 0;
}
inline bool operator!=(const GUID& a, const GUID& b)
{
	return !(a == b);
}

// --- константы -------------------------------------------------------------
#define DPNSESSION_CLIENT_SERVER 0x00000001L
#define DPNSESSION_NODPNSVR 0x00000002L
#define DPNSESSION_REQUIREPASSWORD 0x00000040L
#define DPNSESSION_PERSIST 0x00000004L

#define DPNINITIALIZE_DISABLEPARAMVAL 0x00000002L
#define DPNSETSERVERINFO_SYNC 0x00000001L
#define DPNSETCLIENTINFO_SYNC 0x00000001L
#define DPNA_KEY_HOSTNAME 1L
#define DPNA_KEY_PORT 2L
#define DPNA_KEY_TRAVERSALMODE 3L
#define DPNA_DATATYPE_DWORD 1L
#define DPNSEND_COALESCE 0x00000002L
#define DPNSEND_NOCOMPLETE 0x00000008L
#define DPNSEND_NONSEQUENTIAL 0x00000010L
#define DPNSEND_PRIORITY_HIGH 0x00000020L
#define DPNSEND_PRIORITY_LOW 0x00000040L
#define DPNSEND_NOSUCCESS 0x00000080L
#define DPNSEND_NOMULTICAST 0x00000100L
#define DPNSEND_GUARANTEED 0x00000004L
#define DPNHOST_MIGRATE 0x00000001L

#define DPNA_CLIENT_NAMED 0x00000002L
#define DPNA_SERVER_NAMED 0x00000004L
#define DPNA_GROUP_NAMED 0x00000008L
#define DPNA_PLAYER_HOST 0x00000001L
#define DPNA_PLAYER_READY 0x00000002L
#define DPNA_PLAYER_INPROGRESS 0x00000004L
#define DPNA_PLAYER_SLOT 0x00000008L

#define DPN_PVP 0x00000001L
#define DPN_P2P 0x00000002L
#define DPN_P2P_LEGACY 0x00000004L
#define DPN_TRAVERSALMODE_SERVER 0x00000001L
#define DPN_TRAVERSALMODE_CLIENT 0x00000002L
#define DPN_TRAVERSALMODE_GROUP 0x00000004L

#define DPN_SP_CAPS 0x00000001L

// REFIID и подобные — COM-типы, нужны для сигнатур методов.
struct REFIID
{
	const GUID* ptr;
};
struct IUnknown
{
	virtual ~IUnknown() {}
};

// --- идентификаторы --------------------------------------------------------
typedef DWORD DPNSESSION_HANDLE;
typedef DWORD DPNID;

// --- структуры -------------------------------------------------------------
struct DPN_APPLICATION_DESC
{
	DWORD dwSize;
	DWORD dwFlags;
	GUID guidApplication;
	GUID guidInstance;
	char* pwszSessionName;
	char* pwszPassword;
	char* pwszGroupName;
	DWORD dwMaxPlayers;
	DWORD dwReservedDataSize;
	void* pvReservedData;
	DWORD dwApplicationReservedDataSize;
	void* pvApplicationReservedData;
};

struct DPN_BUFFER_DESC
{
	DWORD dwSize;
	void* pvBuffer;
	DWORD dwBufferSize;
};

struct DPN_CONNECTION_INFO
{
	DWORD dwSize;
	DWORD dwInfoFlags;
	GUID guidEndpoint;
	GUID guidPlayer;
	char* strPlayerName;
	DWORD dwRemoteDeviceID;
	char* strRemoteDeviceName;
	DWORD dwHostDeviceID;
	char* strHostDeviceName;
	DWORD dwTransportCost;
	DWORD dwBandwidthOut;
	DWORD dwBandwidthIn;
	DWORD dwBytesSent;
	DWORD dwBytesReceived;
	DWORD dwTurnaroundTime;
	DWORD dwRoundTripLatencyMS;
	DWORD dwThroughputBPS;
	DWORD dwPeakThroughputBPS;
	DWORD dwPacketsDropped;
	DWORD dwPacketsRetried;
	DWORD dwPacketsReceived;
};

struct DPN_PLAYER_INFO
{
	DWORD dwSize;
	DWORD dwInfoFlags;
	GUID guidPlayer;
	char* pwszName;
	DWORD dwDataSize;
	void* pvData;
	DWORD dwPlayerFlags;
};

struct DPN_PEER_INFO
{
	DWORD dwSize;
	DWORD dwInfoFlags;
	GUID guidPeer;
	char* pwszName;
};

struct DPN_GROUP_INFO
{
	DWORD dwSize;
	DWORD dwInfoFlags;
	GUID guidGroup;
	char* pwszName;
};

struct DPN_HOST_INFO
{
	DWORD dwSize;
	char* pwszName;
};

struct DPN_SESSION_DESC
{
	GUID guidInstance;
	char* pwszSessionName;
	char* pwszPassword;
	DWORD dwFlags;
	DWORD dwMaxPlayers;
};

enum DPN_MESSAGE_TYPE
{
	DPNMSG_INVALID = 0,
	DPNMSG_ADD_PLAYER_TO_GROUP,
	DPNMSG_ASYNC_OP_COMPLETE,
	DPNMSG_CLIENT_INFO,
	DPNMSG_CONNECT_COMPLETE,
	DPNMSG_CREATE_GROUP,
	DPNMSG_CREATE_PLAYER,
	DPNMSG_DESTROY_GROUP,
	DPNMSG_DESTROY_PLAYER,
	DPNMSG_ENUM_HOSTS_QUERY,
	DPNMSG_ENUM_HOSTS_RESPONSE,
	DPNMSG_GROUP_INFO,
	DPNMSG_HOST_MIGRATE,
	DPNMSG_INDICATE_CONNECT,
	DPNMSG_INDICATED_CONNECT_ABORTED,
	DPNMSG_PEER_INFO,
	DPNMSG_RECEIVE,
	DPNMSG_REMOVE_PLAYER_FROM_GROUP,
	DPNMSG_RETURN_BUFFER,
	DPNMSG_SEND_COMPLETE,
	DPNMSG_SERVER_INFO,
	DPNMSG_TERMINATE_SESSION
};

class IDirectPlay8Address;

struct DPNMSG_RECEIVE
{
	DPN_MESSAGE_TYPE dwMessageType;
	DPNID dpnidPlayer;
	void* pvReceivedData;
	DWORD dwReceivedDataSize;
	void* pvReplyData;
	DWORD dwReplyDataSize;
	IDirectPlay8Address* pAddressPlayer;
	IDirectPlay8Address* pAddressSender;
	void* pParam;
};

struct DPNMSG_ASYNC_OP_COMPLETE
{
	DPN_MESSAGE_TYPE dwMessageType;
	DPNID dpnidPlayer;
	DPNID dpnidGroup;
	void* pAsyncOp;
	HRESULT hResult;
	void* pvUserData;
};

// --- интерфейсы ------------------------------------------------------------
// Все методы — заглушки: возвращают ошибку и ничего не делают.

class IDirectPlay8Address
{
public:
	virtual HRESULT AddComponent(DWORD /*dwComponentID*/, const void* /*pData*/, DWORD /*dwDataSize*/, DWORD /*dwDataType*/) { return DPNSVR_ERROR_USER; }
	virtual HRESULT GetComponentByName(DWORD /*dwComponentID*/, void* /*pData*/, DWORD* /*pdwDataSize*/, DWORD* /*pdwDataType*/) { return DPNSVR_ERROR_USER; }
	virtual HRESULT GetApplicationDesc(DPN_APPLICATION_DESC* /*pAppDesc*/, DWORD* /*pdwRequiredDataSize*/, DWORD* /*pdwDataType*/) { return DPNSVR_ERROR_USER; }
	virtual HRESULT GetHostAddressInfo(DPN_HOST_INFO* /*pHostInfo*/, DPN_BUFFER_DESC* /*pHostAddressInfo*/, DPN_CONNECTION_INFO* /*pConnectionInfo*/) { return DPNSVR_ERROR_USER; }
	virtual HRESULT SetApplicationDesc(const DPN_APPLICATION_DESC* /*pAppDesc*/) { return DPNSVR_ERROR_USER; }
	virtual HRESULT GetUserData(void* /*pUserData*/, DWORD* /*pdwUserDataSize*/) { return DPNSVR_ERROR_USER; }
	virtual HRESULT SetUserData(const void* /*pUserData*/, DWORD /*dwUserDataSize*/) { return DPNSVR_ERROR_USER; }
	virtual HRESULT SetHostname(const WCHAR* /*pwszHostname*/) { return DPNSVR_ERROR_USER; }
};

class IDirectPlay8Peer
{
public:
	virtual HRESULT Initialize(void* /*pvUserCallback*/, void* /*pvUserContext*/, DWORD /*dwFlags*/) { return DPNSVR_ERROR_USER; }
	virtual HRESULT Close(DWORD /*dwFlags*/) { return DPNSVR_ERROR_USER; }
	virtual HRESULT Send(const DPN_BUFFER_DESC* /*pBufferDesc*/, DWORD /*dwTimeout*/, DWORD /*dwFlags*/, void** /*ppAsyncOp*/, DWORD /*dwSendFlags*/) { return DPNSVR_ERROR_USER; }
	virtual HRESULT GetSendQueueInfo(DWORD* /*pdwPending*/, DWORD* /*pdwBytes*, DWORD* /*pdwSendCount*/) { return DPNSVR_ERROR_USER; }
	virtual HRESULT GetConnectionInfo(DPN_CONNECTION_INFO* /*pdpConnectionInfo*/, DWORD* /*pdwDataSize*/) { return DPNSVR_ERROR_USER; }
	virtual HRESULT SetSP(const GUID* /*pguidSP*/) { return DPNSVR_ERROR_USER; }
	virtual HRESULT GetSP(GUID* /*pguidSP*/) { return DPNSVR_ERROR_USER; }
	virtual HRESULT GetSPCaps(const GUID* /*pguidSP*, DWORD* /*pdwSPCaps*/) { return DPNSVR_ERROR_USER; }
	virtual HRESULT SetSPCaps(const GUID* /*pguidSP*/, DWORD /*dwSPCaps*/) { return DPNSVR_ERROR_USER; }
};

class IDirectPlay8Client : public IDirectPlay8Peer
{
public:
	virtual HRESULT CreateClient(GUID* /*pguidInstance*/) { return DPNSVR_ERROR_USER; }
	virtual HRESULT Connect(const DPN_HOST_INFO* /*pHostInfo*/, const DPN_SESSION_DESC* /*pSessionDesc*/, const DPN_APPLICATION_DESC* /*pAppDesc*/) { return DPNSVR_ERROR_USER; }
	virtual HRESULT EnumHosts(const DPN_APPLICATION_DESC* /*pApplicationDesc*/, const char* /*pSessionName*/, const char* /*pPassword*/) { return DPNSVR_ERROR_USER; }
	virtual HRESULT Duplicate(IDirectPlay8Address** /*ppAddress*/) { return DPNSVR_ERROR_USER; }
	virtual HRESULT SetClientInfo(const DPN_PLAYER_INFO* /*pdpClientInfo*/, void* /*pvReserved*/, DWORD /*dwReserved*/, DWORD /*dwFlags*/) { return DPNSVR_ERROR_USER; }
	virtual HRESULT GetClientInfo(DPNID /*dpnidPlayer*/, DPN_PLAYER_INFO* /*pdpPlayerInfo*/, DWORD* /*pdwRequiredDataSize*/, DWORD* /*pdwDataType*/) { return DPNSVR_ERROR_USER; }
};

class IDirectPlay8Server : public IDirectPlay8Peer
{
public:
	virtual HRESULT CreateServer(GUID* /*pguidInstance*/, const DPN_APPLICATION_DESC* /*pAppDesc*/) { return DPNSVR_ERROR_USER; }
	virtual HRESULT SetServerInfo(const DPN_PLAYER_INFO* /*pdpServerInfo*/, void* /*pvReserved*/, DWORD /*dwReserved*/, DWORD /*dwFlags*/) { return DPNSVR_ERROR_USER; }
	virtual HRESULT GetClientInfo(DPNID /*dpnidPlayer*/, DPN_PLAYER_INFO* /*pdpPlayerInfo*/, DWORD* /*pdwRequiredDataSize*/, DWORD* /*pdwDataType*/) { return DPNSVR_ERROR_USER; }
	virtual HRESULT DestroyClient(DPNID /*dpnidPlayer*/, const char* /*pReason*/, DWORD /*dwReasonSize*/, DWORD /*dwFlags*/) { return DPNSVR_ERROR_USER; }
	virtual HRESULT GetClientAddress(IDirectPlay8Address** /*ppAddress*/, DPNID /*dpnidPlayer*/) { return DPNSVR_ERROR_USER; }
	virtual HRESULT AddComponent(IDirectPlay8Address* /*pAddress*/, DWORD /*dwComponentID*/, const void* /*pData*/, DWORD /*dwDataSize*/, DWORD /*dwDataType*/) { return DPNSVR_ERROR_USER; }
};

// XR_MONOLITH_PORT: XR_GUID в движке определён иначе (xrInternalGuid_*),
// поэтому здесь GUID-ы заданы напрямую.
inline const GUID CLSID_DP8SP_TCPIP =
	{0x2F9AF3D0UL, 0x0C4B, 0x11D0, {0x83, 0x00, 0x00, 0x0C, 0x29, 0xF3, 0xA4, 0x00}};
inline const GUID CLSID_NETWORKSIMULATOR_DP8SP_TCPIP =
	{0xFB0D9B03UL, 0x0F0F, 0x4C1B, {0x8E, 0x0B, 0xF0, 0x1E, 0x4F, 0x0A, 0x1C, 0x00}};
