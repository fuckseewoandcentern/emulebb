#include "stdafx.h"
#include "BitCometPluginIpc.h"
#include "emule.h"
#include "emuleDlg.h"
#include "SearchDlg.h"
#include "SearchResultsWnd.h"
#include "SearchList.h"
#include "SearchParams.h"
#include "ServerConnect.h"
#include "Preferences.h"
#include "Opcodes.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

namespace
{
	const wchar_t kMapName[] = L"DD5C2804_E054_4804_A0CE_09887910EC62";
	const wchar_t kMutexName[] = L"75DAD82D-A77F-49e5-ADD3-8F11C1940689";
	const wchar_t kEventA[] = L"9562875F_56EE_4564_A45F_3E34F9F5ECAD";
	const wchar_t kEventB[] = L"8A54EF8C-30F0-4aeb-B1A8-0D5E51727811";
	const wchar_t kSinkTitle[] = L"{C7BD0F78-136E-4b06-9D9D-30E5DC357C72}_PluginMsgSink";
	const wchar_t kWhereAreYou[] = L"WMU_WHERE_ARE_YOU-{F17F89AB-1825-464F-82C3-4161E40E2A48}";
	const DWORD kMapSize = 0xA00000;
	const UINT kGuiSearchMsg = WM_APP + 0x2BC;

	const BYTE kPluginDaemon[16] = {
		0xAE, 0x20, 0xA8, 0xDF, 0xE0, 0x3B, 0x20, 0x42,
		0xA0, 0x88, 0xB2, 0x2A, 0x65, 0x14, 0xF2, 0x68
	};
	const BYTE kBitCometDaemon[16] = {
		0x29, 0x62, 0xF7, 0x13, 0x20, 0xC8, 0x84, 0x4A,
		0xAF, 0xEB, 0x1C, 0xF0, 0xF5, 0x76, 0x3E, 0x38
	};
	const BYTE kUpnpDaemon[16] = {
		0xF3, 0x58, 0x89, 0x6B, 0x7C, 0x27, 0xC5, 0x4F,
		0x8A, 0x4C, 0x56, 0x2B, 0xAC, 0xFC, 0xFE, 0x83
	};

	HANDLE g_hMap = NULL;
	HANDLE g_hMutex = NULL;
	HANDLE g_hEventA = NULL;
	HANDLE g_hEventB = NULL;
	BYTE *g_pView = NULL;
	HANDLE g_hWorker = NULL;
	HANDLE g_hSinkThread = NULL;
	volatile LONG g_bStop = 0;
	HWND g_hwndSink = NULL;
	HWND g_hwndMain = NULL;
	UINT g_uWhereAreYou = 0;
	CRITICAL_SECTION g_csSearch;
	bool g_bSearchLockReady = false;
	CString g_strPendingSearch;
	uint64 g_uPendingSize = 0;
	bool g_bSearchPending = false;
	uint32 g_uActiveSearchId = 0;
	BYTE g_lastReplyNonce[16];
	bool g_bHaveReplyNonce = false;
	BYTE g_lastCallToken[16];
	bool g_bHaveCallToken = false;
	int g_nHandshake = 0;

