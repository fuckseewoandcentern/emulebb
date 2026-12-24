#pragma once

class CPPgXtreme2 : public CPropertyPage
{
	DECLARE_DYNAMIC(CPPgXtreme2)

public:
	CPPgXtreme2();

	enum { IDD = IDD_PPG_XTREME2 };

	void Localize();

protected:
	void LoadSettings();
	void UpdateAntiLeecherControls();
	virtual void DoDataExchange(CDataExchange *pDX);
	virtual BOOL OnInitDialog();
	virtual BOOL OnApply();

	DECLARE_MESSAGE_MAP()
	afx_msg void OnSettingsChange();
	afx_msg void OnBnClickedEnable();
	afx_msg void OnBnClickedReload();
};
