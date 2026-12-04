#ifndef LEFTSIDEBARSWITCHER_H
#define LEFTSIDEBARSWITCHER_H

#include <View.h>
#include <Window.h>
#include <String.h>
#include "SystemIcons.h"
#include "Lang.h"

enum {
    MSG_SIDEBAR_TAB = 'sbtb'
};

class LeftSidebarSwitcher : public BView {
public:
    LeftSidebarSwitcher(BMessenger target)
        : BView("sidebar_switcher", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
          fTarget(target), fSelected(0), fPlacesIcon(nullptr), fTreeIcon(nullptr)
    {
        SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
        SetExplicitMinSize(BSize(120, 28));
        SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, 28));

        fPlacesIcon = SystemIcons::GetHomeIcon(16);
        fTreeIcon = SystemIcons::LoadFromMime("application/x-vnd.Be-directory", 16);
    }

    virtual ~LeftSidebarSwitcher()
    {
        delete fPlacesIcon;
        delete fTreeIcon;
    }

    void SetSelection(int32 idx)
    {
        if (idx != fSelected) {
            fSelected = idx;
            Invalidate();
        }
    }

    int32 Selection() const { return fSelected; }

    virtual void Draw(BRect)
    {
        BRect b = Bounds();
        float halfW = b.Width() / 2.0f;
        BRect r0(b.left, b.top, halfW, b.bottom);
        BRect r1(halfW + 1, b.top, b.right, b.bottom);

        rgb_color bg = ui_color(B_PANEL_BACKGROUND_COLOR);
        rgb_color activeBg = ui_color(B_DOCUMENT_BACKGROUND_COLOR);
        rgb_color border = tint_color(bg, B_DARKEN_2_TINT);
        rgb_color txtCol = ui_color(B_PANEL_TEXT_COLOR);

        SetHighColor(border);
        StrokeLine(BPoint(b.left, b.top), BPoint(b.right, b.top));

        _DrawTab(r0, TR("Miejsca"), fPlacesIcon, fSelected == 0, activeBg, bg, border, txtCol);
        _DrawTab(r1, TR("Drzewo"), fTreeIcon, fSelected == 1, activeBg, bg, border, txtCol);
    }

    virtual void MouseDown(BPoint where)
    {
        int32 idx = (where.x <= Bounds().Width() / 2.0f) ? 0 : 1;
        if (idx != fSelected) {
            fSelected = idx;
            Invalidate();
            BMessage msg(MSG_SIDEBAR_TAB);
            msg.AddInt32("index", idx);
            fTarget.SendMessage(&msg);
        }
    }

private:
    void _DrawTab(BRect r, const char* label, BBitmap* icon, bool active,
                  rgb_color activeBg, rgb_color inactiveBg, rgb_color border, rgb_color txtCol)
    {
        SetHighColor(active ? activeBg : tint_color(inactiveBg, B_DARKEN_1_TINT));
        FillRect(r);

        SetHighColor(border);
        StrokeLine(r.LeftBottom(), r.RightBottom());
        StrokeLine(r.RightTop(), r.RightBottom());
        if (!active)
            StrokeLine(r.LeftTop(), r.RightTop());

        font_height fh;
        GetFontHeight(&fh);
        float textW = StringWidth(label);
        float totalW = textW + (icon != nullptr ? 20.0f : 0.0f);
        float x = r.left + (r.Width() - totalW) / 2.0f;
        float ty = r.top + (r.Height() + fh.ascent - fh.descent) / 2.0f;

        if (icon != nullptr) {
            SetDrawingMode(B_OP_ALPHA);
            SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
            DrawBitmap(icon, BPoint(x, r.top + (r.Height() - 16.0f) / 2.0f));
            SetDrawingMode(B_OP_COPY);
            x += 20.0f;
        }

        SetHighColor(txtCol);
        DrawString(label, BPoint(x, ty));
    }

    BMessenger fTarget;
    int32 fSelected;
    BBitmap* fPlacesIcon;
    BBitmap* fTreeIcon;
};
#endif
