#ifndef ICONGRIDVIEW_H
#define ICONGRIDVIEW_H

#include <View.h>
#include <Bitmap.h>
#include <Entry.h>
#include <NodeInfo.h>
#include <Message.h>
#include <ScrollBar.h>
#include <String.h>
#include <Window.h>
#include <algorithm>
#include <vector>

struct GridItem {
    entry_ref ref;
    BString name;
    BBitmap* icon;
    bool isDir;
    bool selected;
    bool thumbRequested;
};

class IconGridView : public BView {
public:
    IconGridView(const char* name, uint32 invokeMsg, uint32 contextMsg, uint32 selMsg = 'slch')
        : BView(name, B_WILL_DRAW | B_FRAME_EVENTS | B_FULL_UPDATE_ON_RESIZE | B_NAVIGABLE),
          fSelWhat(selMsg),
          fInvokeMsg(invokeMsg), fContextMsg(contextMsg), fSelMsg('psel'), fMidClickMsg('pmid'),
          fIconSize(48), fCellW(140), fCellH(100), fFocusIdx(-1), fAnchorIdx(-1), fLastClickIdx(-1), fLastClickTime(0),
          fMouseDown(false), fRubberBanding(false), fDragging(false), fClickedItemIdx(-1), fHoverIdx(-1)
    {
        SetViewColor(ui_color(B_DOCUMENT_BACKGROUND_COLOR));
    }

    virtual ~IconGridView() { Clear(); }

    void Clear()
    {
        for (auto& item : fItems) delete item.icon;
        fItems.clear();
        fFocusIdx = -1; fAnchorIdx = -1; fHoverIdx = -1;
        SetToolTip((const char*)NULL);
        _UpdateScrollBars();
        Invalidate(); _NotifySelChanged();
    }

    void AddItem(const entry_ref& ref, BBitmap* icon48, const char* name, bool isDir)
    {
        fItems.push_back({ref, BString(name), icon48, isDir, false, false});
    }

    void Commit() { _UpdateScrollBars(); Invalidate(); _NotifySelChanged(); }

    void UpdateItemIcon(int32 idx, BBitmap* icon48)
    {
        if (idx >= 0 && idx < (int32)fItems.size() && icon48 != nullptr) {
            delete fItems[idx].icon;
            fItems[idx].icon = icon48;
            Invalidate(_ItemRect(idx, _Columns()));
        } else {
            delete icon48;
        }
    }

    void SelectAll()
    {
        for (auto& it : fItems) it.selected = true;
        Invalidate(); _NotifySelChanged();
        Window()->PostMessage(fSelMsg);
    }

    void InvertSelection()
    {
        for (auto& it : fItems) it.selected = !it.selected;
        Invalidate(); _NotifySelChanged();
        Window()->PostMessage(fSelMsg);
    }

    void SelectByNames(const std::vector<BString>& names)
    {
        int32 firstIdx = -1;
        for (int32 i = 0; i < (int32)fItems.size(); i++) {
            fItems[i].selected = false;
            for (const auto& n : names) {
                if (fItems[i].name == n) {
                    fItems[i].selected = true;
                    if (firstIdx < 0) firstIdx = i;
                    break;
                }
            }
        }
        if (firstIdx >= 0) {
            fFocusIdx = firstIdx;
            fAnchorIdx = firstIdx;
            BRect r = _ItemRect(firstIdx, _Columns());
            BRect vis = Bounds();
            if (r.top < vis.top) ScrollTo(0, r.top);
            else if (r.bottom > vis.bottom) ScrollTo(0, r.bottom - vis.Height());
        }
        Invalidate(); _NotifySelChanged();
    }

    std::vector<entry_ref> SelectedRefs() const
    {
        std::vector<entry_ref> res;
        for (const auto& item : fItems)
            if (item.selected) res.push_back(item.ref);
        return res;
    }

    int32 FirstSelectedIndex() const
    {
        for (size_t i = 0; i < fItems.size(); i++)
            if (fItems[i].selected) return (int32)i;
        return -1;
    }

