#pragma once
#include "pch.h"
#include "resource.h"
#include "LXFreeBackDoc.h"
#include "ActionList.h"

#include <deque>

// ─────────────────────────────────────────────────────────────────────────────
//  The LXFreeBack main view: the list of loaded backup plans, each with
//  Edit / Unload / Remove / Run / Status buttons.  The same five actions are
//  on the Tool menu and act on the selected plan.
// ─────────────────────────────────────────────────────────────────────────────
class CLXFreeBackView : public CView
{
protected:
    CLXFreeBackView();
    DECLARE_DYNCREATE(CLXFreeBackView)

public:
    virtual ~CLXFreeBackView();
    CLXFreeBackDoc* GetDocument() const;

    virtual void OnDraw(CDC* pDC);
    virtual BOOL PreCreateWindow(CREATESTRUCT& cs);

    // Loads a .lbp file and adds it to the list (or selects it if it is
    // already loaded).
    bool LoadPlanFile(const CString& path, bool bReportErrors);

    // Called by the frame before closing; stops running plans after asking.
    bool PrepareToClose();

    // Reloads the plans that were loaded when the program last exited.
    void RestoreSession();

protected:
    afx_msg int  OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg void OnSetFocus(CWnd* pOldWnd);
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg void OnDestroy();

    afx_msg void OnFileNewPlan();
    afx_msg void OnFileLoadPlan();
    afx_msg void OnFileQuickCopy();

    afx_msg void OnToolEdit();
    afx_msg void OnToolUnload();
    afx_msg void OnToolRemove();
    afx_msg void OnToolRun();
    afx_msg void OnToolStatus();
    afx_msg void OnUpdateToolEdit(CCmdUI* pCmdUI);
    afx_msg void OnUpdateToolUnload(CCmdUI* pCmdUI);
    afx_msg void OnUpdateToolRemove(CCmdUI* pCmdUI);
    afx_msg void OnUpdateToolRun(CCmdUI* pCmdUI);
    afx_msg void OnUpdateToolStatus(CCmdUI* pCmdUI);

    afx_msg LRESULT OnListButton(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnListDblClk(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnListCheck(WPARAM wParam, LPARAM lParam);
    afx_msg void    OnSelectAll();

    afx_msg LRESULT OnCopyProgress(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnCopyConflict(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnCopyDone(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnCopyError(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnCopyLog(WPARAM wParam, LPARAM lParam);

    DECLARE_MESSAGE_MAP()

private:
    enum { BTN_EDIT = 0, BTN_STATUS };

    CActionList m_list;
    CButton     m_chkAll;               // "Select all" above the list
    CFont       m_font;
    int         m_headerH = 0;

    // Run queue: checked plans run one after another, top-down
    std::deque<std::weak_ptr<CPlanEntry>> m_runQueue;
    std::shared_ptr<CPlanEntry>           m_current;   // plan the queue is running
    bool        m_bBatch = false;       // a Run is in progress (Run acts as Stop)
    int         m_nBatchDone = 0;
    bool        m_bStopRequested = false;
    bool        m_bClosing = false;
    bool        m_bRestoring = false;   // don't rewrite the session while reading it

    void SaveSession();                 // remember the loaded plans (and selection)

    std::vector<std::shared_ptr<CPlanEntry>>& Plans() const;
    int  SelectedPlan() const;       // -1 if none
    bool IsRunning(int index) const;

    void AddEntry(const CBackupPlan& plan);
    void RemoveDuplicatesOf(const std::shared_ptr<CPlanEntry>& keep);
    int  IndexOf(const std::shared_ptr<CPlanEntry>& entry) const;
    void RefreshRow(int index);
    void SetStatusText(const CString& text);

    void EditPlan(int index);
    void ShowStatus(int index);

    // Unload / Remove / Run act on the checked plans
    void UnloadChecked();
    void RemoveChecked();
    void RunChecked();
    void StopBatch();
    void StartNextQueued();
    bool StartPlan(const std::shared_ptr<CPlanEntry>& e);
    void UpdateSelectAll();
    bool IsBusy(int index) const;       // running or waiting in the queue

    static CString DateTimeNow();    // "2026-10-26 17:05:03"
};
