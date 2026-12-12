#include <PopUpMenu.h>
#include <MenuItem.h>
#include <sys/stat.h>
#include <time.h>
#include "FilePane.h"
#include "FileOps.h"
#include "FileProgressWindow.h"
#include "SystemIcons.h"
#include "MimeHelper.h"
#include "Lang.h"
#include <Bitmap.h>
#include <Box.h>
#include <Button.h>
#include <Button.h>
#include <Directory.h>
#include <dirent.h>
#include <fnmatch.h>
#include <LayoutBuilder.h>
#include <MimeType.h>
#include <NodeInfo.h>
#include <NodeMonitor.h>
#include <Path.h>
#include <Roster.h>
#include <TranslationUtils.h>
#include <Locker.h>
#include <ScrollView.h>
#include <TextControl.h>
#include <algorithm>
#include <map>

class FileSizeField : public BStringField {
public:
    FileSizeField(const char* label, off_t bytes)
        : BStringField(label), fBytes(bytes) {}
    off_t Bytes() const { return fBytes; }
private:
    off_t fBytes;
};

class FileSizeColumn : public BStringColumn {
public:
    FileSizeColumn(const char* title, float width, float minWidth, float maxWidth, alignment align)
        : BStringColumn(title, width, minWidth, maxWidth, B_TRUNCATE_END, align) {}
    virtual int CompareFields(BField* field1, BField* field2)
    {
        FileSizeField* f1 = dynamic_cast<FileSizeField*>(field1);
        FileSizeField* f2 = dynamic_cast<FileSizeField*>(field2);
        if (f1 != nullptr && f2 != nullptr) {
            if (f1->Bytes() < f2->Bytes()) return -1;
            if (f1->Bytes() > f2->Bytes()) return 1;
            return 0;
        }
        return BStringColumn::CompareFields(field1, field2);
    }
};

class FileDateField : public BStringField {
public:
    FileDateField(const char* label, time_t mtime)
        : BStringField(label), fTime(mtime) {}
    time_t Time() const { return fTime; }
private:
    time_t fTime;
};

class FileDateColumn : public BStringColumn {
public:
    FileDateColumn(const char* title, float width, float minWidth, float maxWidth, alignment align)
        : BStringColumn(title, width, minWidth, maxWidth, B_TRUNCATE_END, align) {}
    virtual int CompareFields(BField* field1, BField* field2)
    {
        FileDateField* f1 = dynamic_cast<FileDateField*>(field1);
        FileDateField* f2 = dynamic_cast<FileDateField*>(field2);
        if (f1 != nullptr && f2 != nullptr) {
            if (f1->Time() < f2->Time()) return -1;
            if (f1->Time() > f2->Time()) return 1;
            return 0;
        }
        return BStringColumn::CompareFields(field1, field2);
    }
};

FileRow::FileRow(const entry_ref& ref, BBitmap* icon, const char* name, off_t size, const char* typeDesc, time_t mtime, bool isDir)
    : BRow(), fRef(ref), fIsDir(isDir)
{
    SetField(new BBitmapField(icon), 0);
    SetField(new BStringField(name), 1);
    if (isDir) {
        SetField(new FileSizeField("--", -1), 2);
    } else {
        BString sizeStr;
        if (size < 1024) sizeStr.SetToFormat("%" B_PRIdOFF " B", size);
        else if (size < 1024 * 1024) sizeStr.SetToFormat("%.1f KB", size / 1024.0);
        else if (size < 1024 * 1024 * 1024) sizeStr.SetToFormat("%.1f MB", size / (1024.0 * 1024.0));
        else sizeStr.SetToFormat("%.2f GB", size / (1024.0 * 1024.0 * 1024.0));
        SetField(new FileSizeField(sizeStr.String(), size), 2);
    }
    SetField(new BStringField(typeDesc), 3);
    char dateBuf[32] = "--";
    if (mtime > 0) {
        struct tm tmInfo;
        if (localtime_r(&mtime, &tmInfo) != nullptr)
            strftime(dateBuf, sizeof(dateBuf), "%Y-%m-%d %H:%M", &tmInfo);
    }
    SetField(new FileDateField(dateBuf, mtime), 4);
}

DraggableListView::DraggableListView(const char* name)
    : BColumnListView(name, 0, B_NO_BORDER, true)
{
}

bool DraggableListView::InitiateDrag(BPoint point, bool wasSelected)
{
    if (!wasSelected) return false;
    BMessage dragMsg(B_SIMPLE_DATA);
    dragMsg.AddInt32("be:actions", B_COPY_TARGET | B_MOVE_TARGET);
    BRow* row = nullptr;
    int32 count = 0;
    while ((row = CurrentSelection(row)) != nullptr) {
        FileRow* fRow = dynamic_cast<FileRow*>(row);
        if (fRow != nullptr) {
            entry_ref ref = fRow->Ref();
            dragMsg.AddRef("refs", &ref);
            count++;
        }
    }
    if (count > 0) {
        entry_ref firstRef;
        dragMsg.FindRef("refs", 0, &firstRef);
        BBitmap* dragIcon = new BBitmap(BRect(0, 0, 31, 31), B_RGBA32);
        if (BNodeInfo::GetTrackerIcon(&firstRef, dragIcon, B_LARGE_ICON) == B_OK) {
            DragMessage(&dragMsg, dragIcon, B_OP_ALPHA, BPoint(16, 16));
        } else {
            delete dragIcon;
            DragMessage(&dragMsg, BRect(0, 0, 120, 20));
        }
        return true;
    }
    return false;
}



