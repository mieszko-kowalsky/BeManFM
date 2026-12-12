#ifndef DIRSYNCWINDOW_H
#define DIRSYNCWINDOW_H

#include <Window.h>
#include "Lang.h"
#include <Alert.h>
#include <Button.h>
#include <ColumnListView.h>
#include <ColumnTypes.h>
#include <Entry.h>
#include <LayoutBuilder.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <Messenger.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <String.h>
#include <StringView.h>
#include "FileOps.h"
#include <dirent.h>
#include <map>
#include <sys/stat.h>
#include <vector>

enum SyncAction {
    SYNC_SKIP = 0,
    SYNC_TO_RIGHT,
    SYNC_TO_LEFT,
    SYNC_DEL_RIGHT
};

struct SyncEntry {
    BString name;
    bool isDir;
    bool inLeft;
    bool inRight;
    off_t leftSize;
    off_t rightSize;
    time_t leftTime;
    time_t rightTime;
    SyncAction action;
};

class SyncRow : public BRow {
public:
    SyncRow(int32 idx, const SyncEntry& e) : BRow(), fIndex(idx)
    {
        BString dispName = e.isDir ? (BString("[") << e.name << "]") : e.name;
        SetField(new BStringField(dispName.String()), 0);
        SetField(new BStringField(e.inLeft ? _FmtSize(e.leftSize, e.isDir).String() : "—"), 1);
        SetField(new BStringField(_ActLabel(e.action)), 2);
        SetField(new BStringField(e.inRight ? _FmtSize(e.rightSize, e.isDir).String() : "—"), 3);
    }
    int32 Index() const { return fIndex; }
    void RefreshAction(SyncAction a) { SetField(new BStringField(_ActLabel(a)), 2); }

private:
    static BString _FmtSize(off_t sz, bool isDir)
    {
        if (isDir) return "<Folder>";
        BString s;
        if (sz < 1024) s.SetToFormat("%" B_PRIdOFF " B", sz);
        else if (sz < 1048576) s.SetToFormat("%.1f KB", sz / 1024.0);
        else s.SetToFormat("%.1f MB", sz / 1048576.0);
        return s;
    }
    static const char* _ActLabel(SyncAction a)
    {
        if (a == SYNC_TO_RIGHT) return "-> Kopiuj w prawo";
        if (a == SYNC_TO_LEFT) return "<- Kopiuj w lewo";
        if (a == SYNC_DEL_RIGHT) return TR("X Usuń z prawego");
        return TR("= Pomiń");
    }
    int32 fIndex;
};

class DirSyncWindow : public BWindow {
public:
    DirSyncWindow(const entry_ref& leftDir, const entry_ref& rightDir, bool showHidden, BMessenger mainWin)
        : BWindow(BRect(130, 100, 860, 560), TR("Synchronizacja katalogów"), B_TITLED_WINDOW, B_CLOSE_ON_ESCAPE),
          fLeftDir(leftDir), fRightDir(rightDir), fShowHidden(showHidden), fMainWin(mainWin), fSyncMode(0), fRunning(false)
    {
        BPath lp(&fLeftDir), rp(&fRightDir);
        BString hdr;
        hdr.SetToFormat("Lewy: %s   <->   Prawy: %s", lp.Path(), rp.Path());

        BPopUpMenu* modeMenu = new BPopUpMenu("Aktualizuj nowsze (dwukierunkowo)");
        const char* modes[] = {
            "Aktualizuj nowsze (dwukierunkowo)",
            "Tylko z lewego do prawego (->)",
            "Tylko z prawego do lewego (<-)",
            "Lustrzane odbicie (Lewy -> Prawy)"
        };
        for (int i = 0; i < 4; i++) {
            BMessage* m = new BMessage('symd'); m->AddInt32("mode", i);
            BMenuItem* it = new BMenuItem(modes[i], m);
            if (i == 0) it->SetMarked(true);
            modeMenu->AddItem(it);
        }
        BMenuField* modeField = new BMenuField("smode", "Tryb:", modeMenu);

        fList = new BColumnListView("sync_list", 0, B_FANCY_BORDER, true);
        fList->SetExplicitMinSize(BSize(680, 270));
        fList->SetInvocationMessage(new BMessage('tgac'));
        fList->AddColumn(new BStringColumn("Nazwa", 240, 90, 500, B_TRUNCATE_MIDDLE), 0);
        fList->AddColumn(new BStringColumn("Lewy panel", 110, 60, 200, B_ALIGN_RIGHT), 1);
        fList->AddColumn(new BStringColumn("Akcja", 170, 90, 260, B_ALIGN_CENTER), 2);
        fList->AddColumn(new BStringColumn("Prawy panel", 110, 60, 200, B_ALIGN_RIGHT), 3);

        fStatus = new BStringView("sstat", "");
        fToggleBtn = new BButton("tgl", TR("Zmień akcję wiersza"), new BMessage('tgac'));
        fSyncBtn = new BButton("run", "Synchronizuj teraz", new BMessage('exec'));
        BButton* closeBtn = new BButton("cls", TR("Zamknij"), new BMessage(B_QUIT_REQUESTED));
        SetDefaultButton(fSyncBtn);

        BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING)
            .SetInsets(B_USE_DEFAULT_SPACING)
            .Add(new BStringView("", hdr.String()))
            .AddGroup(B_HORIZONTAL)
                .Add(modeField)
                .AddGlue()
                .Add(fToggleBtn)
            .End()
            .Add(fList, 1.0f)
            .AddGroup(B_HORIZONTAL)
                .Add(fStatus)
                .AddGlue()
                .Add(closeBtn)
                .Add(fSyncBtn)
            .End()
        .End();

