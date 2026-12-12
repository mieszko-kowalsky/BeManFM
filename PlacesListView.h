#include <FindDirectory.h>
#include "Lang.h"
#ifndef PLACESLISTVIEW_H
#define PLACESLISTVIEW_H

#include <ListView.h>
#include <DiskDevice.h>
#include <DiskDeviceRoster.h>
#include <DiskDeviceVisitor.h>
#include <Partition.h>
#include <PopUpMenu.h>
#include <MenuItem.h>
#include <Volume.h>
#include <VolumeRoster.h>
#include <Window.h>
#include "DirTreeView.h"
#include "SystemIcons.h"

class SectionHeaderItem : public BStringItem {
public:
    SectionHeaderItem(const char* title)
        : BStringItem(title, 0, false)
    {
        SetEnabled(false);
    }

    virtual void Update(BView* owner, const BFont* font)
    {
        BStringItem::Update(owner, font);
        SetHeight(22.0f);
    }

    virtual void DrawItem(BView* owner, BRect frame, bool complete = false)
    {
        owner->SetHighColor(owner->ViewColor());
        owner->FillRect(frame);

        BFont smallFont(be_bold_font);
        smallFont.SetSize(be_plain_font->Size() * 0.85f);
        owner->SetFont(&smallFont);

        rgb_color hdrCol = tint_color(ui_color(B_LIST_ITEM_TEXT_COLOR), B_LIGHTEN_1_TINT);
        owner->SetHighColor(hdrCol);

        font_height fh;
        smallFont.GetHeight(&fh);
        float textY = frame.bottom - fh.descent - 3.0f;
        owner->DrawString(Text(), BPoint(frame.left + 8.0f, textY));

        float lineX = frame.left + 8.0f + smallFont.StringWidth(Text()) + 6.0f;
        if (lineX < frame.right - 6.0f) {
            owner->SetHighColor(tint_color(owner->ViewColor(), B_DARKEN_1_TINT));
            float lineY = textY - fh.ascent * 0.35f;
            owner->StrokeLine(BPoint(lineX, lineY), BPoint(frame.right - 6.0f, lineY));
        }

        owner->SetFont(be_plain_font);
    }
};

class PlaceItem : public DirTreeItem {
public:
    // Element zwykły (katalog, zakładka, zamontowany wolumen)
    PlaceItem(const char* label, const entry_ref& ref, bool isVolume = false, partition_id partId = -1, int32 bookmarkIdx = -1)
        : DirTreeItem(label, ref, 0, false, 24),
          fUnmounted(false), fIsVolume(isVolume), fPartitionId(partId), fBookmarkIdx(bookmarkIdx)
    {
        if (isVolume) {
            BPath p(&ref);
            BVolume vol(p.InitCheck() == B_OK ? dev_for_path(p.Path()) : ref.device);
            BBitmap* volBmp = new BBitmap(BRect(0, 0, 23, 23), B_RGBA32);
            if (vol.InitCheck() == B_OK && vol.GetIcon(volBmp, (icon_size)24) == B_OK) {
                delete fIcon;
                fIcon = volBmp;
            } else {
                delete volBmp;
                BBitmap* resBmp = SystemIcons::LoadFromTrackerRes("R_BootVolumeIcon", 24);
                if (resBmp != nullptr) { delete fIcon; fIcon = resBmp; }
            }
        }
    }

    // Element niezamontowanej partycji
    PlaceItem(const char* label, partition_id partId)
        : DirTreeItem(label, entry_ref(), 0, false, 24),
          fUnmounted(true), fIsVolume(true), fPartitionId(partId), fBookmarkIdx(-1)
    {
        delete fIcon;
        fIcon = SystemIcons::LoadFromTrackerRes("R_BootVolumeIcon", 24);
        if (fIcon == nullptr)
            fIcon = SystemIcons::LoadFromMime("application/x-vnd.Be-volume", 24);
    }

    bool IsUnmounted() const { return fUnmounted; }
    bool IsVolume() const { return fIsVolume; }

    void RefreshPlaceIcon()
    {
        if (fUnmounted || fIsVolume) return;
        RefreshIcon();
    }
    partition_id PartitionId() const { return fPartitionId; }
    int32 BookmarkIndex() const { return fBookmarkIdx; }