FilePane::FilePane(const char* name, BMessenger targetWindow)
    : BGroupView(name, B_VERTICAL, 0),
      fTargetWindow(targetWindow),
      fActive(false),
      fShowHidden(false),
      fShowThumbnails(true),
      fSortMode(SORT_BY_NAME),
      fSortDescending(false),
      fFoldersFirst(true),
      fTotalFolders(0),
      fTotalFiles(0),
      fReloadTimer(nullptr),
      fLoadGeneration(0),
      fSelCalcGen(0),
      fSortBtn(nullptr)
{
    fCurrentNodeRef.device = -1;
    fCurrentNodeRef.node = -1;

    fBackButton = new IconButton("back", ICON_BACK, TR("Wstecz (Alt+Strzałka w lewo)"), new BMessage(MSG_PANE_BACK));
    fForwardButton = new IconButton("fwd", ICON_FORWARD, TR("Dalej (Alt+Strzałka w prawo)"), new BMessage(MSG_PANE_FORWARD));
    fUpButton = new IconButton("up", ICON_UP, TR("Katalog nadrzędny (Backspace)"), new BMessage(MSG_PANE_UP));
    fRefreshButton = new IconButton("refresh", ICON_REFRESH, TR("Odśwież zawartość panelu (Ctrl+R)"), new BMessage('rfrp'));
    fBreadcrumbBar = new BreadcrumbBar("breadcrumbs", BMessenger(this));
    fPathControl = new BTextControl("path", nullptr, "", new BMessage(MSG_PANE_PATH));
    BView* pathHost = new BView("path_host", 0);
    fPathCards = new BCardLayout();
    pathHost->SetLayout(fPathCards);
    fPathCards->AddView(fBreadcrumbBar);
    fPathCards->AddView(fPathControl);
    fPathCards->SetVisibleItem((int32)0);

    fListBtn = new IconButton("list", ICON_VIEW_LIST, TR("Lista szczegółowa (Alt+1)"), new BMessage(MSG_PANE_VIEW_LIST));
    fIconBtn = new IconButton("icons", ICON_VIEW_ICONS, TR("Siatka ikon (Alt+2)"), new BMessage(MSG_PANE_VIEW_ICONS));
    fSortBtn = new IconButton("sort", ICON_SORT, TR("Sortowanie zawartości panelu"), new BMessage(MSG_PANE_SORT_MENU));

    fBackButton->SetEnabled(false);
    fForwardButton->SetEnabled(false);
    pathHost->SetExplicitMinSize(BSize(80, B_SIZE_UNSET));

    fFileList = new DraggableListView("files");
    fFileList->SetExplicitMinSize(BSize(100, 100));
    fFileList->SetSelectionMode(B_MULTIPLE_SELECTION_LIST);
    fFileList->SetSortingEnabled(true);
    fFileList->SetInvocationMessage(new BMessage(MSG_PANE_INVOKED));
    fFileList->SetSelectionMessage(new BMessage(MSG_PANE_SEL_CHANGE));
    BColumn* iconCol = new BBitmapColumn("Ikona", 24, 24, 24, B_ALIGN_CENTER);
    iconCol->SetShowHeading(false);
    BColumn* nameCol = new BStringColumn(TR("Nazwa"), 240, 80, 800, B_TRUNCATE_MIDDLE);
    BColumn* sizeCol = new FileSizeColumn(TR("Rozmiar"), 85, 50, 200, B_ALIGN_RIGHT);
    BColumn* typeCol = new BStringColumn(TR("Typ pliku (MIME)"), 160, 70, 500, B_TRUNCATE_END);
    BColumn* dateCol = new FileDateColumn(TR("Zmodyfikowano"), 130, 80, 220, B_ALIGN_LEFT);
    fFileList->AddColumn(iconCol, 0);
    fFileList->AddColumn(nameCol, 1);
    fFileList->AddColumn(sizeCol, 2);
    fFileList->AddColumn(typeCol, 3);
    fFileList->AddColumn(dateCol, 4);

    fIconGrid = new IconGridView("icongrid", MSG_PANE_INVOKED, MSG_PANE_CONTEXT);
    BScrollView* gridScroll = new BScrollView("grid_scroll", fIconGrid, 0, false, true, B_NO_BORDER);

    BView* cardHost = new BView("cards", 0);
    fViewCards = new BCardLayout();
    cardHost->SetLayout(fViewCards);
    fViewCards->AddView(fFileList);
    fViewCards->AddView(gridScroll);
    fViewCards->SetVisibleItem((int32)0);

    fTabBar = new PaneTabBar("tabs", BMessenger(this));

    fFilterControl = new BTextControl("filter_input", TR("Filtruj:"), "", nullptr);
    fFilterControl->SetModificationMessage(new BMessage(MSG_PANE_FILTER_CHG));
    fFilterCloseBtn = new BButton("filter_close", "×", new BMessage(MSG_PANE_FILTER_CLR));
    fFilterCloseBtn->SetExplicitMinSize(BSize(26, 22));
    fFilterCloseBtn->SetExplicitMaxSize(BSize(26, 22));

    BGroupView* filterBar = new BGroupView("filter_bar", B_HORIZONTAL, 4);
    filterBar->SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
    BLayoutBuilder::Group<>(filterBar, B_HORIZONTAL, 4)
        .SetInsets(6, 3, 6, 3)
        .Add(fFilterControl, 1.0f)
        .Add(fFilterCloseBtn, 0.0f)
    .End();
    fFilterBar = filterBar;
    fFilterBar->Hide();

    fBorderBox = new BBox("pane_box");
    BGroupLayout* boxLayout = new BGroupLayout(B_VERTICAL, 0);
    boxLayout->SetInsets(3, 6, 3, 3);
    fBorderBox->SetLayout(boxLayout);
    fBorderBox->AddChild(fTabBar);
    fBorderBox->AddChild(cardHost);
    fBorderBox->AddChild(fFilterBar);

    BLayoutBuilder::Group<>(this, B_VERTICAL, 2)
        .AddGroup(B_HORIZONTAL, 2)
            .Add(fBackButton)
            .Add(fForwardButton)
            .Add(fUpButton)
            .Add(fRefreshButton)
            .Add(pathHost, 1.0f)
            .Add(fListBtn)
            .Add(fIconBtn)
            .Add(fSortBtn)
        .End()
        .Add(fBorderBox)
    .End();
}

FilePane::~FilePane() { delete fReloadTimer; stop_watching(this); }

void FilePane::AttachedToWindow()
{
    BGroupView::AttachedToWindow();
    BColumn* nameCol = fFileList->ColumnAt(1);
    if (nameCol != nullptr)
        fFileList->SetSortColumn(nameCol, false, true);
    fBackButton->SetTarget(this);
    fForwardButton->SetTarget(this);
    fUpButton->SetTarget(this);
    fRefreshButton->SetTarget(this);
    fBreadcrumbBar->SetTarget(this);
    fPathControl->SetTarget(this);
    fListBtn->SetTarget(this);
    fIconBtn->SetTarget(this);
    fSortBtn->SetTarget(this);
    fFileList->SetTarget(this);
    fTabBar->SetTarget(this);
    fFilterControl->SetTarget(this);
    fFilterCloseBtn->SetTarget(this);
}

void FilePane::AddTab(const char* path, bool switchTo)
{
    entry_ref ref;
    if (get_ref_for_path(path, &ref) == B_OK) AddTab(ref, switchTo);
}

void FilePane::AddTab(const entry_ref& dirRef, bool switchTo)
{
    fTabBar->AddTab(dirRef, IsIconView(), switchTo);
    if (switchTo)
        LoadDirectory(dirRef);
}

BString FilePane::CurrentPath() const
{
    return BString(fPathControl->Text());
}

void FilePane::SelectTab(int32 idx)
{
    if (idx >= 0 && idx < fTabBar->CountTabs()) {
        fTabBar->SetSelection(idx);
        SetIconView(fTabBar->TabAt(idx).useIcons);
        LoadDirectory(fTabBar->TabAt(idx).dirRef, false);
    }
}