        _Scan();
    }
    virtual void MessageReceived(BMessage* msg)
    {
        if (msg->what == 'symd' && !fRunning) {
            if (msg->FindInt32("mode", &fSyncMode) == B_OK) { _ApplyMode(); _RebuildTable(); }
        } else if (msg->what == 'tgac' && !fRunning) {
            SyncRow* row = dynamic_cast<SyncRow*>(fList->CurrentSelection());
            if (row != nullptr && row->Index() >= 0 && row->Index() < (int32)fEntries.size()) {
                SyncEntry& e = fEntries[row->Index()];
                if (e.action == SYNC_TO_RIGHT) e.action = e.inRight ? SYNC_TO_LEFT : SYNC_SKIP;
                else if (e.action == SYNC_TO_LEFT) e.action = (!e.inLeft && e.inRight) ? SYNC_DEL_RIGHT : SYNC_SKIP;
                else if (e.action == SYNC_DEL_RIGHT) e.action = SYNC_SKIP;
                else e.action = e.inLeft ? SYNC_TO_RIGHT : SYNC_TO_LEFT;
                row->RefreshAction(e.action);
                fList->Invalidate();
                _UpdateStatus();
            }
        } else if (msg->what == 'exec' && !fRunning) {
            fRunning = true; fSyncBtn->SetEnabled(false); fToggleBtn->SetEnabled(false);
            fStatus->SetText(TR("Trwa synchronizacja katalogów..."));
            struct SyncJob { BMessenger self, mainWin; entry_ref leftDir, rightDir; std::vector<SyncEntry> items; };
            SyncJob* j = new SyncJob{ BMessenger(this), fMainWin, fLeftDir, fRightDir, fEntries };
            thread_id tid = spawn_thread([](void* d) -> int32 {
                SyncJob* job = (SyncJob*)d;
                int32 done = 0;
                BPath lp(&job->leftDir), rp(&job->rightDir);
                for (const auto& e : job->items) {
                    if (e.action == SYNC_SKIP) continue;
                    if (e.action == SYNC_TO_RIGHT && e.inLeft) {
                        entry_ref src, dstExisting;
                        if (get_ref_for_path(BPath(lp.Path(), e.name.String()).Path(), &src) == B_OK) {
                            if (!e.isDir && get_ref_for_path(BPath(rp.Path(), e.name.String()).Path(), &dstExisting) == B_OK)
                                FileOps::RemoveRecursive(dstExisting);
                            if (FileOps::CopyEntry(src, job->rightDir) == B_OK) done++;
                        }
                    } else if (e.action == SYNC_TO_LEFT && e.inRight) {
                        entry_ref src, dstExisting;
                        if (get_ref_for_path(BPath(rp.Path(), e.name.String()).Path(), &src) == B_OK) {
                            if (!e.isDir && get_ref_for_path(BPath(lp.Path(), e.name.String()).Path(), &dstExisting) == B_OK)
                                FileOps::RemoveRecursive(dstExisting);
                            if (FileOps::CopyEntry(src, job->leftDir) == B_OK) done++;
                        }
                    } else if (e.action == SYNC_DEL_RIGHT && e.inRight) {
                        entry_ref target;
                        if (get_ref_for_path(BPath(rp.Path(), e.name.String()).Path(), &target) == B_OK) {
                            if (FileOps::RemoveRecursive(target) == B_OK) done++;
                        }
                    }
                }
                BMessage dn('sydn'); dn.AddInt32("done", done);
                job->self.SendMessage(&dn); job->mainWin.SendMessage('rfrp');
                delete job; return 0;
            }, "bemanfm_sync", B_NORMAL_PRIORITY, j);
            if (tid >= 0) resume_thread(tid); else { delete j; fRunning = false; fSyncBtn->SetEnabled(true); }
        } else if (msg->what == 'sydn') {
            fRunning = false; fSyncBtn->SetEnabled(true); fToggleBtn->SetEnabled(true);
            int32 done = 0; msg->FindInt32("done", &done);
            _Scan();
            BString s; s.SetToFormat(TR("Zakończono synchronizację (wykonano operacji: %d)."), (int)done);
            fStatus->SetText(s.String());
        } else BWindow::MessageReceived(msg);
    }

