#ifndef PANETABBAR_H
#define PANETABBAR_H

#include <View.h>
#include <Entry.h>
#include <Path.h>
#include <String.h>
#include <Window.h>
#include <vector>

struct TabInfo {
    entry_ref dirRef;
    BString label;
    bool useIcons;
    std::vector<entry_ref> history;
    int32 historyIndex;
    BRect tabRect;
    BRect closeRect;
};

class PaneTabBar : public BView {
public:
    PaneTabBar(const char* name, BMessenger targetPane)
        : BView(name, B_WILL_DRAW | B_FRAME_EVENTS | B_FULL_UPDATE_ON_RESIZE),
          fTargetPane(targetPane), fSelected(0)
    {
        SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
        SetExplicitMinSize(BSize(60, 28));
        SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, 28));
    }

    void SetTarget(BMessenger target) { fTargetPane = target; }
    virtual void AttachedToWindow() { BView::AttachedToWindow(); _RecalcRects(); }
    int32 CountTabs() const { return (int32)fTabs.size(); }
    int32 Selection() const { return fSelected; }

    TabInfo& TabAt(int32 idx) { return fTabs[idx]; }
    const TabInfo& TabAt(int32 idx) const { return fTabs[idx]; }

    int32 AddTab(const entry_ref& ref, bool useIcons, bool select = true)
    {
        TabInfo t;
        t.dirRef = ref;
        t.useIcons = useIcons;
        t.history.push_back(ref);
        t.historyIndex = 0;
        BPath p(&ref);
        const char* leaf = p.Leaf();
        t.label = (leaf != nullptr && strlen(leaf) > 0) ? leaf : "/";
        fTabs.push_back(t);
        int32 idx = (int32)fTabs.size() - 1;
        if (select) fSelected = idx;
        _RecalcRects();
        Invalidate();
        return idx;
    }

    void UpdateTab(int32 idx, const entry_ref& ref)
    {
        if (idx < 0 || idx >= (int32)fTabs.size()) return;
        fTabs[idx].dirRef = ref;
        BPath p(&ref);
        const char* leaf = p.Leaf();
        fTabs[idx].label = (leaf != nullptr && strlen(leaf) > 0) ? leaf : "/";
        _RecalcRects();
        Invalidate();
    }

    void SetSelection(int32 idx)
    {
        if (idx >= 0 && idx < (int32)fTabs.size()) {
            fSelected = idx;
            Invalidate();
        }
    }

    void RemoveTab(int32 idx)
    {
        if (fTabs.size() <= 1 || idx < 0 || idx >= (int32)fTabs.size()) return;
        fTabs.erase(fTabs.begin() + idx);
        if (fSelected >= (int32)fTabs.size()) fSelected = (int32)fTabs.size() - 1;
        _RecalcRects();
        Invalidate();
    }

    virtual void FrameResized(float, float) { _RecalcRects(); }

    virtual void Draw(BRect)
    {
        BRect b = Bounds();
        rgb_color bg = ui_color(B_PANEL_BACKGROUND_COLOR);
        rgb_color activeBg = ui_color(B_DOCUMENT_BACKGROUND_COLOR);
        rgb_color border = tint_color(bg, B_DARKEN_2_TINT);
        rgb_color textCol = ui_color(B_PANEL_TEXT_COLOR);

        SetHighColor(border);
        StrokeLine(BPoint(b.left, b.bottom), BPoint(b.right, b.bottom));

        font_height fh;
        GetFontHeight(&fh);

        for (int32 i = 0; i < (int32)fTabs.size(); i++) {
            const TabInfo& t = fTabs[i];
            bool active = (i == fSelected);

            SetHighColor(active ? activeBg : tint_color(bg, B_DARKEN_1_TINT));
            FillRect(t.tabRect);

            SetHighColor(border);
            StrokeLine(t.tabRect.LeftTop(), t.tabRect.LeftBottom());
            StrokeLine(t.tabRect.LeftTop(), t.tabRect.RightTop());
            StrokeLine(t.tabRect.RightTop(), t.tabRect.RightBottom());
            if (!active)
                StrokeLine(t.tabRect.LeftBottom(), t.tabRect.RightBottom());

            SetHighColor(textCol);
            BString lbl(t.label);
            float maxTextW = t.tabRect.Width() - (fTabs.size() > 1 ? 26 : 12);
            TruncateString(&lbl, B_TRUNCATE_END, maxTextW > 20 ? maxTextW : 20);
            float ty = t.tabRect.top + (t.tabRect.Height() + fh.ascent - fh.descent) / 2.0f;
            DrawString(lbl.String(), BPoint(t.tabRect.left + 8, ty));

            if (fTabs.size() > 1) {
                SetHighColor(tint_color(textCol, B_LIGHTEN_1_TINT));
                BRect x = t.closeRect.InsetByCopy(3, 3);
                StrokeLine(x.LeftTop(), x.RightBottom());
                StrokeLine(x.LeftBottom(), x.RightTop());
            }
        }

        // Przycisk "+" nowej karty
        SetHighColor(bg);
        FillRect(fPlusRect);
        SetHighColor(border);
        StrokeRect(fPlusRect);
        SetHighColor(textCol);
        BPoint c = fPlusRect.LeftTop() + BPoint(fPlusRect.Width() / 2.0f, fPlusRect.Height() / 2.0f);
        StrokeLine(BPoint(c.x - 4, c.y), BPoint(c.x + 4, c.y));
        StrokeLine(BPoint(c.x, c.y - 4), BPoint(c.x, c.y + 4));
    }

    virtual void MouseDown(BPoint where)
    {
        int32 buttons = 0;
        Window()->CurrentMessage()->FindInt32("buttons", &buttons);

        if (fPlusRect.Contains(where)) {
            fTargetPane.SendMessage('tbad');
            return;
        }

        for (int32 i = 0; i < (int32)fTabs.size(); i++) {
            if (fTabs[i].tabRect.Contains(where)) {
                if (fTabs.size() > 1 && (fTabs[i].closeRect.Contains(where) || (buttons & B_TERTIARY_MOUSE_BUTTON))) {
                    BMessage msg('tbcl');
                    msg.AddInt32("index", i);
                    fTargetPane.SendMessage(&msg);
                } else {
                    BMessage msg('tbch');
                    msg.AddInt32("index", i);
                    fTargetPane.SendMessage(&msg);
                }
                return;
            }
        }
    }

private:
    void _RecalcRects()
    {
        float availW = Bounds().Width() - 30.0f;
        int32 n = (int32)fTabs.size();
        float tabW = n > 0 ? std::min(150.0f, std::max(60.0f, availW / n)) : 120.0f;
        float h = Bounds().Height();
        float x = 2.0f;
        for (int32 i = 0; i < n; i++) {
            fTabs[i].tabRect = BRect(x, 2, x + tabW - 2, h);
            fTabs[i].closeRect = BRect(x + tabW - 18, 6, x + tabW - 5, h - 5);
            x += tabW;
        }
        fPlusRect = BRect(x + 2, 4, x + 22, h - 3);
    }

    BMessenger fTargetPane;
    int32 fSelected;
    std::vector<TabInfo> fTabs;
    BRect fPlusRect;
};
#endif
