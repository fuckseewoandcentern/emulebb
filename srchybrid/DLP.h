// DLP host for eMuleBB, adapted from eMule Xtreme-Mod DLP (GPL-2.0).
// Loads an optional antiLeech.dll / antiLeechx64.dll and provides a built-in
// fallback checker so DLP still works when no external library is present.
#pragma once

class CDLP
{
public:
	CDLP();
	~CDLP();

	void Reload();
	bool IsDllAvailable() const { return m_bDllAvailable; }
	bool IsBuiltinAvailable() const { return true; }
	DWORD GetVersion() const { return m_dwVersion; }
	CString GetStatusText() const;

	LPCTSTR CheckModstringHard(LPCTSTR pszModVersion, LPCTSTR pszClientVersion);
	LPCTSTR CheckModstringSoft(LPCTSTR pszModVersion, LPCTSTR pszClientVersion);
	LPCTSTR CheckUsernameHard(LPCTSTR pszUsername);
	LPCTSTR CheckUsernameSoft(LPCTSTR pszUsername);
	LPCTSTR CheckNameAndHashAndMod(LPCTSTR pszUsername, LPCTSTR pszUserHash, LPCTSTR pszModVersion);
	LPCTSTR CheckMessageSpam(LPCTSTR pszMessageText);
	LPCTSTR CheckUserhash(const BYTE *pUserHash);
	LPCTSTR CheckHelloTag(UINT uTagNumber);
	LPCTSTR CheckInfoTag(UINT uTagNumber);

	static bool IsBitCometIdentity(LPCTSTR pszModVersion, LPCTSTR pszUsername, LPCTSTR pszClientSoftware);

private:
	typedef DWORD (__cdecl *GETDLPVERSION)();
	typedef LPCTSTR (__cdecl *DLPCHECKMODSTRING)(LPCTSTR, LPCTSTR);
	typedef LPCTSTR (__cdecl *DLPCHECKUSERNAME)(LPCTSTR);
	typedef LPCTSTR (__cdecl *DLPCHECKNAMEHASHMOD)(CString, CString &, CString &);
	typedef LPCTSTR (__cdecl *DLPCHECKMESSAGE)(LPCTSTR);
	typedef LPCTSTR (__cdecl *DLPCHECKUSERHASH)(const PBYTE);
	typedef LPCTSTR (__cdecl *DLPCHECKTAG)(UINT);

	void UnloadDll();
	bool TryLoadDll(const CString &strDirectory);
	bool BindExports();
	static bool ContainsNoCase(LPCTSTR pszHaystack, LPCTSTR pszNeedle);
	static LPCTSTR BuiltinHardMod(LPCTSTR pszModVersion, LPCTSTR pszClientVersion);
	static LPCTSTR BuiltinSoftMod(LPCTSTR pszModVersion, LPCTSTR pszClientVersion);
	static LPCTSTR BuiltinHardName(LPCTSTR pszUsername);
	static LPCTSTR BuiltinSoftName(LPCTSTR pszUsername);

	HINSTANCE m_hDll;
	bool m_bDllAvailable;
	DWORD m_dwVersion;
	CString m_strLoadedPath;
	GETDLPVERSION m_pfnGetVersion;
	DLPCHECKMODSTRING m_pfnModHard;
	DLPCHECKMODSTRING m_pfnModSoft;
	DLPCHECKUSERNAME m_pfnNameHard;
	DLPCHECKUSERNAME m_pfnNameSoft;
	DLPCHECKNAMEHASHMOD m_pfnNameHashMod;
	DLPCHECKMESSAGE m_pfnMessageSpam;
	DLPCHECKUSERHASH m_pfnUserhash;
	DLPCHECKTAG m_pfnHelloTag;
	DLPCHECKTAG m_pfnInfoTag;
};

extern CDLP *theDLP;
