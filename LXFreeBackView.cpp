#include "pch.h"
#include "LXFreeBackView.h"
#include "PlanDlg.h"
#include "PlanStatusDlg.h"
#include "MainDlg.h"
#include "ConflictDialog.h"

IMPLEMENT_DYNCREATE(CLXFreeBackView, CView)

BEGIN_MESSAGE_MAP(CLXFreeBackView, CView)
    ON_WM_CREATE()
    ON_WM_SIZE()
    ON_WM_SETFOCUS()
    ON_WM_ERASEBKGND()
    ON_WM_DESTROY()

    ON_COMMAND(ID_FILE_NEW_PLAN,   &CLXFreeBackView::OnFileNewPlan)
    ON_COMMAND(ID_FILE_LOAD_PLAN,  &CLXFreeBackView::OnFileLoadPlan)
    ON_COMMAND(ID_FILE_QUICK_COPY, &CLXFreeBackView::OnFileQuickCopy)

    ON_COMMAND(ID_TOOL_EDIT_PLAN,   &CLXFreeBackView::OnToolEdit)
    ON_COMMAND(ID_TOOL_UNLOAD_PLAN, &CLXFreeBackView::OnToolUnload)
    ON_COMMAND(ID_TOOL_REMOVE_PLAN, &CLXFreeBackView::OnToolRemove)
    ON_COMMAND(ID_TOOL_RUN_PLAN,    &CLXFreeBackView::OnToolRun)
    ON_COMMAND(ID_TOOL_STATUS_PLAN, &CLXFreeBackView::OnToolStatus)
    ON_UPDATE_COMMAND_UI(ID_TOOL_EDIT_PLAN,   &CLXFreeBackView::OnUpdateToolEdit)
    ON_UPDATE_COMMAND_UI(ID_TOOL_UNLOAD_PLAN, &CLXFreeBackView::OnUpdateToolUnload)
    ON_UPDATE_COMMAND_UI(ID_TOOL_REMOVE_PLAN, &CLXFreeBackView::OnUpdateToolRemove)
    ON_UPDATE_COMMAND_UI(ID_TOOL_RUN_PLAN,    &CLXFreeBackView::OnUpdateToolRun)
    ON_UPDATE_COMMAND_UI(ID_TOOL_STATUS_PLAN, &CLXFreeBackView::OnUpdateToolStatus)

    ON_MESSAGE(WM_ACTIONLIST_BUTTON, &CLXFreeBackView::OnListButton)
    ON_MESSAGE(WM_ACTIONLIST_DBLCLK, &CLXFreeBackView::OnListDblClk)
    ON_MESSAGE(WM_ACTIONLIST_CHECK,  &CLXFreeBackView::OnListCheck)
    ON_BN_CLICKED(IDC_CHK_SELECT_ALL, &CLXFreeBackView::OnSelectAll)

    ON_MESSAGE(WM_COPY_PROGRESS, &CLXFreeBackView::OnCopyProgress)
    ON_MESSAGE(WM_COPY_CONFLICT, &CLXFreeBackView::OnCopyConflict)
    ON_MESSAGE(WM_COPY_DONE,     &CLXFreeBackView::OnCopyDone)
    ON_MESSAGE(WM_COPY_ERROR,    &CLXFreeBackView::OnCopyError)
    ON_MESSAGE(WM_COPY_LOG,      &CLXFreeBackView::OnCopyLog)
END_MESSAGE_MAP()

CLXFreeBackView::CLXFreeBackView() {}
CLXFreeBackView::~CLXFreeBackView() {}

CLXFreeBackDoc* CLXFreeBackView::GetDocument() const
{
    return reinterpret_cast<CLXFreeBackDoc*>(m_pDocument);
}

std::vector<std::shared_ptr<CPlanEntry>>& CLXFreeBackView::Plans() const
{
    return GetDocument()->m_plans;
}

