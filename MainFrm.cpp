#include "pch.h"
#include "resource.h"
#include "MainFrm.h"
#include "LXFreeBackView.h"

IMPLEMENT_DYNCREATE(CMainFrame, CFrameWnd)

BEGIN_MESSAGE_MAP(CMainFrame, CFrameWnd)
    ON_WM_CREATE()
    ON_WM_CLOSE()
    ON_WM_GETMINMAXINFO()
END_MESSAGE_MAP()

static UINT indicators[] =
{
    ID_SEPARATOR,           // status line indicator
};

CMainFrame::CMainFrame() {}
CMainFrame::~CMainFrame() {}

BOOL CMainFrame::PreCreateWindow(CREATESTRUCT& cs)
{
    if (!CFrameWnd::PreCreateWindow(cs))
        return FALSE;

    // Title is just "LXFreeBack" (no document name)
    cs.style &= ~FWS_ADDTOTITLE;

    // A sensible initial size, centred on the primary work area
    CRect work;
    ::SystemParametersInfo(SPI_GETWORKAREA, 0, &work, 0);
    HDC hdc = ::GetDC(nullptr);
    int dpi = ::GetDeviceCaps(hdc, LOGPIXELSX);
    ::ReleaseDC(nullptr, hdc);
    cs.cx = min(work.Width(),  ::MulDiv(820, dpi, 96));
    cs.cy = min(work.Height(), ::MulDiv(520, dpi, 96));
    cs.x  = work.left + (work.Width()  - cs.cx) / 2;
    cs.y  = work.top  + (work.Height() - cs.cy) / 2;
    return TRUE;
}

int CMainFrame::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    if (CFrameWnd::OnCreate(lpCreateStruct) == -1)
        return -1;

    // Toolbar with text labels next to the icons
    if (!m_wndToolBar.CreateEx(this, TBSTYLE_FLAT | TBSTYLE_LIST,
                               WS_CHILD | WS_VISIBLE | CBRS_TOP | CBRS_TOOLTIPS | CBRS_FLYBY) ||
        !m_wndToolBar.LoadToolBar(IDR_MAINFRAME))
    {
        TRACE0("Failed to create toolbar\n");
        return -1;
    }
    // Icons through an image list whose mask makes the bitmap's grey
    // background (RGB 192,192,192) transparent: themed toolbars don't paint
    // that grey, so without the mask it shows as a box behind each icon.
    CBitmap bmpIcons;
    if (bmpIcons.LoadBitmap(IDR_MAINFRAME) &&
        m_tbImages.Create(16, 15, ILC_COLOR24 | ILC_MASK, 3, 0))
    {
        m_tbImages.Add(&bmpIcons, RGB(192, 192, 192));
        m_wndToolBar.GetToolBarCtrl().SetImageList(&m_tbImages);
    }

    m_wndToolBar.SetButtonText(0, _T("Unload"));
    m_wndToolBar.SetButtonText(1, _T("Remove"));
    m_wndToolBar.SetButtonText(2, _T("Run"));
    CRect rcButton(0, 0, 0, 0);
    for (int i = 0; i < 3; ++i)
    {
        CRect rc;
        m_wndToolBar.GetItemRect(i, &rc);
        rcButton.right  = max((int)rcButton.right,  rc.Width());
        rcButton.bottom = max((int)rcButton.bottom, rc.Height());
    }
    m_wndToolBar.SetSizes(CSize(rcButton.right, rcButton.bottom), CSize(16, 15));

    if (!m_wndStatusBar.Create(this) ||
        !m_wndStatusBar.SetIndicators(indicators, sizeof(indicators) / sizeof(UINT)))
    {
        TRACE0("Failed to create status bar\n");
        return -1;
    }
    SetWindowText(_T("LXFreeBack"));
    return 0;
}

void CMainFrame::OnGetMinMaxInfo(MINMAXINFO* lpMMI)
{
    lpMMI->ptMinTrackSize.x = 520;
    lpMMI->ptMinTrackSize.y = 260;
    CFrameWnd::OnGetMinMaxInfo(lpMMI);
}

void CMainFrame::OnClose()
{
    CLXFreeBackView* pView = DYNAMIC_DOWNCAST(CLXFreeBackView, GetActiveView());
    if (pView && !pView->PrepareToClose())
        return;
    CFrameWnd::OnClose();
}