private:
    struct RawStat { off_t size; time_t mtime; bool isDir; };
    std::map<BString, RawStat> _ScanOne(const entry_ref& dirRef)
    {
        std::map<BString, RawStat> out;
        BPath p(&dirRef);
        DIR* d = (p.InitCheck() == B_OK) ? opendir(p.Path()) : nullptr;
        if (d == nullptr) return out;
        struct dirent* dp;
        while ((dp = readdir(d)) != nullptr) {
            if (dp->d_name[0] == '\0' || strcmp(dp->d_name, ".") == 0 || strcmp(dp->d_name, "..") == 0) continue;
            if (!fShowHidden && dp->d_name[0] == '.') continue;
            struct stat st;
            if (stat(BPath(p.Path(), dp->d_name).Path(), &st) == 0)
                out[BString(dp->d_name)] = { st.st_size, st.st_mtime, S_ISDIR(st.st_mode) };
        }
        closedir(d);
        return out;
    }

    void _Scan()
    {
        auto lMap = _ScanOne(fLeftDir), rMap = _ScanOne(fRightDir);
        fEntries.clear();
        for (const auto& kv : lMap) {
            auto it = rMap.find(kv.first);
            if (it == rMap.end())
                fEntries.push_back({ kv.first, kv.second.isDir, true, false, kv.second.size, 0, kv.second.mtime, 0, SYNC_SKIP });
            else if (kv.second.isDir != it->second.isDir || (!kv.second.isDir && (kv.second.size != it->second.size || abs((int)(kv.second.mtime - it->second.mtime)) > 2)))
                fEntries.push_back({ kv.first, kv.second.isDir, true, true, kv.second.size, it->second.size, kv.second.mtime, it->second.mtime, SYNC_SKIP });
        }
        for (const auto& kv : rMap) {
            if (lMap.find(kv.first) == lMap.end())
                fEntries.push_back({ kv.first, kv.second.isDir, false, true, 0, kv.second.size, 0, kv.second.mtime, SYNC_SKIP });
        }
        _ApplyMode();
        _RebuildTable();
    }

    void _ApplyMode()
    {
        for (auto& e : fEntries) {
            if (fSyncMode == 0) {
                if (e.inLeft && !e.inRight) e.action = SYNC_TO_RIGHT;
                else if (!e.inLeft && e.inRight) e.action = SYNC_TO_LEFT;
                else if (e.leftTime > e.rightTime + 2) e.action = SYNC_TO_RIGHT;
                else if (e.rightTime > e.leftTime + 2) e.action = SYNC_TO_LEFT;
                else e.action = SYNC_TO_RIGHT;
            } else if (fSyncMode == 1) {
                e.action = e.inLeft ? SYNC_TO_RIGHT : SYNC_SKIP;
            } else if (fSyncMode == 2) {
                e.action = e.inRight ? SYNC_TO_LEFT : SYNC_SKIP;
            } else {
                if (e.inLeft) e.action = SYNC_TO_RIGHT;
                else e.action = SYNC_DEL_RIGHT;
            }
        }
    }

    void _RebuildTable()
    {
        fList->Clear();
        for (int32 i = 0; i < (int32)fEntries.size(); i++)
            fList->AddRow(new SyncRow(i, fEntries[i]));
        _UpdateStatus();
    }

    void _UpdateStatus()
    {
        int32 active = 0;
        for (const auto& e : fEntries) if (e.action != SYNC_SKIP) active++;
        fSyncBtn->SetEnabled(active > 0 && !fRunning);
        BString s;
        if (fEntries.empty()) s = TR("Katalogi są identyczne — brak różnic do synchronizacji.");
        else s.SetToFormat(TR("Różnic: %d | Zaplanowanych akcji: %d"), (int)fEntries.size(), (int)active);
        fStatus->SetText(s.String());
    }

    entry_ref fLeftDir, fRightDir;
    bool fShowHidden;
    BMessenger fMainWin;
    int32 fSyncMode;
    bool fRunning;
    BColumnListView* fList;
    BStringView* fStatus;
    BButton *fToggleBtn, *fSyncBtn;
    std::vector<SyncEntry> fEntries;
};
#endif
