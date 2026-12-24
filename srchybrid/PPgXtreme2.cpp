#include "stdafx.h"
#include "emule.h"
#include "PPgXtreme2.h"
#include "Preferences.h"
#include "OtherFunctions.h"
#include "DLP.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

IMPLEMENT_DYNAMIC(CPPgXtreme2, CPropertyPage)

BEGIN_MESSAGE_MAP(CPPgXtreme2, CPropertyPage)
	ON_BN_CLICKED(IDC_XT2_ENABLE, OnBnClickedEnable)
	ON_BN_CLICKED(IDC_XT2_BADHELLO, OnSettingsChange)
	ON_BN_CLICKED(IDC_XT2_SNAFU, OnSettingsChange)
	ON_BN_CLICKED(IDC_XT2_GHOST, OnSettingsChange)
	ON_BN_CLICKED(IDC_XT2_MOD, OnSettingsChange)
	ON_BN_CLICKED(IDC_XT2_NAME, OnSettingsChange)
	ON_BN_CLICKED(IDC_XT2_THIEF, OnSettingsChange)
	ON_BN_CLICKED(IDC_XT2_SPAM, OnSettingsChange)
	ON_BN_CLICKED(IDC_XT2_XS, OnSettingsChange)
	ON_BN_CLICKED(IDC_XT2_EMCRYPT, OnSettingsChange)
	ON_BN_CLICKED(IDC_XT2_USERHASH, OnSettingsChange)
	ON_BN_CLICKED(IDC_XT2_COMM_BAN, OnSettingsChange)
	ON_BN_CLICKED(IDC_XT2_COMM_REDUCE, OnSettingsChange)
	ON_BN_CLICKED(IDC_XT2_THIEF_BAN, OnSettingsChange)
	ON_BN_CLICKED(IDC_XT2_THIEF_REDUCE, OnSettingsChange)
	ON_BN_CLICKED(IDC_XT2_BITCOMET, OnSettingsChange)
	ON_BN_CLICKED(IDC_XT2_BOLD, OnSettingsChange)
	ON_BN_CLICKED(IDC_XT2_NARROW, OnSettingsChange)
	ON_BN_CLICKED(IDC_XT2_GRAPH, OnSettingsChange)
	ON_BN_CLICKED(IDC_XT2_FUNNYNICK, OnSettingsChange)
	ON_BN_CLICKED(IDC_XT2_RELOAD, OnBnClickedReload)
END_MESSAGE_MAP()

CPPgXtreme2::CPPgXtreme2()
	: CPropertyPage(CPPgXtreme2::IDD)
{
}

void CPPgXtreme2::DoDataExchange(CDataExchange *pDX)
{
	CPropertyPage::DoDataExchange(pDX);
}

BOOL CPPgXtreme2::OnInitDialog()
{
	CPropertyPage::OnInitDialog();
	InitWindowStyles(this);
	LoadSettings();
	Localize();
	return TRUE;
}

void CPPgXtreme2::LoadSettings()
{
	CheckDlgButton(IDC_XT2_ENABLE, thePrefs.IsDlpEnabled());
	CheckDlgButton(IDC_XT2_BADHELLO, thePrefs.GetAntiLeecherBadHello());
	CheckDlgButton(IDC_XT2_SNAFU, thePrefs.GetAntiLeecherSnafu());
	CheckDlgButton(IDC_XT2_GHOST, thePrefs.GetAntiGhost());
	CheckDlgButton(IDC_XT2_MOD, thePrefs.GetAntiLeecherMod());
	CheckDlgButton(IDC_XT2_NAME, thePrefs.GetAntiLeecherName());
	CheckDlgButton(IDC_XT2_THIEF, thePrefs.GetAntiLeecherThief());
	CheckDlgButton(IDC_XT2_SPAM, thePrefs.GetAntiLeecherSpammer());
	CheckDlgButton(IDC_XT2_XS, thePrefs.GetAntiLeecherXsExploiter());
	CheckDlgButton(IDC_XT2_EMCRYPT, thePrefs.GetAntiLeecherEmcrypt());
	CheckDlgButton(IDC_XT2_USERHASH, thePrefs.GetAntiLeecherUserhash());
	CheckDlgButton(IDC_XT2_COMM_BAN, !thePrefs.GetAntiLeecherCommunityReduce());
	CheckDlgButton(IDC_XT2_COMM_REDUCE, thePrefs.GetAntiLeecherCommunityReduce());
	CheckDlgButton(IDC_XT2_THIEF_BAN, !thePrefs.GetAntiLeecherThiefReduce());
	CheckDlgButton(IDC_XT2_THIEF_REDUCE, thePrefs.GetAntiLeecherThiefReduce());
	CheckDlgButton(IDC_XT2_BITCOMET, thePrefs.IsBitCometSupportEnabled());
	CheckDlgButton(IDC_XT2_BOLD, thePrefs.GetXtremeShowActiveDownloadsBold());
	CheckDlgButton(IDC_XT2_NARROW, thePrefs.GetXtremeNarrowFont());
	CheckDlgButton(IDC_XT2_GRAPH, thePrefs.GetXtremeAdditionalGraph());
	CheckDlgButton(IDC_XT2_FUNNYNICK, thePrefs.GetXtremeFunnyNick());
	UpdateAntiLeecherControls();
}