void FilePane::CloseCurrentTab()
{
    if (fTabBar->CountTabs() <= 1) return;
    int32 idx = fTabBar->Selection();
    fTabBar->RemoveTab(idx);
    int32 nextIdx = fTabBar->Selection();
    SetIconView(fTabBar->TabAt(nextIdx).useIcons);
    LoadDirectory(fTabBar->TabAt(nextIdx).dirRef, false);
}

void FilePane::SetActive(bool active)
{
    fActive = active;
    fBorderBox->SetBorder(active ? B_FANCY_BORDER : B_PLAIN_BORDER);
    fBorderBox->Invalidate();
}

void FilePane::SetIconView(bool useIcons)
{
    fViewCards->SetVisibleItem(useIcons ? (int32)1 : (int32)0);
    int32 idx = fTabBar->Selection();
    if (idx >= 0 && idx < fTabBar->CountTabs())
        fTabBar->TabAt(idx).useIcons = useIcons;
    if (fActive) {
        BMessage msg(MSG_PANE_ACTIVATED);
        msg.AddPointer("pane", this);
        fTargetWindow.SendMessage(&msg);
    }
}

void FilePane::SetViewOptions(bool showHidden, SortMode sortMode, bool desc, bool foldersFirst)
{
    fShowHidden = showHidden; fSortMode = sortMode;
    fSortDescending = desc; fFoldersFirst = foldersFirst;
    Reload();
}

void FilePane::RefreshToolTips()
{
    if (fBackButton) fBackButton->SetToolTip(TR("Wstecz (Alt+Strzałka w lewo)"));
    if (fForwardButton) fForwardButton->SetToolTip(TR("Dalej (Alt+Strzałka w prawo)"));
    if (fUpButton) fUpButton->SetToolTip(TR("Katalog nadrzędny (Backspace)"));
    if (fRefreshButton) fRefreshButton->SetToolTip(TR("Odśwież zawartość panelu (Ctrl+R)"));
    if (fListBtn) fListBtn->SetToolTip(TR("Lista szczegółowa (Alt+1)"));
    if (fIconBtn) fIconBtn->SetToolTip(TR("Siatka ikon (Alt+2)"));
    if (fSortBtn) fSortBtn->SetToolTip(TR("Sortowanie zawartości panelu"));
}

void FilePane::SetShowThumbnails(bool showThumbs)
{
    if (fShowThumbnails != showThumbs) {
        fShowThumbnails = showThumbs;
        Reload();
    }
}

BBitmap* FilePane::_GetIconForEntry(const entry_ref& ref, int32 size)
{
    entry_ref iconRef = ref;
    BEntry entry(&ref, false);
    bool isDir = false;
    if (entry.InitCheck() == B_OK) {
        if (entry.IsSymLink()) {
            BEntry target(&ref, true);
            if (target.InitCheck() == B_OK) {
                target.GetRef(&iconRef);
                isDir = target.IsDirectory();
            }
        } else {
            isDir = entry.IsDirectory();
        }
    }

    BBitmap* icon = new BBitmap(BRect(0, 0, size - 1, size - 1), B_RGBA32);
    if (BNodeInfo::GetTrackerIcon(&iconRef, icon, (icon_size)size) == B_OK)
        return icon;

    if (isDir) {
        BMimeType dirMime("application/x-vnd.Be-directory");
        if (dirMime.GetIcon(icon, (icon_size)size) == B_OK)
            return icon;
    } else {
        BMimeType guessed;
        if (BMimeType::GuessMimeType(&iconRef, &guessed) == B_OK) {
            if (guessed.GetIcon(icon, (icon_size)size) == B_OK)
                return icon;
            BMimeType superType;
            if (guessed.GetSupertype(&superType) == B_OK && superType.GetIcon(icon, (icon_size)size) == B_OK)
                return icon;
            if (strncmp(guessed.Type(), "image/", 6) == 0) {
                BMimeType imgFallback("image/jpeg");
                if (imgFallback.GetIcon(icon, (icon_size)size) == B_OK)
                    return icon;
            }
        }
    }

    delete icon;
    return SystemIcons::LoadFromTrackerRes("R_FileIcon", size);
}

void FilePane::LoadDirectory(const char* path)
{
    entry_ref ref;
    if (get_ref_for_path(path, &ref) == B_OK) {
        LoadDirectory(ref);
        int32 idx = fTabBar->Selection();
        if (idx >= 0 && idx < fTabBar->CountTabs())
            fTabBar->TabAt(idx).fullPath = path;
    }
}

void FilePane::Reload() { LoadDirectory(fCurrentDir, false); }

void FilePane::_UpdateNavButtons()
{
    int32 tabIdx = fTabBar->Selection();
    if (tabIdx >= 0 && tabIdx < fTabBar->CountTabs()) {
        const TabInfo& t = fTabBar->TabAt(tabIdx);
        fBackButton->SetEnabled(t.historyIndex > 0);
        fForwardButton->SetEnabled(t.historyIndex + 1 < (int32)t.history.size());
    }
}

void FilePane::GoBack()
{
    int32 tabIdx = fTabBar->Selection();
    if (tabIdx >= 0 && tabIdx < fTabBar->CountTabs()) {
        TabInfo& t = fTabBar->TabAt(tabIdx);
        if (t.historyIndex > 0) {
            t.historyIndex--;
            LoadDirectory(t.history[t.historyIndex], false);
        }
    }
}

void FilePane::GoForward()
{
    int32 tabIdx = fTabBar->Selection();
    if (tabIdx >= 0 && tabIdx < fTabBar->CountTabs()) {
        TabInfo& t = fTabBar->TabAt(tabIdx);
        if (t.historyIndex + 1 < (int32)t.history.size()) {
            t.historyIndex++;
            LoadDirectory(t.history[t.historyIndex], false);
        }
    }
}

static BLocker sTranslatorLock("bemanfm_translator_lock");

static bool _IsImageExt(const char* name)
{
    const char* dot = strrchr(name, '.');
    if (dot == nullptr) return false;
    return strcasecmp(dot, ".jpg") == 0 || strcasecmp(dot, ".jpeg") == 0
        || strcasecmp(dot, ".png") == 0 || strcasecmp(dot, ".webp") == 0
        || strcasecmp(dot, ".gif") == 0 || strcasecmp(dot, ".bmp") == 0;
}

