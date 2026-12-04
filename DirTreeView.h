#include "SystemIcons.h"
#include <CardLayout.h>
#include <ScrollView.h>
#include <ScrollBar.h>
#ifndef DIRTREEVIEW_H
#define DIRTREEVIEW_H

#include <OutlineListView.h>
#include <ListItem.h>
#include <Bitmap.h>
#include <Directory.h>
#include <Entry.h>
#include <FindDirectory.h>
#include <MimeType.h>
#include <NodeInfo.h>
#include <Path.h>
#include <String.h>
#include <View.h>
#include <algorithm>
#include <vector>

class DirTreeItem : public BStringItem {
public:
    DirTreeItem(const char* name, const entry_ref& ref, uint32 outlineLevel, bool expanded = false, int32 iconSize = 22)
        : BStringItem(name, outlineLevel, expanded),
          fRef(ref),
          fPopulated(false),
          fIcon(nullptr),
          fIconSize(iconSize)
    {
        RefreshIcon();
    }

    virtual ~DirTreeItem()
    {
        delete fIcon;
    }

    void RefreshIcon()
    {
        delete fIcon;
        fIcon = nullptr;
        const int32 kIconSize = fIconSize;
        fIcon = new BBitmap(BRect(0, 0, kIconSize - 1, kIconSize - 1), B_RGBA32);

        bool loaded = false;
        BPath itemPath(&fRef);
        BPath homePath, trashPath;
        if (find_directory(B_USER_DIRECTORY, &homePath) == B_OK && itemPath == homePath) {
            delete fIcon;
            fIcon = SystemIcons::GetHomeIcon(kIconSize);
            loaded = (fIcon != nullptr);
            if (!loaded) fIcon = new BBitmap(BRect(0, 0, kIconSize - 1, kIconSize - 1), B_RGBA32);
        } else if (find_directory(B_TRASH_DIRECTORY, &trashPath) == B_OK && itemPath == trashPath) {
            BDirectory trashDir(&fRef);
            BEntry e;
            bool isEmpty = true;
            while (trashDir.GetNextEntry(&e) == B_OK) {
                char name[B_FILE_NAME_LENGTH];
                if (e.GetName(name) == B_OK && name[0] != '.') { isEmpty = false; break; }
            }
            delete fIcon;
            fIcon = SystemIcons::LoadFromTrackerRes(isEmpty ? "R_TrashIcon" : "R_TrashFullIcon", kIconSize);
            loaded = (fIcon != nullptr);
            if (!loaded) fIcon = new BBitmap(BRect(0, 0, kIconSize - 1, kIconSize - 1), B_RGBA32);
        }

        if (!loaded) {
            entry_ref iconRef = fRef;
            BEntry e(&fRef, false);
            if (e.InitCheck() == B_OK && e.IsSymLink()) {
                BEntry target(&fRef, true);
                if (target.InitCheck() == B_OK) target.GetRef(&iconRef);
            }
            if (BNodeInfo::GetTrackerIcon(&iconRef, fIcon, (icon_size)kIconSize) == B_OK)
                loaded = true;
        }

        if (!loaded) {
            delete fIcon;
            fIcon = nullptr;
        }
    }

    virtual void DrawItem(BView* owner, BRect frame, bool complete = false)
    {
        if (IsSelected() || complete) {
            rgb_color color = IsSelected()
                ? ui_color(B_LIST_SELECTED_BACKGROUND_COLOR)
                : owner->ViewColor();
            owner->SetHighColor(color);
            owner->FillRect(frame);
        }

        float x = frame.left + (fIconSize >= 24 ? 7.0f : 4.0f);
        if (fIcon != nullptr) {
            owner->SetDrawingMode(B_OP_ALPHA);
            owner->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
            float iconY = frame.top + (frame.Height() - fIconSize) / 2.0f;
            owner->DrawBitmap(fIcon, BPoint(x, iconY));
            owner->SetDrawingMode(B_OP_COPY);
            x += fIconSize + 6.0f;
        }

        owner->SetHighColor(IsSelected()
            ? ui_color(B_LIST_SELECTED_ITEM_TEXT_COLOR)
            : ui_color(B_LIST_ITEM_TEXT_COLOR));

        font_height fh;
        owner->GetFontHeight(&fh);
        float textY = frame.top + (frame.Height() + fh.ascent - fh.descent) / 2.0f;
        owner->DrawString(Text(), BPoint(x, textY));
    }

    virtual void Update(BView* owner, const BFont* font)
    {
        BStringItem::Update(owner, font);
        float minH = (fIconSize >= 24) ? 30.0f : 26.0f;
        if (Height() < minH)
            SetHeight(minH);
    }

    entry_ref Ref() const { return fRef; }
    bool IsPopulated() const { return fPopulated; }
    void SetPopulated(bool populated) { fPopulated = populated; }

protected:
    entry_ref fRef;
    bool fPopulated;
    BBitmap* fIcon;
    int32 fIconSize;
};

class DirTreeView : public BOutlineListView {
public:
    DirTreeView(const char* name)
        : BOutlineListView(name, B_SINGLE_SELECTION_LIST),
          fVScrollBar(nullptr), fScrollHost(nullptr), fLastClickIdx(-1), fLastClickTime(0), fIgnoreSelect(false)
    {
    }

    virtual void MouseDown(BPoint where)
    {
        int32 idx = IndexOf(where);
        bigtime_t now = system_time();
        if (idx >= 0 && idx == fLastClickIdx && (now - fLastClickTime) < 400000) {
            BListItem* item = ItemAt(idx);
            if (item != nullptr)
                ExpandOrCollapse(item, !item->IsExpanded());
            fLastClickIdx = -1;
            return;
        }
        fLastClickIdx = idx;
        fLastClickTime = now;
        BOutlineListView::MouseDown(where);
    }