void CPPgXtreme2::UpdateAntiLeecherControls()
{
	if (m_hWnd == NULL)
		return;

	const BOOL bEnable = IsDlgButtonChecked(IDC_XT2_ENABLE);
	const UINT aIds[] = {
		IDC_XT2_BADHELLO, IDC_XT2_SNAFU, IDC_XT2_GHOST, IDC_XT2_MOD, IDC_XT2_NAME,
		IDC_XT2_THIEF, IDC_XT2_SPAM, IDC_XT2_XS, IDC_XT2_EMCRYPT, IDC_XT2_USERHASH,
		IDC_XT2_COMM_BAN, IDC_XT2_COMM_REDUCE, IDC_XT2_THIEF_BAN, IDC_XT2_THIEF_REDUCE
	};
	for (UINT i = 0; i < _countof(aIds); ++i)
		GetDlgItem(aIds[i])->EnableWindow(bEnable);

	CString strStatus = _T("Built-in DLP");
	if (theApp.dlp != NULL)
		strStatus = theApp.dlp->GetStatusText();
	SetDlgItemText(IDC_XT2_DLPSTATUS, strStatus);
}

void CPPgXtreme2::Localize()
{
	if (m_hWnd == NULL)
		return;
	UpdateAntiLeecherControls();
}

BOOL CPPgXtreme2::OnApply()
{
	thePrefs.SetDlpEnabled(IsDlgButtonChecked(IDC_XT2_ENABLE) != 0);
	thePrefs.SetAntiLeecherBadHello(IsDlgButtonChecked(IDC_XT2_BADHELLO) != 0);
	thePrefs.SetAntiLeecherSnafu(IsDlgButtonChecked(IDC_XT2_SNAFU) != 0);
	thePrefs.SetAntiGhost(IsDlgButtonChecked(IDC_XT2_GHOST) != 0);
	thePrefs.SetAntiLeecherMod(IsDlgButtonChecked(IDC_XT2_MOD) != 0);
	thePrefs.SetAntiLeecherName(IsDlgButtonChecked(IDC_XT2_NAME) != 0);
	thePrefs.SetAntiLeecherThief(IsDlgButtonChecked(IDC_XT2_THIEF) != 0);
	thePrefs.SetAntiLeecherSpammer(IsDlgButtonChecked(IDC_XT2_SPAM) != 0);
	thePrefs.SetAntiLeecherXsExploiter(IsDlgButtonChecked(IDC_XT2_XS) != 0);
	thePrefs.SetAntiLeecherEmcrypt(IsDlgButtonChecked(IDC_XT2_EMCRYPT) != 0);
	thePrefs.SetAntiLeecherUserhash(IsDlgButtonChecked(IDC_XT2_USERHASH) != 0);
	thePrefs.SetAntiLeecherCommunityReduce(IsDlgButtonChecked(IDC_XT2_COMM_REDUCE) != 0);
	thePrefs.SetAntiLeecherThiefReduce(IsDlgButtonChecked(IDC_XT2_THIEF_REDUCE) != 0);
	thePrefs.SetBitCometSupportEnabled(IsDlgButtonChecked(IDC_XT2_BITCOMET) != 0);
	thePrefs.SetXtremeShowActiveDownloadsBold(IsDlgButtonChecked(IDC_XT2_BOLD) != 0);
	thePrefs.SetXtremeNarrowFont(IsDlgButtonChecked(IDC_XT2_NARROW) != 0);
	thePrefs.SetXtremeAdditionalGraph(IsDlgButtonChecked(IDC_XT2_GRAPH) != 0);
	thePrefs.SetXtremeFunnyNick(IsDlgButtonChecked(IDC_XT2_FUNNYNICK) != 0);
	if (theApp.dlp != NULL)
		theApp.dlp->Reload();
	LoadSettings();
	SetModified(FALSE);
	return CPropertyPage::OnApply();
}

void CPPgXtreme2::OnSettingsChange()
{
	SetModified();
}

void CPPgXtreme2::OnBnClickedEnable()
{
	UpdateAntiLeecherControls();
	SetModified();
}

void CPPgXtreme2::OnBnClickedReload()
{
	if (theApp.dlp != NULL)
		theApp.dlp->Reload();
	UpdateAntiLeecherControls();
}
