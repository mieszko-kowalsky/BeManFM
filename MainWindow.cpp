#include <Box.h>
#include "MainWindow.h"
#include "PromptWindow.h"
#include "BulkRenameWindow.h"
#include "QuickPreviewWindow.h"
#include "QuerySearchWindow.h"
#include "FileProgressWindow.h"
#include "DeleteProgressWindow.h"
#include "MimeHelper.h"
#include "ArchiveHelper.h"
#include "CreateArchiveWindow.h"
#include "ExtractArchiveWindow.h"
#include "PropertiesWindow.h"
#include "CustomActionsWindow.h"
#include "SplitFileWindow.h"
#include "DirSyncWindow.h"
#include "IconMenuItem.h"
#include "FileOps.h"
#include <Alert.h>
#include <Application.h>
#include <Directory.h>
#include <File.h>
#include <FindDirectory.h>
#include <LayoutBuilder.h>
#include <ListView.h>
#include <MenuBar.h>
#include <MenuItem.h>
#include <MimeType.h>
#include <NodeInfo.h>
#include <NodeMonitor.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <Roster.h>
#include <ScrollView.h>
#include <Slider.h>
#include <SplitView.h>
#include <StringView.h>
#include <Cursor.h>
#include <Application.h>
#include <Volume.h>
#include <VolumeRoster.h>
#include <Clipboard.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include <map>



MainWindow::MainWindow()
    : BWindow(BRect(60, 50, 1280, 780), "BeManFM", B_TITLED_WINDOW, B_ASYNCHRONOUS_CONTROLS),
      fShowHidden(false), fShowThumbnails(true), fSortMode(SORT_BY_NAME), fSortDescending(false),
      fFoldersFirst(true), fStartWithIcons(false), fDualPane(false), fShowToolBar(true), fShowTree(false), fStartWithTree(false), fRestoreSession(true), fToolBarIconSize(24), fGridIconSize(48), fGridZoomSlider(nullptr), fClipboardIsCut(false), fBusyCount(0)
{
    _LoadSettings();
    Lang::DetectSystemLanguage();
    _LoadBookmarks();
    _BuildUI();
    CenterOnScreen();
    _PopulatePlaces();

    BPath homePath;
    const char* startDir = (find_directory(B_USER_DIRECTORY, &homePath) == B_OK) ? homePath.Path() : "/boot/home";

    _ApplyOptionsToPanes();
    fLeftPane->SetIconView(fStartWithIcons);
    fRightPane->SetIconView(fStartWithIcons);

    bool restoredLeft = false, restoredRight = false;
    int32 activePaneIdx = 0;
    if (fRestoreSession) {
        BPath sp;
        if (find_directory(B_USER_SETTINGS_DIRECTORY, &sp) == B_OK) {
            sp.Append("BeManFM_settings");
            BFile sf(sp.Path(), B_READ_ONLY);
            BMessage smsg;
            if (sf.InitCheck() == B_OK && smsg.Unflatten(&sf) == B_OK) {
                int32 lAct = 0, rAct = 0;
                smsg.FindInt32("left_active", &lAct);
                smsg.FindInt32("right_active", &rAct);

                BString tabPath;
                bool useIc = fStartWithIcons;
                int32 addedL = 0;
                for (int32 i = 0; smsg.FindString("left_tabs", i, &tabPath) == B_OK; i++) {
                    if (BEntry(tabPath.String()).Exists()) {
                        if (smsg.FindBool("left_icons", i, &useIc) != B_OK) useIc = fStartWithIcons;
                        fLeftPane->SetIconView(useIc);
                        fLeftPane->AddTab(tabPath.String(), true);
                        restoredLeft = true;
                        addedL++;
                    }
                }
                if (restoredLeft) fLeftPane->SelectTab((lAct >= 0 && lAct < addedL) ? lAct : 0);

                int32 addedR = 0;
                for (int32 i = 0; smsg.FindString("right_tabs", i, &tabPath) == B_OK; i++) {
                    if (BEntry(tabPath.String()).Exists()) {
                        if (smsg.FindBool("right_icons", i, &useIc) != B_OK) useIc = fStartWithIcons;
                        fRightPane->SetIconView(useIc);
                        fRightPane->AddTab(tabPath.String(), true);
                        restoredRight = true;
                        addedR++;
                    }
                }
                if (restoredRight) fRightPane->SelectTab((rAct >= 0 && rAct < addedR) ? rAct : 0);

                smsg.FindInt32("active_pane", &activePaneIdx);
            }
        }
    }
    if (!restoredLeft) fLeftPane->AddTab(startDir, true);
    if (!restoredRight) fRightPane->AddTab(startDir, true);
    _SetActivePane((fDualPane && activePaneIdx == 1) ? fRightPane : fLeftPane);

    if (!fDualPane) {
        fRightPane->Hide();
        if (fPanesSplit != nullptr) {
            fPanesSplit->SetItemCollapsed(1, true);
            fPanesSplit->SetSplitterSize(0);
        }
    }
    if (!fShowToolBar && fToolBar != nullptr) fToolBar->Hide();
    fDirTree->InitRoot("/", "/");
    if (fSidebarCards != nullptr && fSidebarTabs != nullptr) {
        int32 startTab = fShowTree ? 1 : 0;
        fSidebarCards->SetVisibleItem(startTab);
        fSidebarTabs->SetSelection(startTab);
    }

    BPath trashPath;
    if (find_directory(B_TRASH_DIRECTORY, &trashPath, true) == B_OK) {
        BDirectory trashDir(trashPath.Path());
        if (trashDir.GetNodeRef(&fTrashNodeRef) == B_OK)
            watch_node(&fTrashNodeRef, B_WATCH_DIRECTORY, this);
    }

    watch_node(nullptr, B_WATCH_MOUNT, this);
    BDiskDeviceRoster().StartWatching(this);
}

MainWindow::~MainWindow() { BDiskDeviceRoster().StopWatching(this); stop_watching(this); }

void MainWindow::_LoadSettings()
{
    BPath path;
    if (find_directory(B_USER_SETTINGS_DIRECTORY, &path) != B_OK) return;
    path.Append("BeManFM_settings");
    BFile file(path.Path(), B_READ_ONLY);
    if (file.InitCheck() != B_OK) return;
    BMessage msg;
    if (msg.Unflatten(&file) == B_OK) {
        msg.FindBool("show_hidden", &fShowHidden);
        msg.FindBool("show_thumbs", &fShowThumbnails);
        int32 sm = 0;
        if (msg.FindInt32("sort_mode", &sm) == B_OK) fSortMode = (SortMode)sm;
        msg.FindBool("sort_desc", &fSortDescending);
        msg.FindBool("folders_first", &fFoldersFirst);
        msg.FindBool("start_icons", &fStartWithIcons);
        msg.FindBool("dual_pane", &fDualPane);
        msg.FindBool("show_toolbar", &fShowToolBar);
        msg.FindBool("start_with_tree", &fStartWithTree);
        msg.FindBool("restore_session", &fRestoreSession);
        fShowTree = fStartWithTree;
        msg.FindInt32("tb_icon_size", &fToolBarIconSize);
        if (msg.FindInt32("grid_icon_size", &fGridIconSize) != B_OK) fGridIconSize = 48;
        BString langCode;
        if (msg.FindString("lang", &langCode) == B_OK) Lang::SetLanguage(langCode.String());
    }
}