    void SetScrollHost(BView* host) { fScrollHost = host; }
    void InitRoot(const char* rootPath, const char* label)
    {
        MakeEmpty();
        entry_ref ref;
        if (get_ref_for_path(rootPath, &ref) == B_OK) {
            DirTreeItem* root = new DirTreeItem(label, ref, 0, true);
            AddItem(root);
            _PopulateChildren(root);
            _UpdateHorizontalScrollBar();
        }
    }

    void SelectPath(const char* targetPath)
    {
        if (targetPath == nullptr || strlen(targetPath) == 0) return;
        if (FullListCountItems() == 0) InitRoot("/", "/");

        BPath target(targetPath);
        if (target.InitCheck() != B_OK) return;

        // Zbieramy kolejne prefiksy ścieżki od "/" do celu
        std::vector<BString> chain;
        BPath cur = target;
        while (cur.InitCheck() == B_OK) {
            chain.push_back(BString(cur.Path()));
            if (strcmp(cur.Path(), "/") == 0) break;
            if (cur.GetParent(&cur) != B_OK) break;
        }
        std::reverse(chain.begin(), chain.end());

        DirTreeItem* foundItem = nullptr;
        for (const auto& stepPath : chain) {
            for (int32 i = 0; i < FullListCountItems(); i++) {
                DirTreeItem* it = dynamic_cast<DirTreeItem*>(FullListItemAt(i));
                if (it != nullptr) {
                    entry_ref r = it->Ref();
                    BPath p(&r);
                    if (p.InitCheck() == B_OK && stepPath == p.Path()) {
                        foundItem = it;
                        if (stepPath != target.Path() && !it->IsExpanded())
                            Expand(it);
                        break;
                    }
                }
            }
        }

        if (foundItem != nullptr) {
            int32 visIdx = IndexOf(foundItem);
            if (visIdx >= 0 && CurrentSelection() != visIdx) {
                fIgnoreSelect = true;
                Select(visIdx);
                ScrollToSelection();
                fIgnoreSelect = false;
            }
        }
    }

    virtual void ExpandOrCollapse(BListItem* item, bool expand)
    {
        if (expand) {
            DirTreeItem* dirItem = dynamic_cast<DirTreeItem*>(item);
            if (dirItem != nullptr && !dirItem->IsPopulated()) {
                int32 idx = FullListIndexOf(dirItem);
                if (idx >= 0 && idx + 1 < FullListCountItems()) {
                    BListItem* next = FullListItemAt(idx + 1);
                    if (next != nullptr && next->OutlineLevel() > dirItem->OutlineLevel()) {
                        RemoveItem(next);
                        delete next;
                    }
                }
                _PopulateChildren(dirItem);
            }
        }
        BOutlineListView::ExpandOrCollapse(item, expand);
        _UpdateHorizontalScrollBar();
    }

    virtual void AttachedToWindow()
    {
        BOutlineListView::AttachedToWindow();
        if (FullListCountItems() == 0)
            InitRoot("/", "/");
        for (int32 i = 0; i < FullListCountItems(); i++) {
            BListItem* it = FullListItemAt(i);
            if (it != nullptr) it->Update(this, be_plain_font);
        }
        Invalidate();
    }

    virtual void DoLayout()
    {
        BOutlineListView::DoLayout();
        _UpdateHorizontalScrollBar();
    }

    virtual void FrameResized(float newWidth, float newHeight)
    {
        BOutlineListView::FrameResized(newWidth, newHeight);
        _UpdateHorizontalScrollBar();
    }

    void _UpdateHorizontalScrollBar()
    {
    }

    BScrollBar* fVScrollBar;
    BView* fScrollHost;
    int32 fLastClickIdx;
    bigtime_t fLastClickTime;
    bool fIgnoreSelect;

private:
    void _PopulateChildren(DirTreeItem* parent)
    {
        parent->SetPopulated(true);
        entry_ref parentRef = parent->Ref();
        BDirectory dir(&parentRef);
        if (dir.InitCheck() != B_OK) return;

        std::vector<entry_ref> subDirs;
        BEntry entry;
        while (dir.GetNextEntry(&entry) == B_OK) {
            entry_ref ref;
            if (entry.GetRef(&ref) != B_OK || ref.name[0] == '.') continue;
            bool isDir = entry.IsDirectory();
            if (entry.IsSymLink()) {
                BEntry target(&ref, true);
                if (target.InitCheck() == B_OK && target.IsDirectory()) isDir = true;
            }
            if (isDir) subDirs.push_back(ref);
        }

        std::sort(subDirs.begin(), subDirs.end(), [](const entry_ref& a, const entry_ref& b) {
            return strcasecmp(a.name, b.name) < 0;
        });

        uint32 childLevel = parent->OutlineLevel() + 1;
        for (int32 i = (int32)subDirs.size() - 1; i >= 0; i--) {
            DirTreeItem* child = new DirTreeItem(subDirs[i].name, subDirs[i], childLevel, false);
            AddUnder(child, parent);
            if (_HasSubDirs(subDirs[i])) {
                AddUnder(new BStringItem("...", childLevel + 1, false), child);
                Collapse(child);
            }
        }
    }

    bool _HasSubDirs(const entry_ref& dirRef)
    {
        BDirectory dir(&dirRef);
        if (dir.InitCheck() != B_OK) return false;
        BEntry entry;
        while (dir.GetNextEntry(&entry) == B_OK) {
            entry_ref ref;
            if (entry.GetRef(&ref) != B_OK || ref.name[0] == '.') continue;
            if (entry.IsDirectory()) return true;
        }
        return false;
    }
};
#endif
