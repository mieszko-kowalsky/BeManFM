#ifndef SPLITFILEWINDOW_H
#define SPLITFILEWINDOW_H

#include <Window.h>
#include "Lang.h"
#include <Alert.h>
#include <Button.h>
#include <Entry.h>
#include <LayoutBuilder.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <StatusBar.h>
#include <String.h>
#include <StringView.h>
#include <TextControl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>

class SplitFileWindow : public BWindow {
public:
    SplitFileWindow(const entry_ref& fileRef, const entry_ref& destDir, BMessenger targetWin)
        : BWindow(BRect(180, 140, 640, 350), TR("Podziel plik na części"), B_TITLED_WINDOW,
                  B_NOT_RESIZABLE | B_AUTO_UPDATE_SIZE_LIMITS | B_CLOSE_ON_ESCAPE),
          fCombineMode(false), fFileRef(fileRef), fTargetWin(targetWin),
          fTotalSize(0), fCancelFlag(0), fRunning(false), fPresetMenu(nullptr), fSizeCtrl(nullptr)
    {
        BPath srcPath(&fFileRef), dstPath(&destDir);
        struct stat st;
        fTotalSize = (stat(srcPath.Path(), &st) == 0) ? st.st_size : 0;
        BString info;
        info.SetToFormat(TR("Plik źródłowy: %s (%.2f MB)"), fFileRef.name, fTotalSize / (1024.0 * 1024.0));

        fPresetMenu = new BPopUpMenu("100 MB");
        const struct { const char* lbl; int64 mb; } presets[] = {
            { "10 MB", 10 }, { "50 MB", 50 }, { "100 MB", 100 }, { "700 MB (CD)", 700 }, { "4095 MB (FAT32)", 4095 }
        };
        for (int i = 0; i < 5; i++) {
            BMessage* m = new BMessage('prst'); m->AddInt64("mb", presets[i].mb);
            BMenuItem* it = new BMenuItem(presets[i].lbl, m);
            if (i == 2) it->SetMarked(true);
            fPresetMenu->AddItem(it);
        }
        BMenuField* presetField = new BMenuField("preset", "Gotowy rozmiar:", fPresetMenu);
        fSizeCtrl = new BTextControl("sz_mb", TR("Rozmiar części (MB):"), "100", nullptr);
        fDestCtrl = new BTextControl("dest", "Katalog docelowy:", dstPath.Path(), nullptr);
        fBar = new BStatusBar("prog", TR("Postęp dzielenia:")); fBar->SetMaxValue(100.0f);
        fCancelBtn = new BButton("cancel", TR("Anuluj"), new BMessage('cncl'));
        fStartBtn = new BButton("start", "Podziel plik", new BMessage('strt'));
        SetDefaultButton(fStartBtn);

        BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING).SetInsets(B_USE_DEFAULT_SPACING)
            .Add(new BStringView("", info.String())).Add(presetField).Add(fSizeCtrl).Add(fDestCtrl).Add(fBar)
            .AddGroup(B_HORIZONTAL).AddGlue().Add(fCancelBtn).Add(fStartBtn).End().End();
    }

    SplitFileWindow(const entry_ref& firstPartRef, BMessenger targetWin)
        : BWindow(BRect(180, 140, 640, 290), TR("Scal części pliku"), B_TITLED_WINDOW,
                  B_NOT_RESIZABLE | B_AUTO_UPDATE_SIZE_LIMITS | B_CLOSE_ON_ESCAPE),
          fCombineMode(true), fFileRef(firstPartRef), fTargetWin(targetWin),
          fTotalSize(0), fCancelFlag(0), fRunning(false), fPresetMenu(nullptr), fSizeCtrl(nullptr)
    {
        BPath p001(&fFileRef), parentDir; p001.GetParent(&parentDir);
        BString baseName(fFileRef.name);
        if (baseName.EndsWith(".001")) baseName.Truncate(baseName.Length() - 4);
        int partCount = 0;
        for (int i = 1; i <= 999; i++) {
            BString pn; pn.SetToFormat("%s.%03d", baseName.String(), i);
            struct stat st;
            if (stat(BPath(parentDir.Path(), pn.String()).Path(), &st) != 0) break;
            fTotalSize += st.st_size; partCount++;
        }
        BString info;
        info.SetToFormat(TR("Znaleziono części: %d (łącznie %.2f MB)"), partCount, fTotalSize / (1024.0 * 1024.0));
        BPath outPath(parentDir.Path(), baseName.String());
        if (BEntry(outPath.Path()).Exists()) {
            BString alt; alt.SetToFormat("%s.merged", baseName.String());
            outPath.SetTo(parentDir.Path(), alt.String());
        }
        fDestCtrl = new BTextControl("dest", "Plik wynikowy:", outPath.Path(), nullptr);
        fBar = new BStatusBar("prog", TR("Postęp scalania:")); fBar->SetMaxValue(100.0f);
        fCancelBtn = new BButton("cancel", TR("Anuluj"), new BMessage('cncl'));
        fStartBtn = new BButton("start", "Scal teraz", new BMessage('strt'));
        SetDefaultButton(fStartBtn);

        BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING).SetInsets(B_USE_DEFAULT_SPACING)
            .Add(new BStringView("", info.String())).Add(fDestCtrl).Add(fBar)
            .AddGroup(B_HORIZONTAL).AddGlue().Add(fCancelBtn).Add(fStartBtn).End().End();
        PostMessage('strt');
    }

    virtual void MessageReceived(BMessage* msg)
    {
        if (msg->what == 'prst' && fSizeCtrl != nullptr) {
            int64 mb = 100;
            if (msg->FindInt64("mb", &mb) == B_OK) { BString s; s.SetToFormat("%lld", (long long)mb); fSizeCtrl->SetText(s.String()); }
        } else if (msg->what == 'cncl') {
            if (fRunning) atomic_set(&fCancelFlag, 1); else PostMessage(B_QUIT_REQUESTED);
        } else if (msg->what == 'strt' && !fRunning) {
            if (!fCombineMode) _StartSplit(); else _StartCombine();
        } else if (msg->what == 'sppr') {
            float pct = 0.0f; const char* eta = "";
            if (msg->FindFloat("pct", &pct) == B_OK) { msg->FindString("eta", &eta); fBar->Update(pct - fBar->CurrentValue(), nullptr, eta); }
        } else if (msg->what == 'spdn') {
            fRunning = false; bool ok = false; msg->FindBool("ok", &ok);
            if (ok) PostMessage(B_QUIT_REQUESTED);
            else { fStartBtn->SetEnabled(true); (new BAlert("Operacja na pliku", TR("Operacja została przerwana lub wystąpił błąd zapisu."), "OK"))->Go(); }
        } else BWindow::MessageReceived(msg);
    }
