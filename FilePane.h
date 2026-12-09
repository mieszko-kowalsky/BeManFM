#ifndef FILEPANE_H
#define FILEPANE_H

#include <GroupView.h>
#include <CardLayout.h>
#include <Entry.h>
#include <Node.h>
#include <MessageRunner.h>
#include <String.h>
#include <ColumnListView.h>
#include <ColumnTypes.h>
#include "IconGridView.h"
#include "PaneTabBar.h"
#include "BreadcrumbBar.h"
#include "IconButton.h"
#include <vector>

class BButton;
class BTextControl;
class BBitmap;
class BBox;

enum SortMode {
    SORT_BY_NAME = 0,
    SORT_BY_SIZE,
    SORT_BY_TYPE,
    SORT_BY_DATE
};

enum {
    MSG_PANE_ACTIVATED  = 'pact',
    MSG_PANE_BACK       = 'ppbk',
    MSG_PANE_FORWARD    = 'ppfw',
    MSG_PANE_UP         = 'ppup',
    MSG_PANE_PATH       = 'ppth',
    MSG_PANE_INVOKED    = 'ppiv',
    MSG_PANE_CONTEXT    = 'ppcx',
    MSG_PANE_VIEW_LIST  = 'ppvl',
    MSG_PANE_VIEW_ICONS = 'ppvi',
    MSG_PANE_SEL_CHANGE = 'psel',
    MSG_PANE_MID_CLICK  = 'pmid',
    MSG_TAB_CHANGED     = 'tbch',
    MSG_TAB_ADD_BTN     = 'tbad',
    MSG_TAB_CLOSE_BTN   = 'tbcl',
    MSG_PANE_FILTER_CHG = 'flch',
    MSG_PANE_SORT_CHG   = 'psch',
    MSG_PANE_SORT_MENU  = 'psmn',
    MSG_PANE_FILTER_CLR = 'flcl',
    MSG_PANE_BUSY       = 'pbsy',
    MSG_PANE_LOADED     = 'pldd'
};

class FileRow : public BRow {
public:
    FileRow(const entry_ref& ref, BBitmap* icon, const char* name, off_t size, const char* typeDesc, time_t mtime, bool isDir);
    entry_ref Ref() const { return fRef; }
    bool IsDir() const { return fIsDir; }
private:
    entry_ref fRef;
    bool fIsDir;
};

class DraggableListView : public BColumnListView {
public:
    DraggableListView(const char* name);
    virtual bool InitiateDrag(BPoint point, bool wasSelected);
};

struct LoadedEntry {
    entry_ref ref;
    BString name;
    off_t size;
    BString typeDesc;
    time_t mtime;
    bool isDir;
    BBitmap* icon16;
    BBitmap* icon48;
};

class FilePane : public BGroupView {
public:
                    FilePane(const char* name, BMessenger targetWindow);
    virtual         ~FilePane();

    virtual void    AttachedToWindow();
    virtual void    MessageReceived(BMessage* message);

    void            AddTab(const entry_ref& dirRef, bool switchTo = true);
    void            AddTab(const char* path, bool switchTo = true);
    void            CloseCurrentTab();
    int32           TabCount() const { return fTabBar->CountTabs(); }
    int32           ActiveTabIndex() const { return fTabBar->Selection(); }
    entry_ref       TabDirAt(int32 idx) const { return fTabBar->TabAt(idx).dirRef; }
    BString         TabPathAt(int32 idx) const { return fTabBar->TabAt(idx).fullPath; }
    BString         CurrentPath() const;
    bool            TabIconsAt(int32 idx) const { return fTabBar->TabAt(idx).useIcons; }
    void            SelectTab(int32 idx);
    void            MarkCurrentTabTemp() { if (fTabBar->CountTabs() > 0) fTabBar->TabAt(fTabBar->Selection()).isTemp = true; }
    bool            IsCurrentTabTemp() const { return fTabBar->CountTabs() > 0 && fTabBar->TabAt(fTabBar->Selection()).isTemp; }

    void            GoBack();
    void            GoForward();
    void            LoadDirectory(const entry_ref& dirRef, bool recordHistory = true);
    void            LoadDirectory(const char* path);
    void            Reload();

    void            SetActive(bool active);
    bool            IsActive() const { return fActive; }

    void            SetIconView(bool useIcons);
    bool            IsIconView() const { return fViewCards->VisibleIndex() == 1; }

    void            SetViewOptions(bool showHidden, SortMode sortMode, bool desc, bool foldersFirst);
    void            SetShowThumbnails(bool showThumbs);
    int32           GridIconSize() const { return fIconGrid->IconSize(); }
    void            SetGridIconSize(int32 sz) { fIconGrid->SetIconScale(sz, false); }
    void            RefreshToolTips();

    entry_ref       CurrentDir() const { return fCurrentDir; }
    BString         StatusText() const;
    void            SelectAll();
    void            SelectByNames(const std::vector<BString>& names);
    void            InvertSelection();
    void            SelectByPattern(const char* pattern);
    void            SelectAfterLoad(const char* name) { fPendingSelectName = name; }
    void            ToggleFilter();
    void            EditPath();
    void            ShowBreadcrumbs();
    void            StartFilterWithChar(const char* bytes, int32 numBytes);
    std::vector<entry_ref> SelectedRefs() const;
    bool            ContainsView(BView* view) const;
    BRow*           ListRowAtScreen(BPoint screenWhere) const;
    void            SelectSingleListRow(BRow* row);

private:
    static BBitmap* _GetIconForEntry(const entry_ref& ref, int32 size);
    static int32    _LoaderWorker(void* data);
    void            _ApplyFilter();
    void            _UpdateNavButtons();

    BMessenger      fTargetWindow;
    BBox*           fBorderBox;
    IconButton*     fBackButton;
    IconButton*     fForwardButton;
    IconButton*     fUpButton;
    IconButton*     fRefreshButton;
    BCardLayout*    fPathCards;
    BreadcrumbBar*  fBreadcrumbBar;
    BTextControl*   fPathControl;
    IconButton*     fListBtn;
    IconButton*     fIconBtn;
    PaneTabBar*     fTabBar;
    BView*          fFilterBar;
    BTextControl*   fFilterControl;
    BButton*        fFilterCloseBtn;

    DraggableListView* fFileList;
    IconGridView*   fIconGrid;
    BCardLayout*    fViewCards;

    entry_ref       fCurrentDir;
    node_ref        fCurrentNodeRef;
    bool            fActive;

    bool            fShowHidden;
    bool            fShowThumbnails;
    SortMode        fSortMode;
    bool            fSortDescending;
    bool            fFoldersFirst;
    int32           fTotalFolders;
    int32           fTotalFiles;
    BString         fFilterText;
    BString         fPendingSelectName;
    BMessageRunner* fReloadTimer;
    int32           fLoadGeneration;
    int32           fSelCalcGen;
    BString         fAsyncSelText;
    IconButton*     fSortBtn;
};
#endif
