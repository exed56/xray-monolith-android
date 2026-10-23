////////////////////////////////////////////////////////////////////////////
//	Module 		: NET_Stub.cpp
//  Created 	: 21.10.2026
//  Modified 	: 21.10.2026
//  Author		: XR_MONOLITH_PORT
//	Description : Заглушки сетевого слоя (мультиплеер в порту отключён)
////////////////////////////////////////////////////////////////////////////

// XR_MONOLITH_PORT: NET_Client.cpp и NET_Server.cpp опираются на DirectPlay
// (Windows API), поэтому на Android они не собираются. Но игра (Level.cpp,
// game_sv_base.cpp и др.) вызывает методы IPureClient/IPureServer даже в
// одиночном режиме — компилятору нужны их определения.
//
// Мультиплеер в порту не поддерживается (второй движок openxray и сетевой
// режим — отдельная задача), поэтому здесь реализация-заглушка: вызовы
// ничего не делают, соединение всегда «не синхронизировано».

#include "stdafx.h"

#include "NET_Client.h"
#include "NET_Server.h"
#include "NET_Shared.h"

// XR_MONOLITH_PORT: идентификатор широковещательного пакета (в монолите
// определялся в NET_Server.cpp).
XRNETSERVER_API ClientID BroadcastCID = 0;

namespace
{
    // Счётчик «соединений»: чтобы код, проверяющий число клиентов, не падал.
    class CStubClient;
}

//////////////////////////////////////////////////////////////////////////
// INetQueue
//////////////////////////////////////////////////////////////////////////
INetQueue::INetQueue() {}
INetQueue::~INetQueue() {}

NET_Packet* INetQueue::Create()
{
    return new NET_Packet();
}

NET_Packet* INetQueue::Create(const NET_Packet& _other)
{
    return new NET_Packet(_other);
}

NET_Packet* INetQueue::Retreive()
{
    if (ready.empty())
        return nullptr;
    NET_Packet* result = ready.front();
    ready.pop_front();
    return result;
}

void INetQueue::Release()
{
    if (ready.empty())
        return;
    NET_Packet* packet = ready.front();
    ready.pop_front();
    unused.push_back(packet);
}

//////////////////////////////////////////////////////////////////////////
// IPureClient
//////////////////////////////////////////////////////////////////////////
void IPureClient::Flush_Send_Buffer()
{
    // заглушка: сетевого буфера нет
}

void IPureClient::OnMessage(void* /*data*/, u32 /*size*/)
{
    // заглушка: входящие сообщения не обрабатываются
}

BOOL IPureClient::net_IsSyncronised()
{
    // заглушка: соединения нет — значит, и синхронизации нет
    return FALSE;
}

void IPureClient::_Recieve(const void* /*data*/, u32 /*data_size*/, u32 /*param*/)
{
    // заглушка: приёма нет
}

void IPureClient::_SendTo_LL(const void* /*data*/, u32 /*size*/, u32 /*flags*/, u32 /*timeout*/)
{
    // заглушка: отправки нет
}

void IPureClient::SendTo_LL(void* /*data*/, u32 /*size*/, u32 /*dwFlags*/, u32 /*dwTimeout*/)
{
    // заглушка: отправки нет
}

//////////////////////////////////////////////////////////////////////////
// IPureServer
//////////////////////////////////////////////////////////////////////////
IClient* IPureServer::ID_to_client(ClientID /*ID*/, bool /*ScanAll*/)
{
    // заглушка: сервера в порту нет
    return nullptr;
}

void IPureServer::SendTo(ClientID /*ID*/, NET_Packet& /*P*/, u32 /*dwFlags*/, u32 /*dwTimeout*/)
{
    // заглушка: сервера в порту нет
}

//////////////////////////////////////////////////////////////////////////
// ip_address / IClient / IPureServer
//////////////////////////////////////////////////////////////////////////
void ip_address::set(LPCSTR src_string)
{
    u32 buff[4];
    int cnt = sscanf(src_string, "%d.%d.%d.%d", (int*)&buff[0], (int*)&buff[1], (int*)&buff[2], (int*)&buff[3]);
    if (cnt == 4)
    {
        m_data.a1 = u8(buff[0] & 0xff);
        m_data.a2 = u8(buff[1] & 0xff);
        m_data.a3 = u8(buff[2] & 0xff);
        m_data.a4 = u8(buff[3] & 0xff);
    }
    else
    {
        m_data.data = 0;
    }
}

xr_string ip_address::to_string() const
{
    string128 res;
    xr_sprintf(res, sizeof(res), "%d.%d.%d.%d", m_data.a1, m_data.a2, m_data.a3, m_data.a4);
    return res;
}

IClient::IClient(CTimer* timer) : stats(timer), server(NULL)
{
    dwTime_LastUpdate = 0;
    flags.bLocal = FALSE;
    flags.bConnected = FALSE;
    flags.bReconnect = FALSE;
    flags.bVerified = TRUE;
}

IClient::~IClient() {}

IPureServer::IPureServer(CTimer* timer, BOOL /*Dedicated*/) : device_timer(timer)
{
    SV_Client = NULL;
}

IPureServer::~IPureServer() {}

IPureServer::EConnect IPureServer::Connect(LPCSTR /*options*/, GameDescriptionData& /*game_descr*/)
{
    // XR_MONOLITH_PORT: выделенного сервера на Android нет.
    return ErrConnect;
}

void IPureServer::Disconnect()
{
    // XR_MONOLITH_PORT: выделенного сервера на Android нет.
}

