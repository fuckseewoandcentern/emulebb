// DLP host for eMuleBB, adapted from eMule Xtreme-Mod DLP (GPL-2.0).
#include "stdafx.h"
#include "DLP.h"
#include "Preferences.h"
#include "Log.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

CDLP *theDLP = NULL;

namespace
{
	bool FileExists(const CString &strPath)
	{
		const DWORD dwAttr = ::GetFileAttributes(strPath);
		return dwAttr != INVALID_FILE_ATTRIBUTES && (dwAttr & FILE_ATTRIBUTE_DIRECTORY) == 0;
	}

	void PromoteNewLibrary(const CString &strDirectory, LPCTSTR pszBaseName)
	{
		const CString strNew = strDirectory + pszBaseName + _T(".new");
		const CString strCurrent = strDirectory + pszBaseName;
		const CString strOld = strDirectory + pszBaseName + _T(".old");
		if (!FileExists(strNew))
			return;

		if (FileExists(strOld))
			::DeleteFile(strOld);
		if (FileExists(strCurrent))
			::MoveFile(strCurrent, strOld);
		::MoveFile(strNew, strCurrent);
	}
}

CDLP::CDLP()
	: m_hDll(NULL)
	, m_bDllAvailable(false)
	, m_dwVersion(0)
	, m_pfnGetVersion(NULL)
	, m_pfnModHard(NULL)
	, m_pfnModSoft(NULL)
	, m_pfnNameHard(NULL)
	, m_pfnNameSoft(NULL)
	, m_pfnNameHashMod(NULL)
	, m_pfnMessageSpam(NULL)
	, m_pfnUserhash(NULL)
	, m_pfnHelloTag(NULL)
	, m_pfnInfoTag(NULL)
{
}

CDLP::~CDLP()
{
	UnloadDll();
}

void CDLP::UnloadDll()
{
	if (m_hDll != NULL) {
		::FreeLibrary(m_hDll);
		m_hDll = NULL;
	}
	m_bDllAvailable = false;
	m_dwVersion = 0;
	m_strLoadedPath.Empty();
	m_pfnGetVersion = NULL;
	m_pfnModHard = NULL;
	m_pfnModSoft = NULL;
	m_pfnNameHard = NULL;
	m_pfnNameSoft = NULL;
	m_pfnNameHashMod = NULL;
	m_pfnMessageSpam = NULL;
	m_pfnUserhash = NULL;
	m_pfnHelloTag = NULL;
	m_pfnInfoTag = NULL;
}

bool CDLP::BindExports()
{
	m_pfnGetVersion = reinterpret_cast<GETDLPVERSION>(::GetProcAddress(m_hDll, "GetDLPVersion"));
	m_pfnModHard = reinterpret_cast<DLPCHECKMODSTRING>(::GetProcAddress(m_hDll, "DLPCheckModstring_Hard"));
	m_pfnModSoft = reinterpret_cast<DLPCHECKMODSTRING>(::GetProcAddress(m_hDll, "DLPCheckModstring_Soft"));
	m_pfnNameHard = reinterpret_cast<DLPCHECKUSERNAME>(::GetProcAddress(m_hDll, "DLPCheckUsername_Hard"));
	m_pfnNameSoft = reinterpret_cast<DLPCHECKUSERNAME>(::GetProcAddress(m_hDll, "DLPCheckUsername_Soft"));
	m_pfnNameHashMod = reinterpret_cast<DLPCHECKNAMEHASHMOD>(::GetProcAddress(m_hDll, "DLPCheckNameAndHashAndMod"));
	m_pfnMessageSpam = reinterpret_cast<DLPCHECKMESSAGE>(::GetProcAddress(m_hDll, "DLPCheckMessageSpam"));
	m_pfnUserhash = reinterpret_cast<DLPCHECKUSERHASH>(::GetProcAddress(m_hDll, "DLPCheckUserhash"));
	m_pfnHelloTag = reinterpret_cast<DLPCHECKTAG>(::GetProcAddress(m_hDll, "DLPCheckHelloTag"));
	m_pfnInfoTag = reinterpret_cast<DLPCHECKTAG>(::GetProcAddress(m_hDll, "DLPCheckInfoTag"));
	return m_pfnGetVersion && m_pfnModHard && m_pfnModSoft && m_pfnNameHard && m_pfnNameSoft
		&& m_pfnNameHashMod && m_pfnHelloTag && m_pfnInfoTag && m_pfnMessageSpam && m_pfnUserhash;
}

