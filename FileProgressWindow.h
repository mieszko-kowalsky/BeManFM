#ifndef FILEPROGRESSWINDOW_H
#define FILEPROGRESSWINDOW_H

#include <Application.h>
#include <Window.h>
#include "Lang.h"
#include <Alert.h>
#include <Button.h>
#include <Directory.h>
#include <Entry.h>
#include <File.h>
#include <LayoutBuilder.h>
#include <Path.h>
#include <StatusBar.h>
#include <String.h>
#include <StringView.h>
#include <OS.h>
#include <TextControl.h>
#include "FileOps.h"
#include <vector>

enum ConflictMode {
    CONFLICT_ASK = 0,
    CONFLICT_OVERWRITE,
    CONFLICT_SKIP,
    CONFLICT_RENAME
};

class ConflictDialog : public BWindow {
public:
    ConflictDialog(const char* text, const char* suggestedName, bool singleItem)
        : BWindow(BRect(240, 200, 680, 360), "Konflikt nazw", B_MODAL_WINDOW,
                  B_NOT_RESIZABLE | B_AUTO_UPDATE_SIZE_LIMITS),
          fChoice(0), fSingle(singleItem), fNameCtrl(nullptr)
    {
        fSem = create_sem(0, "conflict_dlg_sem");
        BStringView* msgView = new BStringView("cmsg", text);

        BButton* cancelBtn = new BButton("c_cancel", TR("Anuluj"), new BMessage('bt00'));
        BButton* skipBtn = new BButton("c_skip", TR("Pomiń"), new BMessage('bt01'));
        BButton* renBtn = new BButton("c_ren", singleItem ? "Kopiuj jako..." : TR("Zmień nazwy"), new BMessage('bt02'));
        BButton* ovwBtn = new BButton("c_ovw", "Nadpisz / Scal", new BMessage('bt03'));
        SetDefaultButton(renBtn);

        auto layout = BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING)
            .SetInsets(B_USE_DEFAULT_SPACING)
            .Add(msgView);

        if (singleItem) {
            fNameCtrl = new BTextControl("cname", "Nowa nazwa:", suggestedName, nullptr);
            layout.Add(fNameCtrl);
        }

        layout.AddGroup(B_HORIZONTAL, B_USE_SMALL_SPACING)
            .Add(cancelBtn)
            .AddGlue()
            .Add(skipBtn)
            .Add(renBtn)
            .Add(ovwBtn)
        .End();
    }

    virtual ~ConflictDialog() { delete_sem(fSem); }

    int32 Go(BString& outCustomName)
    {
        CenterOnScreen();
        Show();
        acquire_sem(fSem);
        outCustomName = fChosenName;
        int32 res = fChoice;
        Lock();
        Quit();
        return res;
    }

    virtual bool QuitRequested()
    {
        fChoice = 0;
        release_sem(fSem);
        return false;
    }

    virtual void MessageReceived(BMessage* msg)
    {
        if (msg->what >= 'bt00' && msg->what <= 'bt03') {
            fChoice = (int32)(msg->what - 'bt00');
            if (fSingle && fNameCtrl != nullptr) fChosenName = fNameCtrl->Text();
            release_sem(fSem);
        } else {
            BWindow::MessageReceived(msg);
        }
    }

private:
    sem_id fSem;
    int32 fChoice;
    bool fSingle;
    BTextControl* fNameCtrl;
    BString fChosenName;
};

class FileProgressWindow : public BWindow {
public:
    FileProgressWindow(const std::vector<entry_ref>& refs, const entry_ref& destDir, bool isMove)
        : BWindow(BRect(220, 180, 640, 320), isMove ? TR("Przenoszenie plików...") : TR("Kopiowanie plików..."),
                  B_TITLED_WINDOW, B_NOT_RESIZABLE | B_AUTO_UPDATE_SIZE_LIMITS),
          fRefs(refs), fDestDir(destDir), fIsMove(isMove), fCancelRequested(false),
          fConflictMode(CONFLICT_ASK), fTotalBytes(0), fDoneBytes(0), fStartTime(0), fThread(-1)
    {
        fFileLabel = new BStringView("fp_file", TR("Przygotowywanie listy plików..."));
        fFileLabel->SetExplicitMinSize(BSize(380, B_SIZE_UNSET));
        fStatusBar = new BStatusBar("fp_bar", TR("Postęp: "));
        fStatusBar->SetMaxValue(100.0f);
        fCancelBtn = new BButton("fp_cancel", TR("Anuluj"), new BMessage('cncl'));

        BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING)
            .SetInsets(B_USE_DEFAULT_SPACING)
            .Add(fFileLabel)
            .Add(fStatusBar)
            .AddGroup(B_HORIZONTAL).AddGlue().Add(fCancelBtn).End()
        .End();

