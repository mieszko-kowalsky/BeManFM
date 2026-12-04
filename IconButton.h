#ifndef ICONBUTTON_H
#define ICONBUTTON_H

#include <Control.h>
#include <Bitmap.h>
#include <View.h>
#include "SystemIcons.h"

enum NavIconKind {
    ICON_BACK = 0,
    ICON_FORWARD,
    ICON_UP,
    ICON_REFRESH,
    ICON_VIEW_LIST,
    ICON_VIEW_ICONS,
    ICON_SORT,
    ICON_HOME,
    ICON_NEW_TAB,
    ICON_NEW_FOLDER,
    ICON_CUT,
    ICON_COPY,
    ICON_PASTE,
    ICON_DUAL_PANE,
    ICON_SYNC,
    ICON_TERMINAL,
    ICON_SEARCH,
    ICON_BOOKMARK_ADD,
    ICON_BOOKMARKS
};

class IconButton : public BControl {
public:
    IconButton(const char* name, NavIconKind kind, const char* tooltip, BMessage* message, int32 iconSize = 16)
        : BControl(name, "", message, B_WILL_DRAW),
          fKind(kind), fIconSize(iconSize), fCustomIcon(nullptr), fHover(false), fPressed(false)
    {
        SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
        SetToolTip(tooltip);
        SetIconSize(iconSize);
    }

    void SetIconSize(int32 iconSize)
    {
        fIconSize = iconSize;
        delete fCustomIcon;
        fCustomIcon = nullptr;

        int32 btnW = fIconSize + 10;
        int32 btnH = fIconSize + 6;
        SetExplicitMinSize(BSize(btnW, btnH));
        SetExplicitMaxSize(BSize(btnW, btnH));

        switch (fKind) {

            case ICON_BACK:
                fCustomIcon = SystemIcons::LoadFromTrackerRes("R_ResBackNav", fIconSize);
                break;
            case ICON_FORWARD:
                fCustomIcon = SystemIcons::LoadFromTrackerRes("R_ResForwNav", fIconSize);
                break;
            case ICON_UP:
                fCustomIcon = SystemIcons::LoadFromTrackerRes("R_ResUpNav", fIconSize);
                break;
            case ICON_HOME:
                fCustomIcon = SystemIcons::GetHomeIcon(fIconSize);
                break;
            case ICON_NEW_TAB:
                fCustomIcon = SystemIcons::LoadFromTrackerRes("R_BeosFolderIcon", fIconSize);
                if (fCustomIcon == nullptr)
                    fCustomIcon = SystemIcons::LoadFromMime("application/x-vnd.Be-directory", fIconSize);
                break;
            case ICON_NEW_FOLDER:
                fCustomIcon = SystemIcons::LoadFromMime("application/x-vnd.Be-directory", fIconSize);
                break;
            case ICON_CUT:
                fCustomIcon = SystemIcons::LoadFromTrackerRes("R_MoveStatusIcon", fIconSize);
                break;
            case ICON_COPY:
                fCustomIcon = SystemIcons::LoadFromTrackerRes("R_CopyStatusIcon", fIconSize);
                break;
            case ICON_PASTE:
                fCustomIcon = SystemIcons::LoadFromTrackerRes("R_FileIcon", fIconSize);
                break;
            case ICON_DUAL_PANE:
                fCustomIcon = SystemIcons::LoadFromApp("application/x-vnd.Be-TRAK", fIconSize);
                if (fCustomIcon == nullptr) {
                    entry_ref trkRef;
                    if (get_ref_for_path("/boot/system/Tracker", &trkRef) == B_OK) {
                        fCustomIcon = new BBitmap(BRect(0, 0, fIconSize - 1, fIconSize - 1), B_RGBA32);
                        if (BNodeInfo::GetTrackerIcon(&trkRef, fCustomIcon, (icon_size)fIconSize) != B_OK) {
                            delete fCustomIcon;
                            fCustomIcon = nullptr;
                        }
                    }
                }
                break;
            case ICON_TERMINAL:
                fCustomIcon = SystemIcons::LoadFromApp("application/x-vnd.Haiku-Terminal", fIconSize);
                break;

            case ICON_BOOKMARK_ADD:
            case ICON_BOOKMARKS:
                fCustomIcon = SystemIcons::LoadFromTrackerRes("R_BookmarkIcon", fIconSize);
                break;
            default:
                break;
        }
        InvalidateLayout();
        Invalidate();
    }

