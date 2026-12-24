#pragma once

class CPPgXtreme : public CPropertyPage
{
	DECLARE_DYNAMIC(CPPgXtreme)

public:
	CPPgXtreme();

	enum { IDD = IDD_PPG_XTREME };

	void Localize();

protected:
	void LoadSettings();
	virtual void DoDataExchange(CDataExchange *pDX);
	virtual BOOL OnInitDialog();
	virtual BOOL OnApply();

	DECLARE_MESSAGE_MAP()
	afx_msg void OnSettingsChange();
	afx_msg void OnHScroll(UINT nSBCode, UINT nPos, CScrollBar *pScrollBar);
};