    bool IsItemDir(int32 idx) const { return (idx >= 0 && idx < (int32)fItems.size()) ? fItems[idx].isDir : false; }
    entry_ref ItemRef(int32 idx) const { return (idx >= 0 && idx < (int32)fItems.size()) ? fItems[idx].ref : entry_ref(); }
    int32 IndexAtPoint(BPoint pt) const { return _IndexAt(pt); }
    virtual void FrameResized(float, float) { _UpdateScrollBars(); }

    virtual void Draw(BRect updateRect)
    {
        int32 cols = _Columns();
        font_height fh;
        GetFontHeight(&fh);
        std::vector<int32> needThumbs;

        for (int32 i = 0; i < (int32)fItems.size(); i++) {
            BRect cell = _ItemRect(i, cols);
            if (!cell.Intersects(updateRect)) continue;

            GridItem& item = fItems[i];
            if (!item.isDir && !item.thumbRequested) {
                item.thumbRequested = true;
                needThumbs.push_back(i);
            }
            if (item.selected) {
                SetHighColor(ui_color(B_LIST_SELECTED_BACKGROUND_COLOR));
                FillRoundRect(cell.InsetByCopy(4, 2), 4, 4);
            } else if (i == fFocusIdx && IsFocus()) {
                SetHighColor(ui_color(B_KEYBOARD_NAVIGATION_COLOR));
                StrokeRoundRect(cell.InsetByCopy(4, 2), 4, 4);
            }

            if (item.icon != nullptr) {
                SetDrawingMode(B_OP_ALPHA);
                SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
                BRect dst(0, 0, fIconSize - 1, fIconSize - 1);
                dst.OffsetTo(cell.left + (fCellW - fIconSize) / 2.0f, cell.top + 6);
                DrawBitmap(item.icon, item.icon->Bounds(), dst, B_FILTER_BITMAP_BILINEAR);
                SetDrawingMode(B_OP_COPY);
            }

            BString line1, line2;
            _WrapTwoLines(item.name, fCellW - 10.0f, line1, line2);
            float lineH = ceilf(fh.ascent + fh.descent + fh.leading);
            float ty1 = cell.top + fIconSize + 10.0f + fh.ascent;
            SetHighColor(item.selected ? ui_color(B_LIST_SELECTED_ITEM_TEXT_COLOR) : ui_color(B_DOCUMENT_TEXT_COLOR));
            float tx1 = cell.left + (fCellW - StringWidth(line1.String())) / 2.0f;
            DrawString(line1.String(), BPoint(tx1, ty1));
            if (line2.Length() > 0) {
                float tx2 = cell.left + (fCellW - StringWidth(line2.String())) / 2.0f;
                DrawString(line2.String(), BPoint(tx2, ty1 + lineH));
            }
        }

        if (fRubberBanding) {
            BRect selRect(std::min(fDragStart.x, fDragCurrent.x), std::min(fDragStart.y, fDragCurrent.y),
                          std::max(fDragStart.x, fDragCurrent.x), std::max(fDragStart.y, fDragCurrent.y));
            SetHighColor(ui_color(B_KEYBOARD_NAVIGATION_COLOR));
            StrokeRect(selRect);
            SetDrawingMode(B_OP_ALPHA);
            rgb_color fill = ui_color(B_LIST_SELECTED_BACKGROUND_COLOR);
            fill.alpha = 60;
            SetHighColor(fill);
            FillRect(selRect);
            SetDrawingMode(B_OP_COPY);
        }

        if (!needThumbs.empty()) {
            BMessage req('rqth');
            for (int32 idx : needThumbs) req.AddInt32("idx", idx);
            BView* p = Parent();
            while (p != nullptr) {
                if (p->Name() != nullptr && strstr(p->Name(), "pane") != nullptr
                    && strcmp(p->Name(), "pane_box") != 0) {
                    BMessenger(p).SendMessage(&req);
                    break;
                }
                p = p->Parent();
            }
        }
    }

    int32 IconSize() const { return fIconSize; }

