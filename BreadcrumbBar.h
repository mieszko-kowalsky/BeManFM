#ifndef BREADCRUMBBAR_H
#define BREADCRUMBBAR_H

#include <View.h>
#include <Message.h>
#include <Messenger.h>
#include <String.h>
#include <Window.h>
#include <algorithm>
#include <vector>

class BreadcrumbBar : public BView {
public:
    BreadcrumbBar(const char* name, BMessenger targetPane)
        : BView(name, B_WILL_DRAW | B_FRAME_EVENTS | B_FULL_UPDATE_ON_RESIZE),
          fTargetPane(targetPane), fHoverIdx(-1)
    {
        SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
        font_height fh;
        GetFontHeight(&fh);
        float h = std::max(24.0f, ceilf(fh.ascent + fh.descent + 10.0f));
        SetExplicitMinSize(BSize(80, h));
        SetExplicitPreferredSize(BSize(B_SIZE_UNLIMITED, h));
        SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, h));
    }

    void SetTarget(BMessenger target) { fTargetPane = target; }

    void SetPath(const char* path)
    {
        fFullPath = (path != nullptr && strlen(path) > 0) ? path : "/";
        fHoverIdx = -1;
        _RebuildSegments();
        Invalidate();
    }

    virtual void FrameResized(float, float) { _RecalcRects(); Invalidate(); }

    virtual void Draw(BRect)
    {
        BRect b = Bounds();
        rgb_color bg = ui_color(B_DOCUMENT_BACKGROUND_COLOR);
        rgb_color panelBg = ui_color(B_PANEL_BACKGROUND_COLOR);
        rgb_color border = tint_color(panelBg, B_DARKEN_2_TINT);
        rgb_color textCol = ui_color(B_DOCUMENT_TEXT_COLOR);

        SetHighColor(bg);
        FillRoundRect(b, 3, 3);
        SetHighColor(border);
        StrokeRoundRect(b, 3, 3);

        font_height fh;
        GetFontHeight(&fh);
        float ty = (b.Height() + fh.ascent - fh.descent) / 2.0f;

        for (int32 i = 0; i < (int32)fSegments.size(); i++) {
            const Segment& seg = fSegments[i];
            if (seg.rect.right < 2.0f) continue;

            if (i == fHoverIdx) {
                SetHighColor(tint_color(panelBg, B_DARKEN_1_TINT));
                FillRoundRect(seg.rect.InsetByCopy(1, 2), 3, 3);
            }

            SetHighColor(textCol);
            DrawString(seg.label.String(), BPoint(seg.rect.left + 6.0f, ty));

            if (i + 1 < (int32)fSegments.size()) {
                SetHighColor(tint_color(textCol, B_LIGHTEN_1_TINT));
                DrawString(">", BPoint(seg.rect.right + 2.0f, ty));
            }
        }
    }

    virtual void MouseMoved(BPoint where, uint32 transit, const BMessage*)
    {
        int32 nextHover = -1;
        if (transit != B_EXITED_VIEW) {
            for (int32 i = 0; i < (int32)fSegments.size(); i++) {
                if (fSegments[i].rect.Contains(where)) { nextHover = i; break; }
            }
        }
        if (nextHover != fHoverIdx) {
            fHoverIdx = nextHover;
            Invalidate();
        }
    }

    virtual void MouseDown(BPoint where)
    {
        for (int32 i = 0; i < (int32)fSegments.size(); i++) {
            if (fSegments[i].rect.Contains(where)) {
                BMessage m('ppbc');
                m.AddString("path", fSegments[i].fullPath.String());
                fTargetPane.SendMessage(&m);
                return;
            }
        }
        fTargetPane.SendMessage('pped');
    }

private:
    struct Segment {
        BString label;
        BString fullPath;
        BRect rect;
    };

    void _RebuildSegments()
    {
        fSegments.clear();
        fSegments.push_back({ BString("/"), BString("/"), BRect() });

        BString p(fFullPath);
        while (p.Length() > 1 && p.EndsWith("/"))
            p.Truncate(p.Length() - 1);

        if (p.Length() > 1) {
            int32 pos = 1;
            while (pos < p.Length()) {
                int32 slash = p.FindFirst('/', pos);
                BString part, subPath;
                if (slash < 0) {
                    p.CopyInto(part, pos, p.Length() - pos);
                    subPath = p;
                    pos = p.Length();
                } else {
                    p.CopyInto(part, pos, slash - pos);
                    p.CopyInto(subPath, 0, slash);
                    pos = slash + 1;
                }
                if (part.Length() > 0)
                    fSegments.push_back({ part, subPath, BRect() });
            }
        }
        _RecalcRects();
    }

    void _RecalcRects()
    {
        float h = std::max(Bounds().Height(), 22.0f);
        float availW = Bounds().Width() - 8.0f;
        float sepW = StringWidth(">") + 6.0f;

        std::vector<float> widths(fSegments.size(), 0.0f);
        float totalW = 0.0f;
        for (size_t i = 0; i < fSegments.size(); i++) {
            widths[i] = StringWidth(fSegments[i].label.String()) + 12.0f;
            totalW += widths[i] + (i + 1 < fSegments.size() ? sepW : 0.0f);
        }

        float x = 4.0f;
        if (availW > 40.0f && totalW > availW)
            x -= (totalW - availW);

        for (size_t i = 0; i < fSegments.size(); i++) {
            fSegments[i].rect = BRect(x, 1.0f, x + widths[i], h - 2.0f);
            x += widths[i] + sepW;
        }
    }

    BMessenger fTargetPane;
    BString fFullPath;
    int32 fHoverIdx;
    std::vector<Segment> fSegments;
};

#endif