    virtual ~IconButton() { delete fCustomIcon; }

    virtual void MouseMoved(BPoint, uint32 transit, const BMessage*)
    {
        bool inside = (transit == B_INSIDE_VIEW || transit == B_ENTERED_VIEW);
        if (inside != fHover) { fHover = inside; Invalidate(); }
    }

    virtual void MouseDown(BPoint)
    {
        if (!IsEnabled()) return;
        fPressed = true;
        SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS);
        Invalidate();
    }

    virtual void MouseUp(BPoint where)
    {
        if (fPressed) {
            fPressed = false;
            Invalidate();
            if (IsEnabled() && Bounds().Contains(where)) Invoke();
        }
    }

    virtual void Draw(BRect)
    {
        BRect b = Bounds();
        rgb_color bg = ui_color(B_PANEL_BACKGROUND_COLOR);
        SetHighColor(bg);
        FillRect(b);

        if (IsEnabled() && (fHover || fPressed || Value() == B_CONTROL_ON)) {
            rgb_color hi = fPressed ? tint_color(bg, B_DARKEN_2_TINT) : tint_color(bg, B_LIGHTEN_1_TINT);
            SetHighColor(hi);
            FillRoundRect(b.InsetByCopy(1, 1), 4, 4);
            SetHighColor(tint_color(bg, B_DARKEN_2_TINT));
            StrokeRoundRect(b.InsetByCopy(1, 1), 4, 4);
        }

        float cx = b.Width() / 2.0f;
        float cy = b.Height() / 2.0f;
        if (fPressed && IsEnabled()) { cx += 1.0f; cy += 1.0f; }

        if (fCustomIcon != nullptr) {
            float half = fIconSize / 2.0f;
            if (!IsEnabled()) {
                SetDrawingMode(B_OP_ALPHA);
                SetBlendingMode(B_CONSTANT_ALPHA, B_ALPHA_OVERLAY);
                SetHighColor(0, 0, 0, 90);
            } else {
                SetDrawingMode(B_OP_ALPHA);
                SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
            }
            DrawBitmap(fCustomIcon, BPoint(cx - half, cy - half));
            SetDrawingMode(B_OP_COPY);

            if (fKind == ICON_BOOKMARK_ADD || fKind == ICON_NEW_TAB || fKind == ICON_NEW_FOLDER) {
                SetHighColor(45, 195, 75, 255);
                FillRect(BRect(cx + half - 8, cy + half - 4, cx + half, cy + half - 2));
                FillRect(BRect(cx + half - 5, cy + half - 7, cx + half - 3, cy + half + 1));
            }
            return;
        }

        rgb_color col = IsEnabled() ? ui_color(B_CONTROL_TEXT_COLOR) : tint_color(bg, B_DARKEN_2_TINT);
        SetHighColor(col);
        SetPenSize(1.6f);

        switch (fKind) {
            case ICON_SYNC: {
                float s = fIconSize * 0.28f;
                float yTop = cy - s * 0.55f, yBot = cy + s * 0.55f;
                StrokeLine(BPoint(cx - s, yTop), BPoint(cx + s, yTop));
                StrokeLine(BPoint(cx + s * 0.45f, yTop - s * 0.45f), BPoint(cx + s, yTop));
                StrokeLine(BPoint(cx + s * 0.45f, yTop + s * 0.45f), BPoint(cx + s, yTop));
                StrokeLine(BPoint(cx + s, yBot), BPoint(cx - s, yBot));
                StrokeLine(BPoint(cx - s * 0.45f, yBot - s * 0.45f), BPoint(cx - s, yBot));
                StrokeLine(BPoint(cx - s * 0.45f, yBot + s * 0.45f), BPoint(cx - s, yBot));
                break;
            }
            case ICON_SEARCH: {
                float r = fIconSize * 0.27f;
                BPoint c(cx - r * 0.25f, cy - r * 0.25f);
                SetPenSize(2.0f);
                StrokeEllipse(c, r, r);
                StrokeLine(BPoint(c.x + r * 0.72f, c.y + r * 0.72f),
                           BPoint(c.x + r * 1.65f, c.y + r * 1.65f));
                SetPenSize(1.6f);
                break;
            }
            case ICON_REFRESH:
                StrokeArc(BPoint(cx, cy), 5.0f, 5.0f, 45.0f, 280.0f);
                StrokeLine(BPoint(cx + 3.5f, cy - 3.5f), BPoint(cx + 6.5f, cy - 3.5f));
                StrokeLine(BPoint(cx + 3.5f, cy - 3.5f), BPoint(cx + 3.5f, cy - 6.5f));
                break;
            case ICON_VIEW_LIST:
                for (int i = -1; i <= 1; i++) {
                    float y = cy + i * 4.0f;
                    FillRect(BRect(cx - 6, y - 1, cx - 4, y + 1));
                    StrokeLine(BPoint(cx - 2, y), BPoint(cx + 6, y));
                }
                break;
            case ICON_SORT:
                StrokeLine(BPoint(cx - 3, cy - 5), BPoint(cx - 3, cy + 5));
                StrokeLine(BPoint(cx - 6, cy - 2), BPoint(cx - 3, cy - 5));
                StrokeLine(BPoint(cx, cy - 2), BPoint(cx - 3, cy - 5));
                SetHighColor(ui_color(B_KEYBOARD_NAVIGATION_COLOR));
                StrokeLine(BPoint(cx + 3, cy - 5), BPoint(cx + 3, cy + 5));
                StrokeLine(BPoint(cx, cy + 2), BPoint(cx + 3, cy + 5));
                StrokeLine(BPoint(cx + 6, cy + 2), BPoint(cx + 3, cy + 5));
                break;
            case ICON_VIEW_ICONS:
                FillRect(BRect(cx - 5, cy - 5, cx - 1, cy - 1));
                FillRect(BRect(cx + 1, cy - 5, cx + 5, cy - 1));
                FillRect(BRect(cx - 5, cy + 1, cx - 1, cy + 5));
                FillRect(BRect(cx + 1, cy + 1, cx + 5, cy + 5));
                break;
            default:
                break;
        }
        SetPenSize(1.0f);
    }