    virtual void DrawItem(BView* owner, BRect frame, bool complete = false)
    {
        if (!fUnmounted) {
            DirTreeItem::DrawItem(owner, frame, complete);
            return;
        }

        if (IsSelected() || complete) {
            owner->SetHighColor(IsSelected() ? ui_color(B_LIST_SELECTED_BACKGROUND_COLOR) : owner->ViewColor());
            owner->FillRect(frame);
        }

        float x = frame.left + 7.0f;
        if (fIcon != nullptr) {
            owner->SetDrawingMode(B_OP_ALPHA);
            owner->SetBlendingMode(B_CONSTANT_ALPHA, B_ALPHA_OVERLAY);
            owner->SetHighColor(0, 0, 0, 130);
            float iconY = frame.top + (frame.Height() - 24) / 2.0f;
            owner->DrawBitmap(fIcon, BPoint(x, iconY));
            owner->SetDrawingMode(B_OP_COPY);
            x += 30.0f;
        }

        rgb_color txt = IsSelected()
            ? ui_color(B_LIST_SELECTED_ITEM_TEXT_COLOR)
            : tint_color(ui_color(B_LIST_ITEM_TEXT_COLOR), B_LIGHTEN_1_TINT);
        owner->SetHighColor(txt);

        font_height fh;
        owner->GetFontHeight(&fh);
        float textY = frame.top + (frame.Height() + fh.ascent - fh.descent) / 2.0f;
        BString clipped(Text());
        float maxW = frame.right - x - 6.0f;
        owner->TruncateString(&clipped, B_TRUNCATE_MIDDLE, maxW > 20.0f ? maxW : 20.0f);
        owner->DrawString(clipped.String(), BPoint(x, textY));
    }

private:
    bool fUnmounted;
    bool fIsVolume;
    partition_id fPartitionId;
    int32 fBookmarkIdx;
};

class UnmountedVisitor : public BDiskDeviceVisitor {
public:
    UnmountedVisitor(BListView* list) : fList(list) {}

    virtual bool Visit(BDiskDevice* device) { return false; }

    virtual bool Visit(BPartition* partition, int32 level)
    {
        if (partition->ContainsFileSystem() && !partition->IsMounted()) {
            BString name = partition->ContentName();
            if (name.Length() == 0) name = partition->Name();
            if (name.Length() == 0) name = "Wolumen";

            off_t sz = partition->Size();
            BString szStr;
            if (sz >= 1024LL * 1024 * 1024)
                szStr.SetToFormat("%.1f GB", sz / (1024.0 * 1024.0 * 1024.0));
            else
                szStr.SetToFormat("%.0f MB", sz / (1024.0 * 1024.0));

            BString label;
            label.SetToFormat(TR("%s (%s) [zamontuj]"), name.String(), szStr.String());
            fList->AddItem(new PlaceItem(label.String(), partition->ID()));
        }
        return false;
    }

private:
    BListView* fList;
};

class PlacesListView : public BListView {
public:
    PlacesListView(const char* name)
        : BListView(name, B_SINGLE_SELECTION_LIST)
    {
    }

    virtual void MouseDown(BPoint where)
    {
        BMessage* msg = Window()->CurrentMessage();
        int32 buttons = 0;
        if (msg->FindInt32("buttons", &buttons) == B_OK && (buttons & B_SECONDARY_MOUSE_BUTTON)) {
            int32 idx = IndexOf(where);
            if (idx >= 0) {
                Select(idx);
                PlaceItem* item = dynamic_cast<PlaceItem*>(ItemAt(idx));
                if (item != nullptr && !item->IsUnmounted() && !item->IsVolume() && item->BookmarkIndex() < 0) {
                    entry_ref itemRef = item->Ref();
                    BPath trashPath, itemPath(&itemRef);
                    if (find_directory(B_TRASH_DIRECTORY, &trashPath) == B_OK && trashPath == itemPath) {
                        BDirectory trashDir(trashPath.Path());
                        BEntry dummy;
                        if (trashDir.InitCheck() == B_OK && trashDir.GetNextEntry(&dummy) == B_OK) {
                            BPopUpMenu* menu = new BPopUpMenu("trash_ctx", false, false);
                            menu->AddItem(new BMenuItem(TR("Opróżnij Kosz"), new BMessage('empt')));
                            menu->SetTargetForItems(Window());
                            menu->Go(ConvertToScreen(where), true, true, true);
                        }
                        return;
                    }
                }
                if (item != nullptr && item->BookmarkIndex() >= 0) {
                    BPopUpMenu* menu = new BPopUpMenu("bm_ctx", false, false);
                    BMessage* m = new BMessage('dlbm');
                    m->AddInt32("index", item->BookmarkIndex());
                    menu->AddItem(new BMenuItem(TR("Usuń z zakładek"), m));
                    menu->SetTargetForItems(Window());
                    menu->Go(ConvertToScreen(where), true, true, true);
                    return;
                }
                if (item != nullptr && item->IsVolume()) {
                    BPopUpMenu* menu = new BPopUpMenu("vol_ctx", false, false);
                    if (item->IsUnmounted()) {
                        BMessage* m = new BMessage('mntv');
                        m->AddInt32("part_id", item->PartitionId());
                        menu->AddItem(new BMenuItem("Zamontuj wolumen", m));
                    } else {
                        BMessage* m = new BMessage('umtv');
                        entry_ref ref = item->Ref(); m->AddRef("refs", &ref);
                        menu->AddItem(new BMenuItem("Odmontuj wolumen", m));
                    }
                    menu->SetTargetForItems(Window());
                    menu->Go(ConvertToScreen(where), true, true, true);
                    return;
                }
            }
        }
        BListView::MouseDown(where);
    }
};
#endif