static BBitmap* _CreateThumbnail(const char* path, int32 targetSize)
{
    BBitmap* src = nullptr;
    if (sTranslatorLock.Lock()) {
        src = BTranslationUtils::GetBitmap(path);
        sTranslatorLock.Unlock();
    }
    if (src == nullptr || !src->IsValid()) { delete src; return nullptr; }
    color_space cs = src->ColorSpace();
    if (cs != B_RGB32 && cs != B_RGBA32) { delete src; return nullptr; }

    BRect sb = src->Bounds();
    int32 sw = (int32)sb.Width() + 1;
    int32 sh = (int32)sb.Height() + 1;
    if (sw <= 0 || sh <= 0) { delete src; return nullptr; }

    float maxDim = (float)(targetSize - 2);
    float scale = std::min(maxDim / sw, maxDim / sh);
    if (scale > 1.0f) scale = 1.0f;
    int32 dw = std::max(1, (int32)(sw * scale));
    int32 dh = std::max(1, (int32)(sh * scale));
    int32 ox = (targetSize - dw) / 2;
    int32 oy = (targetSize - dh) / 2;

    BBitmap* thumb = new BBitmap(BRect(0, 0, targetSize - 1, targetSize - 1), B_RGBA32);
    memset(thumb->Bits(), 0, thumb->BitsLength());

    const uint8_t* srcBits = (const uint8_t*)src->Bits();
    int32 srcBpr = src->BytesPerRow();
    uint8_t* dstBits = (uint8_t*)thumb->Bits();
    int32 dstBpr = thumb->BytesPerRow();
    bool opaque = (cs == B_RGB32);

    for (int32 y = 0; y < dh; y++) {
        int32 sy = std::min(sh - 1, (y * sh) / dh);
        const uint32_t* sRow = (const uint32_t*)(srcBits + sy * srcBpr);
        uint32_t* dRow = (uint32_t*)(dstBits + (oy + y) * dstBpr);
        for (int32 x = 0; x < dw; x++) {
            int32 sx = std::min(sw - 1, (x * sw) / dw);
            uint32_t px = sRow[sx];
            if (opaque) px |= 0xFF000000U;
            dRow[ox + x] = px;
        }
    }
    delete src;
    return thumb;
}

struct ThumbTask { int32 index; BString path; int32 iconSize; };
static std::map<BString, BBitmap*> sThumbCache;
static BLocker sThumbCacheLock("bemanfm_thumb_cache");

static BBitmap* _GetCachedThumb(const BString& key)
{
    BBitmap* copy = nullptr;
    if (sThumbCacheLock.Lock()) {
        auto it = sThumbCache.find(key);
        if (it != sThumbCache.end() && it->second != nullptr)
            copy = new BBitmap(it->second);
        sThumbCacheLock.Unlock();
    }
    return copy;
}

static void _PutCachedThumb(const BString& key, const BBitmap* bmp)
{
    if (bmp == nullptr) return;
    if (sThumbCacheLock.Lock()) {
        if (sThumbCache.size() >= 400) {
            auto oldest = sThumbCache.begin();
            delete oldest->second;
            sThumbCache.erase(oldest);
        }
        auto it = sThumbCache.find(key);
        if (it != sThumbCache.end()) {
            delete it->second;
            it->second = new BBitmap(bmp);
        } else {
            sThumbCache[key] = new BBitmap(bmp);
        }
        sThumbCacheLock.Unlock();
    }
}


struct ThumbJob {
    BMessenger targetPane;
    int32* genPtr;
    int32 gen;
    std::vector<ThumbTask> tasks;
};

struct DirLoadJob {
    BMessenger targetPane;
    entry_ref dirRef;
    int32 generation;
    bool showHidden;
    bool showThumbnails;
    BString filterText;
    SortMode sortMode;
    bool sortDescending;
    bool foldersFirst;
};

int32 FilePane::_LoaderWorker(void* data)
{
    DirLoadJob* job = (DirLoadJob*)data;
    BPath dirPath(&job->dirRef);
    if (dirPath.InitCheck() != B_OK) {
        delete job;
        return 0;
    }

    DIR* d = opendir(dirPath.Path());
    if (d == nullptr) {
        delete job;
        return 0;
    }

    std::vector<LoadedEntry>* items = new std::vector<LoadedEntry>();
    int32 folders = 0, files = 0;

    struct dirent* dp = nullptr;
    while ((dp = readdir(d)) != nullptr) {
        if (dp->d_name[0] == '\0' || strcmp(dp->d_name, ".") == 0 || strcmp(dp->d_name, "..") == 0)
            continue;
        if (!job->showHidden && dp->d_name[0] == '.')
            continue;
        if (job->filterText.Length() > 0 && BString(dp->d_name).IFindFirst(job->filterText) < 0)
            continue;

        BPath fullPath(dirPath.Path(), dp->d_name);
        entry_ref ref;
        if (get_ref_for_path(fullPath.Path(), &ref) != B_OK)
            continue;

        BEntry entry(&ref, false);
        bool isDir = entry.IsDirectory();
        if (entry.IsSymLink()) {
            BEntry target(&ref, true);
            if (target.InitCheck() == B_OK && target.IsDirectory()) isDir = true;
        }
        off_t size = 0;
        time_t mtime = 0;
        struct stat st;
        if (stat(fullPath.Path(), &st) == 0) {
            if (!isDir) size = st.st_size;
            mtime = st.st_mtime;
        } else if (!isDir) {
            entry.GetSize(&size);
        }

        char mimeStr[B_MIME_TYPE_LENGTH];
        MimeHelper::DetectMime(ref, mimeStr, sizeof(mimeStr));
        BMimeType mime(mimeStr);
        char shortDesc[B_MIME_TYPE_LENGTH];
        if (mime.GetShortDescription(shortDesc) != B_OK) strlcpy(shortDesc, mimeStr, sizeof(shortDesc));

        if (isDir) folders++; else files++;
        items->push_back({
            ref, BString(dp->d_name), size, BString(shortDesc), mtime, isDir,
            _GetIconForEntry(ref, 16), _GetIconForEntry(ref, 48)
        });
    }
    closedir(d);

    std::sort(items->begin(), items->end(), [job](const LoadedEntry& a, const LoadedEntry& b) {
        if (job->foldersFirst && a.isDir != b.isDir) return a.isDir > b.isDir;
        int cmp = 0;
        if (job->sortMode == SORT_BY_SIZE) {
            cmp = (a.size < b.size) ? -1 : ((a.size > b.size) ? 1 : strcasecmp(a.name.String(), b.name.String()));
        } else if (job->sortMode == SORT_BY_TYPE) {
            cmp = strcasecmp(a.typeDesc.String(), b.typeDesc.String());
            if (cmp == 0) cmp = strcasecmp(a.name.String(), b.name.String());
        } else if (job->sortMode == SORT_BY_DATE) {
            cmp = (a.mtime < b.mtime) ? -1 : ((a.mtime > b.mtime) ? 1 : strcasecmp(a.name.String(), b.name.String()));
        } else {
            cmp = strcasecmp(a.name.String(), b.name.String());
        }
        return job->sortDescending ? (cmp > 0) : (cmp < 0);
    });

    BMessage doneMsg(MSG_PANE_LOADED);
    doneMsg.AddInt32("generation", job->generation);
    doneMsg.AddPointer("items", items);
    doneMsg.AddInt32("folders", folders);
    doneMsg.AddInt32("files", files);
    if (job->targetPane.SendMessage(&doneMsg) != B_OK) {
        for (auto& it : *items) { delete it.icon16; delete it.icon48; }
        delete items;
    }

    delete job;
    return 0;
}

