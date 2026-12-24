#include "stdafx.h"
#include "emule.h"
#include "PPgXtreme.h"
#include "Preferences.h"
#include "OtherFunctions.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

IMPLEMENT_DYNAMIC(CPPgXtreme, CPropertyPage)

BEGIN_MESSAGE_MAP(CPPgXtreme, CPropertyPage)
	ON_BN_CLICKED(IDC_XT_MULTIQUEUE, OnSettingsChange)
	ON_BN_CLICKED(IDC_XT_OPENMORESLOTS, OnSettingsChange)
	ON_BN_CLICKED(IDC_XT_NAFC, OnSettingsChange)
	ON_BN_CLICKED(IDC_XT_13RATIO, OnSettingsChange)
	ON_BN_CLICKED(IDC_XT_SENDBUF1, OnSettingsChange)
	ON_BN_CLICKED(IDC_XT_SENDBUF2, OnSettingsChange)
	ON_BN_CLICKED(IDC_XT_SENDBUF3, OnSettingsChange)
	ON_BN_CLICKED(IDC_XT_SENDBUF4, OnSettingsChange)
	ON_EN_CHANGE(IDC_XT_MTU, OnSettingsChange)
	ON_BN_CLICKED(IDC_XT_DOUBLESEND, OnSettingsChange)
	ON_BN_CLICKED(IDC_XT_DROPBLOCK, OnSettingsChange)
	ON_BN_CLICKED(IDC_XT_RELEASESLOT, OnSettingsChange)
	ON_BN_CLICKED(IDC_XT_ADVUPPRIO, OnSettingsChange)
	ON_BN_CLICKED(IDC_XT_CC_MAELLA, OnSettingsChange)
	ON_BN_CLICKED(IDC_XT_CC_ZZ, OnSettingsChange)
	ON_BN_CLICKED(IDC_XT_AUTOIPFILTER, OnSettingsChange)
	ON_BN_CLICKED(IDC_XT_SHOWBLOCK, OnSettingsChange)
	ON_BN_CLICKED(IDC_XT_RETRYCONNECT, OnSettingsChange)
	ON_BN_CLICKED(IDC_XT_PRIO_HIGH, OnSettingsChange)
	ON_BN_CLICKED(IDC_XT_PRIO_ABOVE, OnSettingsChange)
	ON_BN_CLICKED(IDC_XT_PRIO_NORMAL, OnSettingsChange)
	ON_WM_HSCROLL()
END_MESSAGE_MAP()

CPPgXtreme::CPPgXtreme()
	: CPropertyPage(CPPgXtreme::IDD)
{
}

void CPPgXtreme::DoDataExchange(CDataExchange *pDX)
{
	CPropertyPage::DoDataExchange(pDX);
}

BOOL CPPgXtreme::OnInitDialog()
{
	CPropertyPage::OnInitDialog();
	InitWindowStyles(this);
	static_cast<CSliderCtrl *>(GetDlgItem(IDC_XT_DATARATE))->SetRange(1, 20, TRUE);
	LoadSettings();
	Localize();
	return TRUE;
}

void CPPgXtreme::LoadSettings()
{
	CheckDlgButton(IDC_XT_MULTIQUEUE, thePrefs.GetXtremeMultiQueue());
	CheckDlgButton(IDC_XT_OPENMORESLOTS, thePrefs.GetXtremeOpenMoreSlots());
	CheckDlgButton(IDC_XT_NAFC, thePrefs.GetXtremeNafcFullControl());
	CheckDlgButton(IDC_XT_13RATIO, thePrefs.GetXtreme13Ratio());
	CheckDlgButton(IDC_XT_DOUBLESEND, thePrefs.GetXtremeDoubleSendSize());
	CheckDlgButton(IDC_XT_DROPBLOCK, thePrefs.GetXtremeDropBlockingSockets());
	CheckDlgButton(IDC_XT_RELEASESLOT, thePrefs.GetXtremeReleaseSlot());
	CheckDlgButton(IDC_XT_ADVUPPRIO, thePrefs.GetXtremeAdvancedUploadPrio());
	CheckDlgButton(IDC_XT_CC_MAELLA, thePrefs.GetXtremeChunkChooser() == 1);
	CheckDlgButton(IDC_XT_CC_ZZ, thePrefs.GetXtremeChunkChooser() != 1);
	CheckDlgButton(IDC_XT_AUTOIPFILTER, thePrefs.GetXtremeAutoUpdateIpFilter());
	CheckDlgButton(IDC_XT_SHOWBLOCK, thePrefs.GetXtremeShowBlockingRatio());
	CheckDlgButton(IDC_XT_RETRYCONNECT, thePrefs.GetXtremeRetryConnectionAttempts());
	SetDlgItemInt(IDC_XT_MTU, thePrefs.GetXtremeMtu(), FALSE);
	switch (thePrefs.GetXtremeSendBufferSize()) {
	case 6000:
		CheckDlgButton(IDC_XT_SENDBUF1, TRUE);
		break;
	case 12000:
		CheckDlgButton(IDC_XT_SENDBUF3, TRUE);
		break;
	case 24000:
		CheckDlgButton(IDC_XT_SENDBUF4, TRUE);
		break;
	default:
		CheckDlgButton(IDC_XT_SENDBUF2, TRUE);
		break;
	}
	switch (thePrefs.GetXtremeProcessPriority()) {
	case HIGH_PRIORITY_CLASS:
		CheckDlgButton(IDC_XT_PRIO_HIGH, TRUE);
		break;
	case ABOVE_NORMAL_PRIORITY_CLASS:
		CheckDlgButton(IDC_XT_PRIO_ABOVE, TRUE);
		break;
	default:
		CheckDlgButton(IDC_XT_PRIO_NORMAL, TRUE);
		break;
	}
	static_cast<CSliderCtrl *>(GetDlgItem(IDC_XT_DATARATE))->SetPos(thePrefs.GetXtremeDatarateSamples());
}

