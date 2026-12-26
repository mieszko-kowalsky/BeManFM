#ifndef DELETEPROGRESSWINDOW_H
#define DELETEPROGRESSWINDOW_H

#include <Window.h>
#include <Button.h>
#include <Directory.h>
#include <Entry.h>
#include <LayoutBuilder.h>
#include <Messenger.h>
#include <Path.h>
#include <StatusBar.h>
#include <String.h>
#include <StringView.h>
#include <dirent.h>
#include <sys/stat.h>
#include <vector>
#include "FileOps.h"
#include "Lang.h"

class DeleteProgressWindow : public BWindow {
public:
    DeleteProgressWindow(const std::vector<entry_ref>& refs, bool toTrash, BMessenger mainWin)
        : BWindow(BRect(240, 200, 660, 330),
                  toTrash ? TR("Przenoszenie do Kosza...") : TR("Usuwanie plików..."),
                  B_TITLED_WINDOW,
                  B_NOT_RESIZABLE | B_AUTO_UPDATE_SIZE_LIMITS),
          fRefs(refs), fToTrash(toTrash), fMainWin(mainWin), fCancel(0), fRemoved(0)
    {
        fBar = new BStatusBar("del_bar", TR("Postęp: "), "");
        fBar->SetMaxValue(100.0f);
        fCurrent = new BStringView("del_cur", TR("Usuwanie w toku..."));
        fCurrent->SetExplicitMinSize(BSize(380, B_SIZE_UNSET));
        BButton* cancelBtn = new BButton("del_cancel", TR("Anuluj"), new BMessage('cncl'));

        BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING)
            .SetInsets(B_USE_DEFAULT_SPACING)
            .Add(fBar)
            .Add(fCurrent)
            .AddGroup(B_HORIZONTAL)
                .AddGlue()
                .Add(cancelBtn)
            .End()
        .End();

        thread_id tid = spawn_thread(_Worker, "bemanfm_delete", B_LOW_PRIORITY, this);
        if (tid >= 0) resume_thread(tid);
        else PostMessage(B_QUIT_REQUESTED);
    }

    virtual bool QuitRequested()
    {
        atomic_set(&fCancel, 1);
        return true;
    }

    virtual void MessageReceived(BMessage* msg)
    {
        if (msg->what == 'cncl') {
            atomic_set(&fCancel, 1);
        } else if (msg->what == 'dprg') {
            const char* name = "";
            int32 done = 0;
            msg->FindString("name", &name);
            msg->FindInt32("done", &done);
            BString trail;
            trail.SetToFormat("%" B_PRId32, done);
            fBar->SetTrailingText(trail.String());
            fBar->SetTo((float)(done % 100));
            fCurrent->SetText(name);
        } else if (msg->what == 'ddon') {
            fMainWin.SendMessage('rfrp');
            Lock();
            Quit();
        } else {
            BWindow::MessageReceived(msg);
        }
    }

private:
    void _Report(const char* name)
    {
        fRemoved++;
        bigtime_t now = system_time();
        if (fRemoved == 1 || now - fLastUpdate > 50000) {
            fLastUpdate = now;
            BMessage m('dprg');
            m.AddString("name", name != nullptr ? name : "");
            m.AddInt32("done", fRemoved);
            BMessenger(this).SendMessage(&m);
        }
    }

    void _RemovePath(const char* path)
    {
        if (atomic_get(&fCancel)) return;
        struct stat st;
        if (lstat(path, &st) != 0) return;

        if (S_ISDIR(st.st_mode)) {
            DIR* d = opendir(path);
            if (d != nullptr) {
                std::vector<BString> children;
                struct dirent* dp;
                while ((dp = readdir(d)) != nullptr && !atomic_get(&fCancel)) {
                    if (dp->d_name[0] == '\0' || strcmp(dp->d_name, ".") == 0 || strcmp(dp->d_name, "..") == 0)
                        continue;
                    children.push_back(BString(BPath(path, dp->d_name).Path()));
                }
                closedir(d);
                for (const auto& ch : children) {
                    if (atomic_get(&fCancel)) return;
                    _RemovePath(ch.String());
                }
            }
            if (!atomic_get(&fCancel)) {
                BEntry(path, false).Remove();
                _Report(BPath(path).Leaf());
            }
        } else {
            BEntry(path, false).Remove();
            _Report(BPath(path).Leaf());
        }
    }

    static int32 _Worker(void* data)
    {
        DeleteProgressWindow* self = static_cast<DeleteProgressWindow*>(data);
        self->fLastUpdate = 0;
        for (const auto& r : self->fRefs) {
            if (atomic_get(&self->fCancel)) break;
            if (self->fToTrash) {
                self->_Report(r.name);
                if (FileOps::MoveToTrash(r) != B_OK && !atomic_get(&self->fCancel)) {
                    BPath p(&r);
                    if (p.InitCheck() == B_OK) self->_RemovePath(p.Path());
                }
            } else {
                BPath p(&r);
                if (p.InitCheck() == B_OK) self->_RemovePath(p.Path());
            }
        }
        BMessenger(self).SendMessage('ddon');
        return 0;
    }

    std::vector<entry_ref> fRefs;
    bool fToTrash;
    BMessenger fMainWin;
    int32 fCancel;
    int32 fRemoved;
    bigtime_t fLastUpdate;
    BStatusBar* fBar;
    BStringView* fCurrent;
};

#endif