void FilePane::LoadDirectory(const entry_ref& dirRef, bool recordHistory)
{
    BPath checkPath(&dirRef);
    BDirectory dir;
    if (checkPath.InitCheck() == B_OK) dir.SetTo(checkPath.Path());
    if (dir.InitCheck() != B_OK) dir.SetTo(&dirRef);
    if (dir.InitCheck() != B_OK) return;

    if (fCurrentNodeRef.node != -1) watch_node(&fCurrentNodeRef, B_STOP_WATCHING, this);
    fCurrentDir = dirRef;
    dir.GetNodeRef(&fCurrentNodeRef);
    watch_node(&fCurrentNodeRef, B_WATCH_DIRECTORY, this);

    int32 tabIdx = fTabBar->Selection();
    if (tabIdx >= 0 && tabIdx < fTabBar->CountTabs()) {
        TabInfo& t = fTabBar->TabAt(tabIdx);
        if (recordHistory) {
            if (fFilterText.Length() > 0) {
                fFilterText = "";
                fFilterControl->SetText("");
                if (!fFilterBar->IsHidden()) fFilterBar->Hide();
            }
            if (t.history.empty() || !(t.history[t.historyIndex] == dirRef)) {
                if (t.historyIndex + 1 < (int32)t.history.size())
                    t.history.erase(t.history.begin() + t.historyIndex + 1, t.history.end());
                t.history.push_back(dirRef);
                t.historyIndex = (int32)t.history.size() - 1;
            }
        }
        fTabBar->UpdateTab(tabIdx, dirRef);
        _UpdateNavButtons();
    }

    BPath path(&dirRef);
    fPathControl->SetText(path.Path());
    fBreadcrumbBar->SetPath(path.Path());
    fTargetWindow.SendMessage('svss');

    int32 gen = atomic_add(&fLoadGeneration, 1) + 1;

    BMessage busyMsg(MSG_PANE_BUSY);
    busyMsg.AddBool("busy", true);
    BString busyText;
    busyText.SetToFormat(TR("Wczytywanie zawartości: %s ..."), path.Path());
    busyMsg.AddString("text", busyText.String());
    fTargetWindow.SendMessage(&busyMsg);

    DirLoadJob* job = new DirLoadJob{
        BMessenger(this), dirRef, gen, fShowHidden, fShowThumbnails, fFilterText,
        fSortMode, fSortDescending, fFoldersFirst
    };
    thread_id tid = spawn_thread(_LoaderWorker, "bemanfm_dir_loader", B_NORMAL_PRIORITY, job);
    if (tid >= 0) resume_thread(tid);
    else delete job;
}

void FilePane::StartFilterWithChar(const char* bytes, int32 numBytes)
{
    if (bytes == nullptr || numBytes <= 0) return;
    if (fFilterBar->IsHidden())
        fFilterBar->Show();

    BString cur(fFilterControl->Text());
    cur.Append(bytes, numBytes);
    fFilterControl->SetText(cur.String());
    fFilterControl->MakeFocus(true);
    if (fFilterControl->TextView() != nullptr)
        fFilterControl->TextView()->Select(cur.Length(), cur.Length());

    fFilterText = cur;
    Reload();
}

void FilePane::EditPath()
{
    fPathCards->SetVisibleItem((int32)1);
    fPathControl->MakeFocus(true);
    if (fPathControl->TextView() != nullptr)
        fPathControl->TextView()->SelectAll();
}

void FilePane::ShowBreadcrumbs()
{
    fPathControl->SetText(BPath(&fCurrentDir).Path());
    fPathCards->SetVisibleItem((int32)0);
    if (IsIconView()) fIconGrid->MakeFocus(true);
    else fFileList->MakeFocus(true);
}

void FilePane::ToggleFilter()
{
    if (fFilterBar->IsHidden()) {
        fFilterBar->Show();
        fFilterControl->MakeFocus(true);
    } else {
        fFilterText = "";
        fFilterControl->SetText("");
        fFilterBar->Hide();
        Reload();
        if (IsIconView()) fIconGrid->MakeFocus(true);
        else fFileList->MakeFocus(true);
    }
}

void FilePane::SelectAll()
{
    atomic_add(&fSelCalcGen, 1);
    fAsyncSelText = "";
    if (IsIconView()) fIconGrid->SelectAll();
    else for (int32 i = 0; i < fFileList->CountRows(); i++) fFileList->AddToSelection(fFileList->RowAt(i));
    if (fActive) {
        BMessage msg(MSG_PANE_ACTIVATED);
        msg.AddPointer("pane", this);
        fTargetWindow.SendMessage(&msg);
    }
}

void FilePane::SelectByNames(const std::vector<BString>& names)
{
    atomic_add(&fSelCalcGen, 1);
    fAsyncSelText = "";
    fIconGrid->SelectByNames(names);
    fFileList->DeselectAll();
    for (int32 i = 0; i < fFileList->CountRows(); i++) {
        FileRow* fRow = dynamic_cast<FileRow*>(fFileList->RowAt(i));
        if (fRow != nullptr) {
            BString rowName(fRow->Ref().name);
            for (const auto& n : names) {
                if (rowName == n) {
                    fFileList->AddToSelection(fRow);
                    break;
                }
            }
        }
    }
    if (fActive) {
        BMessage msg(MSG_PANE_ACTIVATED);
        msg.AddPointer("pane", this);
        fTargetWindow.SendMessage(&msg);
    }
}

void FilePane::InvertSelection()
{
    atomic_add(&fSelCalcGen, 1);
    fAsyncSelText = "";
    fIconGrid->InvertSelection();
    for (int32 i = 0; i < fFileList->CountRows(); i++) {
        BRow* row = fFileList->RowAt(i);
        if (row->IsSelected()) fFileList->Deselect(row);
        else fFileList->AddToSelection(row);
    }
    if (fActive) {
        BMessage msg(MSG_PANE_ACTIVATED);
        msg.AddPointer("pane", this);
        fTargetWindow.SendMessage(&msg);
    }
}

void FilePane::SelectByPattern(const char* pattern)
{
    if (pattern == nullptr || strlen(pattern) == 0) return;
    std::vector<BString> matched;
    for (int32 i = 0; i < fFileList->CountRows(); i++) {
        FileRow* fRow = dynamic_cast<FileRow*>(fFileList->RowAt(i));
        if (fRow != nullptr && fnmatch(pattern, fRow->Ref().name, FNM_CASEFOLD) == 0)
            matched.push_back(BString(fRow->Ref().name));
    }
    SelectByNames(matched);
}

static std::map<BString, off_t> sDirSizeCache;