void CPPgXtreme::Localize()
{
	if (m_hWnd == NULL)
		return;
}

BOOL CPPgXtreme::OnApply()
{
	thePrefs.SetXtremeMultiQueue(IsDlgButtonChecked(IDC_XT_MULTIQUEUE) != 0);
	thePrefs.SetXtremeOpenMoreSlots(IsDlgButtonChecked(IDC_XT_OPENMORESLOTS) != 0);
	thePrefs.SetXtremeNafcFullControl(IsDlgButtonChecked(IDC_XT_NAFC) != 0);
	thePrefs.SetXtreme13Ratio(IsDlgButtonChecked(IDC_XT_13RATIO) != 0);
	thePrefs.SetXtremeDoubleSendSize(IsDlgButtonChecked(IDC_XT_DOUBLESEND) != 0);
	thePrefs.SetXtremeDropBlockingSockets(IsDlgButtonChecked(IDC_XT_DROPBLOCK) != 0);
	thePrefs.SetXtremeReleaseSlot(IsDlgButtonChecked(IDC_XT_RELEASESLOT) != 0);
	thePrefs.SetXtremeAdvancedUploadPrio(IsDlgButtonChecked(IDC_XT_ADVUPPRIO) != 0);
	thePrefs.SetXtremeChunkChooser(IsDlgButtonChecked(IDC_XT_CC_MAELLA) ? 1 : 2);
	thePrefs.SetXtremeAutoUpdateIpFilter(IsDlgButtonChecked(IDC_XT_AUTOIPFILTER) != 0);
	thePrefs.SetXtremeShowBlockingRatio(IsDlgButtonChecked(IDC_XT_SHOWBLOCK) != 0);
	thePrefs.SetXtremeRetryConnectionAttempts(IsDlgButtonChecked(IDC_XT_RETRYCONNECT) != 0);
	thePrefs.SetXtremeMtu(GetDlgItemInt(IDC_XT_MTU, NULL, FALSE));
	if (IsDlgButtonChecked(IDC_XT_SENDBUF1))
		thePrefs.SetXtremeSendBufferSize(6000);
	else if (IsDlgButtonChecked(IDC_XT_SENDBUF3))
		thePrefs.SetXtremeSendBufferSize(12000);
	else if (IsDlgButtonChecked(IDC_XT_SENDBUF4))
		thePrefs.SetXtremeSendBufferSize(24000);
	else
		thePrefs.SetXtremeSendBufferSize(8192);
	if (IsDlgButtonChecked(IDC_XT_PRIO_HIGH))
		thePrefs.SetXtremeProcessPriority(HIGH_PRIORITY_CLASS);
	else if (IsDlgButtonChecked(IDC_XT_PRIO_ABOVE))
		thePrefs.SetXtremeProcessPriority(ABOVE_NORMAL_PRIORITY_CLASS);
	else
		thePrefs.SetXtremeProcessPriority(NORMAL_PRIORITY_CLASS);
	thePrefs.SetXtremeDatarateSamples(static_cast<UINT>(static_cast<CSliderCtrl *>(GetDlgItem(IDC_XT_DATARATE))->GetPos()));
	::SetPriorityClass(::GetCurrentProcess(), thePrefs.GetXtremeProcessPriority());
	SetModified(FALSE);
	return CPropertyPage::OnApply();
}

void CPPgXtreme::OnSettingsChange()
{
	SetModified();
}

void CPPgXtreme::OnHScroll(UINT nSBCode, UINT nPos, CScrollBar *pScrollBar)
{
	UNREFERENCED_PARAMETER(nSBCode);
	UNREFERENCED_PARAMETER(nPos);
	UNREFERENCED_PARAMETER(pScrollBar);
	SetModified();
}