void MainWindow::_SaveSettings()
{
    BPath path;
    if (find_directory(B_USER_SETTINGS_DIRECTORY, &path) != B_OK) return;
    path.Append("BeManFM_settings");
    BFile file(path.Path(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
    if (file.InitCheck() != B_OK) return;
    BMessage msg('stng');
    msg.AddBool("show_hidden", fShowHidden);
    msg.AddBool("show_thumbs", fShowThumbnails);
    msg.AddInt32("sort_mode", (int32)fSortMode);
    msg.AddBool("sort_desc", fSortDescending);
    msg.AddBool("folders_first", fFoldersFirst);
    msg.AddBool("start_icons", fStartWithIcons);
    msg.AddBool("dual_pane", fDualPane);
    msg.AddBool("show_toolbar", fShowToolBar);
    msg.AddBool("start_with_tree", fStartWithTree);
    msg.AddInt32("tb_icon_size", fToolBarIconSize);
    msg.AddInt32("grid_icon_size", fGridIconSize);
    msg.AddBool("restore_session", fRestoreSession);
    if (fLeftPane != nullptr) {
        for (int32 i = 0; i < fLeftPane->TabCount(); i++) {
            BString pStr = fLeftPane->TabPathAt(i);
            if (i == fLeftPane->ActiveTabIndex() && fLeftPane->CurrentPath().Length() > 0)
                pStr = fLeftPane->CurrentPath();
            if (pStr.Length() > 0) {
                msg.AddString("left_tabs", pStr.String());
                msg.AddBool("left_icons", fLeftPane->TabIconsAt(i));
            }
        }
        msg.AddInt32("left_active", fLeftPane->ActiveTabIndex());
    }
    if (fRightPane != nullptr) {
        for (int32 i = 0; i < fRightPane->TabCount(); i++) {
            BString pStr = fRightPane->TabPathAt(i);
            if (i == fRightPane->ActiveTabIndex() && fRightPane->CurrentPath().Length() > 0)
                pStr = fRightPane->CurrentPath();
            if (pStr.Length() > 0) {
                msg.AddString("right_tabs", pStr.String());
                msg.AddBool("right_icons", fRightPane->TabIconsAt(i));
            }
        }
        msg.AddInt32("right_active", fRightPane->ActiveTabIndex());
    }
    msg.AddInt32("active_pane", (fActivePane == fRightPane) ? 1 : 0);
    msg.AddString("lang", Lang::SettingCode().String());
    msg.Flatten(&file);
}

void MainWindow::_BuildUI()
{
    fMenuBar = new BMenuBar("menubar");
    _RebuildMenuBar();

    fPlacesList = new PlacesListView("places");
    fPlacesList->SetSelectionMessage(new BMessage(MSG_PLACE_SELECTED));
    BScrollView* placesScroll = new BScrollView("places_scroll", fPlacesList, 0, false, false);

    fDirTree = new DirTreeView("dirtree");
    fDirTree->SetSelectionMessage(new BMessage(MSG_TREE_SELECTED));
    BScrollView* treeScroll = new BScrollView("tree_scroll", fDirTree, 0, false, true);

    BView* sidebarDeck = new BView("sidebar_deck", 0);
    fSidebarCards = new BCardLayout();
    sidebarDeck->SetLayout(fSidebarCards);
    fSidebarCards->AddView(placesScroll);
    fSidebarCards->AddView(treeScroll);
    fSidebarCards->SetVisibleItem((int32)0);

    fSidebarTabs = new LeftSidebarSwitcher(BMessenger(this));

    BGroupView* leftSplit = new BGroupView("left_sidebar", B_VERTICAL, 0);
    BLayoutBuilder::Group<>(leftSplit, B_VERTICAL, 0)
        .Add(sidebarDeck, 1.0f)
        .Add(fSidebarTabs, 0.0f)
    .End();

    fLeftPane = new FilePane("left_pane", BMessenger(this));
    fRightPane = new FilePane("right_pane", BMessenger(this));
    fActivePane = fLeftPane;

    leftSplit->SetExplicitMinSize(BSize(190, 200));

    fPanesSplit = new BSplitView(B_HORIZONTAL);
    fPanesSplit->AddChild(fLeftPane, 0.5f);
    fPanesSplit->AddChild(fRightPane, 0.5f);
    fPanesSplit->SetCollapsible(0, false);
    fPanesSplit->SetCollapsible(1, false);

    BSplitView* mainSplit = new BSplitView(B_HORIZONTAL);
    mainSplit->AddChild(leftSplit, 0.21f);
    mainSplit->AddChild(fPanesSplit, 0.79f);
    mainSplit->SetCollapsible(0, false);
    mainSplit->SetCollapsible(1, false);

    fStatusLeft = new BStringView("status_left", "");
    fStatusRight = new BStringView("status_right", "");
    fStatusRight->SetAlignment(B_ALIGN_RIGHT);

    fGridZoomSlider = new BSlider("grid_zoom", nullptr, new BMessage('grsl'), 24, 128, B_HORIZONTAL);
    fGridZoomSlider->SetModificationMessage(new BMessage('grsl'));
    fGridZoomSlider->SetValue(fGridIconSize);
    fGridZoomSlider->SetKeyIncrementValue(8);
    fGridZoomSlider->SetExplicitMinSize(BSize(110, 18));
    fGridZoomSlider->SetExplicitMaxSize(BSize(110, 18));
    fGridZoomSlider->SetToolTip(TR("Rozmiar ikon siatki"));

    fGridZoomSlider->SetEnabled(fStartWithIcons);
    BBox* statusBar = new BBox("status_bar", B_WILL_DRAW | B_FRAME_EVENTS, B_FANCY_BORDER);
    BLayoutBuilder::Group<>(statusBar, B_HORIZONTAL, B_USE_DEFAULT_SPACING)
        .SetInsets(8, 2, 8, 2)
        .Add(fStatusLeft)
        .AddGlue()
        .Add(fStatusRight)
        .Add(fGridZoomSlider)
    .End();

    IconButton* tbHome = new IconButton("tb_home", ICON_HOME, TR("Katalog domowy (/boot/home)"), new BMessage(MSG_GO_HOME), fToolBarIconSize);
    IconButton* tbNewTab = new IconButton("tb_tab", ICON_NEW_TAB, TR("Nowa karta (Ctrl+T)"), new BMessage(MSG_NEW_TAB), fToolBarIconSize);
    IconButton* tbNewDir = new IconButton("tb_dir", ICON_NEW_FOLDER, TR("Nowy folder (F7)"), new BMessage(MSG_NEW_FOLDER), fToolBarIconSize);
    IconButton* tbCut = new IconButton("tb_cut", ICON_CUT, TR("Wytnij (Ctrl+X)"), new BMessage(MSG_CUT), fToolBarIconSize);
    IconButton* tbCopy = new IconButton("tb_copy", ICON_COPY, TR("Kopiuj (Ctrl+C)"), new BMessage(MSG_COPY), fToolBarIconSize);
    IconButton* tbPaste = new IconButton("tb_paste", ICON_PASTE, TR("Wklej (Ctrl+V)"), new BMessage(MSG_PASTE), fToolBarIconSize);
    IconButton* tbDual = new IconButton("tb_dual", ICON_DUAL_PANE, TR("Tryb dwupanelowy (F3)"), new BMessage(MSG_TOGGLE_DUAL), fToolBarIconSize);
    fSyncToolBtn = new IconButton("tb_sync", ICON_SYNC, TR("Synchronizuj katalogi..."), new BMessage(MSG_SYNC_DIRS), fToolBarIconSize);
    fSyncToolBtn->SetEnabled(fDualPane);
    IconButton* tbTerm = new IconButton("tb_term", ICON_TERMINAL, TR("Otwórz Terminal tutaj"), new BMessage(MSG_OPEN_TERMINAL), fToolBarIconSize);
    IconButton* tbSearch = new IconButton("tb_search", ICON_SEARCH, TR(TR("Szukaj w systemie (BFS)...")), new BMessage(MSG_BFS_QUERY), fToolBarIconSize);
    IconButton* tbBmAdd = new IconButton("tb_bm_add", ICON_BOOKMARK_ADD, TR(TR("Dodaj bieżący katalog do zakładek")), new BMessage(MSG_ADD_BOOKMARK), fToolBarIconSize);
    IconButton* tbBmList = new IconButton("tb_bm_list", ICON_BOOKMARKS, TR("Zakładki (ulubione foldery)"), new BMessage(MSG_SHOW_BOOKMARKS), fToolBarIconSize);
    fToolBarButtons = { tbHome, tbNewTab, tbNewDir, tbCut, tbCopy, tbPaste, tbDual, fSyncToolBtn, tbTerm, tbSearch, tbBmAdd, tbBmList };

    BGroupView* toolBar = new BGroupView("main_toolbar", B_VERTICAL, 0);
    toolBar->SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
    fToolBar = toolBar;

    BLayoutBuilder::Group<>(toolBar, B_VERTICAL, 0)
        .AddGroup(B_HORIZONTAL, 2)
            .SetInsets(6, 2, 6, 2)
            .Add(tbHome)
            .Add(new SeparatorView(B_VERTICAL))
            .Add(tbNewTab)
            .Add(tbNewDir)
            .Add(new SeparatorView(B_VERTICAL))
            .Add(tbCut)
            .Add(tbCopy)
            .Add(tbPaste)
            .Add(new SeparatorView(B_VERTICAL))
            .Add(tbDual)
            .Add(fSyncToolBtn)
            .Add(tbTerm)
            .Add(tbSearch)
            .Add(new SeparatorView(B_VERTICAL))
            .Add(tbBmAdd)
            .Add(tbBmList)
            .AddGlue()
        .End()
        .Add(new SeparatorView(B_HORIZONTAL))
    .End();

    fBusyLabel = new BStringView("busy_label", TR("Proszę czekać..."));
    fBusyLabel->SetHighColor(255, 255, 255);
    BGroupView* busyBar = new BGroupView("busy_bar", B_HORIZONTAL, 8);
    busyBar->SetViewColor(45, 115, 195);
    BLayoutBuilder::Group<>(busyBar, B_HORIZONTAL, 8)
        .SetInsets(10, 3, 10, 3)
        .Add(fBusyLabel)
        .AddGlue()
    .End();
    fBusyBar = busyBar;
    fBusyBar->Hide();

    BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
        .Add(fMenuBar)
        .Add(toolBar)
        .Add(mainSplit)
        .Add(fBusyBar)
        .Add(statusBar)
    .End();
}

void MainWindow::_SetToolbarIconSize(int32 size)
{
    fToolBarIconSize = size;
    fTb16Item->SetMarked(size == 16);
    fTb24Item->SetMarked(size == 24);
    fTb32Item->SetMarked(size == 32);
    for (IconButton* btn : fToolBarButtons)
        btn->SetIconSize(size);
    if (fToolBar != nullptr) fToolBar->InvalidateLayout();
    _SaveSettings();
}

void MainWindow::_RefreshTrashIcons()
{
    for (int32 i = 0; i < fPlacesList->CountItems(); i++) {
        PlaceItem* it = dynamic_cast<PlaceItem*>(fPlacesList->ItemAt(i));
        if (it != nullptr) it->RefreshPlaceIcon();
    }
    fPlacesList->Invalidate();

    for (int32 i = 0; i < fDirTree->FullListCountItems(); i++) {
        DirTreeItem* it = dynamic_cast<DirTreeItem*>(fDirTree->FullListItemAt(i));
        if (it != nullptr) it->RefreshIcon();
    }
    fDirTree->InitRoot("/", "/");
}

void MainWindow::_PopulatePlaces()
{
    BPath path;
    entry_ref ref;
    int32 headerCount = 0;

    // 1. Sekcja POŁOŻENIA
    fPlacesList->AddItem(new SectionHeaderItem(TR("POŁOŻENIA")));
    headerCount++;

    if (find_directory(B_USER_DIRECTORY, &path) == B_OK && get_ref_for_path(path.Path(), &ref) == B_OK)
        fPlacesList->AddItem(new PlaceItem(TR("Katalog domowy"), ref));
    if (find_directory(B_DESKTOP_DIRECTORY, &path) == B_OK && get_ref_for_path(path.Path(), &ref) == B_OK)
        fPlacesList->AddItem(new PlaceItem(TR("Pulpit"), ref));
    if (find_directory(B_TRASH_DIRECTORY, &path, true) == B_OK && get_ref_for_path(path.Path(), &ref) == B_OK)
        fPlacesList->AddItem(new PlaceItem(TR("Kosz"), ref));

    // 2. Sekcja ZAKŁADKI (widoczna gdy użytkownik dodał ulubione foldery)
    bool addedBmHeader = false;
    for (size_t i = 0; i < fBookmarks.size(); i++) {
        BEntry e(&fBookmarks[i]);
        if (e.Exists()) {
            if (!addedBmHeader) {
                fPlacesList->AddItem(new SectionHeaderItem(TR("ZAKŁADKI")));
                headerCount++;
                addedBmHeader = true;
            }
            fPlacesList->AddItem(new PlaceItem(fBookmarks[i].name, fBookmarks[i], false, -1, (int32)i));
        }
    }

    // 3. Sekcja URZĄDZENIA I DYSKI (zamontowane wolumeny + niezamontowane partycje)
    fPlacesList->AddItem(new SectionHeaderItem(TR("URZĄDZENIA I DYSKI")));
    headerCount++;

    BVolumeRoster volRoster;
    BVolume vol;
    while (volRoster.GetNextVolume(&vol) == B_OK) {
        if (vol.IsPersistent()) {
            char volName[B_FILE_NAME_LENGTH];
            vol.GetName(volName);
            BDirectory rootDir;
            if (vol.GetRootDirectory(&rootDir) == B_OK) {
                BEntry entry;
                if (rootDir.GetEntry(&entry) == B_OK && entry.GetRef(&ref) == B_OK) {
                    fPlacesList->AddItem(new PlaceItem(volName, ref, true));
                }
            }
        }
    }

    // Niezamontowane dyski/partycje (gotowe do zamontowania kliknięciem)
    UnmountedVisitor visitor(fPlacesList);
    BDiskDeviceRoster().VisitEachPartition(&visitor);

}

void MainWindow::_SetActivePane(FilePane* pane)
{
    fActivePane = pane;
    fLeftPane->SetActive(fLeftPane == pane);
    fRightPane->SetActive(fRightPane == pane && fDualPane);

    entry_ref dirRef = pane->CurrentDir();
    BPath path(&dirRef);
    if (fPlacesList != nullptr) {
        int32 sel = fPlacesList->CurrentSelection();
        if (sel >= 0) {
            PlaceItem* pi = dynamic_cast<PlaceItem*>(fPlacesList->ItemAt(sel));
            if (pi == nullptr || !(pi->Ref() == dirRef))
                fPlacesList->DeselectAll();
        }
    }

    BString title;
    title.SetToFormat("BeManFM - %s", path.Path());
    SetTitle(title.String());
    _UpdateStatusBar();
    if (fRestoreSession && !IsHidden()) _SaveSettings();
}

void MainWindow::_SetBusy(bool busy, const char* text)
{
    if (busy) {
        fBusyCount++;
        if (text != nullptr && fBusyLabel != nullptr)
            fBusyLabel->SetText(text);
        if (fBusyBar != nullptr && fBusyBar->IsHidden())
            fBusyBar->Show();
        BCursor progressCursor(B_CURSOR_ID_PROGRESS);
        be_app->SetCursor(&progressCursor);
    } else {
        if (fBusyCount > 0) fBusyCount--;
        if (fBusyCount == 0) {
            if (fBusyBar != nullptr && !fBusyBar->IsHidden())
                fBusyBar->Hide();
            be_app->SetCursor(B_CURSOR_SYSTEM_DEFAULT);
        }
    }
}

void MainWindow::_UpdateStatusBar()
{
    if (fActivePane == nullptr) return;
    if (fGridZoomSlider != nullptr)
        fGridZoomSlider->SetEnabled(fActivePane->IsIconView());
    fStatusLeft->SetText(fActivePane->StatusText().String());


    entry_ref dirRef = fActivePane->CurrentDir();
    BPath dirPath(&dirRef);
    dev_t dev = (dirPath.InitCheck() == B_OK) ? dev_for_path(dirPath.Path()) : dirRef.device;
    BVolume vol(dev);
    if (vol.InitCheck() != B_OK || vol.Capacity() <= 0)
        BVolumeRoster().GetBootVolume(&vol);
    if (vol.InitCheck() == B_OK && vol.Capacity() > 0) {
        off_t freeBytes = vol.FreeBytes();
        off_t capBytes = vol.Capacity();
        BString diskText;
        diskText.SetToFormat(TR("Wolne miejsce: %.1f GB z %.1f GB"),
            freeBytes / (1024.0 * 1024.0 * 1024.0),
            capBytes / (1024.0 * 1024.0 * 1024.0));
        fStatusRight->SetText(diskText.String());
    } else {
        fStatusRight->SetText("");
    }
}

void MainWindow::_ApplyOptionsToPanes()
{
    fLeftPane->SetViewOptions(fShowHidden, fSortMode, fSortDescending, fFoldersFirst);
    fRightPane->SetViewOptions(fShowHidden, fSortMode, fSortDescending, fFoldersFirst);
    fLeftPane->SetShowThumbnails(fShowThumbnails);
    fRightPane->SetShowThumbnails(fShowThumbnails);
    fLeftPane->SetGridIconSize(fGridIconSize);
    fRightPane->SetGridIconSize(fGridIconSize);
}

void MainWindow::_PromptName(const char* title, const char* initialText, uint32 msgWhat)
{
    PromptWindow* win = new PromptWindow(title, initialText, BMessenger(this), msgWhat);
    win->CenterIn(Frame());
    win->Show();
}

void MainWindow::_LoadBookmarks()
{
    fBookmarks.clear();
    BPath path;
    if (find_directory(B_USER_SETTINGS_DIRECTORY, &path) != B_OK) return;
    path.Append("BeManFM_bookmarks");
    BFile file(path.Path(), B_READ_ONLY);
    if (file.InitCheck() != B_OK) return;
    BMessage msg;
    if (msg.Unflatten(&file) == B_OK) {
        entry_ref ref;
        for (int32 i = 0; msg.FindRef("refs", i, &ref) == B_OK; i++)
            fBookmarks.push_back(ref);
    }
}

void MainWindow::_SaveBookmarks()
{
    BPath path;
    if (find_directory(B_USER_SETTINGS_DIRECTORY, &path) != B_OK) return;
    path.Append("BeManFM_bookmarks");
    BFile file(path.Path(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
    if (file.InitCheck() != B_OK) return;
    BMessage msg('bkmk');
    for (const auto& r : fBookmarks)
        msg.AddRef("refs", &r);
    msg.Flatten(&file);
}

void MainWindow::_RebuildMenuBar()
{
    const char* tbTips[] = {
        TR("Katalog domowy (/boot/home)"),
        TR("Nowa karta (Ctrl+T)"),
        TR("Nowy folder (F7)"),
        TR("Wytnij (Ctrl+X)"),
        TR("Kopiuj (Ctrl+C)"),
        TR("Wklej (Ctrl+V)"),
        TR("Tryb dwupanelowy (F3)"),
        TR("Synchronizuj katalogi..."),
        TR("Otwórz Terminal tutaj"),
        TR(TR("Szukaj w systemie (BFS)...")),
        TR(TR("Dodaj bieżący katalog do zakładek")),
        TR("Zakładki (ulubione foldery)")
    };
    if (fToolBarButtons.size() == 12) {
        for (size_t i = 0; i < 12; i++)
            if (fToolBarButtons[i] != nullptr)
                fToolBarButtons[i]->SetToolTip(tbTips[i]);
    }
    if (fLeftPane != nullptr) fLeftPane->RefreshToolTips();
    if (fRightPane != nullptr) fRightPane->RefreshToolTips();
    if (fGridZoomSlider != nullptr) fGridZoomSlider->SetToolTip(TR("Rozmiar ikon siatki"));

    if (fMenuBar == nullptr) return;
    while (fMenuBar->CountItems() > 0)
        delete fMenuBar->RemoveItem((int32)0);

    BMenu* fileMenu = new BMenu(TR("Plik"));
    fileMenu->AddItem(new IconMenuItem(TR("Nowa karta"), new BMessage(MSG_NEW_TAB),
        IconMenuItem::IconForAction(MICON_NEW_TAB), 'T'));
    fileMenu->AddItem(new IconMenuItem(TR("Zamknij kartę"), new BMessage(MSG_CLOSE_TAB),
        IconMenuItem::IconForAction(MICON_CLOSE_TAB), 'W'));
    fileMenu->AddSeparatorItem();
    fileMenu->AddItem(new IconMenuItem(TR(TR("Nowy folder...")), new BMessage(MSG_NEW_FOLDER),
        IconMenuItem::IconForAction(MICON_NEW_FOLDER), 'N'));
    fileMenu->AddItem(new IconMenuItem(TR(TR("Szukaj w systemie (BFS)...")), new BMessage(MSG_BFS_QUERY),
        IconMenuItem::IconForAction(MICON_SORT), 'F', B_SHIFT_KEY));
    fileMenu->AddItem(new IconMenuItem(TR(TR("Właściwości...")), new BMessage(MSG_PROPERTIES),
        IconMenuItem::IconForAction(MICON_PROPERTIES), 'I'));
    fileMenu->AddSeparatorItem();
    fileMenu->AddItem(new IconMenuItem(TR("Zamknij"), new BMessage(B_QUIT_REQUESTED),
        IconMenuItem::IconForAction(MICON_QUIT), 'Q'));
    fMenuBar->AddItem(fileMenu);

    BMenu* editMenu = new BMenu(TR("Edycja"));
    editMenu->AddItem(new IconMenuItem(TR("Zaznacz wszystko"), new BMessage(MSG_SELECT_ALL),
        IconMenuItem::IconForAction(MICON_SELECT_ALL), 'A'));
    editMenu->AddItem(new IconMenuItem(TR("Zaznacz według wzorca..."), new BMessage(MSG_SELECT_PATTERN),
        IconMenuItem::IconForAction(MICON_SELECT_ALL), 'S'));
    editMenu->AddItem(new IconMenuItem(TR("Odwróć zaznaczenie"), new BMessage(MSG_INVERT_SEL),
        IconMenuItem::IconForAction(MICON_SELECT_ALL)));
    editMenu->AddSeparatorItem();
    editMenu->AddItem(new IconMenuItem(TR(TR("Wytnij")), new BMessage(MSG_CUT),
        IconMenuItem::IconForAction(MICON_CUT), 'X'));
    editMenu->AddItem(new IconMenuItem(TR(TR("Kopiuj")), new BMessage(MSG_COPY),
        IconMenuItem::IconForAction(MICON_COPY), 'C'));
    editMenu->AddItem(new IconMenuItem(TR(TR("Wklej")), new BMessage(MSG_PASTE),
        IconMenuItem::IconForAction(MICON_PASTE), 'V'));
    editMenu->AddSeparatorItem();
    editMenu->AddItem(new IconMenuItem(TR(TR("Kopiuj do drugiego panelu (F5)")), new BMessage(MSG_COPY_TO_OTHER),
        IconMenuItem::IconForAction(MICON_TO_OTHER)));
    editMenu->AddItem(new IconMenuItem(TR(TR("Przenieś do drugiego panelu (F6)")), new BMessage(MSG_MOVE_TO_OTHER),
        IconMenuItem::IconForAction(MICON_TO_OTHER)));
    editMenu->AddSeparatorItem();
    editMenu->AddItem(new IconMenuItem(TR(TR("Zmień nazwę...")), new BMessage(MSG_RENAME),
        IconMenuItem::IconForAction(MICON_RENAME), 'E'));
    editMenu->AddItem(new IconMenuItem(TR("Masowa zmiana nazw..."), new BMessage(MSG_BULK_RENAME),
        IconMenuItem::IconForAction(MICON_RENAME)));
    editMenu->AddItem(new IconMenuItem(TR("Konfiguruj własne akcje..."), new BMessage(MSG_CUSTOM_ACTIONS),
        IconMenuItem::IconForAction(MICON_RENAME)));
    editMenu->AddItem(new IconMenuItem(TR(TR("Przenieś do Kosza")), new BMessage(MSG_TRASH),
        IconMenuItem::IconForAction(MICON_TRASH)));
    fMenuBar->AddItem(editMenu);

    BMenu* viewMenu = new BMenu(TR("Widok"));
    fDualPaneItem = new IconMenuItem(TR("Tryb dwupanelowy (F3)"), new BMessage(MSG_TOGGLE_DUAL),
        IconMenuItem::IconForAction(MICON_DUAL_PANE));
    fDualPaneItem->SetMarked(fDualPane);
    viewMenu->AddItem(fDualPaneItem);

    fCompareDirsItem = new IconMenuItem(TR("Porównaj katalogi"), new BMessage(MSG_COMPARE_DIRS),
        IconMenuItem::IconForAction(MICON_DUAL_PANE));
    fCompareDirsItem->SetEnabled(fDualPane);
    viewMenu->AddItem(fCompareDirsItem);
    fSyncDirsItem = new IconMenuItem(TR("Synchronizuj katalogi..."), new BMessage(MSG_SYNC_DIRS),
        IconMenuItem::IconForAction(MICON_DUAL_PANE));
    fSyncDirsItem->SetEnabled(fDualPane);
    viewMenu->AddItem(fSyncDirsItem);

    fToolBarItem = new IconMenuItem(TR("Pasek narzędzi"), new BMessage(MSG_TOGGLE_TOOLBAR), IconMenuItem::IconForAction(MICON_TOOLBAR));
    fToolBarItem->SetMarked(fShowToolBar);
    viewMenu->AddItem(fToolBarItem);

    BMenu* sbStartMenu = new BMenu(TR("Domyślna zakładka boczna"));
    fSbStartPlacesItem = new IconMenuItem(TR("Miejsca"), new BMessage(MSG_SB_START_PLACES), SystemIcons::GetHomeIcon(16));
    fSbStartPlacesItem->SetMarked(!fStartWithTree);
    fSbStartTreeItem = new IconMenuItem(TR("Drzewo katalogów"), new BMessage(MSG_SB_START_TREE), IconMenuItem::IconForAction(MICON_NEW_FOLDER));
    fSbStartTreeItem->SetMarked(fStartWithTree);
    sbStartMenu->AddItem(fSbStartPlacesItem);
    sbStartMenu->AddItem(fSbStartTreeItem);
    viewMenu->AddItem(new IconMenuItem(sbStartMenu, IconMenuItem::IconForAction(MICON_NEW_FOLDER)));

    BMenu* tbSizeMenu = new BMenu(TR("Rozmiar ikon paska"));
    fTb16Item = new BMenuItem(TR("Małe (16 px)"), new BMessage(MSG_TB_ICON_16));
    fTb16Item->SetMarked(fToolBarIconSize == 16);
    fTb24Item = new BMenuItem(TR("Średnie (24 px)"), new BMessage(MSG_TB_ICON_24));
    fTb24Item->SetMarked(fToolBarIconSize == 24);
    fTb32Item = new BMenuItem(TR("Duże (32 px)"), new BMessage(MSG_TB_ICON_32));
    fTb32Item->SetMarked(fToolBarIconSize == 32);
    tbSizeMenu->AddItem(fTb16Item);
    tbSizeMenu->AddItem(fTb24Item);
    tbSizeMenu->AddItem(fTb32Item);
    viewMenu->AddItem(new IconMenuItem(tbSizeMenu, IconMenuItem::IconForAction(MICON_TOOLBAR)));
    viewMenu->AddSeparatorItem();
    viewMenu->AddItem(new IconMenuItem(TR("Lista szczegółowa"), new BMessage(MSG_VIEW_LIST),
        IconMenuItem::IconForAction(MICON_VIEW_LIST), '1'));
    viewMenu->AddItem(new IconMenuItem(TR("Ikony"), new BMessage(MSG_VIEW_ICONS),
        IconMenuItem::IconForAction(MICON_VIEW_ICONS), '2'));
    viewMenu->AddSeparatorItem();

    BMenu* startViewMenu = new BMenu(TR("Widok startowy"));
    fStartListItem = new IconMenuItem(TR("Lista szczegółowa"), new BMessage(MSG_START_LIST),
        IconMenuItem::IconForAction(MICON_VIEW_LIST));
    fStartListItem->SetMarked(!fStartWithIcons);
    fStartIconsItem = new IconMenuItem(TR("Siatka ikon (katalogi/ikony)"), new BMessage(MSG_START_ICONS),
        IconMenuItem::IconForAction(MICON_VIEW_ICONS));
    fStartIconsItem->SetMarked(fStartWithIcons);
    startViewMenu->AddItem(fStartListItem);
    startViewMenu->AddItem(fStartIconsItem);
    viewMenu->AddItem(new IconMenuItem(startViewMenu, IconMenuItem::IconForAction(MICON_VIEW_ICONS)));
    fRestoreSessionItem = new IconMenuItem(TR("Przywracaj poprzednią sesję"), new BMessage(MSG_RESTORE_SESSION),
        IconMenuItem::IconForAction(MICON_NEW_TAB));
    fRestoreSessionItem->SetMarked(fRestoreSession);
    viewMenu->AddItem(fRestoreSessionItem);
    viewMenu->AddSeparatorItem();

    BMenu* sortMenu = new BMenu(TR("Sortuj według"));
    fSortNameItem = new BMenuItem(TR("Nazwa"), new BMessage(MSG_SORT_NAME));
    fSortNameItem->SetMarked(fSortMode == SORT_BY_NAME);
    fSortSizeItem = new BMenuItem(TR("Rozmiar"), new BMessage(MSG_SORT_SIZE));
    fSortSizeItem->SetMarked(fSortMode == SORT_BY_SIZE);
    fSortTypeItem = new BMenuItem(TR("Typ pliku (MIME)"), new BMessage(MSG_SORT_TYPE));
    fSortTypeItem->SetMarked(fSortMode == SORT_BY_TYPE);
    fSortDateItem = new BMenuItem(TR("Data modyfikacji"), new BMessage(MSG_SORT_DATE));
    fSortDateItem->SetMarked(fSortMode == SORT_BY_DATE);
    fSortDescItem = new BMenuItem(TR("Malejąco"), new BMessage(MSG_SORT_DESC));
    fSortDescItem->SetMarked(fSortDescending);
    fFoldersFirstItem = new BMenuItem(TR("Katalogi na początku"), new BMessage(MSG_FOLDERS_FIRST));
    fFoldersFirstItem->SetMarked(fFoldersFirst);

    sortMenu->AddItem(fSortNameItem);
    sortMenu->AddItem(fSortSizeItem);
    sortMenu->AddItem(fSortTypeItem);
    sortMenu->AddItem(fSortDateItem);
    sortMenu->AddSeparatorItem();
    sortMenu->AddItem(fSortDescItem);
    sortMenu->AddSeparatorItem();
    sortMenu->AddItem(fFoldersFirstItem);
    viewMenu->AddItem(new IconMenuItem(sortMenu, IconMenuItem::IconForAction(MICON_SORT)));
    viewMenu->AddSeparatorItem();

    fHiddenMenuItem = new IconMenuItem(TR("Pokaż ukryte pliki"), new BMessage(MSG_TOGGLE_HIDDEN),
        IconMenuItem::IconForAction(MICON_HIDDEN), 'H');
    fHiddenMenuItem->SetMarked(fShowHidden);
    viewMenu->AddItem(fHiddenMenuItem);

    fThumbnailsItem = new IconMenuItem(TR("Pokazuj miniatury obrazów"), new BMessage(MSG_TOGGLE_THUMBS),
        IconMenuItem::IconForAction(MICON_VIEW_ICONS));
    fThumbnailsItem->SetMarked(fShowThumbnails);
    viewMenu->AddItem(fThumbnailsItem);

    viewMenu->AddItem(new IconMenuItem(TR("Filtruj pliki..."), new BMessage(MSG_TOGGLE_FILTER),
        IconMenuItem::IconForAction(MICON_SORT), 'F'));
    viewMenu->AddItem(new IconMenuItem(TR("Edytuj ścieżkę"), new BMessage(MSG_EDIT_PATH),
        IconMenuItem::IconForAction(MICON_RENAME), 'L'));
    viewMenu->AddItem(new IconMenuItem(TR("Odśwież zawartość"), new BMessage('rfrp'),
        SystemIcons::LoadFromTrackerRes("R_ResUpNav", 16), 'R'));
    fMenuBar->AddItem(viewMenu);

    fBookmarksMenu = new BMenu(TR("Zakładki"));
    _RebuildBookmarksMenu();
    fMenuBar->AddItem(fBookmarksMenu);

    BMenu* langMenu = new BMenu(TR("Język / Language"));
    struct LangOpt { const char* code; const char* name; };
    LangOpt lopts[] = {
        { "auto", TR("Automatyczny (System)") },
        { "pl", "Polski" },
        { "en", "English" },
        { "de", "Deutsch" },
        { "fr", "Français" },
        { "es", "Español" }
    };
    for (int i = 0; i < 6; i++) {
        BMessage* lm = new BMessage('slng');
        lm->AddString("code", lopts[i].code);
        BMenuItem* li = new BMenuItem(lopts[i].name, lm);
        li->SetMarked(Lang::SettingCode() == lopts[i].code);
        langMenu->AddItem(li);
    }
    viewMenu->AddSeparatorItem();
    viewMenu->AddItem(new IconMenuItem(langMenu, IconMenuItem::IconForAction(MICON_HIDDEN)));

    BMenu* helpMenu = new BMenu(TR("Pomoc"));
    helpMenu->AddItem(new IconMenuItem(TR("O programie BeManFM..."), new BMessage(B_ABOUT_REQUESTED),
        SystemIcons::LoadFromApp("application/x-vnd.BeManFM", 16)));
    helpMenu->SetTargetForItems(be_app);
    fMenuBar->AddItem(helpMenu);


    fMenuBar->SetTargetForItems(this);
    for (int32 i = 0; i < fMenuBar->CountItems(); i++) {
        BMenu* sub = fMenuBar->SubmenuAt(i);
        if (sub != nullptr && i < fMenuBar->CountItems() - 1)
            sub->SetTargetForItems(this);
    }
}

void MainWindow::_RebuildBookmarksMenu()
{
    if (fBookmarksMenu == nullptr) return;
    while (fBookmarksMenu->CountItems() > 0)
        delete fBookmarksMenu->RemoveItem((int32)0);

    fBookmarksMenu->AddItem(new IconMenuItem(TR("Dodaj bieżący katalog"),
        new BMessage(MSG_ADD_BOOKMARK), IconMenuItem::IconForAction(MICON_NEW_FOLDER), 'D'));

    if (!fBookmarks.empty()) {
        fBookmarksMenu->AddSeparatorItem();
        for (size_t i = 0; i < fBookmarks.size(); i++) {
            BMessage* openMsg = new BMessage(MSG_OPEN_BOOKMARK);
            openMsg->AddRef("refs", &fBookmarks[i]);
            BPath p(&fBookmarks[i]);
            fBookmarksMenu->AddItem(new IconMenuItem(p.Path(), openMsg, IconMenuItem::IconForRef(fBookmarks[i])));
        }
        fBookmarksMenu->AddSeparatorItem();
        BMenu* delMenu = new BMenu(TR("Usuń zakładkę"));
        for (size_t i = 0; i < fBookmarks.size(); i++) {
            BMessage* delMsg = new BMessage(MSG_DEL_BOOKMARK);
            delMsg->AddInt32("index", (int32)i);
            delMenu->AddItem(new IconMenuItem(fBookmarks[i].name, delMsg, IconMenuItem::IconForAction(MICON_QUIT)));
        }
        delMenu->SetTargetForItems(this);
        fBookmarksMenu->AddItem(new IconMenuItem(delMenu, IconMenuItem::IconForAction(MICON_QUIT)));
    }
    fBookmarksMenu->SetTargetForItems(this);
}

void MainWindow::_ShowBookmarksMenu(BPoint screenWhere)
{
    BPopUpMenu* menu = new BPopUpMenu("bookmarks", false, false);
    menu->AddItem(new IconMenuItem(TR("Dodaj bieżący katalog do zakładek"),
        new BMessage(MSG_ADD_BOOKMARK), IconMenuItem::IconForAction(MICON_NEW_FOLDER)));

    if (!fBookmarks.empty()) {
        menu->AddSeparatorItem();
        for (size_t i = 0; i < fBookmarks.size(); i++) {
            BMessage* openMsg = new BMessage(MSG_OPEN_BOOKMARK);
            openMsg->AddRef("refs", &fBookmarks[i]);
            BPath p(&fBookmarks[i]);
            menu->AddItem(new IconMenuItem(p.Path(), openMsg, IconMenuItem::IconForRef(fBookmarks[i])));
        }
        menu->AddSeparatorItem();
        BMenu* delMenu = new BMenu(TR("Usuń zakładkę"));
        for (size_t i = 0; i < fBookmarks.size(); i++) {
            BMessage* delMsg = new BMessage(MSG_DEL_BOOKMARK);
            delMsg->AddInt32("index", (int32)i);
            delMenu->AddItem(new BMenuItem(fBookmarks[i].name, delMsg));
        }
        delMenu->SetTargetForItems(this);
        menu->AddItem(delMenu);
    }
    menu->SetTargetForItems(this);
    menu->Go(screenWhere, true, true, true);
}

void MainWindow::_ShowContextMenu(BPoint screenWhere)
{
    BPopUpMenu* menu = new BPopUpMenu("context", false, false);
    auto refs = fActivePane->SelectedRefs();
    entry_ref curDir = fActivePane->CurrentDir();
    bool inTrash = FileOps::IsInTrash(curDir);

    if (!refs.empty()) {
        menu->AddItem(new IconMenuItem(TR("Otwórz"), new BMessage(MSG_PANE_INVOKED),
            IconMenuItem::IconForRef(refs[0])));
        menu->AddItem(new IconMenuItem(TR("Szybki podgląd (Spacja)"), new BMessage(MSG_QUICK_PREVIEW),
            IconMenuItem::IconForAction(MICON_HIDDEN)));

        BMenu* openWithMenu = new BMenu(TR("Otwórz za pomocą"));
        char mimeStr[B_MIME_TYPE_LENGTH];
        MimeHelper::DetectMime(refs[0], mimeStr, sizeof(mimeStr));
        BMimeType mime(mimeStr);
        BMessage apps;
        if (mime.GetSupportingApps(&apps) == B_OK) {
            const char* sig;
            for (int32 i = 0; apps.FindString("applications", i, &sig) == B_OK; i++) {
                entry_ref appRef;
                if (be_roster->FindApp(sig, &appRef) == B_OK) {
                    BMessage* appMsg = new BMessage(MSG_OPEN_WITH);
                    appMsg->AddString("sig", sig);
                    openWithMenu->AddItem(new IconMenuItem(appRef.name, appMsg,
                        IconMenuItem::IconForRef(appRef)));
                }
            }
        }
        if (openWithMenu->CountItems() == 0) {
            BMenuItem* emptyItem = new BMenuItem(TR("(brak skojarzonych aplikacji)"), nullptr);
            emptyItem->SetEnabled(false);
            openWithMenu->AddItem(emptyItem);
        }
        openWithMenu->SetTargetForItems(this);
        menu->AddItem(new IconMenuItem(openWithMenu,
            IconMenuItem::IconForMime("application/x-vnd.Be-elfexecutable")));
        menu->AddSeparatorItem();

        if (fDualPane) {
            menu->AddItem(new IconMenuItem(TR("Kopiuj do drugiego panelu (F5)"), new BMessage(MSG_COPY_TO_OTHER), IconMenuItem::IconForAction(MICON_TO_OTHER)));
            menu->AddItem(new IconMenuItem(TR("Przenieś do drugiego panelu (F6)"), new BMessage(MSG_MOVE_TO_OTHER), IconMenuItem::IconForAction(MICON_TO_OTHER)));
            if (!inTrash)
                menu->AddItem(new IconMenuItem(TR("Utwórz dowiązanie w drugim panelu"), new BMessage(MSG_LINK_TO_OTHER), IconMenuItem::IconForAction(MICON_TO_OTHER)));
            menu->AddSeparatorItem();
        }

        if (inTrash) {
            menu->AddItem(new IconMenuItem(TR("Przywróć z Kosza"), new BMessage(MSG_RESTORE),
                SystemIcons::LoadFromTrackerRes("R_ResForwNav", 16)));
            menu->AddItem(new IconMenuItem(TR("Usuń trwale"), new BMessage(MSG_DELETE_PERM),
                IconMenuItem::IconForAction(MICON_QUIT)));
        } else {
            menu->AddItem(new IconMenuItem(TR("Wytnij"), new BMessage(MSG_CUT), IconMenuItem::IconForAction(MICON_CUT)));
            menu->AddItem(new IconMenuItem(TR("Kopiuj"), new BMessage(MSG_COPY), IconMenuItem::IconForAction(MICON_COPY)));
            menu->AddItem(new IconMenuItem(TR("Kopiuj ścieżkę"), new BMessage(MSG_COPY_PATH), IconMenuItem::IconForAction(MICON_COPY)));
            menu->AddItem(new IconMenuItem(TR("Utwórz dowiązanie symboliczne"), new BMessage(MSG_MAKE_SYMLINK), IconMenuItem::IconForAction(MICON_NEW_FOLDER)));
            menu->AddItem(new IconMenuItem(TR("Zmień nazwę..."), new BMessage(MSG_RENAME), IconMenuItem::IconForAction(MICON_RENAME)));
            menu->AddItem(new IconMenuItem(TR("Przenieś do Kosza"), new BMessage(MSG_TRASH),
                IconMenuItem::IconForAction(MICON_TRASH)));
            menu->AddItem(new IconMenuItem(TR("Usuń trwale (pomiń Kosz)"), new BMessage(MSG_DELETE_PERM),
                IconMenuItem::IconForAction(MICON_QUIT)));
        }
        if (!inTrash) {
            if (!ArchiveHelper::AvailableFormats().empty()) {
                menu->AddItem(new IconMenuItem(TR("Spakuj do archiwum..."), new BMessage('arcd'),
                    IconMenuItem::IconForMime("application/zip")));
            }
            if (refs.size() == 1 && ArchiveHelper::IsArchiveFile(refs[0].name)) {
                menu->AddItem(new IconMenuItem(TR("Rozpakuj..."), new BMessage('xard'),
                    IconMenuItem::IconForMime("application/zip")));
            }
            if (refs.size() == 1) {
                BEntry selE(&refs[0], true);
                if (selE.InitCheck() == B_OK && !selE.IsDirectory()) {
                    BString nm(refs[0].name);
                    if (nm.EndsWith(".001")) {
                        menu->AddItem(new IconMenuItem(TR("Scal części pliku (.001)..."), new BMessage(MSG_COMBINE_FILE),
                            IconMenuItem::IconForAction(MICON_COPY)));
                    } else {
                        menu->AddItem(new IconMenuItem(TR("Podziel plik na części..."), new BMessage(MSG_SPLIT_FILE),
                            IconMenuItem::IconForAction(MICON_CUT)));
                    }
                }
            }
        }
        menu->AddSeparatorItem();
    }

    if (!inTrash) {
        // Podmenu TR("Nowy") (jak w systemowym Trackerze: Nowy folder + szablony z Tracker New Templates!)
        BMenu* newMenu = new BMenu(TR("Nowy"));
        newMenu->AddItem(new IconMenuItem(TR("Nowy folder..."), new BMessage(MSG_NEW_FOLDER),
            IconMenuItem::IconForMime("application/x-vnd.Be-directory")));

        BPath tplPath;
        if (find_directory(B_USER_SETTINGS_DIRECTORY, &tplPath) == B_OK) {
            tplPath.Append("Tracker/Tracker New Templates");
            BDirectory tplDir(tplPath.Path());
            if (tplDir.InitCheck() == B_OK) {
                bool addedSep = false;
                BEntry tplEntry;
                while (tplDir.GetNextEntry(&tplEntry) == B_OK) {
                    entry_ref tplRef;
                    if (tplEntry.GetRef(&tplRef) != B_OK || tplRef.name[0] == '.') continue;
                    if (!addedSep) {
                        newMenu->AddSeparatorItem();
                        addedSep = true;
                    }
                    BMessage* tplMsg = new BMessage(MSG_NEW_FROM_TPL);
                    tplMsg->AddRef("refs", &tplRef);
                    newMenu->AddItem(new IconMenuItem(tplRef.name, tplMsg,
                        IconMenuItem::IconForRef(tplRef)));
                }
            }
        }
        newMenu->SetTargetForItems(this);
        menu->AddItem(new IconMenuItem(newMenu,
            IconMenuItem::IconForMime("application/x-vnd.Be-directory")));

        BMenuItem* pasteItem = new IconMenuItem(TR("Wklej"), new BMessage(MSG_PASTE), IconMenuItem::IconForAction(MICON_PASTE));
        pasteItem->SetEnabled(!fClipboardRefs.empty());
        menu->AddItem(pasteItem);
        menu->AddSeparatorItem();
    }

    entry_ref termRef;
    BBitmap* termIcon = (be_roster->FindApp("application/x-vnd.Haiku-Terminal", &termRef) == B_OK)
        ? IconMenuItem::IconForRef(termRef) : nullptr;
    menu->AddItem(new IconMenuItem(TR("Otwórz Terminal tutaj"), new BMessage(MSG_OPEN_TERMINAL), termIcon));

    auto customActs = CustomActions::Load();
    bool addedCustomSep = false;
    for (size_t i = 0; i < customActs.size(); i++) {
        if (customActs[i].name.Length() == 0 || customActs[i].command.Length() == 0) continue;
        if (CustomActions::MatchesSelection(customActs[i], refs, curDir)) {
            if (!addedCustomSep) { menu->AddSeparatorItem(); addedCustomSep = true; }
            BMessage* am = new BMessage(MSG_RUN_CUSTOM_ACT);
            am->AddInt32("index", (int32)i);
            menu->AddItem(new IconMenuItem(customActs[i].name.String(), am, termIcon));
        }
    }

    menu->AddSeparatorItem();
    menu->AddItem(new IconMenuItem(TR("Właściwości..."), new BMessage(MSG_PROPERTIES),
        IconMenuItem::IconForRef(refs.empty() ? curDir : refs[0])));

    menu->SetTargetForItems(this);
    menu->Go(screenWhere, true, true, true);
}

void MainWindow::DispatchMessage(BMessage* message, BHandler* target)
{
    if (message->what == B_KEY_DOWN) {
        int32 rawChar = 0;
        int32 key = 0;
        int32 modifiers = 0;
        message->FindInt32("modifiers", &modifiers);
        if (message->FindInt32("raw_char", &rawChar) == B_OK) {
            if ((modifiers & B_OPTION_KEY) && rawChar == B_LEFT_ARROW) {
                fActivePane->GoBack();
                return;
            }
            if ((modifiers & B_OPTION_KEY) && rawChar == B_RIGHT_ARROW) {
                fActivePane->GoForward();
                return;
            }
            if (rawChar == B_ESCAPE && dynamic_cast<BTextView*>(target) != nullptr) {
                BView* tv = dynamic_cast<BView*>(target);
                if (tv != nullptr && tv->Parent() != nullptr && strcmp(tv->Parent()->Name(), "filter_input") == 0) {
                    PostMessage(MSG_PANE_FILTER_CLR, fActivePane);
                    return;
                }
                if (tv != nullptr && tv->Parent() != nullptr && strcmp(tv->Parent()->Name(), "path") == 0) {
                    fActivePane->ShowBreadcrumbs();
                    return;
                }
            }
            if (dynamic_cast<BTextView*>(target) == nullptr
                && !(modifiers & (B_COMMAND_KEY | B_CONTROL_KEY | B_OPTION_KEY))
                && rawChar >= 32 && rawChar != B_DELETE && rawChar != B_SPACE) {
                BView* targetView = dynamic_cast<BView*>(target);
                if (targetView != nullptr && fActivePane != nullptr && fActivePane->ContainsView(targetView)) {
                    const char* bytes = nullptr;
                    if (message->FindString("bytes", &bytes) == B_OK && bytes != nullptr) {
                        fActivePane->StartFilterWithChar(bytes, strlen(bytes));
                        return;
                    }
                }
            }
            if ((modifiers & (B_COMMAND_KEY | B_CONTROL_KEY))
                && dynamic_cast<BTextView*>(target) == nullptr
                && (rawChar == '+' || rawChar == '=' || rawChar == '-' || rawChar == '0')) {
                int32 nextSz = (rawChar == '0') ? 48 : (fGridIconSize + (rawChar == '-' ? -8 : 8));
                nextSz = std::max((int32)24, std::min((int32)128, nextSz));
                if (nextSz != fGridIconSize) {
                    fGridIconSize = nextSz;
                    if (fGridZoomSlider != nullptr) fGridZoomSlider->SetValue(fGridIconSize);
                    fLeftPane->SetGridIconSize(fGridIconSize);
                    fRightPane->SetGridIconSize(fGridIconSize);
                    _SaveSettings();
                }
                return;
            }
            if (rawChar == B_SPACE && dynamic_cast<BTextView*>(target) == nullptr) {
                PostMessage(MSG_QUICK_PREVIEW);
                return;
            }
            if (rawChar == B_DELETE && dynamic_cast<BTextView*>(target) == nullptr) {
                if (modifiers & B_SHIFT_KEY) PostMessage(MSG_DELETE_PERM);
                else PostMessage(MSG_DELETE_ASK);
                return;
            }
            if (rawChar == B_FUNCTION_KEY && message->FindInt32("key", &key) == B_OK) {
                if (key == B_F2_KEY) { PostMessage(MSG_RENAME); return; }
                if (key == B_F3_KEY) { PostMessage(MSG_TOGGLE_DUAL); return; }
                if (key == B_F5_KEY && fDualPane) { PostMessage(MSG_COPY_TO_OTHER); return; }
                if (key == B_F6_KEY && fDualPane) { PostMessage(MSG_MOVE_TO_OTHER); return; }
                if (key == B_F7_KEY) { PostMessage(MSG_NEW_FOLDER); return; }
            }
        }
    }

    if (message->what == B_MOUSE_DOWN) {
        BView* targetView = dynamic_cast<BView*>(target);
        FilePane* clickedPane = nullptr;
        if (fLeftPane->ContainsView(targetView)) clickedPane = fLeftPane;
        else if (fDualPane && fRightPane->ContainsView(targetView)) clickedPane = fRightPane;

        if (clickedPane != nullptr) {
            if (clickedPane != fActivePane) _SetActivePane(clickedPane);

            int32 buttons = 0;
            BPoint screenWhere;
            if (message->FindInt32("buttons", &buttons) == B_OK
                && (buttons & B_TERTIARY_MOUSE_BUTTON)
                && message->FindPoint("screen_where", &screenWhere) == B_OK) {
                if (!clickedPane->IsIconView()) {
                    BRow* row = clickedPane->ListRowAtScreen(screenWhere);
                    FileRow* fRow = dynamic_cast<FileRow*>(row);
                    if (fRow != nullptr && fRow->IsDir()) {
                        clickedPane->AddTab(fRow->Ref(), false);
                        return;
                    }
                }
            }

            if (message->FindInt32("buttons", &buttons) == B_OK
                && (buttons & B_SECONDARY_MOUSE_BUTTON)
                && message->FindPoint("screen_where", &screenWhere) == B_OK) {
                if (!clickedPane->IsIconView()) {
                    BRow* row = clickedPane->ListRowAtScreen(screenWhere);
                    if (row != nullptr && !row->IsSelected()) clickedPane->SelectSingleListRow(row);
                }
                _ShowContextMenu(screenWhere);
                return;
            }
        }
    }
    BWindow::DispatchMessage(message, target);
    if (message->what == B_MOUSE_UP || message->what == B_KEY_DOWN) {
        _UpdateStatusBar();
    }
}

void MainWindow::MessageReceived(BMessage* message)
{
    switch (message->what) {
        case B_NODE_MONITOR: {
            int32 opcode = 0;
            if (message->FindInt32("opcode", &opcode) == B_OK
                && (opcode == B_DEVICE_MOUNTED || opcode == B_DEVICE_UNMOUNTED)) {
                fPlacesList->MakeEmpty();
                _PopulatePlaces();
            } else {
                _RefreshTrashIcons();
            }
            break;
        }
        case MSG_TB_ICON_16: _SetToolbarIconSize(16); break;
        case MSG_TB_ICON_24: _SetToolbarIconSize(24); break;
        case MSG_TB_ICON_32: _SetToolbarIconSize(32); break;
        case MSG_SIDEBAR_TAB: {
            int32 idx = 0;
            if (message->FindInt32("index", &idx) == B_OK) {
                fShowTree = (idx == 1);
                if (fSidebarCards != nullptr) fSidebarCards->SetVisibleItem(idx);
                if (fShowTree) {
                    if (fDirTree->FullListCountItems() == 0) fDirTree->InitRoot("/", "/");
                    entry_ref cur = fActivePane->CurrentDir();
                    BPath p(&cur);
                    if (p.InitCheck() == B_OK) fDirTree->SelectPath(p.Path());
                }
                _SaveSettings();
            }
            break;
        }
        case MSG_SB_START_PLACES:
            fStartWithTree = false;
            fSbStartPlacesItem->SetMarked(true);
            fSbStartTreeItem->SetMarked(false);
            _SaveSettings();
            break;
        case MSG_SB_START_TREE:
            fStartWithTree = true;
            fSbStartPlacesItem->SetMarked(false);
            fSbStartTreeItem->SetMarked(true);
            _SaveSettings();
            break;
        case MSG_TOGGLE_TOOLBAR:
            fShowToolBar = !fShowToolBar;
            fToolBarItem->SetMarked(fShowToolBar);
            if (fShowToolBar) fToolBar->Show();
            else fToolBar->Hide();
            _SaveSettings();
            break;
        case MSG_PANE_ACTIVATED: {
            void* ptr = nullptr;
            if (message->FindPointer("pane", &ptr) == B_OK && ptr == fActivePane)
                _SetActivePane(fActivePane);
            break;
        }
        case MSG_PANE_MID_CLICK: {
            entry_ref ref;
            if (message->FindRef("refs", &ref) == B_OK) fActivePane->AddTab(ref, false);
            break;
        }
        case MSG_NEW_TAB: {
            entry_ref targetRef = fActivePane->CurrentDir();
            auto sel = fActivePane->SelectedRefs();
            if (!sel.empty()) {
                BEntry e(&sel[0], true);
                if (e.InitCheck() == B_OK && e.IsDirectory())
                    targetRef = sel[0];
            }
            fActivePane->AddTab(targetRef, true);
            break;
        }
        case MSG_CLOSE_TAB:
            fActivePane->CloseCurrentTab();
            break;
        case MSG_GO_HOME: {
            if (fActivePane->IsCurrentTabTemp()) fActivePane->CloseCurrentTab();
            BPath homePath;
            if (find_directory(B_USER_DIRECTORY, &homePath) == B_OK)
                fActivePane->LoadDirectory(homePath.Path());
            break;
        }
        case MSG_ADD_BOOKMARK: {
            entry_ref cur = fActivePane->CurrentDir();
            bool exists = false;
            for (const auto& r : fBookmarks) if (r == cur) { exists = true; break; }
            if (!exists) {
                fBookmarks.push_back(cur);
                _SaveBookmarks();
                _RebuildBookmarksMenu();
                fPlacesList->MakeEmpty();
                _PopulatePlaces();
            }
            break;
        }
        case MSG_SHOW_BOOKMARKS: {
            BView* btn = FindView("tb_bm_list");
            BPoint pt = btn != nullptr ? btn->ConvertToScreen(BPoint(0, btn->Bounds().Height())) : Frame().LeftTop();
            _ShowBookmarksMenu(pt);
            break;
        }
        case MSG_OPEN_BOOKMARK: {
            entry_ref ref;
            if (message->FindRef("refs", &ref) == B_OK)
                fActivePane->LoadDirectory(ref);
            break;
        }
        case MSG_DEL_BOOKMARK: {
            int32 idx = -1;
            if (message->FindInt32("index", &idx) == B_OK && idx >= 0 && idx < (int32)fBookmarks.size()) {
                fBookmarks.erase(fBookmarks.begin() + idx);
                _SaveBookmarks();
                _RebuildBookmarksMenu();
                fPlacesList->MakeEmpty();
                _PopulatePlaces();
            }
            break;
        }
        case MSG_PANE_INVOKED: PostMessage(MSG_PANE_INVOKED, fActivePane); break;
        case MSG_PANE_CONTEXT: {
            BPoint where;
            if (message->FindPoint("where", &where) == B_OK) _ShowContextMenu(where);
            break;
        }
        case MSG_TOGGLE_DUAL: {
            fDualPane = !fDualPane;
            fDualPaneItem->SetMarked(fDualPane);
            if (fCompareDirsItem != nullptr) fCompareDirsItem->SetEnabled(fDualPane);
            if (fSyncDirsItem != nullptr) fSyncDirsItem->SetEnabled(fDualPane);
            if (fSyncToolBtn != nullptr) fSyncToolBtn->SetEnabled(fDualPane);
            if (fDualPane) {
                if (fPanesSplit != nullptr) {
                    fPanesSplit->SetSplitterSize(5);
                    fPanesSplit->SetItemCollapsed(1, false);
                }
                fRightPane->Show();
                _SetActivePane(fActivePane);
            } else {
                fRightPane->Hide();
                if (fPanesSplit != nullptr) {
                    fPanesSplit->SetItemCollapsed(1, true);
                    fPanesSplit->SetSplitterSize(0);
                }
                _SetActivePane(fLeftPane);
            }
            _SaveSettings();
            break;
        }
        case MSG_SYNC_DIRS: {
            if (fDualPane) {
                DirSyncWindow* sw = new DirSyncWindow(fLeftPane->CurrentDir(), fRightPane->CurrentDir(), fShowHidden, BMessenger(this));
                sw->CenterIn(Frame());
                sw->Show();
            }
            break;
        }
        case MSG_COMPARE_DIRS: {
            if (!fDualPane) break;
            struct CmpStat { off_t size; time_t mtime; bool isDir; };
            auto scanDir = [&](const entry_ref& dirRef) {
                std::map<BString, CmpStat> out;
                BPath p(&dirRef);
                DIR* d = (p.InitCheck() == B_OK) ? opendir(p.Path()) : nullptr;
                if (d == nullptr) return out;
                struct dirent* dp = nullptr;
                while ((dp = readdir(d)) != nullptr) {
                    if (dp->d_name[0] == '\0' || strcmp(dp->d_name, ".") == 0 || strcmp(dp->d_name, "..") == 0)
                        continue;
                    if (!fShowHidden && dp->d_name[0] == '.')
                        continue;
                    BPath full(p.Path(), dp->d_name);
                    struct stat st;
                    if (stat(full.Path(), &st) == 0)
                        out[BString(dp->d_name)] = { st.st_size, st.st_mtime, S_ISDIR(st.st_mode) };
                }
                closedir(d);
                return out;
            };

            auto leftMap = scanDir(fLeftPane->CurrentDir());
            auto rightMap = scanDir(fRightPane->CurrentDir());
            std::vector<BString> selLeft, selRight;

            for (const auto& kv : leftMap) {
                auto it = rightMap.find(kv.first);
                if (it == rightMap.end()) {
                    selLeft.push_back(kv.first);
                } else if (kv.second.isDir != it->second.isDir) {
                    selLeft.push_back(kv.first);
                } else if (!kv.second.isDir) {
                    if (kv.second.size != it->second.size || kv.second.mtime > it->second.mtime + 2)
                        selLeft.push_back(kv.first);
                }
            }
            for (const auto& kv : rightMap) {
                auto it = leftMap.find(kv.first);
                if (it == leftMap.end()) {
                    selRight.push_back(kv.first);
                } else if (kv.second.isDir != it->second.isDir) {
                    selRight.push_back(kv.first);
                } else if (!kv.second.isDir) {
                    if (kv.second.size != it->second.size || kv.second.mtime > it->second.mtime + 2)
                        selRight.push_back(kv.first);
                }
            }

            fLeftPane->SelectByNames(selLeft);
            fRightPane->SelectByNames(selRight);
            _UpdateStatusBar();

            if (selLeft.empty() && selRight.empty()) {
                (new BAlert(TR("Porównaj katalogi"),
                    TR("Oba katalogi zawierają identyczne elementy."), "OK",
                    nullptr, nullptr, B_WIDTH_AS_USUAL, B_INFO_ALERT))->Go();
            }
            break;
        }
        case 'mntv': {
            partition_id partId = -1;
            if (message->FindInt32("part_id", &partId) == B_OK && partId >= 0) {
                BDiskDevice device;
                BPartition* part = nullptr;
                if (BDiskDeviceRoster().GetPartitionWithID(partId, &device, &part) == B_OK && part != nullptr) {
                    if (part->Mount() == B_OK) {
                        BPath mntPath;
                        if (part->GetMountPoint(&mntPath) == B_OK)
                            fActivePane->LoadDirectory(mntPath.Path());
                        fPlacesList->MakeEmpty();
                        _PopulatePlaces();
                    }
                }
            }
            break;
        }
        case 'umtv': {
            entry_ref volRef;
            if (message->FindRef("refs", &volRef) == B_OK) {
                BPath mntPath(&volRef);
                dev_t dev = (mntPath.InitCheck() == B_OK) ? dev_for_path(mntPath.Path()) : volRef.device;
                BVolume vol(dev);
                BVolume bootVol;
                BVolumeRoster().GetBootVolume(&bootVol);
                if (vol.InitCheck() == B_OK && vol != bootVol) {
                    char volName[B_FILE_NAME_LENGTH] = "wolumenu";
                    vol.GetName(volName);

                    BPath homePath;
                    if (find_directory(B_USER_DIRECTORY, &homePath) == B_OK) {
                        entry_ref leftRef = fLeftPane->CurrentDir();
                        entry_ref rightRef = fRightPane->CurrentDir();
                        if (dev_for_path(BPath(&leftRef).Path()) == dev)
                            fLeftPane->LoadDirectory(homePath.Path());
                        if (dev_for_path(BPath(&rightRef).Path()) == dev)
                            fRightPane->LoadDirectory(homePath.Path());
                    }

                    BString busyTxt;
                    busyTxt.SetToFormat(TR("Odmontowywanie „%s” — trwa zapisywanie bufora danych na dysk, proszę czekać..."), volName);
                    _SetBusy(true, busyTxt.String());

                    struct UnmountJob { BMessenger win; BString path; BString name; };
                    UnmountJob* ujob = new UnmountJob{ BMessenger(this), BString(mntPath.Path()), BString(volName) };
                    thread_id tid = spawn_thread([](void* data) -> int32 {
                        UnmountJob* j = (UnmountJob*)data;
                        snooze(250000);
                        BDiskDevice device;
                        BPartition* part = nullptr;
                        status_t err = B_ERROR;
                        if (BDiskDeviceRoster().FindPartitionByMountPoint(j->path.String(), &device, &part) == B_OK && part != nullptr)
                            err = part->Unmount();
                        BMessage done('umdn');
                        done.AddInt32("err", err);
                        done.AddString("name", j->name.String());
                        j->win.SendMessage(&done);
                        delete j;
                        return 0;
                    }, "bemanfm_unmount", B_NORMAL_PRIORITY, ujob);
                    if (tid >= 0) resume_thread(tid);
                    else { delete ujob; _SetBusy(false); }
                }
            }
            break;
        }
        case 'umdn': {
            _SetBusy(false);
            status_t err = B_OK;
            const char* name = "";
            message->FindInt32("err", &err);
            message->FindString("name", &name);
            fPlacesList->MakeEmpty();
            _PopulatePlaces();
            if (err != B_OK) {
                BString errTxt;
                errTxt.SetToFormat(TR("Nie udało się odmontować wolumenu „%s”.\nUpewnij się, że żaden program nie używa otwartych plików na tym dysku."), name);
                (new BAlert(TR("Błąd odmontowywania"), errTxt.String(), "OK", nullptr, nullptr, B_WIDTH_AS_USUAL, B_WARNING_ALERT))->Go();
            }
            break;
        }
        case MSG_PANE_BUSY: {
            bool busy = false;
            const char* txt = nullptr;
            message->FindBool("busy", &busy);
            message->FindString("text", &txt);
            _SetBusy(busy, txt);
            break;
        }
        case B_DEVICE_UPDATE: {
            fPlacesList->MakeEmpty();
            _PopulatePlaces();
            break;
        }
        case MSG_PLACE_SELECTED: {
            int32 idx = fPlacesList->CurrentSelection();
            if (idx >= 0) {
                PlaceItem* item = dynamic_cast<PlaceItem*>(fPlacesList->ItemAt(idx));
                if (item != nullptr) {
                    if (item->IsUnmounted()) {
                        BMessage m('mntv');
                        m.AddInt32("part_id", item->PartitionId());
                        PostMessage(&m);
                    } else {
                        if (fActivePane->IsCurrentTabTemp()) fActivePane->CloseCurrentTab();
                        fActivePane->LoadDirectory(item->Ref());
                    }
                }
            }
            break;
        }
        case MSG_TREE_SELECTED: {
            if (fDirTree->fIgnoreSelect) break;
            int32 idx = fDirTree->CurrentSelection();
            if (idx >= 0) {
                DirTreeItem* item = dynamic_cast<DirTreeItem*>(fDirTree->ItemAt(idx));
                if (item != nullptr && !(item->Ref() == fActivePane->CurrentDir()))
                    fActivePane->LoadDirectory(item->Ref());
            }
            break;
        }
        case MSG_VIEW_LIST: fActivePane->SetIconView(false); _UpdateStatusBar(); break;
        case MSG_VIEW_ICONS: fActivePane->SetIconView(true); _UpdateStatusBar(); break;
        case MSG_START_LIST:
            fStartWithIcons = false; fStartListItem->SetMarked(true); fStartIconsItem->SetMarked(false);
            fLeftPane->SetIconView(false); fRightPane->SetIconView(false); _SaveSettings(); break;
        case MSG_RESTORE_SESSION:
            fRestoreSession = !fRestoreSession;
            fRestoreSessionItem->SetMarked(fRestoreSession);
            _SaveSettings();
            break;
        case MSG_START_ICONS:
            fStartWithIcons = true; fStartListItem->SetMarked(false); fStartIconsItem->SetMarked(true);
            fLeftPane->SetIconView(true); fRightPane->SetIconView(true); _SaveSettings(); break;
        case MSG_TOGGLE_FILTER: fActivePane->ToggleFilter(); break;
        case MSG_EDIT_PATH: fActivePane->EditPath(); break;
        case MSG_TOGGLE_HIDDEN:
            fShowHidden = !fShowHidden; fHiddenMenuItem->SetMarked(fShowHidden);
            _ApplyOptionsToPanes(); fLeftPane->Reload(); if (fDualPane) fRightPane->Reload(); _SaveSettings(); break;
        case MSG_TOGGLE_THUMBS:
            fShowThumbnails = !fShowThumbnails; fThumbnailsItem->SetMarked(fShowThumbnails);
            fLeftPane->SetShowThumbnails(fShowThumbnails); fRightPane->SetShowThumbnails(fShowThumbnails); _SaveSettings(); break;
        case MSG_PANE_SORT_CHG: {
            int32 m = 0;
            bool d = false;
            if (message->FindInt32("mode", &m) == B_OK && message->FindBool("desc", &d) == B_OK) {
                fSortMode = (SortMode)m;
                fSortDescending = d;
                fSortNameItem->SetMarked(fSortMode == SORT_BY_NAME);
                fSortSizeItem->SetMarked(fSortMode == SORT_BY_SIZE);
                fSortTypeItem->SetMarked(fSortMode == SORT_BY_TYPE);
                fSortDateItem->SetMarked(fSortMode == SORT_BY_DATE);
                fSortDescItem->SetMarked(fSortDescending);
                bool ff = fFoldersFirst;
                if (message->FindBool("ffirst", &ff) == B_OK) {
                    fFoldersFirst = ff;
                    fFoldersFirstItem->SetMarked(fFoldersFirst);
                }
                _SaveSettings();
            }
            break;
        }
        case MSG_SORT_NAME:
        case MSG_SORT_SIZE:
        case MSG_SORT_TYPE:
        case MSG_SORT_DATE: {
            fSortMode = (message->what == MSG_SORT_SIZE) ? SORT_BY_SIZE :
                        (message->what == MSG_SORT_TYPE) ? SORT_BY_TYPE :
                        (message->what == MSG_SORT_DATE) ? SORT_BY_DATE : SORT_BY_NAME;
            fSortNameItem->SetMarked(fSortMode == SORT_BY_NAME);
            fSortSizeItem->SetMarked(fSortMode == SORT_BY_SIZE);
            fSortTypeItem->SetMarked(fSortMode == SORT_BY_TYPE);
            fSortDateItem->SetMarked(fSortMode == SORT_BY_DATE);
            _ApplyOptionsToPanes(); fLeftPane->Reload(); if (fDualPane) fRightPane->Reload(); _SaveSettings(); break;
        }
        case MSG_SORT_DESC:
            fSortDescending = !fSortDescending; fSortDescItem->SetMarked(fSortDescending);
            _ApplyOptionsToPanes(); fLeftPane->Reload(); if (fDualPane) fRightPane->Reload(); _SaveSettings(); break;
        case MSG_FOLDERS_FIRST:
            fFoldersFirst = !fFoldersFirst; fFoldersFirstItem->SetMarked(fFoldersFirst);
            _ApplyOptionsToPanes(); fLeftPane->Reload(); if (fDualPane) fRightPane->Reload(); _SaveSettings(); break;
        case MSG_QUICK_PREVIEW: {
            auto refs = fActivePane->SelectedRefs();
            if (!refs.empty()) {
                QuickPreviewWindow* qp = new QuickPreviewWindow(refs[0]);
                qp->CenterIn(Frame());
                qp->Show();
            }
            break;
        }
        case MSG_BFS_QUERY: {
            entry_ref curD = fActivePane->CurrentDir();
            QuerySearchWindow* qw = new QuerySearchWindow(BMessenger(this), BPath(&curD).Path());
            qw->CenterIn(Frame());
            qw->Show();
            break;
        }
        case 'exto': {
            entry_ref ref;
            if (message->FindRef("refs", &ref) == B_OK)
                OpenExternalRef(ref, true);
            break;
        }
        case MSG_PROPERTIES: {
            auto refs = fActivePane->SelectedRefs();
            entry_ref target = refs.empty() ? fActivePane->CurrentDir() : refs[0];
            PropertiesWindow* propWin = new PropertiesWindow(target);
            propWin->CenterIn(Frame());
            propWin->Show();
            break;
        }
        case MSG_NEW_FROM_TPL: {
            entry_ref tplRef;
            if (message->FindRef("refs", &tplRef) == B_OK) {
                BString createdName;
                if (FileOps::CopyFromTemplate(tplRef, fActivePane->CurrentDir(), createdName) == B_OK) {
                    fActivePane->Reload();
                }
            }
            break;
        }
        case MSG_NEW_FOLDER: _PromptName(TR("Nowy folder"), TR("Nowy folder"), MSG_NEW_FOLDER_DO); break;
        case MSG_NEW_FOLDER_DO: {
            const char* name;
            if (message->FindString("name", &name) == B_OK && strlen(name) > 0) {
                entry_ref cur = fActivePane->CurrentDir();
                BDirectory dir(&cur), newDir; dir.CreateDirectory(name, &newDir);
            }
            break;
        }
        case MSG_SPLIT_FILE: {
            auto refs = fActivePane->SelectedRefs();
            if (refs.size() == 1) {
                BEntry e(&refs[0], true);
                if (e.InitCheck() == B_OK && !e.IsDirectory()) {
                    SplitFileWindow* sw = new SplitFileWindow(refs[0], fActivePane->CurrentDir(), BMessenger(this));
                    sw->CenterIn(Frame());
                    sw->Show();
                }
            }
            break;
        }
        case MSG_COMBINE_FILE: {
            auto refs = fActivePane->SelectedRefs();
            if (refs.size() == 1 && BString(refs[0].name).EndsWith(".001")) {
                SplitFileWindow* cw = new SplitFileWindow(refs[0], BMessenger(this));
                cw->CenterIn(Frame());
                cw->Show();
            }
            break;
        }
        case MSG_CUSTOM_ACTIONS: {
            CustomActionsWindow* cw = new CustomActionsWindow();
            cw->CenterIn(Frame());
            cw->Show();
            break;
        }
        case MSG_RUN_CUSTOM_ACT: {
            int32 idx = -1;
            auto customActs = CustomActions::Load();
            if (message->FindInt32("index", &idx) == B_OK && idx >= 0 && idx < (int32)customActs.size())
                CustomActions::Execute(customActs[idx], fActivePane->SelectedRefs(), fActivePane->CurrentDir());
            break;
        }
        case MSG_BULK_RENAME: {
            auto refs = fActivePane->SelectedRefs();
            if (!refs.empty()) {
                BulkRenameWindow* brWin = new BulkRenameWindow(refs, BMessenger(fActivePane));
                brWin->CenterIn(Frame());
                brWin->Show();
            }
            break;
        }
        case MSG_RENAME: {
            auto refs = fActivePane->SelectedRefs();
            if (refs.size() > 1) {
                BulkRenameWindow* brWin = new BulkRenameWindow(refs, BMessenger(fActivePane));
                brWin->CenterIn(Frame());
                brWin->Show();
            } else if (refs.size() == 1) {
                _PromptName(TR("Zmień nazwę"), refs[0].name, MSG_RENAME_DO);
            }
            break;
        }
        case MSG_RENAME_DO: {
            const char* newName;
            auto refs = fActivePane->SelectedRefs();
            if (!refs.empty() && message->FindString("name", &newName) == B_OK && strlen(newName) > 0) {
                BEntry entry(&refs[0]); entry.Rename(newName);
            }
            break;
        }
        case MSG_SELECT_ALL: fActivePane->SelectAll(); break;
        case MSG_SELECT_PATTERN: _PromptName(TR("Zaznacz według wzorca..."), "*", MSG_SELECT_PAT_DO); break;
        case MSG_SELECT_PAT_DO: {
            const char* pat = nullptr;
            if (message->FindString("name", &pat) == B_OK && pat != nullptr) {
                fActivePane->SelectByPattern(pat);
                _UpdateStatusBar();
            }
            break;
        }
        case MSG_INVERT_SEL:
            fActivePane->InvertSelection();
            _UpdateStatusBar();
            break;
        case MSG_COPY_PATH: {
            auto refs = fActivePane->SelectedRefs();
            BString joined;
            if (refs.empty()) {
                entry_ref cur = fActivePane->CurrentDir();
                joined = BPath(&cur).Path();
            } else {
                for (size_t i = 0; i < refs.size(); i++) {
                    if (i > 0) joined << "\n";
                    joined << BPath(&refs[i]).Path();
                }
            }
            if (joined.Length() > 0 && be_clipboard->Lock()) {
                be_clipboard->Clear();
                BMessage* clip = be_clipboard->Data();
                if (clip != nullptr) {
                    clip->AddData("text/plain", B_MIME_TYPE, joined.String(), joined.Length());
                    be_clipboard->Commit();
                }
                be_clipboard->Unlock();
            }
            break;
        }
        case MSG_MAKE_SYMLINK: {
            auto refs = fActivePane->SelectedRefs();
            entry_ref cur = fActivePane->CurrentDir();
            BPath dirPath(&cur);
            if (!refs.empty() && dirPath.InitCheck() == B_OK) {
                for (const auto& r : refs) {
                    BPath srcPath(&r);
                    if (srcPath.InitCheck() != B_OK) continue;
                    BString baseName;
                    baseName.SetToFormat(TR("%s (dowiązanie)"), r.name);
                    BPath dstPath(dirPath.Path(), baseName.String());
                    int n = 2;
                    while (BEntry(dstPath.Path()).Exists()) {
                        baseName.SetToFormat(TR("%s (dowiązanie %d)"), r.name, n++);
                        dstPath.SetTo(dirPath.Path(), baseName.String());
                    }
                    symlink(srcPath.Path(), dstPath.Path());
                }
                fActivePane->Reload();
            }
            break;
        }
        case MSG_LINK_TO_OTHER: {
            if (!fDualPane) break;
            auto refs = fActivePane->SelectedRefs();
            FilePane* destPane = (fActivePane == fLeftPane) ? fRightPane : fLeftPane;
            entry_ref dest = destPane->CurrentDir();
            BPath destDir(&dest);
            if (!refs.empty() && destDir.InitCheck() == B_OK) {
                for (const auto& r : refs) {
                    BPath srcPath(&r);
                    if (srcPath.InitCheck() != B_OK) continue;
                    BPath dstPath(destDir.Path(), r.name);
                    int n = 2;
                    while (BEntry(dstPath.Path()).Exists()) {
                        BString alt;
                        alt.SetToFormat("%s (%d)", r.name, n++);
                        dstPath.SetTo(destDir.Path(), alt.String());
                    }
                    symlink(srcPath.Path(), dstPath.Path());
                }
                destPane->Reload();
            }
            break;
        }
        case MSG_COPY:
        case MSG_CUT: {
            auto refs = fActivePane->SelectedRefs();
            if (!refs.empty()) { fClipboardRefs = refs; fClipboardIsCut = (message->what == MSG_CUT); }
            break;
        }
        case MSG_PASTE: {
            if (!fClipboardRefs.empty()) {
                entry_ref dest = fActivePane->CurrentDir();
                FileProgressWindow* pw = new FileProgressWindow(fClipboardRefs, dest, fClipboardIsCut);
                pw->CenterIn(Frame());
                pw->Show();
                if (fClipboardIsCut) fClipboardRefs.clear();
            }
            break;
        }
        case MSG_COPY_TO_OTHER:
        case MSG_MOVE_TO_OTHER: {
            if (!fDualPane) break;
            auto refs = fActivePane->SelectedRefs();
            if (!refs.empty()) {
                FilePane* destPane = (fActivePane == fLeftPane) ? fRightPane : fLeftPane;
                entry_ref dest = destPane->CurrentDir();
                bool isMove = (message->what == MSG_MOVE_TO_OTHER);
                FileProgressWindow* pw = new FileProgressWindow(refs, dest, isMove);
                pw->CenterIn(Frame());
                pw->Show();
            }
            break;
        }
        case 'arcd': {
            auto refs = fActivePane->SelectedRefs();
            if (!refs.empty()) {
                CreateArchiveWindow* aw = new CreateArchiveWindow(refs, fActivePane->CurrentDir(), BMessenger(this));
                aw->CenterIn(Frame());
                aw->Show();
            }
            break;
        }
        case 'arcg': {
            const char* name = nullptr;
            const char* fmtId = nullptr;
            const char* pass = "";
            int32 level = 1;
            entry_ref destDir;
            std::vector<entry_ref> refs;
            entry_ref r;
            for (int32 i = 0; message->FindRef("refs", i, &r) == B_OK; i++) refs.push_back(r);

            if (!refs.empty() && message->FindString("name", &name) == B_OK
                && message->FindString("fmt", &fmtId) == B_OK && message->FindRef("dest", &destDir) == B_OK) {
                message->FindInt32("level", &level);
                message->FindString("pass", &pass);

                BString busyTxt;
                busyTxt.SetToFormat("Tworzenie archiwum: %s ...", name);
                _SetBusy(true, busyTxt.String());

                struct ArchJob { BMessenger win; std::vector<entry_ref> refs; entry_ref destDir; BString name; BString fmt; int32 level; BString pass; };
                ArchJob* job = new ArchJob{ BMessenger(this), refs, destDir, BString(name), BString(fmtId), level, BString(pass) };
                thread_id tid = spawn_thread([](void* data) -> int32 {
                    ArchJob* j = (ArchJob*)data;
                    int rc = ArchiveHelper::CreateCustomArchive(j->refs, j->destDir, j->name.String(),
                        j->fmt.String(), j->level, j->pass.String());
                    BMessage done('ardn');
                    done.AddInt32("rc", rc);
                    done.AddString("name", j->name.String());
                    j->win.SendMessage(&done);
                    delete j;
                    return 0;
                }, "bemanfm_archiver", B_NORMAL_PRIORITY, job);
                if (tid >= 0) resume_thread(tid);
                else { delete job; _SetBusy(false); }
            }
            break;
        }
        case 'xard': {
            auto refs = fActivePane->SelectedRefs();
            if (refs.size() == 1) {
                ExtractArchiveWindow* ew = new ExtractArchiveWindow(refs[0], fActivePane->CurrentDir(), BMessenger(this));
                ew->CenterIn(Frame());
                ew->Show();
            }
            break;
        }
        case 'xarc': {
            entry_ref archRef;
            const char* destStr = nullptr;
            const char* pass = "";
            bool sub = true;
            if (message->FindRef("refs", &archRef) == B_OK && message->FindString("dest", &destStr) == B_OK) {
                message->FindBool("sub", &sub);
                message->FindString("pass", &pass);

                BString busyTxt;
                busyTxt.SetToFormat("Rozpakowywanie: %s ...", archRef.name);
                _SetBusy(true, busyTxt.String());

                struct ExtrJob { BMessenger win; entry_ref archRef; BString dest; bool sub; BString pass; };
                ExtrJob* job = new ExtrJob{ BMessenger(this), archRef, BString(destStr), sub, BString(pass) };
                thread_id tid = spawn_thread([](void* data) -> int32 {
                    ExtrJob* j = (ExtrJob*)data;
                    int rc = ArchiveHelper::ExtractArchive(j->archRef, j->dest.String(), j->sub, j->pass.String());
                    BMessage done('ardn');
                    done.AddInt32("rc", rc);
                    done.AddString("name", j->archRef.name);
                    done.AddRef("refs", &j->archRef);
                    j->win.SendMessage(&done);
                    delete j;
                    return 0;
                }, "bemanfm_extractor", B_NORMAL_PRIORITY, job);
                if (tid >= 0) resume_thread(tid);
                else { delete job; _SetBusy(false); }
            }
            break;
        }
        case 'ardn': {
            _SetBusy(false);
            if (fActivePane != nullptr) fActivePane->Reload();
            int32 rc = 0;
            const char* name = "";
            entry_ref archRef;
            bool hasRef = (message->FindRef("refs", &archRef) == B_OK);
            message->FindInt32("rc", &rc);
            message->FindString("name", &name);
            if (rc == -2) {
                BString errTxt;
                errTxt.SetToFormat(TR("Podane hasło dla archiwum „%s” jest niepoprawne!"), name);
                BAlert* alert = new BAlert(TR("Niepoprawne hasło"), errTxt.String(),
                    TR("Anuluj"), hasRef ? "Wpisz ponownie" : nullptr, nullptr, B_WIDTH_AS_USUAL, B_STOP_ALERT);
                if (alert->Go() == 1 && hasRef) {
                    ExtractArchiveWindow* ew = new ExtractArchiveWindow(archRef, fActivePane->CurrentDir(), BMessenger(this));
                    ew->CenterIn(Frame());
                    ew->Show();
                }
            } else if (rc != 0) {
                BString errTxt;
                errTxt.SetToFormat(TR("Operacja na archiwum „%s” zakończyła się błędem."), name);
                (new BAlert(TR("Błąd archiwum"), errTxt.String(), "OK", nullptr, nullptr, B_WIDTH_AS_USUAL, B_WARNING_ALERT))->Go();
            }
            break;
        }
        case 'slng': {
            const char* code = nullptr;
            if (message->FindString("code", &code) == B_OK) {
                Lang::SetLanguage(code);
                _SaveSettings();
                _RebuildMenuBar();
                fPlacesList->MakeEmpty();
                _PopulatePlaces();
                if (fSidebarTabs != nullptr) fSidebarTabs->Invalidate();
                if (fLeftPane != nullptr) fLeftPane->Reload();
                if (fRightPane != nullptr && fDualPane) fRightPane->Reload();
            }
            break;
        }
        case 'grsl': {
            if (fGridZoomSlider != nullptr) {
                int32 raw = fGridZoomSlider->Value();
                int32 snapped = ((raw + 4) / 8) * 8;
                snapped = std::max((int32)24, std::min((int32)128, snapped));
                if (snapped != fGridIconSize) {
                    fGridIconSize = snapped;
                    fLeftPane->SetGridIconSize(fGridIconSize);
                    fRightPane->SetGridIconSize(fGridIconSize);
                    _SaveSettings();
                }
            }
            break;
        }
        case 'grsz': {
            int32 sz = 48;
            if (message->FindInt32("size", &sz) == B_OK && sz != fGridIconSize) {
                fGridIconSize = sz;
                if (fGridZoomSlider != nullptr) fGridZoomSlider->SetValue(fGridIconSize);
                fLeftPane->SetGridIconSize(fGridIconSize);
                fRightPane->SetGridIconSize(fGridIconSize);
                _SaveSettings();
            }
            break;
        }
        case 'svss': {
            if (fRestoreSession && !IsHidden()) _SaveSettings();
            break;
        }
        case 'rfrp': {
            _RefreshTrashIcons();
            if (fLeftPane != nullptr) fLeftPane->Reload();
            if (fRightPane != nullptr && fDualPane) fRightPane->Reload();
            break;
        }
        case 'empt': {
            BAlert* alert = new BAlert(TR("Opróżnij Kosz"),
                TR("Czy na pewno chcesz trwale usunąć całą zawartość Kosza?"),
                TR("Anuluj"), TR("Opróżnij Kosz"), nullptr, B_WIDTH_AS_USUAL, B_WARNING_ALERT);
            alert->SetShortcut(0, B_ESCAPE);
            if (alert->Go() == 1) {
                std::vector<entry_ref> trashRefs;
                BPath trashPath;
                if (find_directory(B_TRASH_DIRECTORY, &trashPath) == B_OK) {
                    BDirectory trashDir(trashPath.Path());
                    BEntry entry;
                    while (trashDir.GetNextEntry(&entry) == B_OK) {
                        entry_ref ref;
                        if (entry.GetRef(&ref) == B_OK)
                            trashRefs.push_back(ref);
                    }
                }
                if (!trashRefs.empty()) {
                    DeleteProgressWindow* dw = new DeleteProgressWindow(trashRefs, false, BMessenger(this));
                    dw->CenterIn(Frame());
                    dw->Show();
                }
            }
            break;
        }
        case MSG_TRASH: {
            auto refs = fActivePane->SelectedRefs();
            if (!refs.empty()) {
                DeleteProgressWindow* dw = new DeleteProgressWindow(refs, true, BMessenger(this));
                dw->CenterIn(Frame());
                dw->Show();
            }
            break;
        }
        case MSG_RESTORE:
            for (const auto& r : fActivePane->SelectedRefs()) { FileOps::RestoreFromTrash(r); }
            fActivePane->Reload();
            break;
        case MSG_DELETE_ASK: {
            auto refs = fActivePane->SelectedRefs();
            if (!refs.empty()) {
                if (FileOps::IsInTrash(fActivePane->CurrentDir())) {
                    PostMessage(MSG_DELETE_PERM);
                    break;
                }
                BString text;
                if (refs.size() == 1)
                    text.SetToFormat(TR("Co zrobić z elementem „%s”?"), refs[0].name);
                else
                    text.SetToFormat(TR("Co zrobić z zaznaczonymi elementami (%zu)?"), refs.size());

                BAlert* alert = new BAlert("Usuwanie", text.String(),
                    TR("Anuluj"), TR("Usuń trwale"), TR("Przenieś do Kosza"),
                    B_WIDTH_AS_USUAL, B_IDEA_ALERT);
                alert->SetShortcut(0, B_ESCAPE);
                int32 choice = alert->Go();
                if (choice == 1 || choice == 2) {
                    DeleteProgressWindow* dw = new DeleteProgressWindow(refs, choice == 2, BMessenger(this));
                    dw->CenterIn(Frame());
                    dw->Show();
                }
            }
            break;
        }
        case MSG_DELETE_PERM: {
            auto refs = fActivePane->SelectedRefs();
            if (!refs.empty()) {
                BAlert* alert = new BAlert(TR("Usuń trwale"), TR("Czy na pewno chcesz trwale usunąć zaznaczone elementy?"),
                    TR("Anuluj"), TR("Usuń trwale"), nullptr, B_WIDTH_AS_USUAL, B_WARNING_ALERT);
                if (alert->Go() == 1) {
                    DeleteProgressWindow* dw = new DeleteProgressWindow(refs, false, BMessenger(this));
                    dw->CenterIn(Frame());
                    dw->Show();
                }
            }
            break;
        }
        case MSG_OPEN_WITH: {
            const char* sig;
            auto refs = fActivePane->SelectedRefs();
            if (!refs.empty() && message->FindString("sig", &sig) == B_OK) {
                BMessage refsMsg(B_REFS_RECEIVED);
                for (const auto& r : refs) refsMsg.AddRef("refs", &r);
                be_roster->Launch(sig, &refsMsg);
            }
            break;
        }
        case MSG_OPEN_TERMINAL: {
            entry_ref cur = fActivePane->CurrentDir();
            BPath dirPath(&cur);
            const char* argv[] = { "-w", dirPath.Path(), nullptr };
            be_roster->Launch("application/x-vnd.Haiku-Terminal", 2, (char**)argv);
            break;
        }
        default: BWindow::MessageReceived(message); break;
    }
}

void MainWindow::OpenExternalRef(const entry_ref& ref, bool newTab)
{
    entry_ref targetDir = ref;
    bool selectFile = false;
    BEntry entry(&ref, true);
    if (entry.InitCheck() == B_OK && !entry.IsDirectory()) {
        BEntry parent;
        if (entry.GetParent(&parent) == B_OK) {
            parent.GetRef(&targetDir);
            selectFile = true;
        }
    }

    if (selectFile) {
        if (ref.name[0] == '.' && !fShowHidden) {
            fShowHidden = true;
            if (fHiddenMenuItem != nullptr) fHiddenMenuItem->SetMarked(true);
            _ApplyOptionsToPanes();
        }
        fActivePane->SelectAfterLoad(ref.name);
    }
    if (newTab) {
        fActivePane->AddTab(targetDir, true);
        fActivePane->MarkCurrentTabTemp();
    }
    else
        fActivePane->LoadDirectory(targetDir);

    Activate();
}

bool MainWindow::QuitRequested()
{
    _SaveSettings();
    be_app->PostMessage(B_QUIT_REQUESTED);
    return true;
}