static BString _FormatBytes(off_t bytes)
{
    BString s;
    if (bytes < 1024) s.SetToFormat("%" B_PRIdOFF " B", bytes);
    else if (bytes < 1024 * 1024) s.SetToFormat("%.1f KB", bytes / 1024.0);
    else if (bytes < 1024LL * 1024 * 1024) s.SetToFormat("%.1f MB", bytes / (1024.0 * 1024.0));
    else s.SetToFormat("%.2f GB", bytes / (1024.0 * 1024.0 * 1024.0));
    return s;
}

static off_t _SumDirBytes(const char* dirPath, bigtime_t deadline, bool& partial, int32* genPtr = nullptr, int32 expectedGen = 0)
{
    DIR* d = opendir(dirPath);
    if (d == nullptr) return 0;
    off_t sum = 0;
    struct dirent* dp = nullptr;
    while ((dp = readdir(d)) != nullptr) {
        if (dp->d_name[0] == '\0' || strcmp(dp->d_name, ".") == 0 || strcmp(dp->d_name, "..") == 0)
            continue;
        if (genPtr != nullptr && atomic_get(genPtr) != expectedGen) {
            partial = true;
            break;
        }
        if (deadline > 0 && system_time() > deadline) {
            partial = true;
            break;
        }
        BPath sub(dirPath, dp->d_name);
        struct stat st;
        if (lstat(sub.Path(), &st) == 0) {
            if (S_ISDIR(st.st_mode))
                sum += _SumDirBytes(sub.Path(), deadline, partial, genPtr, expectedGen);
            else if (S_ISREG(st.st_mode))
                sum += st.st_size;
        }
    }
    closedir(d);
    return sum;
}

struct SelSizeJob {
    BMessenger targetPane;
    std::vector<BString> paths;
    int32* genPtr;
    int32 gen;
};

BString FilePane::StatusText() const
{
    int32 total = fTotalFolders + fTotalFiles;
    BString text;
    text.SetToFormat(TR("Elementów: %d (%d folderów, %d plików)"), total, fTotalFolders, fTotalFiles);
    auto sel = SelectedRefs();
    if (!sel.empty()) {
        if (fAsyncSelText.Length() > 0) {
            text << fAsyncSelText;
            return text;
        }

        off_t selBytes = 0;
        bool partial = false;
        bigtime_t deadline = system_time() + 18000;
        std::vector<BString> pathsToCalc;

        for (const auto& r : sel) {
            BPath p(&r);
            if (p.InitCheck() != B_OK) continue;
            BString pStr(p.Path());
            pathsToCalc.push_back(pStr);

            auto it = sDirSizeCache.find(pStr);
            if (it != sDirSizeCache.end()) {
                selBytes += it->second;
                continue;
            }
            struct stat st;
            if (stat(pStr.String(), &st) == 0) {
                if (S_ISDIR(st.st_mode)) {
                    bool subPartial = false;
                    off_t subSz = _SumDirBytes(pStr.String(), deadline, subPartial);
                    if (!subPartial) sDirSizeCache[pStr] = subSz;
                    else partial = true;
                    selBytes += subSz;
                } else {
                    selBytes += st.st_size;
                }
            }
        }

        BString selStr = _FormatBytes(selBytes);
        BString extra;
        extra.SetToFormat(TR("   |   Zaznaczono: %zu (%s%s)"), sel.size(), partial ? ">" : "", selStr.String());
        text << extra;

        if (partial) {
            FilePane* self = const_cast<FilePane*>(this);
            int32 gen = atomic_add(&self->fSelCalcGen, 1) + 1;
            SelSizeJob* job = new SelSizeJob{ BMessenger(self), pathsToCalc, &self->fSelCalcGen, gen };
            thread_id tid = spawn_thread([](void* data) -> int32 {
                SelSizeJob* j = (SelSizeJob*)data;
                off_t exactTotal = 0;
                bool aborted = false;
                for (const auto& pStr : j->paths) {
                    if (atomic_get(j->genPtr) != j->gen) { aborted = true; break; }
                    struct stat st;
                    if (stat(pStr.String(), &st) == 0) {
                        if (S_ISDIR(st.st_mode)) {
                            bool pFlag = false;
                            off_t sz = _SumDirBytes(pStr.String(), 0, pFlag, j->genPtr, j->gen);
                            if (!pFlag) exactTotal += sz;
                            else aborted = true;
                        } else {
                            exactTotal += st.st_size;
                        }
                    }
                }
                if (!aborted && atomic_get(j->genPtr) == j->gen) {
                    BMessage done('slsz');
                    done.AddInt32("gen", j->gen);
                    done.AddInt64("bytes", exactTotal);
                    done.AddInt32("count", (int32)j->paths.size());
                    j->targetPane.SendMessage(&done);
                }
                delete j;
                return 0;
            }, "bemanfm_selsize", B_LOW_PRIORITY, job);
            if (tid >= 0) resume_thread(tid);
            else delete job;
        }
    }
    return text;
}

std::vector<entry_ref> FilePane::SelectedRefs() const
{
    if (IsIconView()) return fIconGrid->SelectedRefs();
    std::vector<entry_ref> refs;
    BRow* row = nullptr;
    while ((row = fFileList->CurrentSelection(row)) != nullptr) {
        FileRow* fRow = dynamic_cast<FileRow*>(row);
        if (fRow != nullptr) refs.push_back(fRow->Ref());
    }
    return refs;
}

bool FilePane::ContainsView(BView* view) const
{
    for (BView* v = view; v != nullptr; v = v->Parent())
        if (v == this) return true;
    return false;
}

BRow* FilePane::ListRowAtScreen(BPoint screenWhere) const
{
    return fFileList->RowAt(fFileList->ScrollView()->ConvertFromScreen(screenWhere));
}

void FilePane::SelectSingleListRow(BRow* row)
{
    fFileList->DeselectAll();
    fFileList->AddToSelection(row);
}