        fThread = spawn_thread(_WorkerEntry, "bemanfm_file_worker", B_NORMAL_PRIORITY, this);
        if (fThread >= 0) resume_thread(fThread);
    }

    virtual bool QuitRequested() { fCancelRequested = true; return false; }

    virtual void MessageReceived(BMessage* msg)
    {
        if (msg->what == 'cncl') {
            fCancelRequested = true;
            fCancelBtn->SetEnabled(false);
            fFileLabel->SetText("Anulowanie operacji...");
        } else if (msg->what == 'prog') {
            const char* name = nullptr;
            float pct = 0.0f;
            const char* trailing = nullptr;
            if (msg->FindString("name", &name) == B_OK) {
                BString lbl;
                lbl.SetToFormat("%s: %s", fIsMove ? "Przenoszenie" : "Kopiowanie", name);
                fFileLabel->SetText(lbl.String());
            }
            if (msg->FindFloat("pct", &pct) == B_OK && msg->FindString("trail", &trailing) == B_OK)
                fStatusBar->Update(pct - fStatusBar->CurrentValue(), nullptr, trailing);
        } else if (msg->what == 'done') {
            Hide();
            Quit();
        } else {
            BWindow::MessageReceived(msg);
        }
    }

private:
    static int32 _WorkerEntry(void* data) { ((FileProgressWindow*)data)->_RunWorker(); return 0; }

    bool _CheckConflictsBeforeStart()
    {
        BDirectory destDir(&fDestDir);
        if (destDir.InitCheck() != B_OK) return false;

        std::vector<BString> existing;
        for (const auto& r : fRefs) {
            if (destDir.Contains(r.name)) existing.push_back(BString(r.name));
        }
        if (existing.empty()) {
            fConflictMode = CONFLICT_OVERWRITE;
            return true;
        }

        BString msgText;
        if (existing.size() == 1) {
            BEntry e(&destDir, existing[0].String());
            bool isDir = (e.InitCheck() == B_OK && e.IsDirectory());
            msgText.SetToFormat(TR("%s „%s” już istnieje w katalogu docelowym.\nCzy chcesz %s?"),
                isDir ? "Katalog" : "Plik", existing[0].String(),
                isDir ? TR("scalić katalogi i nadpisać pliki") : TR("nadpisać istniejący plik"));
        } else {
            msgText.SetToFormat(TR("W katalogu docelowym istnieje już %zu elementów o takich samych nazwach (np. „%s”).\nCo zrobić?"),
                existing.size(), existing[0].String());
        }

        BString suggested;
        if (existing.size() == 1) {
            BEntry e(&destDir, existing[0].String());
            bool isDir = (e.InitCheck() == B_OK && e.IsDirectory());
            suggested = _MakeUniqueName(destDir, existing[0].String(), isDir);
        }
        ConflictDialog* dlg = new ConflictDialog(msgText.String(), suggested.String(), existing.size() == 1);
        BString customName;
        int32 choice = dlg->Go(customName);
        if (choice <= 0) return false;
        if (choice == 1) fConflictMode = CONFLICT_SKIP;
        else if (choice == 2) {
            fConflictMode = CONFLICT_RENAME;
            if (existing.size() == 1 && customName.Length() > 0)
                fSingleRename = customName;
        } else {
            fConflictMode = CONFLICT_OVERWRITE;
        }
        return true;
    }

    static BString _MakeUniqueName(BDirectory& destDir, const char* origName, bool isDir)
    {
        BString base(origName), ext("");
        int32 dot = base.FindLast('.');
        if (!isDir && dot > 0) {
            base.Truncate(dot);
            ext = origName + dot;
        }
        BString candidate;
        int32 n = 2;
        do {
            candidate.SetToFormat("%s (kopia %" B_PRId32 ")%s", base.String(), n++, ext.String());
        } while (destDir.Contains(candidate.String()));
        return candidate;
    }

    off_t _CalculateSize(const entry_ref& ref)
    {
        if (fCancelRequested) return 0;
        BEntry entry(&ref, false);
        if (entry.InitCheck() != B_OK) return 0;
        if (entry.IsDirectory()) {
            off_t sum = 0;
            BDirectory dir(&entry);
            BEntry child;
            while (!fCancelRequested && dir.GetNextEntry(&child) == B_OK) {
                entry_ref cRef;
                if (child.GetRef(&cRef) == B_OK) sum += _CalculateSize(cRef);
            }
            return sum;
        }
        off_t sz = 0;
        entry.GetSize(&sz);
        return sz > 0 ? sz : 1;
    }

    void _PostProgress(const char* currentName, bool force = false)
    {
        static bigtime_t sLastUpdate = 0;
        bigtime_t now = system_time();
        if (!force && (now - sLastUpdate) < 50000) return;
        sLastUpdate = now;

        float pct = fTotalBytes > 0 ? (float)((double)fDoneBytes * 100.0 / (double)fTotalBytes) : 100.0f;
        if (pct > 100.0f) pct = 100.0f;

        BString trail;
        if (fTotalBytes >= 1024LL * 1024 * 1024)
            trail.SetToFormat("%.2f / %.2f GB", fDoneBytes / (1024.0 * 1024.0 * 1024.0), fTotalBytes / (1024.0 * 1024.0 * 1024.0));
        else if (fTotalBytes >= 1024 * 1024)
            trail.SetToFormat("%.1f / %.1f MB", fDoneBytes / (1024.0 * 1024.0), fTotalBytes / (1024.0 * 1024.0));
        else
            trail.SetToFormat("%.1f / %.1f KB", fDoneBytes / 1024.0, fTotalBytes / 1024.0);

        double elapsed = (fStartTime > 0) ? ((now - fStartTime) / 1000000.0) : 0.0;
        if (elapsed >= 0.35 && fDoneBytes > 0) {
            double speed = fDoneBytes / elapsed;
            int remSec = (fTotalBytes > fDoneBytes && speed > 1.2) ? (int)((fTotalBytes - fDoneBytes) / speed) : 0;
            BString etaStr;
            if (remSec >= 3600)
                etaStr.SetToFormat(TR("  |  %.1f MB/s  |  Pozostało: %d:%02d:%02d"), speed / 1048576.0, remSec / 3600, (remSec % 3600) / 60, remSec % 60);
            else
                etaStr.SetToFormat(TR("  |  %.1f MB/s  |  Pozostało: %02d:%02d"), speed / 1048576.0, remSec / 60, remSec % 60);
            trail << etaStr;
        }

        BMessage m('prog');
        if (currentName != nullptr) m.AddString("name", currentName);
        m.AddFloat("pct", pct);
        m.AddString("trail", trail.String());
        PostMessage(&m);
    }

    status_t _CopyWithProgress(const entry_ref& srcRef, const entry_ref& destDirRef, const char* overrideName = nullptr)
    {
        if (fCancelRequested) return B_CANCELED;
        BEntry srcEntry(&srcRef, false);
        if (srcEntry.InitCheck() != B_OK) return B_ENTRY_NOT_FOUND;

        BDirectory destDir(&destDirRef);
        if (destDir.InitCheck() != B_OK) return B_BAD_VALUE;
        if (srcEntry.IsDirectory() && FileOps::IsSameOrSubdir(srcRef, destDirRef)) return B_BAD_VALUE;

        BString destName((overrideName != nullptr && strlen(overrideName) > 0) ? overrideName : srcRef.name);
        if (destDir.Contains(destName.String()) && fConflictMode == CONFLICT_RENAME)
            destName = _MakeUniqueName(destDir, destName.String(), srcEntry.IsDirectory());
        bool exists = destDir.Contains(destName.String());

        if (srcEntry.IsDirectory()) {
            BDirectory targetSubDir;
            if (exists) {
                BEntry existingEntry(&destDir, destName.String());
                if (existingEntry.IsDirectory()) targetSubDir.SetTo(&existingEntry);
                else if (fConflictMode == CONFLICT_SKIP) return B_OK;
                else { existingEntry.Remove(); destDir.CreateDirectory(destName.String(), &targetSubDir); }
            } else {
                status_t err = destDir.CreateDirectory(destName.String(), &targetSubDir);
                if (err != B_OK) return err;
                BNode sNode(&srcEntry);
                FileOps::CopyAttributes(sNode, targetSubDir);
            }

            entry_ref newDirRef;
            BEntry newDirEntry(&destDir, destName.String());
            newDirEntry.GetRef(&newDirRef);

            BDirectory srcDir(&srcEntry);
            BEntry child;
            while (!fCancelRequested && srcDir.GetNextEntry(&child) == B_OK) {
                entry_ref childRef;
                if (child.GetRef(&childRef) == B_OK) _CopyWithProgress(childRef, newDirRef);
            }
            return fCancelRequested ? B_CANCELED : B_OK;
        } else {
            if (exists && fConflictMode == CONFLICT_SKIP) {
                off_t sz = 0; srcEntry.GetSize(&sz);
                fDoneBytes += (sz > 0 ? sz : 1);
                _PostProgress(nullptr, false);
                return B_OK;
            }

            _PostProgress(srcRef.name, true);
            BFile srcFile(&srcEntry, B_READ_ONLY);
            if (srcFile.InitCheck() != B_OK) return srcFile.InitCheck();

            BString tmpName;
            tmpName.SetToFormat(".bemanfm_cp_%d_%s", (int)rand(), destName.String());
            BFile dstFile(&destDir, tmpName.String(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
            if (dstFile.InitCheck() != B_OK) return dstFile.InitCheck();

            const size_t kBufSize = 131072;
            char* buf = new char[kBufSize];
            ssize_t bytesRead = 0;
            while (!fCancelRequested && (bytesRead = srcFile.Read(buf, kBufSize)) > 0) {
                dstFile.Write(buf, bytesRead);
                fDoneBytes += bytesRead;
                _PostProgress(nullptr, false);
            }
            delete[] buf;

            if (fCancelRequested) {
                dstFile.Unset();
                BEntry tmpEntry(&destDir, tmpName.String());
                tmpEntry.Remove();
                return B_CANCELED;
            }

            FileOps::CopyAttributes(srcFile, dstFile);
            dstFile.Unset();
            BEntry tmpEntry(&destDir, tmpName.String());
            return tmpEntry.Rename(destName.String(), true);
        }
    }

    void _RunWorker()
    {
        if (!_CheckConflictsBeforeStart()) { PostMessage('done'); return; }
        for (const auto& r : fRefs) fTotalBytes += _CalculateSize(r);
        fStartTime = system_time();

        for (const auto& r : fRefs) {
            if (fCancelRequested) break;
            const char* ovr = (fConflictMode == CONFLICT_RENAME && fSingleRename.Length() > 0)
                ? fSingleRename.String() : nullptr;
            if (fIsMove) {
                BEntry srcEntry(&r, false);
                BDirectory destDir(&fDestDir);
                BString targetName(ovr != nullptr ? ovr : r.name);
                if (destDir.Contains(targetName.String()) && fConflictMode == CONFLICT_RENAME)
                    targetName = _MakeUniqueName(destDir, targetName.String(), srcEntry.IsDirectory());
                if (srcEntry.InitCheck() == B_OK && destDir.InitCheck() == B_OK
                    && !FileOps::IsSameOrSubdir(r, fDestDir) && !destDir.Contains(targetName.String())) {
                    _PostProgress(targetName.String(), true);
                    off_t itemSz = _CalculateSize(r);
                    if (srcEntry.MoveTo(&destDir, targetName.String()) == B_OK) {
                        fDoneBytes += itemSz;
                        _PostProgress(nullptr, true);
                        continue;
                    }
                }
                if (_CopyWithProgress(r, fDestDir, ovr) == B_OK && !fCancelRequested)
                    FileOps::RemoveRecursive(r);
            } else {
                _CopyWithProgress(r, fDestDir, ovr);
            }
        }
        _PostProgress(nullptr, true);
        be_app->PostMessage('rfrp');
        PostMessage('done');
    }

    std::vector<entry_ref> fRefs;
    entry_ref fDestDir;
    bool fIsMove;
    volatile bool fCancelRequested;
    ConflictMode fConflictMode;
    BString fSingleRename;
    off_t fTotalBytes;
    off_t fDoneBytes;
    bigtime_t fStartTime;
    thread_id fThread;
    BStringView* fFileLabel;
    BStatusBar* fStatusBar;
    BButton* fCancelBtn;
};
#endif