    void SetIconScale(int32 newSize, bool notify = true)
    {
        newSize = std::max((int32)24, std::min((int32)128, newSize));
        if (newSize == fIconSize) return;
        fIconSize = newSize;
        fCellW = fIconSize + 92.0f;
        fCellH = fIconSize + 52.0f;
        for (auto& item : fItems) {
            BBitmap* fresh = new BBitmap(BRect(0, 0, fIconSize - 1, fIconSize - 1), B_RGBA32);
            if (BNodeInfo::GetTrackerIcon(&item.ref, fresh, (icon_size)fIconSize) == B_OK) {
                delete item.icon;
                item.icon = fresh;
            } else {
                delete fresh;
            }
            item.thumbRequested = false;
        }
        _UpdateScrollBars();
        Invalidate();
        if (notify && Window() != nullptr) {
            BMessage sm('grsz');
            sm.AddInt32("size", fIconSize);
            Window()->PostMessage(&sm);
        }
    }

    virtual void MessageReceived(BMessage* msg)
    {
        if (msg->what == B_MOUSE_WHEEL_CHANGED) {
            int32 mods = modifiers();
            if (mods & (B_COMMAND_KEY | B_CONTROL_KEY)) {
                float dy = 0.0f;
                if (msg->FindFloat("be:wheel_delta_y", &dy) == B_OK && dy != 0.0f) {
                    SetIconScale(fIconSize + (dy < 0 ? 8 : -8));
                    return;
                }
            }
        }
        BView::MessageReceived(msg);
    }

    virtual void KeyDown(const char* bytes, int32 numBytes)
    {
        if (numBytes < 1 || fItems.empty()) { BView::KeyDown(bytes, numBytes); return; }
        int32 modifiers = 0;
        Window()->CurrentMessage()->FindInt32("modifiers", &modifiers);
        bool shift = (modifiers & B_SHIFT_KEY) != 0;

        if ((modifiers & (B_COMMAND_KEY | B_CONTROL_KEY)) && (bytes[0] == 'a' || bytes[0] == 'A')) {
            SelectAll(); return;
        }
        if (bytes[0] == B_RETURN) { Window()->PostMessage(fInvokeMsg); return; }
        if (bytes[0] == B_BACKSPACE) { Window()->PostMessage('ppup'); return; }

        int32 cols = _Columns();
        int32 nextIdx = fFocusIdx < 0 ? 0 : fFocusIdx;
        switch (bytes[0]) {
            case B_LEFT_ARROW:  if (nextIdx > 0) nextIdx--; break;
            case B_RIGHT_ARROW: if (nextIdx + 1 < (int32)fItems.size()) nextIdx++; break;
            case B_UP_ARROW:    if (nextIdx - cols >= 0) nextIdx -= cols; break;
            case B_DOWN_ARROW:  if (nextIdx + cols < (int32)fItems.size()) nextIdx += cols; break;
            default: BView::KeyDown(bytes, numBytes); return;
        }

        if (!shift) {
            for (auto& it : fItems) it.selected = false;
            fItems[nextIdx].selected = true;
            fAnchorIdx = nextIdx;
        } else {
            if (fAnchorIdx < 0) fAnchorIdx = (fFocusIdx < 0 ? 0 : fFocusIdx);
            for (auto& it : fItems) it.selected = false;
            int32 a = std::min(fAnchorIdx, nextIdx);
            int32 b = std::max(fAnchorIdx, nextIdx);
            for (int32 i = a; i <= b; i++)
                fItems[i].selected = true;
        }
        fFocusIdx = nextIdx;
        _EnsureVisible(fFocusIdx);
        Invalidate(); _NotifySelChanged();
        Window()->PostMessage(fSelMsg);
    }

    virtual void MouseDown(BPoint where)
    {
        MakeFocus(true);
        int32 idx = _IndexAt(where);
        BMessage* msg = Window()->CurrentMessage();
        int32 buttons = 0, modifiers = 0;
        msg->FindInt32("buttons", &buttons);
        msg->FindInt32("modifiers", &modifiers);

        if (buttons & B_TERTIARY_MOUSE_BUTTON) {
            if (idx >= 0 && fItems[idx].isDir) {
                BMessage midMsg(fMidClickMsg);
                midMsg.AddRef("refs", &fItems[idx].ref);
                Window()->PostMessage(&midMsg);
            }
            return;
        }

        if (buttons & B_SECONDARY_MOUSE_BUTTON) {
            if (idx >= 0 && !fItems[idx].selected) {
                for (auto& it : fItems) it.selected = false;
                fItems[idx].selected = true;
                fFocusIdx = idx;
            if (!modifiers) fAnchorIdx = idx;
                Invalidate(); _NotifySelChanged();
            }
            BMessage ctx(fContextMsg);
            ctx.AddPoint("where", ConvertToScreen(where));
            Window()->PostMessage(&ctx);
            return;
        }

        SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS);
        fMouseDown = true; fDragStart = where; fDragCurrent = where;
        fClickedItemIdx = idx; fRubberBanding = false; fDragging = false;