void FilePane::MessageReceived(BMessage* message)
{
    switch (message->what) {
        case MSG_TAB_ADD_BTN:
            AddTab(fCurrentDir, true);
            break;
        case MSG_TAB_CLOSE_BTN: {
            int32 idx = -1;
            if (message->FindInt32("index", &idx) == B_OK && fTabBar->CountTabs() > 1) {
                fTabBar->RemoveTab(idx);
                int32 nextIdx = fTabBar->Selection();
                SetIconView(fTabBar->TabAt(nextIdx).useIcons);
                LoadDirectory(fTabBar->TabAt(nextIdx).dirRef, false);
            }
            break;
        }
        case 'rqth': {
            if (!fShowThumbnails || !IsIconView()) break;
            std::vector<ThumbTask> tasks;
            int32 idx = -1;
            for (int32 i = 0; message->FindInt32("idx", i, &idx) == B_OK; i++) {
                if (idx < 0 || fIconGrid->IsItemDir(idx)) continue;
                entry_ref ref = fIconGrid->ItemRef(idx);
                if (!_IsImageExt(ref.name)) continue;
                BPath fp(&ref);
                if (fp.InitCheck() != B_OK) continue;
                struct stat st;
                if (stat(fp.Path(), &st) != 0 || st.st_size <= 0 || st.st_size > 12 * 1024 * 1024) continue;

                BString key;
                key.SetToFormat("%s|%lld|%ld|%d", fp.Path(), (long long)st.st_size, (long)st.st_mtime, (int)fIconGrid->IconSize());
                BBitmap* cached = _GetCachedThumb(key);
                if (cached != nullptr) {
                    fIconGrid->UpdateItemIcon(idx, cached);
                } else {
                    tasks.push_back({ idx, BString(fp.Path()), fIconGrid->IconSize() });
                }
            }
            if (!tasks.empty()) {
                ThumbJob* tj = new ThumbJob{ BMessenger(this), &fLoadGeneration, fLoadGeneration, std::move(tasks) };
                thread_id ttid = spawn_thread([](void* d) -> int32 {
                    ThumbJob* job = (ThumbJob*)d;
                    for (const auto& t : job->tasks) {
                        if (atomic_get(job->genPtr) != job->gen) break;
                        struct stat st;
                        if (stat(t.path.String(), &st) != 0) continue;
                        BString key;
                        key.SetToFormat("%s|%lld|%ld|%d", t.path.String(), (long long)st.st_size, (long)st.st_mtime, (int)t.iconSize);
                        BBitmap* bmp = _GetCachedThumb(key);
                        if (bmp == nullptr) {
                            bmp = _CreateThumbnail(t.path.String(), t.iconSize);
                            if (bmp != nullptr) _PutCachedThumb(key, bmp);
                        }
                        if (bmp != nullptr) {
                            if (atomic_get(job->genPtr) != job->gen) { delete bmp; break; }
                            BMessage m('thmb');
                            m.AddInt32("gen", job->gen);
                            m.AddInt32("idx", t.index);
                            m.AddPointer("bmp", bmp);
                            if (job->targetPane.SendMessage(&m) != B_OK) { delete bmp; break; }
                        }
                        snooze(5000);
                    }
                    delete job;
                    return 0;
                }, "bemanfm_thumbs", B_LOW_PRIORITY, tj);
                if (ttid >= 0) resume_thread(ttid);
                else delete tj;
            }
            break;
        }
        case 'thmb': {
            int32 gen = 0, idx = -1;
            void* ptr = nullptr;
            if (message->FindInt32("gen", &gen) == B_OK && message->FindInt32("idx", &idx) == B_OK
                && message->FindPointer("bmp", &ptr) == B_OK && ptr != nullptr) {
                BBitmap* bmp = static_cast<BBitmap*>(ptr);
                if (gen == fLoadGeneration) fIconGrid->UpdateItemIcon(idx, bmp);
                else delete bmp;
            }
            break;
        }
        case MSG_PANE_LOADED: {
            int32 gen = 0;
            void* ptr = nullptr;
            int32 folders = 0, files = 0;
            if (message->FindInt32("generation", &gen) == B_OK
                && message->FindPointer("items", &ptr) == B_OK && ptr != nullptr) {
                auto* items = static_cast<std::vector<LoadedEntry>*>(ptr);
                if (gen == fLoadGeneration) {
                    fFileList->Clear();
                    fIconGrid->Clear();
                    fTotalFolders = 0;
                    fTotalFiles = 0;
                    message->FindInt32("folders", &folders);
                    message->FindInt32("files", &files);
                    fTotalFolders = folders;
                    fTotalFiles = files;

                    for (int32 i = 0; i < (int32)items->size(); i++) {
                        const auto& it = (*items)[i];
                        fFileList->AddRow(new FileRow(it.ref, it.icon16, it.name.String(), it.size, it.typeDesc.String(), it.mtime, it.isDir));
                        fIconGrid->AddItem(it.ref, it.icon48, it.name.String(), it.isDir);
                    }
                    fIconGrid->Commit();
                    if (fPendingSelectName.Length() > 0) {
                        std::vector<BString> one = { fPendingSelectName };
                        fPendingSelectName = "";
                        SelectByNames(one);
                        if (fFileList->CurrentSelection() != nullptr) fFileList->ScrollTo(fFileList->CurrentSelection());
                    }

                    if (fActive) {
                        BMessage msg(MSG_PANE_ACTIVATED);
                        msg.AddPointer("pane", this);
                        fTargetWindow.SendMessage(&msg);
                    }
                } else {
                    for (auto& it : *items) { delete it.icon16; delete it.icon48; }
                }
                BMessage busyMsg(MSG_PANE_BUSY);
                busyMsg.AddBool("busy", false);
                fTargetWindow.SendMessage(&busyMsg);
                delete items;
            }
            break;
        }
        case MSG_TAB_CHANGED: {
            int32 idx = -1;
            if (message->FindInt32("index", &idx) == B_OK && idx >= 0 && idx < fTabBar->CountTabs()) {
                fTabBar->SetSelection(idx);
                SetIconView(fTabBar->TabAt(idx).useIcons);
                LoadDirectory(fTabBar->TabAt(idx).dirRef, false);
            }
            break;
        }
        case MSG_PANE_MID_CLICK: {
            entry_ref ref;
            if (message->FindRef("refs", &ref) == B_OK) AddTab(ref, false);
            break;
        }
        case B_SIMPLE_DATA: {
            if (message->HasRef("refs")) {
                entry_ref destDir = fCurrentDir;
                BPoint dropPoint;
                if (message->FindPoint("_drop_point_", &dropPoint) == B_OK) {
                    if (!IsIconView()) {
                        BRow* row = ListRowAtScreen(dropPoint);
                        FileRow* fRow = dynamic_cast<FileRow*>(row);
                        if (fRow != nullptr && fRow->IsDir()) destDir = fRow->Ref();
                    } else {
                        BPoint gridPt = fIconGrid->ConvertFromScreen(dropPoint);
                        int32 idx = fIconGrid->IndexAtPoint(gridPt);
                        if (idx >= 0 && fIconGrid->IsItemDir(idx)) destDir = fIconGrid->ItemRef(idx);
                    }
                }
                int32 modifiers = 0; uint32 userAction = 0;
                message->FindInt32("modifiers", &modifiers);
                message->FindUInt32("be:user_action", &userAction);
                bool forceCopy = (modifiers & (B_COMMAND_KEY | B_OPTION_KEY)) != 0 || userAction == B_COPY_TARGET;

                std::vector<entry_ref> refsToProcess;
                entry_ref srcRef;
                for (int32 i = 0; message->FindRef("refs", i, &srcRef) == B_OK; i++) {
                    BEntry srcEntry(&srcRef), parentEntry; entry_ref srcParentRef;
                    if (srcEntry.GetParent(&parentEntry) == B_OK && parentEntry.GetRef(&srcParentRef) == B_OK)
                        if (srcParentRef == destDir) continue;
                    refsToProcess.push_back(srcRef);
                }
                if (!refsToProcess.empty()) {
                    bool isMove = (!forceCopy && refsToProcess[0].device == destDir.device);
                    FileProgressWindow* pw = new FileProgressWindow(refsToProcess, destDir, isMove);
                    if (Window() != nullptr) pw->CenterIn(Window()->Frame());
                    pw->Show();
                }
            }
            break;
        }
        case B_NODE_MONITOR: {
            delete fReloadTimer;
            fReloadTimer = new BMessageRunner(BMessenger(this), new BMessage('drld'), 90000, 1);
            break;
        }
        case 'rfrp':
        case 'drld': {
            delete fReloadTimer;
            fReloadTimer = nullptr;
            Reload();
            break;
        }
        case MSG_PANE_BACK: GoBack(); break;
        case MSG_PANE_FORWARD: GoForward(); break;
        case MSG_PANE_FILTER_CHG:
            fFilterText = fFilterControl->Text();
            Reload();
            break;
        case MSG_PANE_FILTER_CLR:
            fFilterText = "";
            fFilterControl->SetText("");
            if (!fFilterBar->IsHidden()) fFilterBar->Hide();
            Reload();
            if (IsIconView()) fIconGrid->MakeFocus(true);
            else fFileList->MakeFocus(true);
            break;
        case MSG_PANE_UP: {
            BEntry entry(&fCurrentDir), parent;
            if (entry.GetParent(&parent) == B_OK) {
                entry_ref parentRef;
                if (parent.GetRef(&parentRef) == B_OK) LoadDirectory(parentRef);
            }
            break;
        }
        case 'pped': EditPath(); break;
        case 'ppbc': {
            const char* p = nullptr;
            if (message->FindString("path", &p) == B_OK && p != nullptr)
                LoadDirectory(p);
            break;
        }
        case MSG_PANE_PATH:
            LoadDirectory(fPathControl->Text());
            ShowBreadcrumbs();
            break;
        case MSG_PANE_VIEW_LIST: SetIconView(false); break;
        case MSG_PANE_VIEW_ICONS: SetIconView(true); break;
        case MSG_PANE_SORT_MENU: {
            BPopUpMenu* sm = new BPopUpMenu("sort_popup", false, false);
            BMenuItem* mName = new BMenuItem(TR("Nazwa"), new BMessage('srt0'));
            mName->SetMarked(fSortMode == SORT_BY_NAME);
            BMenuItem* mSize = new BMenuItem(TR("Rozmiar"), new BMessage('srt1'));
            mSize->SetMarked(fSortMode == SORT_BY_SIZE);
            BMenuItem* mType = new BMenuItem(TR("Typ pliku (MIME)"), new BMessage('srt2'));
            mType->SetMarked(fSortMode == SORT_BY_TYPE);
            BMenuItem* mDate = new BMenuItem(TR("Data modyfikacji"), new BMessage('srt3'));
            mDate->SetMarked(fSortMode == SORT_BY_DATE);
            BMenuItem* mDesc = new BMenuItem(TR("Malejąco"), new BMessage('srtd'));
            mDesc->SetMarked(fSortDescending);
            BMenuItem* mFirs = new BMenuItem(TR("Katalogi na początku"), new BMessage('srtf'));
            mFirs->SetMarked(fFoldersFirst);

            sm->AddItem(mName);
            sm->AddItem(mSize);
            sm->AddItem(mType);
            sm->AddItem(mDate);
            sm->AddSeparatorItem();
            sm->AddItem(mDesc);
            sm->AddSeparatorItem();
            sm->AddItem(mFirs);
            sm->SetTargetForItems(this);

            BPoint pt = fSortBtn->ConvertToScreen(BPoint(0, fSortBtn->Bounds().Height()));
            sm->Go(pt, true, true, true);
            break;
        }
        case 'srt0':
        case 'srt1':
        case 'srt2':
        case 'srt3':
        case 'srtd':
        case 'srtf': {
            if (message->what == 'srt0') fSortMode = SORT_BY_NAME;
            else if (message->what == 'srt1') fSortMode = SORT_BY_SIZE;
            else if (message->what == 'srt2') fSortMode = SORT_BY_TYPE;
            else if (message->what == 'srt3') fSortMode = SORT_BY_DATE;
            else if (message->what == 'srtd') fSortDescending = !fSortDescending;
            else if (message->what == 'srtf') fFoldersFirst = !fFoldersFirst;

            SetViewOptions(fShowHidden, fSortMode, fSortDescending, fFoldersFirst);
            BMessage syncMsg(MSG_PANE_SORT_CHG);
            syncMsg.AddInt32("mode", (int32)fSortMode);
            syncMsg.AddBool("desc", fSortDescending);
            syncMsg.AddBool("ffirst", fFoldersFirst);
            fTargetWindow.SendMessage(&syncMsg);
            break;
        }
        case 'slsz': {
            int32 gen = 0, cnt = 0;
            int64 bytes = 0;
            if (message->FindInt32("gen", &gen) == B_OK && gen == fSelCalcGen
                && message->FindInt64("bytes", &bytes) == B_OK && message->FindInt32("count", &cnt) == B_OK) {
                BString szStr = _FormatBytes(bytes);
                fAsyncSelText.SetToFormat(TR("   |   Zaznaczono: %" B_PRId32 " (%s)"), cnt, szStr.String());
                if (fActive) {
                    BMessage msg(MSG_PANE_ACTIVATED);
                    msg.AddPointer("pane", this);
                    fTargetWindow.SendMessage(&msg);
                }
            }
            break;
        }
        case MSG_PANE_SEL_CHANGE: {
            atomic_add(&fSelCalcGen, 1);
            fAsyncSelText = "";
            if (fActive) {
                BMessage msg(MSG_PANE_ACTIVATED);
                msg.AddPointer("pane", this);
                fTargetWindow.SendMessage(&msg);
            }
            break;
        }
        case MSG_PANE_INVOKED: {
            if (IsIconView()) {
                int32 idx = fIconGrid->FirstSelectedIndex();
                if (idx >= 0) {
                    if (fIconGrid->IsItemDir(idx)) LoadDirectory(fIconGrid->ItemRef(idx));
                    else { entry_ref ref = fIconGrid->ItemRef(idx); MimeHelper::LaunchRef(ref); }
                }
            } else {
                FileRow* row = dynamic_cast<FileRow*>(fFileList->CurrentSelection());
                if (row != nullptr) {
                    if (row->IsDir()) LoadDirectory(row->Ref());
                    else { entry_ref ref = row->Ref(); MimeHelper::LaunchRef(ref); }
                }
            }
            break;
        }
        default: BGroupView::MessageReceived(message); break;
    }
}