bool CDLP::TryLoadDll(const CString &strDirectory)
{
	static const LPCTSTR s_apszNames[] = {
		_T("antiLeech.dll"),
		_T("antiLeechx64.dll")
	};

	for (size_t i = 0; i < _countof(s_apszNames); ++i) {
		PromoteNewLibrary(strDirectory, s_apszNames[i]);
		const CString strPath = strDirectory + s_apszNames[i];
		if (!FileExists(strPath))
			continue;

		HINSTANCE hDll = ::LoadLibrary(strPath);
		if (hDll == NULL) {
			LogError(_T("Failed to load DLP library %s (error %u)"), (LPCTSTR)strPath, ::GetLastError());
			continue;
		}

		m_hDll = hDll;
		if (!BindExports()) {
			LogError(_T("DLP library %s is missing required exports"), (LPCTSTR)strPath);
			UnloadDll();
			continue;
		}

		m_dwVersion = m_pfnGetVersion();
		m_bDllAvailable = true;
		m_strLoadedPath = strPath;
		AddLogLine(false, _T("Dynamic Leecher Protection library v%u loaded from %s"), m_dwVersion, (LPCTSTR)strPath);
		return true;
	}
	return false;
}

void CDLP::Reload()
{
	UnloadDll();
	if (!thePrefs.IsDlpEnabled()) {
		AddLogLine(false, _T("Dynamic Leecher Protection is disabled"));
		return;
	}

	const CString strConfigDir = thePrefs.GetMuleDirectory(EMULE_CONFIGDIR);
	const CString strExeDir = thePrefs.GetMuleDirectory(EMULE_EXECUTABLEDIR);
	if (!TryLoadDll(strConfigDir) && strExeDir.CompareNoCase(strConfigDir) != 0)
		TryLoadDll(strExeDir);

	if (!m_bDllAvailable)
		AddLogLine(false, _T("No antiLeech DLP library found; using built-in DLP checks"));
}

CString CDLP::GetStatusText() const
{
	CString str;
	if (!thePrefs.IsDlpEnabled())
		return _T("DLP disabled");
	if (m_bDllAvailable)
		str.Format(_T("DLP library v%u"), m_dwVersion);
	else
		str = _T("Built-in DLP");
	return str;
}

bool CDLP::ContainsNoCase(LPCTSTR pszHaystack, LPCTSTR pszNeedle)
{
	if (pszHaystack == NULL || pszNeedle == NULL || pszNeedle[0] == _T('\0'))
		return false;
	CString strHay(pszHaystack);
	CString strNeedle(pszNeedle);
	strHay.MakeLower();
	strNeedle.MakeLower();
	return strHay.Find(strNeedle) >= 0;
}

bool CDLP::IsBitCometIdentity(LPCTSTR pszModVersion, LPCTSTR pszUsername, LPCTSTR pszClientSoftware)
{
	return ContainsNoCase(pszModVersion, _T("BitComet"))
		|| ContainsNoCase(pszModVersion, _T("FreeCD"))
		|| ContainsNoCase(pszModVersion, _T("bcplugin"))
		|| ContainsNoCase(pszUsername, _T("BitComet"))
		|| ContainsNoCase(pszClientSoftware, _T("BitComet"))
		|| ContainsNoCase(pszClientSoftware, _T("bcplugin"));
}

LPCTSTR CDLP::BuiltinHardMod(LPCTSTR pszModVersion, LPCTSTR pszClientVersion)
{
	if (pszModVersion == NULL)
		pszModVersion = _T("");
	if (pszClientVersion == NULL)
		pszClientVersion = _T("");

	if (ContainsNoCase(pszModVersion, _T("FreeCD")))
		return _T("BitComet");
	if (ContainsNoCase(pszModVersion, _T("BitComet"))
		|| ContainsNoCase(pszModVersion, _T("bcplugin")))
		return _T("BitComet");
	if (ContainsNoCase(pszModVersion, _T("Applejuice"))
		|| ContainsNoCase(pszModVersion, _T("Apple Juice")))
		return _T("Applejuice");
	if (ContainsNoCase(pszModVersion, _T("Xunlei"))
		|| ContainsNoCase(pszModVersion, _T("XunLei")))
		return _T("Xunlei");
	if (ContainsNoCase(pszModVersion, _T("QQDownload"))
		|| ContainsNoCase(pszModVersion, _T("Tencent")))
		return _T("QQDownload");
	if (ContainsNoCase(pszModVersion, _T("FlashGet"))
		|| ContainsNoCase(pszModVersion, _T("JetCar")))
		return _T("FlashGet");
	if (ContainsNoCase(pszModVersion, _T("easyMule2")))
		return _T("easyMule2");
	if (ContainsNoCase(pszModVersion, _T("PlayMule"))
		|| ContainsNoCase(pszModVersion, _T("VMULE"))
		|| ContainsNoCase(pszModVersion, _T("miniMule")))
		return _T("Leecher mod");
	if (ContainsNoCase(pszClientVersion, _T("BitComet")))
		return _T("BitComet");
	return NULL;
}