        if (idx >= 0) {
            fFocusIdx = idx;
            if (!modifiers) fAnchorIdx = idx;
            if (modifiers & B_COMMAND_KEY) fItems[idx].selected = !fItems[idx].selected;
            else if (modifiers & B_SHIFT_KEY) {
                int32 start = fLastClickIdx >= 0 ? fLastClickIdx : 0;
                for (int32 i = std::min(start, idx); i <= std::max(start, idx); i++) fItems[i].selected = true;
            } else if (!fItems[idx].selected) {
                for (auto& it : fItems) it.selected = false;
                fItems[idx].selected = true;
            }
            Invalidate(); _NotifySelChanged();
            bigtime_t now = system_time();
            if (idx == fLastClickIdx && (now - fLastClickTime) < 400000) Window()->PostMessage(fInvokeMsg);
            fLastClickIdx = idx; fLastClickTime = now;
        } else {
            if (!(modifiers & (B_COMMAND_KEY | B_SHIFT_KEY)))
                for (auto& it : fItems) it.selected = false;
            fRubberBanding = true;
            Invalidate(); _NotifySelChanged();
        }
        Window()->PostMessage(fSelMsg);
    }

    virtual void MouseMoved(BPoint where, uint32 transit, const BMessage*)
    {
        if (!fMouseDown) {
            int32 hover = (transit == B_EXITED_VIEW) ? -1 : _IndexAt(where);
            if (hover != fHoverIdx) {
                fHoverIdx = hover;
                if (hover >= 0) {
                    BString l1, l2;
                    if (_WrapTwoLines(fItems[hover].name, fCellW - 10.0f, l1, l2))
                        SetToolTip(fItems[hover].name.String());
                    else
                        SetToolTip((const char*)NULL);
                } else {
                    SetToolTip((const char*)NULL);
                }
            }
            return;
        }
        fDragCurrent = where;
        if (fRubberBanding) {
            BRect selRect(std::min(fDragStart.x, fDragCurrent.x), std::min(fDragStart.y, fDragCurrent.y),
                          std::max(fDragStart.x, fDragCurrent.x), std::max(fDragStart.y, fDragCurrent.y));
            int32 cols = _Columns();
            for (int32 i = 0; i < (int32)fItems.size(); i++)
                fItems[i].selected = _ItemRect(i, cols).InsetByCopy(6, 4).Intersects(selRect);
            Invalidate(); _NotifySelChanged();
            Window()->PostMessage(fSelMsg);
        } else if (fClickedItemIdx >= 0 && !fDragging) {
            if (fabs(where.x - fDragStart.x) > 5 || fabs(where.y - fDragStart.y) > 5) {
                fDragging = true; fMouseDown = false;
                auto refs = SelectedRefs();
                if (!refs.empty()) {
                    BMessage dragMsg(B_SIMPLE_DATA);
                    dragMsg.AddInt32("be:actions", B_COPY_TARGET | B_MOVE_TARGET);
                    for (const auto& r : refs) dragMsg.AddRef("refs", &r);
                    BBitmap* srcIcon = fItems[fClickedItemIdx].icon;
                    if (srcIcon != nullptr) {
                        BBitmap* dragBmp = new BBitmap(srcIcon);
                        DragMessage(&dragMsg, dragBmp, B_OP_ALPHA, BPoint(24, 24));
                    } else {
                        DragMessage(&dragMsg, BRect(0, 0, 47, 47));
                    }
                }
            }
        }
    }

    virtual void MouseUp(BPoint)
    {
        if (fRubberBanding) { fRubberBanding = false; Invalidate(); _NotifySelChanged(); }
        fMouseDown = false; fDragging = false;
    }