bool IPureServer::GetClientAddress(ClientID /*ID*/, ip_address& /*Address*/, DWORD* /*pPort*/)
{
    return false;
}

//////////////////////////////////////////////////////////////////////////
// Остальные методы IPureServer / IClient — сервера в порту нет.
//////////////////////////////////////////////////////////////////////////
void IPureServer::UpdateBannedList() {}

void IPureServer::SendTo_Buf(ClientID /*ID*/, void* /*data*/, u32 /*size*/, u32 /*dwFlags*/, u32 /*dwTimeout*/) {}

void IPureServer::Flush_Clients_Buffers() {}

u32 IPureServer::OnMessage(NET_Packet& /*P*/, ClientID /*sender*/) { return 0; }

BOOL IPureServer::HasBandwidth(IClient* /*C*/) { return TRUE; }

bool IPureServer::DisconnectClient(IClient* /*C*/, LPCSTR /*Reason*/) { return false; }

bool IPureServer::DisconnectAddress(const ip_address& /*Address*/, LPCSTR /*reason*/) { return false; }

void IPureServer::BanClient(IClient* /*C*/, u32 /*BanTime*/) {}

void IPureServer::BanAddress(const ip_address& /*Address*/, u32 /*BanTime*/) {}

void IPureServer::UnBanAddress(const ip_address& /*Address*/) {}

void IPureServer::_Recieve(const void* /*data*/, u32 /*data_size*/, u32 /*param*/) {}

void IClient::_SendTo_LL(const void* /*data*/, u32 /*size*/, u32 /*flags*/, u32 /*timeout*/) {}

// XR_MONOLITH_PORT: частота обновления сервера (в монолите — NET_Server.cpp).
XRNETSERVER_API int psNET_ServerUpdate = 30; // FPS
XRNETSERVER_API int psNET_ServerPending = 3;
XRNETSERVER_API int psNET_ClientUpdate = 30; // FPS

void IPureClient::ClearStatistic() {}

void IPureClient::net_Syncronize() {}

// XR_MONOLITH_PORT: флаги сетевого соединения (в монолите — NET_Server.cpp).
XRNETSERVER_API Flags32 psNET_Flags = { 0 };

bool IPureClient::GetServerAddress(ip_address& /*pAddress*/, DWORD* /*pPort*/) { return false; }

void IPureServer::ClearStatistic() {}

void IPureServer::UpdateClientStatistic(IClient* /*C*/) {}

void IPureServer::Print_Banned_Addreses() {}

//////////////////////////////////////////////////////////////////////////
// IPureServer — виртуальные методы, на которые ссылается vtable класса.
//
// XR_MONOLITH_PORT: мультиплеер в порту отключён. Эти методы — часть
// vtable IPureServer (vtable порождается в NET_Stub.cpp, т.к. конструктор
// IPureServer определён здесь), поэтому они обязаны быть определены, даже
// если вызывать их некому. Все реализации — no-op.
//////////////////////////////////////////////////////////////////////////

// XR_MONOLITH_PORT: клиент не может подключиться — событие не обрабатывается.
void IPureServer::OnCL_Connected(IClient* /*C*/) {}

// XR_MONOLITH_PORT: клиент не может отключиться — событие не обрабатывается.
void IPureServer::OnCL_Disconnected(IClient* /*C*/) {}

// XR_MONOLITH_PORT: широковещательной рассылки нет (сервера в порту нет).
void IPureServer::SendBroadcast(ClientID /*exclude*/, NET_Packet& /*P*/, u32 /*dwFlags*/) {}

// XR_MONOLITH_PORT: низкоуровневой отправки нет (сервера в порту нет).
void IPureServer::SendTo_LL(ClientID /*ID*/, void* /*data*/, u32 /*size*/, u32 /*dwFlags*/, u32 /*dwTimeout*/) {}

//////////////////////////////////////////////////////////////////////////
// ip_filter
//
// XR_MONOLITH_PORT: ip_filter.cpp не собирается (sscanf_s — функция MSVC),
// а класс ip_filter входит в состав IPureServer (член m_ip_filter), поэтому
// его конструктор/деструктор должны быть определены. Фильтр IP-адресов в
// порту не используется: мультиплеер отключён, список подсетей не грузится.
//////////////////////////////////////////////////////////////////////////

ip_filter::ip_filter() {}

ip_filter::~ip_filter() {}

// XR_MONOLITH_PORT: список подсетей не загружается — фильтрация IP не работает.
u32 ip_filter::load() { return 0; }

// XR_MONOLITH_PORT: список подсетей пуст — ничего освобождать не нужно.
void ip_filter::unload() {}

// XR_MONOLITH_PORT: фильтр IP отключён — адрес не блокируется.
bool ip_filter::is_ip_present(u32 /*ip_address*/) { return false; }

//////////////////////////////////////////////////////////////////////////
// IPureClient — остальные методы (сервера в порту нет).
//////////////////////////////////////////////////////////////////////////
IPureClient::IPureClient(CTimer* tm) : net_Statistic(tm), net_ClientID(0) {}
IPureClient::~IPureClient() {}

HRESULT IPureClient::net_Handler(u32 /*dwMessageType*/, PVOID /*pMessage*/) { return S_OK; }

BOOL IPureClient::Connect(LPCSTR /*server_name*/) { return FALSE; }

void IPureClient::Disconnect() {}

void IPureClient::Send(NET_Packet& /*P*/, u32 /*dwFlags*/, u32 /*dwTimeout*/) {}

BOOL IPureClient::net_HasBandwidth() { return TRUE; }

void IPureClient::UpdateStatistic() {}
