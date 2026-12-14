#pragma once
#include "pch.h"

// The LXFreeBack SDI frame window.
class CMainFrame : public CFrameWnd
{
protected:
    CMainFrame();
    DECLARE_DYNCREATE(CMainFrame)

public:
    virtual ~CMainFrame();
    virtual BOOL PreCreateWindow(CREATESTRUCT& cs);

protected:
    CStatusBar m_wndStatusBar;
    CToolBar   m_wndToolBar;            // Unload / Remove / Run
    CImageList m_tbImages;              // toolbar icons with transparent background

    afx_msg int  OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void OnClose();
    afx_msg void OnGetMinMaxInfo(MINMAXINFO* lpMMI);
    DECLARE_MESSAGE_MAP()
};