LPCTSTR CDLP::BuiltinSoftMod(LPCTSTR pszModVersion, LPCTSTR pszClientVersion)
{
	UNREFERENCED_PARAMETER(pszClientVersion);
	if (pszModVersion == NULL)
		return NULL;
	if (ContainsNoCase(pszModVersion, _T("VeryCD"))
		|| ContainsNoCase(pszModVersion, _T("easyMule")))
		return _T("Community leecher");
	return NULL;
}

LPCTSTR CDLP::BuiltinHardName(LPCTSTR pszUsername)
{
	if (pszUsername == NULL)
		return NULL;
	if (ContainsNoCase(pszUsername, _T("BitComet")))
		return _T("BitComet");
	if (ContainsNoCase(pszUsername, _T("[Xunlei]"))
		|| ContainsNoCase(pszUsername, _T("Xunlei")))
		return _T("Xunlei");
	if (ContainsNoCase(pszUsername, _T("QQDownload")))
		return _T("QQDownload");
	return NULL;
}

LPCTSTR CDLP::BuiltinSoftName(LPCTSTR pszUsername)
{
	if (pszUsername == NULL)
		return NULL;
	if (ContainsNoCase(pszUsername, _T("[VeryCD]"))
		|| ContainsNoCase(pszUsername, _T("easyMule")))
		return _T("Community leecher");
	return NULL;
}

LPCTSTR CDLP::CheckModstringHard(LPCTSTR pszModVersion, LPCTSTR pszClientVersion)
{
	if (m_bDllAvailable && m_pfnModHard)
		return m_pfnModHard(pszModVersion, pszClientVersion);
	return BuiltinHardMod(pszModVersion, pszClientVersion);
}

LPCTSTR CDLP::CheckModstringSoft(LPCTSTR pszModVersion, LPCTSTR pszClientVersion)
{
	if (m_bDllAvailable && m_pfnModSoft)
		return m_pfnModSoft(pszModVersion, pszClientVersion);
	return BuiltinSoftMod(pszModVersion, pszClientVersion);
}

LPCTSTR CDLP::CheckUsernameHard(LPCTSTR pszUsername)
{
	if (m_bDllAvailable && m_pfnNameHard)
		return m_pfnNameHard(pszUsername);
	return BuiltinHardName(pszUsername);
}

LPCTSTR CDLP::CheckUsernameSoft(LPCTSTR pszUsername)
{
	if (m_bDllAvailable && m_pfnNameSoft)
		return m_pfnNameSoft(pszUsername);
	return BuiltinSoftName(pszUsername);
}

LPCTSTR CDLP::CheckNameAndHashAndMod(LPCTSTR pszUsername, LPCTSTR pszUserHash, LPCTSTR pszModVersion)
{
	if (m_bDllAvailable && m_pfnNameHashMod) {
		CString strName(pszUsername != NULL ? pszUsername : _T(""));
		CString strHash(pszUserHash != NULL ? pszUserHash : _T(""));
		CString strMod(pszModVersion != NULL ? pszModVersion : _T(""));
		return m_pfnNameHashMod(strName, strHash, strMod);
	}
	UNREFERENCED_PARAMETER(pszUserHash);
	return BuiltinHardName(pszUsername);
}

LPCTSTR CDLP::CheckMessageSpam(LPCTSTR pszMessageText)
{
	if (m_bDllAvailable && m_pfnMessageSpam)
		return m_pfnMessageSpam(pszMessageText);
	return NULL;
}

LPCTSTR CDLP::CheckUserhash(const BYTE *pUserHash)
{
	if (m_bDllAvailable && m_pfnUserhash)
		return m_pfnUserhash(const_cast<PBYTE>(pUserHash));
	return NULL;
}

LPCTSTR CDLP::CheckHelloTag(UINT uTagNumber)
{
	if (m_bDllAvailable && m_pfnHelloTag)
		return m_pfnHelloTag(uTagNumber);
	return NULL;
}

LPCTSTR CDLP::CheckInfoTag(UINT uTagNumber)
{
	if (m_bDllAvailable && m_pfnInfoTag)
		return m_pfnInfoTag(uTagNumber);
	return NULL;
}
