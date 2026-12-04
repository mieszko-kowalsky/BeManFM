#include "SystemIcons.h"
#ifndef ICONMENUITEM_H
#define ICONMENUITEM_H

#include <MenuItem.h>
#include <Bitmap.h>
#include <Entry.h>
#include <MimeType.h>
#include <NodeInfo.h>
#include <View.h>

enum MenuIconKind {
    MICON_NEW_TAB = 0,
    MICON_CLOSE_TAB,
    MICON_NEW_FOLDER,
    MICON_PROPERTIES,
    MICON_QUIT,
    MICON_SELECT_ALL,
    MICON_CUT,
    MICON_COPY,
    MICON_PASTE,
    MICON_TO_OTHER,
    MICON_RENAME,
    MICON_TRASH,
    MICON_DUAL_PANE,
    MICON_TOOLBAR,
    MICON_VIEW_LIST,
    MICON_VIEW_ICONS,
    MICON_SORT,
    MICON_HIDDEN
};

class IconMenuItem : public BMenuItem {
public:
    IconMenuItem(const char* label, BMessage* message, BBitmap* icon, char shortcut = 0, uint32 modifiers = 0)
        : BMenuItem(label, message, shortcut, modifiers),
          fIcon(icon)
    {
    }

    IconMenuItem(BMenu* subMenu, BBitmap* icon)
        : BMenuItem(subMenu),
          fIcon(icon)
    {
    }

    virtual ~IconMenuItem()
    {
        delete fIcon;
    }

    virtual void GetContentSize(float* width, float* height)
    {
        BMenuItem::GetContentSize(width, height);
        *width += 22.0f;
        if (*height < 19.0f) *height = 19.0f;
    }

    virtual void DrawContent()
    {
        BMenu* menu = Menu();
        BPoint drawPt = ContentLocation();

        if (menu != nullptr) {
            if (fIcon != nullptr) {
                menu->SetDrawingMode(B_OP_ALPHA);
                menu->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
                BRect frame = Frame();
                float iconY = frame.top + (frame.Height() - 16.0f) / 2.0f;
                menu->DrawBitmap(fIcon, BPoint(drawPt.x, iconY));
                menu->SetDrawingMode(B_OP_COPY);
            }
            menu->MovePenTo(drawPt.x + 22.0f, drawPt.y);
        }
        BMenuItem::DrawContent();
    }

    static BBitmap* IconForRef(const entry_ref& ref)
    {
        BBitmap* bmp = new BBitmap(BRect(0, 0, 15, 15), B_RGBA32);
        if (BNodeInfo::GetTrackerIcon(&ref, bmp, B_MINI_ICON) != B_OK) {
            delete bmp;
            return nullptr;
        }
        return bmp;
    }

    static BBitmap* IconForMime(const char* mimeStr)
    {
        BBitmap* bmp = new BBitmap(BRect(0, 0, 15, 15), B_RGBA32);
        BMimeType mime(mimeStr);
        if (mime.GetIcon(bmp, B_MINI_ICON) != B_OK) {
            delete bmp;
            return nullptr;
        }
        return bmp;
    }