private:
    NavIconKind fKind;
    int32 fIconSize;
    BBitmap* fCustomIcon;
    bool fHover;
    bool fPressed;
};

class SeparatorView : public BView {
public:
    SeparatorView(orientation orient)
        : BView("sep", B_WILL_DRAW), fOrient(orient)
    {
        SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
        if (orient == B_VERTICAL) {
            SetExplicitMinSize(BSize(6, 20));
            SetExplicitMaxSize(BSize(6, 24));
        } else {
            SetExplicitMinSize(BSize(10, 2));
            SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, 2));
        }
    }

    virtual void Draw(BRect)
    {
        BRect b = Bounds();
        rgb_color bg = ui_color(B_PANEL_BACKGROUND_COLOR);
        rgb_color dark = tint_color(bg, B_DARKEN_2_TINT);
        rgb_color light = tint_color(bg, B_LIGHTEN_1_TINT);

        if (fOrient == B_VERTICAL) {
            float x = b.Width() / 2.0f;
            SetHighColor(dark);
            StrokeLine(BPoint(x, b.top + 2), BPoint(x, b.bottom - 2));
            SetHighColor(light);
            StrokeLine(BPoint(x + 1, b.top + 2), BPoint(x + 1, b.bottom - 2));
        } else {
            SetHighColor(dark);
            StrokeLine(BPoint(b.left, b.top), BPoint(b.right, b.top));
            SetHighColor(light);
            StrokeLine(BPoint(b.left, b.top + 1), BPoint(b.right, b.top + 1));
        }
    }

private:
    orientation fOrient;
};
#endif
