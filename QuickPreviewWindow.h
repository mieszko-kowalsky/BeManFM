#ifndef QUICKPREVIEWWINDOW_H
#define QUICKPREVIEWWINDOW_H

#include <Window.h>
#include "Lang.h"
#include <Bitmap.h>
#include <Button.h>
#include <Entry.h>
#include <File.h>
#include <LayoutBuilder.h>
#include <MimeType.h>
#include <NodeInfo.h>
#include <Path.h>
#include <Roster.h>
#include <ScrollView.h>
#include <String.h>
#include <StringView.h>
#include <TextView.h>
#include <TranslationUtils.h>
#include <View.h>
#include <sys/stat.h>
#include "MimeHelper.h"
#include "ArchiveHelper.h"
#include <algorithm>

class ImagePreviewCanvas : public BView {
public:
    ImagePreviewCanvas(BBitmap* bmp)
        : BView("img_canvas", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE), fBitmap(bmp)
    {
        SetViewColor(30, 32, 36);
        SetExplicitMinSize(BSize(420, 320));
    }

    virtual ~ImagePreviewCanvas() { delete fBitmap; }

    virtual void Draw(BRect)
    {
        if (fBitmap == nullptr) return;
        BRect b = Bounds();
        BRect sb = fBitmap->Bounds();
        float scaleX = (b.Width() - 16.0f) / (sb.Width() + 1.0f);
        float scaleY = (b.Height() - 16.0f) / (sb.Height() + 1.0f);
        float scale = std::min(1.0f, std::min(scaleX, scaleY));
        if (scale <= 0.0f) scale = 0.1f;

        float dw = (sb.Width() + 1.0f) * scale;
        float dh = (sb.Height() + 1.0f) * scale;
        float dx = (b.Width() - dw) / 2.0f;
        float dy = (b.Height() - dh) / 2.0f;

        SetDrawingMode(B_OP_ALPHA);
        SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
        DrawBitmap(fBitmap, sb, BRect(dx, dy, dx + dw - 1.0f, dy + dh - 1.0f), B_FILTER_BITMAP_BILINEAR);
        SetDrawingMode(B_OP_COPY);
    }

private:
    BBitmap* fBitmap;
};

class QuickPreviewWindow : public BWindow {
public:
    QuickPreviewWindow(const entry_ref& ref)
        : BWindow(BRect(180, 120, 740, 560), TR("Szybki podgląd"), B_TITLED_WINDOW,
                  B_AUTO_UPDATE_SIZE_LIMITS | B_CLOSE_ON_ESCAPE),
          fRef(ref)
    {
        BString title;
        title.SetToFormat(TR("Podgląd: %s"), fRef.name);
        SetTitle(title.String());

        BPath path(&fRef);
        BEntry entry(path.Path(), true);
        off_t sz = 0;
        struct stat st;
        if (stat(path.Path(), &st) == 0) sz = st.st_size;
        else entry.GetSize(&sz);

        char mimeStr[B_MIME_TYPE_LENGTH];
        MimeHelper::DetectMime(fRef, mimeStr, sizeof(mimeStr));

        BString meta;
        meta.SetToFormat("%s   |   %" B_PRIdOFF " B", mimeStr, sz);

        BView* contentView = nullptr;

        // 1. Próba wczytania jako obraz przez Haiku Translation Kit
        BBitmap* bmp = BTranslationUtils::GetBitmap(path.Path());
        if (bmp != nullptr && bmp->IsValid()) {
            BString imgMeta;
            imgMeta.SetToFormat("%s   |   %dx%d px   |   %" B_PRIdOFF " B",
                mimeStr, (int)bmp->Bounds().Width() + 1, (int)bmp->Bounds().Height() + 1, sz);
            meta = imgMeta;
            contentView = new ImagePreviewCanvas(bmp);
        } else {
            delete bmp;
            BString lowName(fRef.name);
            lowName.ToLower();
            // 2. Podgląd zawartości archiwów (.zip, .7z, .tar.*, .hpkg)
            if (!entry.IsDirectory() && (ArchiveHelper::IsArchiveFile(fRef.name) || lowName.EndsWith(".hpkg"))) {
                BString listing = ArchiveHelper::ListArchiveContents(fRef);
                if (listing.Length() > 0) {
                    BTextView* tv = new BTextView("arch_preview");
                    tv->MakeEditable(false);
                    tv->SetStylable(false);
                    tv->SetFontAndColor(be_fixed_font);
                    tv->SetText(listing.String(), listing.Length());
                    BScrollView* sv = new BScrollView("arch_scroll", tv, 0, true, true);
                    sv->SetExplicitMinSize(BSize(560, 380));
                    contentView = sv;
                }
            }
            // 3. Podgląd tekstowy / kodu źródłowego (do 32 KB)
            if (contentView == nullptr) {
            BFile file(path.Path(), B_READ_ONLY);
            if (file.InitCheck() == B_OK && !entry.IsDirectory() && sz > 0) {
                size_t toRead = (size_t)std::min(sz, (off_t)32768);
                char* buf = new char[toRead + 1];
                ssize_t got = file.Read(buf, toRead);
                bool isBinary = false;
                for (ssize_t i = 0; i < got; i++) {
                    if (buf[i] == '\0') { isBinary = true; break; }
                }
                if (got > 0 && !isBinary) {
                    buf[got] = '\0';
                    BTextView* tv = new BTextView("text_preview");
                    tv->MakeEditable(false);
                    tv->SetStylable(false);
                    tv->SetFontAndColor(be_fixed_font);
                    tv->SetText(buf, got);
                    BScrollView* sv = new BScrollView("txt_scroll", tv, 0, true, true);
                    sv->SetExplicitMinSize(BSize(520, 360));
                    contentView = sv;
                }
                delete[] buf;
            }
            }
        }

        if (contentView == nullptr) {
            BString fallback;
            fallback.SetToFormat(TR("Brak podglądu dla tego typu pliku.\nŚcieżka: %s"), path.Path());
            BStringView* sv = new BStringView("no_prev", fallback.String());
            sv->SetExplicitMinSize(BSize(420, 140));
            contentView = sv;
        }

        BButton* openBtn = new BButton("open", TR("Otwórz w aplikacji"), new BMessage('open'));
        BButton* closeBtn = new BButton("close", "Zamknij (Esc / Spacja)", new BMessage(B_QUIT_REQUESTED));
        SetDefaultButton(closeBtn);

        BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING)
            .SetInsets(B_USE_DEFAULT_SPACING)
            .Add(contentView, 1.0f)
            .AddGroup(B_HORIZONTAL)
                .Add(new BStringView("meta", meta.String()))
                .AddGlue()
                .Add(openBtn)
                .Add(closeBtn)
            .End()
        .End();
    }

    virtual void DispatchMessage(BMessage* message, BHandler* target)
    {
        if (message->what == B_KEY_DOWN) {
            int32 rawChar = 0;
            if (message->FindInt32("raw_char", &rawChar) == B_OK && rawChar == B_SPACE) {
                PostMessage(B_QUIT_REQUESTED);
                return;
            }
        }
        BWindow::DispatchMessage(message, target);
    }

    virtual void MessageReceived(BMessage* msg)
    {
        if (msg->what == 'open') {
            MimeHelper::LaunchRef(fRef);
            PostMessage(B_QUIT_REQUESTED);
        } else {
            BWindow::MessageReceived(msg);
        }
    }

private:
    entry_ref fRef;
};
#endif
