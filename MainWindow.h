#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <Window.h>
#include <Entry.h>
#include <String.h>
#include "DirTreeView.h"
#include "PlacesListView.h"
#include "LeftSidebarSwitcher.h"
#include "Lang.h"
#include "FilePane.h"
#include <vector>

class BCardLayout;
class BMenuBar;
class BMenuItem;
class BStringView;

enum {
    MSG_PLACE_SELECTED  = 'plsl',
    MSG_TREE_SELECTED   = 'trsl',
    MSG_GO_HOME         = 'ghom',
    MSG_ADD_BOOKMARK    = 'adbm',
    MSG_SHOW_BOOKMARKS  = 'shbm',
    MSG_OPEN_BOOKMARK   = 'opbm',
    MSG_DEL_BOOKMARK    = 'dlbm',
    MSG_NEW_TAB         = 'nwtb',
    MSG_CLOSE_TAB       = 'cltb',
    MSG_NEW_FOLDER      = 'nwfd',
    MSG_NEW_FROM_TPL    = 'nwtp',
    MSG_PROPERTIES      = 'prop',
    MSG_QUICK_PREVIEW   = 'qprv',
    MSG_BFS_QUERY       = 'bfsq',
    MSG_NEW_FOLDER_DO   = 'nwdo',
    MSG_RENAME          = 'renm',
    MSG_RENAME_DO       = 'rndo',
    MSG_BULK_RENAME     = 'bkrn',
    MSG_CUSTOM_ACTIONS  = 'cuac',
    MSG_SPLIT_FILE      = 'splf',
    MSG_COMBINE_FILE    = 'cmbf',
    MSG_RUN_CUSTOM_ACT  = 'rnca',
    MSG_SELECT_ALL      = 'slal',
    MSG_SELECT_PATTERN  = 'slpt',
    MSG_SELECT_PAT_DO   = 'slpd',
    MSG_INVERT_SEL      = 'ivsl',
    MSG_COPY            = 'copy',
    MSG_CUT             = 'cut ',
    MSG_PASTE           = 'past',
    MSG_COPY_TO_OTHER   = 'cpot',
    MSG_COPY_PATH       = 'cppa',
    MSG_MAKE_SYMLINK    = 'mksy',
    MSG_LINK_TO_OTHER   = 'lkot',
    MSG_MOVE_TO_OTHER   = 'mvot',
    MSG_TRASH           = 'trsh',
    MSG_RESTORE         = 'rest',
    MSG_DELETE_PERM     = 'delp',
    MSG_DELETE_ASK      = 'dlak',
    MSG_OPEN_WITH       = 'opwt',
    MSG_OPEN_TERMINAL   = 'optr',
    MSG_VIEW_LIST       = 'vwls',
    MSG_VIEW_ICONS      = 'vwic',
    MSG_TOGGLE_HIDDEN   = 'tghd',
    MSG_TOGGLE_THUMBS   = 'tgth',
    MSG_TOGGLE_FILTER   = 'tgfl',
    MSG_EDIT_PATH       = 'edpt',
    MSG_SORT_NAME       = 'srnm',
    MSG_SORT_SIZE       = 'srsz',
    MSG_SORT_TYPE       = 'srtp',
    MSG_SORT_DATE       = 'srdt',
    MSG_SORT_DESC       = 'srds',
    MSG_FOLDERS_FIRST   = 'flfr',
    MSG_START_LIST      = 'stls',
    MSG_START_ICONS     = 'stic',
    MSG_RESTORE_SESSION = 'rsss',
    MSG_TOGGLE_DUAL     = 'tgdl',
    MSG_COMPARE_DIRS    = 'cmpd',
    MSG_SYNC_DIRS       = 'sydr',
    MSG_TOGGLE_TOOLBAR  = 'tgtb',
    MSG_SB_START_PLACES = 'sbsp',
    MSG_SB_START_TREE   = 'sbst',
    MSG_TB_ICON_16      = 'tb16',
    MSG_TB_ICON_24      = 'tb24',
    MSG_TB_ICON_32      = 'tb32'
};

class BSlider;
class BSplitView;

class MainWindow : public BWindow {
public:
                    MainWindow();
    virtual         ~MainWindow();
    virtual void    DispatchMessage(BMessage* message, BHandler* target);
    virtual void    MessageReceived(BMessage* message);
    virtual bool    QuitRequested();
    void            OpenExternalRef(const entry_ref& ref, bool newTab = false);

private:
    void            _LoadSettings();
    void            _SaveSettings();
    void            _BuildUI();
    void            _PopulatePlaces();
    void            _RefreshTrashIcons();
    void            _SetToolbarIconSize(int32 size);
    void            _LoadBookmarks();
    void            _SaveBookmarks();
    void            _ShowBookmarksMenu(BPoint screenWhere);
    void            _RebuildBookmarksMenu();
    void            _RebuildMenuBar();
    void            _SetActivePane(FilePane* pane);
    void            _UpdateStatusBar();
    void            _SetBusy(bool busy, const char* text = nullptr);
    void            _ApplyOptionsToPanes();
    void            _PromptName(const char* title, const char* initialText, uint32 msgWhat);
    void            _ShowContextMenu(BPoint screenWhere);

    BMenuBar*       fMenuBar;
    BMenu*          fBookmarksMenu;
    BView*          fToolBar;
    BStringView*    fStatusLeft;
    BStringView*    fStatusRight;
    BView*          fBusyBar;
    BStringView*    fBusyLabel;
    PlacesListView* fPlacesList;
    BCardLayout*    fSidebarCards;
    LeftSidebarSwitcher* fSidebarTabs;
    DirTreeView*    fDirTree;
    FilePane*       fLeftPane;
    BSplitView*     fPanesSplit;
    FilePane*       fRightPane;
    FilePane*       fActivePane;

    bool            fShowHidden;
    bool            fShowThumbnails;
    SortMode        fSortMode;
    bool            fSortDescending;
    bool            fFoldersFirst;
    bool            fStartWithIcons;
    bool            fDualPane;
    bool            fShowToolBar;
    bool            fShowTree;
    bool            fStartWithTree;
    bool            fRestoreSession;
    int32           fToolBarIconSize;
    int32           fGridIconSize;
    BSlider*        fGridZoomSlider;
    node_ref        fTrashNodeRef;

    BMenuItem*      fHiddenMenuItem;
    BMenuItem*      fThumbnailsItem;
    BMenuItem*      fFoldersFirstItem;
    BMenuItem*      fSortDescItem;
    BMenuItem*      fSortNameItem;
    BMenuItem*      fSortSizeItem;
    BMenuItem*      fSortTypeItem;
    BMenuItem*      fSortDateItem;
    BMenuItem*      fStartListItem;
    BMenuItem*      fStartIconsItem;
    BMenuItem*      fRestoreSessionItem;
    BMenuItem*      fDualPaneItem;
    BMenuItem*      fCompareDirsItem;
    BMenuItem*      fSyncDirsItem;
    BMenuItem*      fToolBarItem;
    BMenuItem*      fSbStartPlacesItem;
    BMenuItem*      fSbStartTreeItem;
    BMenuItem*      fTb16Item;
    BMenuItem*      fTb24Item;
    BMenuItem*      fTb32Item;

    std::vector<IconButton*> fToolBarButtons;
    IconButton*     fSyncToolBtn;
    std::vector<entry_ref> fBookmarks;
    std::vector<entry_ref> fClipboardRefs;
    bool            fClipboardIsCut;
    int32           fBusyCount;
};
#endif