private:
    static BString _FormatEta(off_t doneBytes, off_t totalBytes, bigtime_t startTime)
    {
        double elapsed = (system_time() - startTime) / 1000000.0;
        if (elapsed < 0.25 || doneBytes <= 0) return BString("Szacowanie czasu...");
        double speed = doneBytes / elapsed;
        int remSec = (totalBytes > doneBytes && speed > 1.2) ? (int)((totalBytes - doneBytes) / speed) : 0;
        BString s;
        if (remSec >= 3600) s.SetToFormat(TR("%.1f MB/s | Pozostało: %d:%02d:%02d"), speed / 1048576.0, remSec / 3600, (remSec % 3600) / 60, remSec % 60);
        else s.SetToFormat(TR("%.1f MB/s | Pozostało: %02d:%02d"), speed / 1048576.0, remSec / 60, remSec % 60);
        return s;
    }

    void _StartSplit()
    {
        double mb = atof(fSizeCtrl->Text());
        if (mb <= 0.0) { (new BAlert(TR("Błąd"), TR("Podaj dodatni rozmiar części w MB."), "OK"))->Go(); return; }
        off_t partBytes = std::max((off_t)1024, (off_t)(mb * 1048576.0));
        if (fTotalSize > 0 && (fTotalSize / partBytes) > 999) { (new BAlert(TR("Błąd"), TR("Zbyt mały rozmiar części (>999 plików)."), "OK"))->Go(); return; }
        fRunning = true; fStartBtn->SetEnabled(false);
        struct SplitJob { BMessenger self, mainWin; BString srcPath, destDir, baseName; off_t partSize, totalSize; int32* cancelPtr; };
        SplitJob* j = new SplitJob{ BMessenger(this), fTargetWin, BString(BPath(&fFileRef).Path()), BString(fDestCtrl->Text()), BString(fFileRef.name), partBytes, fTotalSize, &fCancelFlag };
        thread_id tid = spawn_thread([](void* d) -> int32 {
            SplitJob* job = (SplitJob*)d; FILE* in = fopen(job->srcPath.String(), "rb");
            bool ok = (in != nullptr); off_t doneBytes = 0; bigtime_t t0 = system_time(), lastUi = 0; int partIdx = 1; uint8_t buf[65536];
            while (ok && !atomic_get(job->cancelPtr)) {
                BString pn; pn.SetToFormat("%s.%03d", job->baseName.String(), partIdx++);
                BPath outPath(job->destDir.String(), pn.String()); FILE* out = fopen(outPath.Path(), "wb");
                if (out == nullptr) { ok = false; break; }
                off_t written = 0; bool eof = false;
                while (written < job->partSize && !atomic_get(job->cancelPtr)) {
                    size_t toRead = (size_t)std::min((off_t)sizeof(buf), job->partSize - written);
                    size_t n = fread(buf, 1, toRead, in);
                    if (n == 0) { eof = true; break; }
                    if (fwrite(buf, 1, n, out) != n) { ok = false; break; }
                    written += (off_t)n; doneBytes += (off_t)n; bigtime_t now = system_time();
                    if (job->totalSize > 0 && (now - lastUi >= 200000)) {
                        lastUi = now; BMessage pm('sppr'); pm.AddFloat("pct", (float)(doneBytes * 100.0 / job->totalSize));
                        pm.AddString("eta", _FormatEta(doneBytes, job->totalSize, t0).String()); job->self.SendMessage(&pm);
                    }
                }
                fclose(out); if (written == 0) remove(outPath.Path()); if (eof) break;
            }
            if (in != nullptr) fclose(in);
            BMessage dn('spdn'); dn.AddBool("ok", ok && !atomic_get(job->cancelPtr)); job->self.SendMessage(&dn);
            job->mainWin.SendMessage('rfrp'); delete job; return 0;
        }, "bemanfm_split", B_NORMAL_PRIORITY, j);
        if (tid >= 0) resume_thread(tid); else { delete j; fRunning = false; fStartBtn->SetEnabled(true); }
    }

    void _StartCombine()
    {
        fRunning = true; fStartBtn->SetEnabled(false);
        BPath p001(&fFileRef), parentDir; p001.GetParent(&parentDir);
        BString baseName(fFileRef.name); if (baseName.EndsWith(".001")) baseName.Truncate(baseName.Length() - 4);
        struct CombineJob { BMessenger self, mainWin; BString dir, baseName, outFile; off_t totalSize; int32* cancelPtr; };
        CombineJob* j = new CombineJob{ BMessenger(this), fTargetWin, BString(parentDir.Path()), baseName, BString(fDestCtrl->Text()), fTotalSize, &fCancelFlag };
        thread_id tid = spawn_thread([](void* d) -> int32 {
            CombineJob* job = (CombineJob*)d; FILE* out = fopen(job->outFile.String(), "wb");
            bool ok = (out != nullptr); off_t doneBytes = 0; bigtime_t t0 = system_time(), lastUi = 0; int idx = 1; uint8_t buf[65536];
            while (ok && !atomic_get(job->cancelPtr)) {
                BString pn; pn.SetToFormat("%s.%03d", job->baseName.String(), idx++);
                FILE* in = fopen(BPath(job->dir.String(), pn.String()).Path(), "rb");
                if (in == nullptr) break;
                size_t n;
                while ((n = fread(buf, 1, sizeof(buf), in)) > 0 && !atomic_get(job->cancelPtr)) {
                    if (fwrite(buf, 1, n, out) != n) { ok = false; break; }
                    doneBytes += (off_t)n; bigtime_t now = system_time();
                    if (job->totalSize > 0 && (now - lastUi >= 200000)) {
                        lastUi = now; BMessage pm('sppr'); pm.AddFloat("pct", (float)(doneBytes * 100.0 / job->totalSize));
                        pm.AddString("eta", _FormatEta(doneBytes, job->totalSize, t0).String()); job->self.SendMessage(&pm);
                    }
                }
                fclose(in);
            }
            if (out != nullptr) fclose(out);
            bool finished = ok && idx > 2 && !atomic_get(job->cancelPtr);
            if (!finished) remove(job->outFile.String());
            BMessage dn('spdn'); dn.AddBool("ok", finished); job->self.SendMessage(&dn);
            job->mainWin.SendMessage('rfrp'); delete job; return 0;
        }, "bemanfm_combine", B_NORMAL_PRIORITY, j);
        if (tid >= 0) resume_thread(tid); else { delete j; fRunning = false; fStartBtn->SetEnabled(true); }
    }

    bool fCombineMode; entry_ref fFileRef; BMessenger fTargetWin; off_t fTotalSize;
    int32 fCancelFlag; bool fRunning; BPopUpMenu* fPresetMenu; BTextControl *fSizeCtrl, *fDestCtrl;
    BStatusBar* fBar; BButton *fCancelBtn, *fStartBtn;
};
#endif