	void LogLine(const wchar_t *psz)
	{
		wchar_t szPath[MAX_PATH];
		if (::GetTempPathW(MAX_PATH, szPath) == 0)
			return;
		wcscat_s(szPath, L"emulebb-bc-ipc.log");
		HANDLE h = ::CreateFileW(szPath, FILE_APPEND_DATA, FILE_SHARE_READ, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
		if (h == INVALID_HANDLE_VALUE)
			return;
		SYSTEMTIME st;
		::GetLocalTime(&st);
		wchar_t szLine[512];
		_snwprintf_s(szLine, _TRUNCATE, L"%02u:%02u:%02u %s\r\n", st.wHour, st.wMinute, st.wSecond, psz);
		DWORD nWritten = 0;
		::WriteFile(h, szLine, (DWORD)(wcslen(szLine) * sizeof(wchar_t)), &nWritten, NULL);
		::CloseHandle(h);
	}

	DWORD ReadU32(const BYTE *p, DWORD off)
	{
		DWORD v = 0;
		memcpy(&v, p + off, 4);
		return v;
	}

	void WriteU32(BYTE *p, DWORD off, DWORD v)
	{
		memcpy(p + off, &v, 4);
	}

	void FillNonce(BYTE *pNonce)
	{
		for (int i = 0; i < 16; ++i)
			pNonce[i] = (BYTE)(rand() & 0xFF);
		GUID guid;
		if (SUCCEEDED(::CoCreateGuid(&guid)))
			memcpy(pNonce, &guid, 16);
	}

	bool LockMap()
	{
		if (g_hMutex == NULL)
			return false;
		return ::WaitForSingleObject(g_hMutex, 2000) == WAIT_OBJECT_0;
	}

	void UnlockMap()
	{
		if (g_hMutex != NULL)
			::ReleaseMutex(g_hMutex);
	}

	void SignalPeer()
	{
		// Wake BitComet on the event it waits on. The worker waits on the other event
		// so it does not consume the wake meant for BitComet.
		if (g_hEventA != NULL)
			::SetEvent(g_hEventA);
		if (g_hEventB != NULL)
			::SetEvent(g_hEventB);
	}

	void QueueSearch(const CString &strName, uint64 uSize)
	{
		::EnterCriticalSection(&g_csSearch);
		g_strPendingSearch = strName;
		g_uPendingSize = uSize;
		g_bSearchPending = true;
		::LeaveCriticalSection(&g_csSearch);
		if (g_hwndMain != NULL)
			::PostMessage(g_hwndMain, kGuiSearchMsg, 0, 0);
	}

	void CollectSearchStatus(DWORD &rdwState, DWORD &rdwItems, DWORD &rdwProgressMax, DWORD &rdwProgress)
	{
		rdwState = 2;
		rdwItems = 0;
		rdwProgressMax = 100;
		rdwProgress = 0;
		if (theApp.serverconnect == NULL || !theApp.serverconnect->IsConnected()) {
			if (theApp.serverconnect != NULL && theApp.serverconnect->IsConnecting())
				rdwState = 1;
			else
				rdwState = 0;
		}
		if (theApp.searchlist == NULL || theApp.emuledlg == NULL || theApp.emuledlg->searchwnd == NULL
			|| theApp.emuledlg->searchwnd->m_pwndResults == NULL)
			return;

		const uint32 uSearchId = g_uActiveSearchId != 0 ? g_uActiveSearchId : theApp.searchlist->GetCurrentED2KSearchID();
		rdwItems = theApp.searchlist->GetResultCount(uSearchId);
		const bool bRunning = theApp.emuledlg->searchwnd->m_pwndResults->IsSearchRunning(uSearchId)
			|| theApp.emuledlg->searchwnd->m_pwndResults->IsSearchQueued(uSearchId);
		if (bRunning) {
			rdwState = 3;
			rdwProgress = rdwItems > 0 ? 50 : 10;
		} else if (g_uActiveSearchId != 0 || rdwItems > 0) {
			rdwState = 2;
			rdwProgress = 100;
		}
	}

	bool ParseSearchRequest(const BYTE *pPacket, DWORD uSize, CString &rstrName, uint64 &ruSize)
	{
		if (uSize < 0x80)
			return false;
		const DWORD uNameBytes = ReadU32(pPacket, 0x70);
		if (uNameBytes == 0 || uNameBytes > 512 || 0x7C + uNameBytes > uSize)
			return false;
		const int nChars = (int)(uNameBytes / sizeof(wchar_t));
		rstrName.SetString(reinterpret_cast<const wchar_t *>(pPacket + 0x7C), nChars);
		ruSize = 0;
		DWORD uSizeOff = 0x7C + uNameBytes;
		if ((uSizeOff & 1) != 0)
			++uSizeOff;
		if (uSizeOff + 8 <= uSize)
			memcpy(&ruSize, pPacket + uSizeOff, 8);
		// Observed packets place the uint64 after a UTF-16 NUL.
		if (ruSize == 0 && uSizeOff + 2 + 8 <= uSize)
			memcpy(&ruSize, pPacket + uSizeOff + 2, 8);
		return !rstrName.IsEmpty();
	}

	void WritePollReply(const BYTE *pRequest, DWORD uSize)
	{
		if (uSize < 0x60)
			return;
		BYTE reply[125];
		memset(reply, 0, sizeof(reply));
		WriteU32(reply, 0, 125);
		FillNonce(reply + 4);
		WriteU32(reply, 0x14, 0x66);
		// Reply is addressed back to the caller and keeps the request token.
		memcpy(reply + 0x18, pRequest + 0x28, 16);
		memcpy(reply + 0x28, pRequest + 0x18, 16);
		WriteU32(reply, 0x38, 0x3B);
		WriteU32(reply, 0x3C, 0x3B);
		memcpy(reply + 0x40, pRequest + 0x40, 16);
		WriteU32(reply, 0x50, 4);
		WriteU32(reply, 0x54, 0x1C);
		WriteU32(reply, 0x58, 0x1C);
		WriteU32(reply, 0x5C, ReadU32(pRequest, 0x5C));
		memcpy(g_pView, reply, sizeof(reply));
		memcpy(g_lastReplyNonce, reply + 4, 16);
		g_bHaveReplyNonce = true;
	}

	void SendPluginCall(DWORD uProc, const BYTE *pPayload, DWORD uPayload)
	{
		const DWORD uSize = 0x64 + uPayload;
		if (uSize > 512)
			return;
		BYTE packet[512];
		memset(packet, 0, uSize);
		WriteU32(packet, 0, uSize);
		FillNonce(packet + 4);
		WriteU32(packet, 0x14, uSize - 0x17);
		memcpy(packet + 0x18, kPluginDaemon, 16);
		memcpy(packet + 0x28, kBitCometDaemon, 16);
		WriteU32(packet, 0x38, uSize - 0x42);
		WriteU32(packet, 0x3C, uSize - 0x42);
		FillNonce(packet + 0x40);
		WriteU32(packet, 0x50, 3);
		WriteU32(packet, 0x54, uSize - 0x61);
		WriteU32(packet, 0x58, uSize - 0x61);
		WriteU32(packet, 0x5C, uProc);
		WriteU32(packet, 0x60, 987);
		if (pPayload != NULL && uPayload != 0)
			memcpy(packet + 0x64, pPayload, uPayload);
		memcpy(g_pView, packet, uSize);
		wchar_t szBack[64];
		_snwprintf_s(szBack, _TRUNCATE, L"call written size=%lu", ReadU32(g_pView, 0));
		LogLine(szBack);
		memcpy(g_lastCallToken, packet + 0x40, 16);
		g_bHaveCallToken = true;
		memcpy(g_lastReplyNonce, packet + 4, 16);
		g_bHaveReplyNonce = true;
		wchar_t szLog[80];
		_snwprintf_s(szLog, _TRUNCATE, L"call proc=%lu size=%lu", uProc, uSize);
		LogLine(szLog);
		wchar_t szHex[400];
		DWORD uPos = 0;
		const DWORD uDump = uSize < 180 ? uSize : 180;
		for (DWORD i = 0; i < uDump && uPos + 3 < _countof(szHex); ++i)
			uPos += _snwprintf_s(szHex + uPos, _countof(szHex) - uPos, _TRUNCATE, L"%02X", packet[i]);
		LogLine(szHex);
	}

	void SendConnectionSettings()
	{
		BYTE payload[61];
		memset(payload, 0, sizeof(payload));
		WriteU32(payload, 4, 4);
		WriteU32(payload, 8, 0x34);
		WriteU32(payload, 12, 4);
		WriteU32(payload, 16, 0x38);
		WriteU32(payload, 20, 4);
		WriteU32(payload, 24, 0x3C);
		WriteU32(payload, 28, 2);
		WriteU32(payload, 32, 0x3E);
		WriteU32(payload, 36, 2);
		const WORD uPort = thePrefs.GetPort() != 0 ? thePrefs.GetPort() : 19596;
		memcpy(payload + 48, &uPort, 2);
		memcpy(payload + 50, &uPort, 2);
		WriteU32(payload, 56, 0x65);
		SendPluginCall(5, payload, sizeof(payload));
	}

	void SendShowDialog()
	{
		BYTE payload[26];
		memset(payload, 0, sizeof(payload));
		WriteU32(payload, 0, 1);
		WriteU32(payload, 4, 0x1C);
		WriteU32(payload, 8, 1);
		payload[12] = 1;
		SendPluginCall(4, payload, sizeof(payload));
	}

	void WriteSearchStatusReply(BYTE *pPacket, DWORD uSize)
	{
		DWORD dwState = 2, dwItems = 0, dwMax = 100, dwProgress = 0;
		CollectSearchStatus(dwState, dwItems, dwMax, dwProgress);
		if (uSize >= 0x8C) {
			WriteU32(pPacket, 0x74, dwState);
			WriteU32(pPacket, 0x78, dwMax);
			WriteU32(pPacket, 0x80, dwItems);
			WriteU32(pPacket, 0x84, dwProgress);
		}
		memcpy(g_lastReplyNonce, pPacket + 4, 16);
		g_bHaveReplyNonce = true;
	}

	void HandlePacket(BYTE *pPacket, DWORD uSize)
	{
		const DWORD uKind = ReadU32(pPacket, 0x50);
		const DWORD uProc = ReadU32(pPacket, 0x5C);
		wchar_t szLog[160];
		_snwprintf_s(szLog, _TRUNCATE, L"req size=%lu kind=%lu proc=%lu", uSize, uKind, uProc);
		LogLine(szLog);
		wchar_t szHex[360];
		const DWORD uDump = uSize < 160 ? uSize : 160;
		DWORD uPos = 0;
		for (DWORD i = 0; i < uDump && uPos + 3 < _countof(szHex); ++i)
			uPos += _snwprintf_s(szHex + uPos, _countof(szHex) - uPos, _TRUNCATE, L"%02X", pPacket[i]);
		LogLine(szHex);
		if (uSize > 160) {
			wchar_t szPath[MAX_PATH];
			if (::GetTempPathW(MAX_PATH, szPath) != 0) {
				wcscat_s(szPath, L"emulebb-bc-ipc.bin");
				HANDLE h = ::CreateFileW(szPath, FILE_APPEND_DATA, FILE_SHARE_READ, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
				if (h != INVALID_HANDLE_VALUE) {
					DWORD nWritten = 0;
					::WriteFile(h, &uSize, sizeof(uSize), &nWritten, NULL);
					::WriteFile(h, pPacket, uSize, &nWritten, NULL);
					::CloseHandle(h);
				}
			}
		}

		if (uProc == 6) {
			CString strName;
			uint64 uFileSize = 0;
			if (ParseSearchRequest(pPacket, uSize, strName, uFileSize)) {
				QueueSearch(strName, uFileSize);
				_snwprintf_s(szLog, _TRUNCATE, L"search %s size=%llu", (LPCTSTR)strName, uFileSize);
				LogLine(szLog);
			}
			WritePollReply(pPacket, uSize);
			return;
		}

		if (uProc == 7) {
			if (uSize >= 141)
				WriteSearchStatusReply(pPacket, uSize);
			else
				WritePollReply(pPacket, uSize);
			return;
		}

		if (uProc == 8) {
			if (theApp.emuledlg != NULL && theApp.emuledlg->searchwnd != NULL
				&& theApp.emuledlg->searchwnd->m_pwndResults != NULL && g_hwndMain != NULL) {
				::PostMessage(g_hwndMain, kGuiSearchMsg, 1, 0);
			}
			WritePollReply(pPacket, uSize);
			return;
		}

		if (uProc == 3) {
			if (theApp.serverconnect != NULL && !theApp.serverconnect->IsConnected())
				theApp.serverconnect->ConnectToAnyServer();
			WritePollReply(pPacket, uSize);
			return;
		}

		if (uProc == 4 && g_hwndMain != NULL) {
			::ShowWindow(g_hwndMain, SW_SHOW);
			::SetForegroundWindow(g_hwndMain);
		}

		// Procedures 0, 1, 2 and 5 still need a live reply so BitComet keeps the session.
		WritePollReply(pPacket, uSize);
	}

	void PollOnce()
	{
		if (g_pView == NULL || !LockMap())
			return;
		const DWORD uSize = ReadU32(g_pView, 0);
		if (uSize >= 0x60 && uSize <= 8192) {
			BYTE packet[8192];
			memcpy(packet, g_pView, uSize);
			const bool bOwnReply = g_bHaveReplyNonce && memcmp(packet + 4, g_lastReplyNonce, 16) == 0;
			const bool bBitCometFirst = memcmp(packet + 0x18, kBitCometDaemon, 16) == 0;
			const BYTE *pPeer = packet + 0x28;
			const bool bUpnp = memcmp(pPeer, kUpnpDaemon, 16) == 0;
			const DWORD uKind = ReadU32(packet, 0x50);
			const DWORD uProc = ReadU32(packet, 0x5C);
			const bool bAckOfOurCall = g_bHaveCallToken && uKind == 4 && memcmp(packet + 0x40, g_lastCallToken, 16) == 0;
			if (!bOwnReply && bBitCometFirst && !bUpnp && bAckOfOurCall) {
				g_bHaveCallToken = false;
				if (uProc == 5 && g_nHandshake < 2) {
					g_nHandshake = 2;
					SendShowDialog();
					UnlockMap();
					SignalPeer();
					return;
				} else if (uProc == 4) {
					g_nHandshake = 3;
				}
				UnlockMap();
				return;
			}
			const bool bWaitingForAck = g_bHaveCallToken && !bAckOfOurCall;
			const bool bRequest = !bOwnReply && bBitCometFirst && !bUpnp && !bAckOfOurCall && !bWaitingForAck
				&& (uKind == 3 || uKind == 4);
			if (bRequest) {
				HandlePacket(packet, uSize);
				UnlockMap();
				SignalPeer();
				if (uProc == 0 && g_nHandshake == 0) {
					g_nHandshake = 1;
					::Sleep(20);
					if (LockMap()) {
						SendConnectionSettings();
						UnlockMap();
						SignalPeer();
					}
				}
				return;
			}
		}
		UnlockMap();
	}

	DWORD WINAPI WorkerProc(LPVOID)
	{
		::CoInitializeEx(NULL, COINIT_MULTITHREADED);
		while (::InterlockedCompareExchange(&g_bStop, 0, 0) == 0) {
			HANDLE waits[2] = { g_hEventA, g_hEventB };
			::WaitForMultipleObjects(2, waits, FALSE, 5);
			PollOnce();
		}
		::CoUninitialize();
		return 0;
	}

	LRESULT CALLBACK SinkProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
	{
		if (g_uWhereAreYou != 0 && msg == g_uWhereAreYou)
			return (LRESULT)hwnd;
		if (msg == WM_USER + 0x121)
			return 0;
		return ::DefWindowProc(hwnd, msg, wParam, lParam);
	}

	DWORD WINAPI SinkThreadProc(LPVOID)
	{
		WNDCLASSW wc;
		memset(&wc, 0, sizeof(wc));
		wc.lpfnWndProc = SinkProc;
		wc.hInstance = ::GetModuleHandle(NULL);
		wc.lpszClassName = L"Static";
		::RegisterClassW(&wc);
		g_uWhereAreYou = ::RegisterWindowMessageW(kWhereAreYou);
		g_hwndSink = ::CreateWindowExW(0, L"Static", kSinkTitle, WS_POPUP, 0, 0, 0, 0, NULL, NULL, wc.hInstance, NULL);
		LogLine(g_hwndSink ? L"sink created" : L"sink create failed");
		MSG msg;
		while (::GetMessage(&msg, NULL, 0, 0) > 0) {
			::TranslateMessage(&msg);
			::DispatchMessage(&msg);
		}
		return 0;
	}
}

void BitCometPluginIpc::Start()
{
	if (g_hWorker != NULL)
		return;
	if (!g_bSearchLockReady) {
		::InitializeCriticalSection(&g_csSearch);
		g_bSearchLockReady = true;
	}
	::InterlockedExchange(&g_bStop, 0);
	g_hMap = ::CreateFileMappingW(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE, 0, kMapSize, kMapName);
	g_hMutex = ::CreateMutexW(NULL, FALSE, kMutexName);
	g_hEventA = ::CreateEventW(NULL, FALSE, FALSE, kEventA);
	g_hEventB = ::CreateEventW(NULL, FALSE, FALSE, kEventB);
	if (g_hMap != NULL)
		g_pView = (BYTE *)::MapViewOfFile(g_hMap, FILE_MAP_ALL_ACCESS, 0, 0, kMapSize);
	LogLine(g_pView ? L"ipc mapping ready" : L"ipc mapping failed");
	g_hSinkThread = ::CreateThread(NULL, 0, SinkThreadProc, NULL, 0, NULL);
	g_hWorker = ::CreateThread(NULL, 0, WorkerProc, NULL, 0, NULL);
}

void BitCometPluginIpc::Stop()
{
	::InterlockedExchange(&g_bStop, 1);
	if (g_hEventA != NULL)
		::SetEvent(g_hEventA);
	if (g_hWorker != NULL) {
		::WaitForSingleObject(g_hWorker, 2000);
		::CloseHandle(g_hWorker);
		g_hWorker = NULL;
	}
	if (g_hwndSink != NULL) {
		::PostMessage(g_hwndSink, WM_CLOSE, 0, 0);
		::DestroyWindow(g_hwndSink);
		g_hwndSink = NULL;
	}
	if (g_hSinkThread != NULL) {
		::PostThreadMessage(::GetThreadId(g_hSinkThread), WM_QUIT, 0, 0);
		::WaitForSingleObject(g_hSinkThread, 1000);
		::CloseHandle(g_hSinkThread);
		g_hSinkThread = NULL;
	}
	if (g_pView != NULL) {
		::UnmapViewOfFile(g_pView);
		g_pView = NULL;
	}
	if (g_hMap != NULL) {
		::CloseHandle(g_hMap);
		g_hMap = NULL;
	}
	if (g_hMutex != NULL) {
		::CloseHandle(g_hMutex);
		g_hMutex = NULL;
	}
	if (g_hEventA != NULL) {
		::CloseHandle(g_hEventA);
		g_hEventA = NULL;
	}
	if (g_hEventB != NULL) {
		::CloseHandle(g_hEventB);
		g_hEventB = NULL;
	}
}

void BitCometPluginIpc::AttachGui(HWND hwndMain)
{
	g_hwndMain = hwndMain;
	if (g_bSearchPending)
		::PostMessage(hwndMain, kGuiSearchMsg, 0, 0);
}

void BitCometPluginIpc::HandleGuiSearch()
{
	CString strName;
	uint64 uSize = 0;
	::EnterCriticalSection(&g_csSearch);
	if (!g_bSearchPending) {
		::LeaveCriticalSection(&g_csSearch);
		return;
	}
	strName = g_strPendingSearch;
	uSize = g_uPendingSize;
	g_bSearchPending = false;
	::LeaveCriticalSection(&g_csSearch);

	if (theApp.emuledlg == NULL || theApp.emuledlg->searchwnd == NULL
		|| theApp.emuledlg->searchwnd->m_pwndResults == NULL)
		return;

	SSearchParams *pParams = new SSearchParams;
	pParams->strExpression = strName;
	pParams->strSearchTitle = strName;
	pParams->eType = SearchTypeEd2kGlobal;
	if (uSize > 10) {
		pParams->ullMinSize = uSize - 10;
		pParams->ullMaxSize = uSize + 10;
	} else if (uSize > 0) {
		pParams->ullMinSize = uSize;
		pParams->ullMaxSize = uSize + 10;
	}
	CString strError;
	if (theApp.emuledlg->searchwnd->m_pwndResults->StartSearchFromApi(pParams, strError))
		g_uActiveSearchId = pParams->dwSearchID;
	else
		LogLine(L"search start failed");
}

void BitCometPluginIpc::HandleGuiStopSearch()
{
	if (theApp.emuledlg == NULL || theApp.emuledlg->searchwnd == NULL
		|| theApp.emuledlg->searchwnd->m_pwndResults == NULL)
		return;
	theApp.emuledlg->searchwnd->m_pwndResults->DeleteAllSearches();
	g_uActiveSearchId = 0;
}