BOOL CLXFreeBackView::PreCreateWindow(CREATESTRUCT& cs)
{
    if (!CView::PreCreateWindow(cs)) return FALSE;
    cs.style     |= WS_CLIPCHILDREN;
    cs.dwExStyle &= ~WS_EX_CLIENTEDGE;     // the list draws its own border
    return TRUE;
}

void CLXFreeBackView::OnDraw(CDC* /*pDC*/)
{
    // The list control covers the whole client area.
}

BOOL CLXFreeBackView::OnEraseBkgnd(CDC* pDC)
{
    // Only the "Select all" strip is visible; the list paints the rest.
    // A sunken line along its top separates it from the toolbar.
    CRect rc;
    GetClientRect(&rc);
    rc.bottom = rc.top + m_headerH;
    pDC->FillSolidRect(rc, ::GetSysColor(COLOR_BTNFACE));
    pDC->FillSolidRect(0, 0, rc.Width(), 1, ::GetSysColor(COLOR_3DSHADOW));
    pDC->FillSolidRect(0, 1, rc.Width(), 1, ::GetSysColor(COLOR_3DHIGHLIGHT));
    return TRUE;
}

int CLXFreeBackView::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    if (CView::OnCreate(lpCreateStruct) == -1)
        return -1;

    m_list.SetButtonLabels({ _T("Edit"), _T("Status") });
    m_list.EnableCheckboxes(true);
    m_list.SetEmptyText(_T("No backup plans loaded.\n\n")
                        _T("Use File \u2192 New Backup Plan to create one, or\n")
                        _T("File \u2192 Load Backup Plan to open an existing .lbp file."));
    if (!m_list.Create(CRect(0, 0, 0, 0), this, IDC_PLAN_LIST))
        return -1;

    // "Select all" strip above the list
    NONCLIENTMETRICS ncm = {};
    ncm.cbSize = sizeof(ncm);
    ::SystemParametersInfo(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0);
    m_font.CreateFontIndirect(&ncm.lfMessageFont);
    m_headerH = max(22, (int)(-ncm.lfMessageFont.lfHeight) + 16);   // + separator line
    if (!m_chkAll.Create(_T("Select all"), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_3STATE,
                         CRect(0, 0, 0, 0), this, IDC_CHK_SELECT_ALL))
        return -1;
    m_chkAll.SetFont(&m_font);
    UpdateSelectAll();
    return 0;
}

void CLXFreeBackView::OnSize(UINT nType, int cx, int cy)
{
    CView::OnSize(nType, cx, cy);
    if (m_chkAll.GetSafeHwnd())
    {
        // line the box up with the row checkboxes (list border + padding)
        int x = ::GetSystemMetrics(SM_CXEDGE) + m_list.GetCheckboxLeft();
        m_chkAll.MoveWindow(x, 4, max(0, min(cx - x, 200)), m_headerH - 6);  // below the line
    }
    if (m_list.GetSafeHwnd())
        m_list.MoveWindow(0, m_headerH, cx, max(0, cy - m_headerH));
}

void CLXFreeBackView::OnSetFocus(CWnd* pOldWnd)
{
    CView::OnSetFocus(pOldWnd);
    if (m_list.GetSafeHwnd()) m_list.SetFocus();
}

// ── Helpers ───────────────────────────────────────────────────────────────────