    static BBitmap* IconForAction(MenuIconKind kind)
    {
        if (kind == MICON_NEW_FOLDER) return IconForMime("application/x-vnd.Be-directory");
        if (kind == MICON_TRASH) return SystemIcons::LoadFromTrackerRes("R_TrashIcon", 16);

        BRect r(0, 0, 15, 15);
        BBitmap* bmp = new BBitmap(r, B_RGBA32, true);
        BView* v = new BView(r, "micon", B_FOLLOW_ALL, 0);
        bmp->AddChild(v);
        bmp->Lock();

        v->SetHighColor(0, 0, 0, 0);
        v->FillRect(r);

        rgb_color fg = ui_color(B_MENU_ITEM_TEXT_COLOR);
        rgb_color accent = ui_color(B_KEYBOARD_NAVIGATION_COLOR);
        v->SetHighColor(fg);
        v->SetPenSize(1.3f);

        switch (kind) {
            case MICON_NEW_TAB:
                v->StrokeRect(BRect(2, 4, 13, 13));
                v->SetHighColor(accent);
                v->StrokeLine(BPoint(8, 6), BPoint(8, 11));
                v->StrokeLine(BPoint(5, 8.5f), BPoint(11, 8.5f));
                break;
            case MICON_CLOSE_TAB:
                v->StrokeRect(BRect(2, 4, 13, 13));
                v->SetHighColor(210, 70, 70, 255);
                v->StrokeLine(BPoint(5, 6), BPoint(10, 11));
                v->StrokeLine(BPoint(5, 11), BPoint(10, 6));
                break;
            case MICON_PROPERTIES:
                v->SetHighColor(accent);
                v->StrokeEllipse(BRect(2, 2, 13, 13));
                v->FillRect(BRect(7, 4, 8, 5));
                v->FillRect(BRect(7, 7, 8, 11));
                break;
            case MICON_QUIT:
                v->SetHighColor(210, 70, 70, 255);
                v->StrokeLine(BPoint(4, 4), BPoint(11, 11));
                v->StrokeLine(BPoint(4, 11), BPoint(11, 4));
                break;
            case MICON_SELECT_ALL:
                v->StrokeRect(BRect(2, 2, 13, 13));
                v->SetHighColor(accent);
                v->FillRect(BRect(4, 4, 11, 11));
                break;
            case MICON_CUT:
                v->StrokeEllipse(BRect(2, 9, 6, 13));
                v->StrokeEllipse(BRect(9, 9, 13, 13));
                v->StrokeLine(BPoint(5, 9), BPoint(11, 2));
                v->StrokeLine(BPoint(10, 9), BPoint(4, 2));
                break;
            case MICON_COPY:
                v->StrokeRect(BRect(2, 2, 10, 11));
                v->SetHighColor(accent);
                v->StrokeRect(BRect(5, 5, 13, 14));
                break;
            case MICON_PASTE:
                v->StrokeRect(BRect(3, 3, 12, 14));
                v->SetHighColor(accent);
                v->FillRect(BRect(5, 1, 10, 4));
                break;
            case MICON_TO_OTHER:
                v->StrokeRect(BRect(1, 3, 6, 12));
                v->StrokeRect(BRect(9, 3, 14, 12));
                v->SetHighColor(accent);
                v->StrokeLine(BPoint(5, 8), BPoint(11, 8));
                v->StrokeLine(BPoint(9, 6), BPoint(11, 8));
                v->StrokeLine(BPoint(9, 10), BPoint(11, 8));
                break;
            case MICON_RENAME:
                v->StrokeRect(BRect(2, 5, 13, 11));
                v->SetHighColor(accent);
                v->StrokeLine(BPoint(9, 3), BPoint(9, 13));
                break;
            case MICON_TOOLBAR:
                v->StrokeRect(BRect(1, 2, 14, 13));
                v->SetHighColor(accent);
                v->FillRect(BRect(2, 3, 13, 6));
                break;
            case MICON_DUAL_PANE:
                v->StrokeRect(BRect(1, 2, 7, 13));
                v->StrokeRect(BRect(8, 2, 14, 13));
                break;
            case MICON_VIEW_LIST:
                for (int y = 4; y <= 12; y += 4) {
                    v->FillRect(BRect(2, y - 1, 4, y + 1));
                    v->StrokeLine(BPoint(6, y), BPoint(13, y));
                }
                break;
            case MICON_VIEW_ICONS:
                v->FillRect(BRect(2, 2, 6, 6));
                v->FillRect(BRect(9, 2, 13, 6));
                v->FillRect(BRect(2, 9, 6, 13));
                v->FillRect(BRect(9, 9, 13, 13));
                break;
            case MICON_SORT:
                v->StrokeLine(BPoint(5, 3), BPoint(5, 13));
                v->StrokeLine(BPoint(3, 10), BPoint(5, 13));
                v->StrokeLine(BPoint(7, 10), BPoint(5, 13));
                v->SetHighColor(accent);
                v->StrokeLine(BPoint(10, 4), BPoint(14, 4));
                v->StrokeLine(BPoint(10, 8), BPoint(13, 8));
                v->StrokeLine(BPoint(10, 12), BPoint(12, 12));
                break;
            case MICON_HIDDEN:
                v->StrokeEllipse(BRect(2, 5, 13, 11));
                v->SetHighColor(accent);
                v->FillEllipse(BRect(6, 6, 9, 10));
                break;
            default:
                break;
        }

        v->Sync();
        bmp->Unlock();
        bmp->RemoveChild(v);
        delete v;
        return bmp;
    }

private:
    BBitmap* fIcon;
};
#endif