private:
    uint32 fSelWhat;
    bool _WrapTwoLines(const BString& text, float maxW, BString& out1, BString& out2) const
    {
        out2 = "";
        if (StringWidth(text.String()) <= maxW) {
            out1 = text;
            return false;
        }
        int32 byteLen = text.Length();
        int32 fitBytes = 0;
        int32 lastBreak = -1;
        int32 i = 0;
        while (i < byteLen) {
            int32 next = i + 1;
            while (next < byteLen && ((unsigned char)text[next] & 0xC0) == 0x80) next++;
            BString prefix;
            text.CopyInto(prefix, 0, next);
            if (StringWidth(prefix.String()) > maxW) break;
            fitBytes = next;
            char ch = text[i];
            if (ch == ' ' || ch == '-' || ch == '_' || ch == '.') lastBreak = next;
            i = next;
        }
        if (fitBytes <= 0) fitBytes = 1;
        int32 splitAt = (lastBreak > fitBytes / 2) ? lastBreak : fitBytes;
        text.CopyInto(out1, 0, splitAt);
        while (out1.EndsWith(" ")) out1.Truncate(out1.Length() - 1);

        int32 restStart = splitAt;
        while (restStart < byteLen && text[restStart] == ' ') restStart++;
        if (restStart < byteLen) {
            text.CopyInto(out2, restStart, byteLen - restStart);
            if (StringWidth(out2.String()) > maxW) {
                TruncateString(&out2, B_TRUNCATE_END, maxW);
                return true;
            }
        }
        return false;
    }
    void _EnsureVisible(int32 idx)
    {
        BScrollBar* vsb = ScrollBar(B_VERTICAL);
        if (vsb == nullptr) return;
        BRect r = _ItemRect(idx, _Columns()), b = Bounds();
        if (r.top < b.top) vsb->SetValue(r.top);
        else if (r.bottom > b.bottom) vsb->SetValue(r.bottom - b.Height());
    }
    int32 _Columns() const { int32 c = (int32)(Bounds().Width() / fCellW); return c > 0 ? c : 1; }
    BRect _ItemRect(int32 idx, int32 cols) const { int32 r = idx / cols, c = idx % cols; return BRect(c * fCellW, r * fCellH, (c + 1) * fCellW - 1, (r + 1) * fCellH - 1); }
    int32 _IndexAt(BPoint pt) const {
        int32 cols = _Columns(), c = (int32)(pt.x / fCellW), r = (int32)(pt.y / fCellH);
        if (c < 0 || c >= cols) return -1;
        int32 idx = r * cols + c;
        return (idx >= 0 && idx < (int32)fItems.size()) ? idx : -1;
    }
    void _NotifySelChanged()
    {
        if (Window() == nullptr) return;
        BView* p = Parent();
        while (p != nullptr) {
            if (p->Name() != nullptr && strstr(p->Name(), "pane") != nullptr
                && strcmp(p->Name(), "pane_box") != 0) {
                BMessenger(p).SendMessage('psel');
                return;
            }
            p = p->Parent();
        }
    }

    void _UpdateScrollBars()
    {
        BScrollBar* vsb = ScrollBar(B_VERTICAL);
        if (vsb == nullptr) return;
        int32 cols = _Columns(), rows = ((int32)fItems.size() + cols - 1) / cols;
        float totalH = rows * fCellH, viewH = Bounds().Height();
        if (totalH <= viewH || viewH <= 1.0f) {
            vsb->SetRange(0, 0);
            vsb->SetProportion(1.0f);
        } else {
            vsb->SetSteps(fCellH / 2.0f, viewH > fCellH ? viewH - fCellH : fCellH);
            vsb->SetRange(0, totalH - viewH);
            vsb->SetProportion(viewH / totalH);
        }
    }

    uint32 fInvokeMsg, fContextMsg, fSelMsg, fMidClickMsg;
    int32 fIconSize;
    float fCellW, fCellH;
    int32 fFocusIdx, fAnchorIdx, fLastClickIdx;
    bigtime_t fLastClickTime;
    bool fMouseDown, fRubberBanding, fDragging;
    int32 fClickedItemIdx, fHoverIdx;
    BPoint fDragStart, fDragCurrent;
    std::vector<GridItem> fItems;
};
#endif