CString CLXFreeBackView::DateTimeNow()
{
    SYSTEMTIME st;
    ::GetLocalTime(&st);
    CString s;
    s.Format(_T("%04u-%02u-%02u %02u:%02u:%02u"),
             st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    return s;
}

int CLXFreeBackView::SelectedPlan() const
{
    int i = m_list.GetSel();
    return (i >= 0 && i < (int)Plans().size()) ? i : -1;
}

bool CLXFreeBackView::IsRunning(int index) const
{
    return index >= 0 && index < (int)Plans().size() && Plans()[index]->bRunning;
}

bool CLXFreeBackView::IsBusy(int index) const
{
    return index >= 0 && index < (int)Plans().size() &&
           (Plans()[index]->bRunning || Plans()[index]->bQueued);
}

int CLXFreeBackView::IndexOf(const std::shared_ptr<CPlanEntry>& entry) const
{
    for (int i = 0; i < (int)Plans().size(); ++i)
        if (Plans()[i] == entry) return i;
    return -1;
}

void CLXFreeBackView::SetStatusText(const CString& text)
{
    CFrameWnd* pFrame = GetParentFrame();
    if (pFrame) pFrame->SetMessageText(text);
}

void CLXFreeBackView::RefreshRow(int index)
{
    if (index < 0 || index >= (int)Plans().size()) return;
    const CPlanEntry& e = *Plans()[index];

    CString sub;
    int n = (int)e.plan.items.size();
    if (!e.strLastRun.IsEmpty())
        sub = e.strLastRun + _T("     ") + e.plan.strFilePath;
    else
        sub.Format(_T("%d item%s  \u00b7  %s"), n, n == 1 ? _T("") : _T("s"),
                   (LPCTSTR)e.plan.strFilePath);
    m_list.SetRowText(index, e.plan.strTitle, sub);

    m_list.EnableButton(index, BTN_EDIT, !e.bRunning && !e.bQueued);

    CString caption;
    if (e.bQueued)
        caption = _T("Waiting to run\u2026");
    else
        caption.Format(_T("%d%%   %s"), e.nPercent, (LPCTSTR)e.strStatus);
    m_list.SetRowProgress(index, e.bRunning || e.bQueued, e.bQueued ? 0 : e.nPercent, caption);
}

void CLXFreeBackView::AddEntry(const CBackupPlan& plan)
{
    auto e = std::make_shared<CPlanEntry>();
    e->plan = plan;
    Plans().push_back(e);
    int i = m_list.AddRow(plan.strTitle, _T(""));
    RefreshRow(i);
    m_list.SetSel(i);
    SaveSession();
    UpdateSelectAll();
}

// A plan saved over the file of another loaded plan replaces that entry.
void CLXFreeBackView::RemoveDuplicatesOf(const std::shared_ptr<CPlanEntry>& keep)
{
    for (int j = (int)Plans().size() - 1; j >= 0; --j)
    {
        auto& other = Plans()[j];
        if (other != keep && !other->bRunning &&
            other->plan.strFilePath.CompareNoCase(keep->plan.strFilePath) == 0)
        {
            Plans().erase(Plans().begin() + j);
            m_list.DeleteRow(j);
        }
    }
    SaveSession();
    UpdateSelectAll();
}

// ── File menu ─────────────────────────────────────────────────────────────────

void CLXFreeBackView::OnFileNewPlan()
{
    CBackupPlan plan;
    CPlanDlg dlg(plan, false, this);
    dlg.DoModal();
    if (!dlg.m_bSaved) return;         // never saved → nothing to show

    AddEntry(dlg.m_savedPlan);
    auto e = Plans().back();
    RemoveDuplicatesOf(e);
    m_list.SetSel(IndexOf(e));
    SetStatusText(_T("Saved backup plan ") + e->plan.strFilePath);
}

bool CLXFreeBackView::LoadPlanFile(const CString& path, bool bReportErrors)
{
    TCHAR full[4096] = {};
    CString fullPath = ::GetFullPathName(path, 4096, full, nullptr) ? CString(full) : path;

    int existing = GetDocument()->FindByPath(fullPath);
    if (existing >= 0)
    {
        m_list.SetSel(existing);
        SetStatusText(_T("Already loaded: ") + fullPath);
        return true;
    }

    CBackupPlan plan;
    CString err;
    if (!PlanFile::Load(fullPath, plan, err))
    {
        if (bReportErrors)
            MessageBox(err, _T("Load Backup Plan"), MB_ICONERROR);
        return false;
    }
    AddEntry(plan);
    SetStatusText(_T("Loaded backup plan ") + fullPath);
    return true;
}

void CLXFreeBackView::OnFileLoadPlan()
{
    CString exeDir = PlanFile::GetExeDir();
    CFileDialog dlg(TRUE, _T("lbp"), nullptr,
                    OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY |
                    OFN_ALLOWMULTISELECT,
                    _T("LXFreeBack Backup Plans (*.lbp)|*.lbp|All Files (*.*)|*.*||"),
                    this);
    std::vector<TCHAR> buf(64 * 1024, 0);
    dlg.m_ofn.lpstrFile       = buf.data();
    dlg.m_ofn.nMaxFile        = (DWORD)buf.size();
    dlg.m_ofn.lpstrInitialDir = exeDir;
    dlg.m_ofn.lpstrTitle      = _T("Load Backup Plan");
    if (dlg.DoModal() != IDOK) return;

    POSITION pos = dlg.GetStartPosition();
    while (pos)
        LoadPlanFile(dlg.GetNextPathName(pos), true);
}

void CLXFreeBackView::OnFileQuickCopy()
{
    CMainDlg dlg(this);
    dlg.DoModal();
}

// ── Plan actions ──────────────────────────────────────────────────────────────

void CLXFreeBackView::EditPlan(int index)
{
    if (index < 0 || index >= (int)Plans().size() || IsRunning(index)) return;
    auto e = Plans()[index];

    CPlanDlg dlg(e->plan, true, this);
    dlg.DoModal();
    if (!dlg.m_bSaved) return;

    e->plan = dlg.m_savedPlan;
    RemoveDuplicatesOf(e);
    int i = IndexOf(e);
    RefreshRow(i);
    m_list.SetSel(i);
    SetStatusText(_T("Saved backup plan ") + e->plan.strFilePath);
}

// ── Unload / Remove / Run: act on the checked plans ──────────────────────────

void CLXFreeBackView::UnloadChecked()
{
    std::vector<int> rows = m_list.GetCheckedRows();
    int unloaded = 0, busy = 0;
    for (int k = (int)rows.size() - 1; k >= 0; --k)     // bottom-up keeps indexes valid
    {
        int i = rows[k];
        if (i >= (int)Plans().size()) continue;
        if (IsBusy(i)) { ++busy; continue; }
        Plans().erase(Plans().begin() + i);
        m_list.DeleteRow(i);
        ++unloaded;
    }
    SaveSession();
    UpdateSelectAll();

    CString msg;
    msg.Format(_T("Unloaded %d plan(s)."), unloaded);
    if (busy > 0)
    {
        CString more;
        more.Format(_T("  %d running or waiting plan(s) were left in the list."), busy);
        msg += more;
    }
    SetStatusText(msg);
}

void CLXFreeBackView::RemoveChecked()
{
    std::vector<int> rows;
    int busy = 0;
    for (int i : m_list.GetCheckedRows())
    {
        if (i >= (int)Plans().size()) continue;
        if (IsBusy(i)) ++busy; else rows.push_back(i);
    }
    if (rows.empty())
    {
        if (busy > 0)
            MessageBox(_T("The checked plans are running or waiting to run.\nStop them first."),
                       _T("Remove Backup Plan"), MB_ICONINFORMATION);
        return;
    }

    // One confirmation for all checked plans
    CString list;
    for (size_t k = 0; k < rows.size() && k < 10; ++k)
    {
        const CBackupPlan& p = Plans()[rows[k]]->plan;
        list += _T("\n  ") + p.strTitle + _T("   (") + p.strFilePath + _T(")");
    }
    if (rows.size() > 10)
    {
        CString more;
        more.Format(_T("\n  … and %d more"), (int)rows.size() - 10);
        list += more;
    }
    CString q;
    q.Format(_T("Remove %d backup plan(s)?\n%s\n\n")
             _T("The plan files will be deleted from disk.\n")
             _T("Files that were already backed up are not affected."),
             (int)rows.size(), (LPCTSTR)list);
    if (busy > 0)
    {
        CString note;
        note.Format(_T("\n\n%d running or waiting plan(s) are not removed."), busy);
        q += note;
    }
    if (MessageBox(q, _T("Remove Backup Plan"), MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES)
        return;

    CString failed;
    int removed = 0;
    for (int k = (int)rows.size() - 1; k >= 0; --k)     // bottom-up keeps indexes valid
    {
        int i = rows[k];
        const CBackupPlan& plan = Plans()[i]->plan;
        if (!plan.strFilePath.IsEmpty() && !::DeleteFile(plan.strFilePath))
        {
            DWORD err = ::GetLastError();
            if (err != ERROR_FILE_NOT_FOUND && err != ERROR_PATH_NOT_FOUND)
            {
                failed += _T("\n  ") + plan.strFilePath + _T(": ") + PlanFile::ErrorText(err);
                continue;                                 // keep it in the list
            }
        }
        Plans().erase(Plans().begin() + i);
        m_list.DeleteRow(i);
        ++removed;
    }
    SaveSession();
    UpdateSelectAll();

    CString msg;
    msg.Format(_T("Removed %d plan(s)."), removed);
    SetStatusText(msg);
    if (!failed.IsEmpty())
        MessageBox(_T("These plan files could not be deleted and stay in the list:") + failed,
                   _T("Remove Backup Plan"), MB_ICONERROR);
}

void CLXFreeBackView::RunChecked()
{
    if (m_bClosing) return;
    if (m_bBatch) { StopBatch(); return; }          // Run reads "Stop" while running

    CString empty;
    for (int i : m_list.GetCheckedRows())
    {
        if (i >= (int)Plans().size()) continue;
        auto e = Plans()[i];
        if (e->bRunning || e->bQueued) continue;
        if (e->plan.items.empty()) { empty += _T("\n  ") + e->plan.strTitle; continue; }
        e->bQueued = true;
        m_runQueue.push_back(e);
        RefreshRow(i);
    }
    if (!empty.IsEmpty())
        MessageBox(_T("These plans have no items yet and are skipped:") + empty +
                   _T("\n\nUse Edit to add items."), _T("Run Backup Plan"), MB_ICONINFORMATION);
    if (m_runQueue.empty()) return;

    m_bBatch = true;
    m_bStopRequested = false;
    m_nBatchDone = 0;
    StartNextQueued();
}

// Starts the next waiting plan, top-down; ends the Run when none is left.
void CLXFreeBackView::StartNextQueued()
{
    m_current.reset();
    while (!m_runQueue.empty() && !m_bClosing)
    {
        auto e = m_runQueue.front().lock();
        m_runQueue.pop_front();
        if (!e || IndexOf(e) < 0) continue;              // unloaded meanwhile
        e->bQueued = false;
        if (StartPlan(e)) { m_current = e; return; }
        RefreshRow(IndexOf(e));
    }

    // Queue finished (or stopped)
    for (auto& w : m_runQueue)
        if (auto e = w.lock()) { e->bQueued = false; RefreshRow(IndexOf(e)); }
    m_runQueue.clear();
    if (m_bBatch)
    {
        m_bBatch = false;
        CString msg;
        if (m_bStopRequested)
            msg.Format(_T("Run stopped after %d plan(s)."), m_nBatchDone);
        else
            msg.Format(_T("Run finished: %d plan(s) run."), m_nBatchDone);
        SetStatusText(msg);
    }
}

void CLXFreeBackView::StopBatch()
{
    m_bStopRequested = true;
    // Drop the waiting plans, then cancel the running one; its WM_COPY_DONE
    // finds the queue empty and ends the Run.
    for (auto& w : m_runQueue)
        if (auto e = w.lock()) { e->bQueued = false; RefreshRow(IndexOf(e)); }
    m_runQueue.clear();
    if (m_current && m_current->bRunning && m_current->job)
    {
        m_current->job->Cancel();
        m_current->strStatus = _T("Stopping…");
        RefreshRow(IndexOf(m_current));
    }
    else
    {
        m_bBatch = false;
        m_current.reset();
    }
}

bool CLXFreeBackView::StartPlan(const std::shared_ptr<CPlanEntry>& e)
{
    int index = IndexOf(e);
    if (index < 0) return false;

    e->job = std::make_shared<CCopyJob>(GetSafeHwnd(), PlanFile::ToTasks(e->plan), true);
    e->log.clear();
    ++e->nRunSerial;
    e->nPercent = 0;
    e->strStatus = _T("Starting…");
    e->strCurrentFile.Empty();
    e->log.push_back(_T("Run started ") + DateTimeNow());

    if (!CCopyJob::Start(e->job))
    {
        e->log.push_back(_T("[ERR] Could not start the copy thread."));
        e->strLastRun = _T("Could not start the copy thread.");
        return false;
    }
    e->bRunning = true;
    RefreshRow(index);
    SetStatusText(_T("Running ") + e->plan.strTitle);
    return true;
}

// ── "Select all" ──────────────────────────────────────────────────────────────

void CLXFreeBackView::UpdateSelectAll()
{
    if (!m_chkAll.GetSafeHwnd()) return;
    int n = m_list.GetCount();
    int c = m_list.GetCheckedCount();
    m_chkAll.SetCheck(c == 0 ? BST_UNCHECKED : (c == n ? BST_CHECKED : BST_INDETERMINATE));
    m_chkAll.EnableWindow(n > 0 ? TRUE : FALSE);
}

void CLXFreeBackView::OnSelectAll()
{
    int n = m_list.GetCount();
    m_list.SetAllChecks(m_list.GetCheckedCount() < n);   // partial or none → all
    UpdateSelectAll();
}

LRESULT CLXFreeBackView::OnListCheck(WPARAM, LPARAM)
{
    UpdateSelectAll();
    return 0;
}

void CLXFreeBackView::ShowStatus(int index)
{
    if (index < 0 || index >= (int)Plans().size()) return;
    CPlanStatusDlg dlg(Plans()[index], this);
    dlg.DoModal();
}

// ── Row buttons / Tool menu ───────────────────────────────────────────────────

LRESULT CLXFreeBackView::OnListButton(WPARAM wParam, LPARAM)
{
    int row = (int)LOWORD(wParam);
    switch ((int)HIWORD(wParam))
    {
    case BTN_EDIT:   EditPlan(row);   break;
    case BTN_STATUS: ShowStatus(row); break;
    }
    return 0;
}

LRESULT CLXFreeBackView::OnListDblClk(WPARAM wParam, LPARAM)
{
    ShowStatus((int)wParam);
    return 0;
}

// Edit / Status act on the highlighted plan; Unload / Remove / Run (toolbar,
// Tool menu, Ctrl+U / Del / F5) on the checked plans.
void CLXFreeBackView::OnToolEdit()   { EditPlan(SelectedPlan()); }
void CLXFreeBackView::OnToolUnload() { UnloadChecked(); }
void CLXFreeBackView::OnToolRemove() { RemoveChecked(); }
void CLXFreeBackView::OnToolRun()    { RunChecked(); }
void CLXFreeBackView::OnToolStatus() { ShowStatus(SelectedPlan()); }

void CLXFreeBackView::OnUpdateToolEdit(CCmdUI* pCmdUI)
{
    int i = SelectedPlan();
    pCmdUI->Enable(i >= 0 && !IsBusy(i));
}

void CLXFreeBackView::OnUpdateToolUnload(CCmdUI* pCmdUI)
{
    pCmdUI->Enable(!m_bClosing && m_list.GetCheckedCount() > 0);
}

void CLXFreeBackView::OnUpdateToolRemove(CCmdUI* pCmdUI)
{
    pCmdUI->Enable(!m_bClosing && m_list.GetCheckedCount() > 0);
}

void CLXFreeBackView::OnUpdateToolRun(CCmdUI* pCmdUI)
{
    pCmdUI->Enable(!m_bClosing && (m_bBatch || m_list.GetCheckedCount() > 0));
    if (pCmdUI->m_pMenu)
        pCmdUI->SetText(m_bBatch ? _T("&Stop\tF5") : _T("&Run\tF5"));
    else
        pCmdUI->SetCheck(m_bBatch ? 1 : 0);      // toolbar: stays pressed while running
}

void CLXFreeBackView::OnUpdateToolStatus(CCmdUI* pCmdUI)
{
    pCmdUI->Enable(SelectedPlan() >= 0);
}

// ── Copy-job notifications ────────────────────────────────────────────────────

LRESULT CLXFreeBackView::OnCopyProgress(WPARAM wParam, LPARAM lParam)
{
    std::unique_ptr<CProgressInfo> info(reinterpret_cast<CProgressInfo*>(lParam));
    int i = GetDocument()->FindByJob((UINT)wParam);
    if (!info || i < 0) return 0;
    CPlanEntry& e = *Plans()[i];
    if (!e.bRunning) return 0;

    e.nPercent = info->OverallPercent();
    if (info->nTotal > 0)
        e.strStatus.Format(_T("Item %d/%d  \u00b7  copying %d of %d"),
                           info->nTask, info->nTaskCount, info->nCurrent, info->nTotal);
    else
        e.strStatus.Format(_T("Item %d/%d  \u00b7  preparing\u2026"),
                           info->nTask, info->nTaskCount);
    e.strCurrentFile = info->strCurrentFile;

    CString caption;
    caption.Format(_T("%d%%   %s"), e.nPercent, (LPCTSTR)e.strStatus);
    m_list.SetRowProgress(i, true, e.nPercent, caption);
    return 0;
}

LRESULT CLXFreeBackView::OnCopyConflict(WPARAM wParam, LPARAM lParam)
{
    std::unique_ptr<CString> pPath(reinterpret_cast<CString*>(lParam));
    int i = GetDocument()->FindByJob((UINT)wParam);
    if (i < 0) return 0;
    auto e   = Plans()[i];
    auto job = e->job;
    if (!job) return 0;

    if (m_bClosing || job->IsCancelled())
    {
        job->SetConflictResolution(CONFLICT_CANCEL, false);
        return 0;
    }

    CConflictInfo info;
    info.strRelPath = pPath ? *pPath : CString(_T("(unknown)"));
    info.strCaption = _T("File Conflict - ") + e->plan.strTitle;
    job->GetConflictTimes(info.ftSrc, info.ftDst);

    CConflictDialog dlg(info, this);
    dlg.DoModal();
    job->SetConflictResolution(dlg.m_nResolution, dlg.m_bApplyToAll != FALSE);
    return 0;
}

LRESULT CLXFreeBackView::OnCopyDone(WPARAM wParam, LPARAM lParam)
{
    std::unique_ptr<CDoneInfo> done(reinterpret_cast<CDoneInfo*>(lParam));
    int i = GetDocument()->FindByJob((UINT)wParam);
    if (i < 0) return 0;
    CPlanEntry& e = *Plans()[i];

    bool cancelled = done ? done->bCancelled : true;
    int  errors    = done ? done->nErrors : 0;
    CString result = cancelled ? _T("Cancelled")
                   : (errors > 0 ? _T("Finished with errors") : _T("Done"));

    e.bRunning = false;
    e.nPercent = 100;
    e.strCurrentFile.Empty();
    e.strStatus = result;
    e.strLastRun.Format(_T("Last run %s: %s.  %s"), (LPCTSTR)DateTimeNow(), (LPCTSTR)result,
                        done ? (LPCTSTR)done->strSummary : _T(""));
    if (done) e.log.push_back(done->strSummary);
    e.log.push_back(_T("Run ended ") + DateTimeNow() + _T(" (") + result + _T(")"));

    RefreshRow(i);
    SetStatusText(e.plan.strTitle + _T(": ") + result);
    if (errors > 0 && !cancelled) ::MessageBeep(MB_ICONWARNING);

    // Next checked plan, top-down
    if (m_bBatch && m_current.get() == &e)
    {
        ++m_nBatchDone;
        StartNextQueued();
    }
    return 0;
}

LRESULT CLXFreeBackView::OnCopyError(WPARAM wParam, LPARAM lParam)
{
    std::unique_ptr<CString> pMsg(reinterpret_cast<CString*>(lParam));
    int i = GetDocument()->FindByJob((UINT)wParam);
    if (pMsg && i >= 0) Plans()[i]->log.push_back(_T("[ERR] ") + *pMsg);
    return 0;
}

LRESULT CLXFreeBackView::OnCopyLog(WPARAM wParam, LPARAM lParam)
{
    std::unique_ptr<CString> pMsg(reinterpret_cast<CString*>(lParam));
    int i = GetDocument()->FindByJob((UINT)wParam);
    if (pMsg && i >= 0) Plans()[i]->log.push_back(*pMsg);
    return 0;
}

// ── Session ───────────────────────────────────────────────────────────────────

void CLXFreeBackView::SaveSession()
{
    if (m_bRestoring) return;
    std::vector<CString> paths;
    for (auto& p : Plans())
        if (!p->plan.strFilePath.IsEmpty()) paths.push_back(p->plan.strFilePath);
    PlanFile::SaveSession(paths, SelectedPlan());
}

void CLXFreeBackView::RestoreSession()
{
    std::vector<CString> paths;
    int sel = -1;
    if (!PlanFile::LoadSession(paths, sel) || paths.empty()) return;

    std::vector<CString> failed;
    m_bRestoring = true;
    for (auto& path : paths)
    {
        CBackupPlan plan;
        CString err;
        if (GetDocument()->FindByPath(path) >= 0) continue;
        if (PlanFile::Load(path, plan, err))
            AddEntry(plan);
        else
            failed.push_back(path);
    }
    m_bRestoring = false;

    // Restore the selection (by position; it may shift if a plan is missing)
    if (sel >= 0 && sel < (int)Plans().size()) m_list.SetSel(sel);
    else if (!Plans().empty())                 m_list.SetSel(0);

    SaveSession();                            // drop the ones that no longer load

    CString msg;
    msg.Format(_T("Reloaded %d backup plan(s) from the last session."), (int)Plans().size());
    SetStatusText(msg);

    if (!failed.empty())
    {
        CString list;
        for (size_t i = 0; i < failed.size() && i < 10; ++i) list += _T("\n  ") + failed[i];
        if (failed.size() > 10)
        {
            CString more;
            more.Format(_T("\n  \u2026 and %d more"), (int)failed.size() - 10);
            list += more;
        }
        MessageBox(_T("These backup plans from the last session could not be loaded ")
                   _T("(moved, deleted or damaged) and were removed from the list:") + list,
                   _T("LXFreeBack"), MB_ICONINFORMATION);
    }
}

void CLXFreeBackView::OnDestroy()
{
    SaveSession();                            // also records the final selection
    CView::OnDestroy();
}

// ── Closing ───────────────────────────────────────────────────────────────────

bool CLXFreeBackView::PrepareToClose()
{
    if (m_bClosing) return false;            // already waiting for jobs to stop
    if (!GetDocument()->AnyRunning()) return true;

    if (MessageBox(_T("Some backup plans are still running.\n\nStop them and exit?"),
                   _T("LXFreeBack"), MB_YESNO | MB_ICONQUESTION) != IDYES)
        return false;

    m_bClosing = true;
    for (auto& w : m_runQueue)
        if (auto e = w.lock()) e->bQueued = false;
    m_runQueue.clear();
    for (auto& p : Plans())
        if (p->bRunning && p->job) p->job->Cancel();

    // Give the workers a moment to finish the file they are on.
    CWaitCursor wait;
    const ULONGLONG t0 = ::GetTickCount64();
    while (::GetTickCount64() - t0 < 15000)
    {
        bool any = false;
        for (auto& p : Plans())
            if (p->job && p->job->IsRunning()) any = true;
        if (!any) break;

        MSG msg;
        while (::PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT)
            {
                ::PostQuitMessage((int)msg.wParam);
                return true;
            }
            ::TranslateMessage(&msg);
            ::DispatchMessage(&msg);
        }
        ::Sleep(30);
    }
    return true;     // m_bClosing stays set: late conflict prompts are auto-cancelled
}
