#ifndef QUERYSEARCHWINDOW_H
#define QUERYSEARCHWINDOW_H

#include <Window.h>
#include "Lang.h"
#include <Bitmap.h>
#include <Button.h>
#include <CheckBox.h>
#include <ColumnListView.h>
#include <ColumnTypes.h>
#include <Entry.h>
#include <LayoutBuilder.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <Messenger.h>
#include <NodeInfo.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <Query.h>
#include <Roster.h>
#include <String.h>
#include <StringView.h>
#include <TextControl.h>
#include <Volume.h>
#include <VolumeRoster.h>
#include <dirent.h>
#include <fstream>
#include <string>
#include <sys/stat.h>

class QueryResultRow : public BRow {
public:
    QueryResultRow(const entry_ref& ref, BBitmap* icon, const char* name, const char* folderPath, off_t size, bool isDir, const char* snippet = "")
        : BRow(), fRef(ref), fIsDir(isDir), fSnippet(snippet)
    {
        SetField(new BBitmapField(icon), 0);
        SetField(new BStringField(name), 1);
        SetField(new BStringField(folderPath), 2);
        if (isDir) SetField(new BStringField("<Folder>"), 3);
        else {
            BString s;
            if (size < 1024) s.SetToFormat("%" B_PRIdOFF " B", size);
            else if (size < 1024 * 1024) s.SetToFormat("%.1f KB", size / 1024.0);
            else s.SetToFormat("%.1f MB", size / (1024.0 * 1024.0));
            SetField(new BStringField(s.String()), 3);
        }
    }

    entry_ref Ref() const { return fRef; }
    bool IsDir() const { return fIsDir; }
    BString Snippet() const { return fSnippet; }

private:
    entry_ref fRef;
    bool fIsDir;
    BString fSnippet;
};

class QuerySearchWindow : public BWindow {
public:
    QuerySearchWindow(BMessenger mainWin, const char* startFolder = "/boot/home")
        : BWindow(BRect(150, 120, 860, 600), TR("Wyszukiwanie plików i treści"), B_TITLED_WINDOW,
                  B_ASYNCHRONOUS_CONTROLS | B_CLOSE_ON_ESCAPE),
          fMainWindow(mainWin), fContentMode(false), fCancelFlag(0), fSearching(false)
    {
        fModeMenu = new BPopUpMenu(TR("Nazwa pliku (BFS)"));
        BMenuItem* mBfs = new BMenuItem(TR("Nazwa pliku (BFS)"), new BMessage('mdbf'));
        mBfs->SetMarked(true);
        BMenuItem* mCnt = new BMenuItem(TR("Tekst wewnątrz plików"), new BMessage('mdcn'));
        fModeMenu->AddItem(mBfs);
        fModeMenu->AddItem(mCnt);
        BMenuField* modeField = new BMenuField("q_mode", TR("Tryb:"), fModeMenu);
        modeField->SetExplicitMinSize(BSize(245, B_SIZE_UNSET));
        modeField->SetExplicitMaxSize(BSize(245, B_SIZE_UNSET));

        fSearchInput = new BTextControl("q_input", TR("Szukaj:"), "", nullptr);
        fDirCtrl = new BTextControl("q_dir", TR("W katalogu:"), startFolder, new BMessage('find'));
        fDirCtrl->SetEnabled(false);
        fCaseChk = new BCheckBox("q_case", TR("Uwzględniaj wielkość liter"), nullptr);
        fCaseChk->SetEnabled(false);

        fSearchBtn = new BButton("q_btn", TR("Szukaj"), new BMessage('find'));
        SetDefaultButton(fSearchBtn);

        fResultsList = new BColumnListView("q_results", 0, B_FANCY_BORDER, true);
        fResultsList->SetExplicitMinSize(BSize(660, 290));
        fResultsList->SetSelectionMessage(new BMessage('selr'));
        fResultsList->SetInvocationMessage(new BMessage('open'));
        fResultsList->AddColumn(new BBitmapColumn("Ikona", 24, 24, 24, B_ALIGN_CENTER), 0);
        fResultsList->AddColumn(new BStringColumn(TR("Nazwa"), 200, 80, 500, B_TRUNCATE_MIDDLE), 1);
        fResultsList->AddColumn(new BStringColumn(TR("Lokalizacja"), 310, 100, 700, B_TRUNCATE_MIDDLE), 2);
        fResultsList->AddColumn(new BStringColumn(TR("Rozmiar"), 85, 50, 180, B_ALIGN_RIGHT), 3);

        fMatchPreview = new BStringView("q_snip", TR("Dopasowana linia: —"));
        fMatchPreview->SetExplicitMinSize(BSize(100, B_SIZE_UNSET));
        fMatchPreview->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
        fStatus = new BStringView("q_status", TR("Wpisz fragment nazwy lub tekstu i naciśnij Enter."));
        BButton* gotoBtn = new BButton("q_goto", TR("Pokaż w BeManFM"), new BMessage('goto'));
        BButton* closeBtn = new BButton("q_close", TR("Zamknij"), new BMessage(B_QUIT_REQUESTED));

        BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING)
            .SetInsets(B_USE_DEFAULT_SPACING)
            .AddGroup(B_HORIZONTAL, B_USE_SMALL_SPACING)
                .Add(modeField, 0.0f)
                .Add(fSearchInput, 1.0f)
                .Add(fSearchBtn, 0.0f)
            .End()
            .AddGroup(B_HORIZONTAL, B_USE_SMALL_SPACING)
                .Add(fDirCtrl, 1.0f)
                .Add(fCaseChk, 0.0f)
            .End()
            .Add(fResultsList, 1.0f)
            .Add(fMatchPreview)
            .AddGroup(B_HORIZONTAL)
                .Add(fStatus)
                .AddGlue()
                .Add(gotoBtn)
                .Add(closeBtn)
            .End()
        .End();

        fSearchInput->MakeFocus(true);
    }

    virtual bool QuitRequested() { atomic_set(&fCancelFlag, 1); return true; }
    virtual void MessageReceived(BMessage* msg)
    {
        switch (msg->what) {
            case 'mdbf':
                fContentMode = false; fDirCtrl->SetEnabled(false); fCaseChk->SetEnabled(false);
                fMatchPreview->SetText(TR("Dopasowana linia: —")); break;
            case 'mdcn':
                fContentMode = true; fDirCtrl->SetEnabled(true); fCaseChk->SetEnabled(true);
                break;
            case 'selr': {
                QueryResultRow* row = dynamic_cast<QueryResultRow*>(fResultsList->CurrentSelection());
                if (row != nullptr && row->Snippet().Length() > 0) {
                    BString s("Dopasowana linia: "); s << row->Snippet();
                    fMatchPreview->SetText(s.String());
                } else fMatchPreview->SetText(TR("Dopasowana linia: —"));
                break;
            }
            case 'find':
                if (fSearching) { atomic_set(&fCancelFlag, 1); break; }
                if (!fContentMode) _RunQuery();
                else _RunContentSearch();
                break;
            case 'cntf': {
                int32 cnt = 0;
                if (msg->FindInt32("cnt", &cnt) == B_OK) {
                    BString st; st.SetToFormat("Przeszukiwanie... znaleziono: %d", (int)cnt);
                    fStatus->SetText(st.String());
                }
                break;
            }
            case 'cntd': {
                fSearching = false; fSearchBtn->SetLabel(TR("Szukaj"));
                int32 cnt = 0; msg->FindInt32("cnt", &cnt);
                DisableUpdates();
                entry_ref ref;
                for (int32 i = 0; msg->FindRef("refs", i, &ref) == B_OK; i++) {
                    const char *dir = "", *snip = ""; int64 sz = 0;
                    msg->FindString("dir", i, &dir);
                    msg->FindInt64("sz", i, &sz);
                    msg->FindString("snip", i, &snip);
                    BBitmap* icon = new BBitmap(BRect(0, 0, 15, 15), B_RGBA32);
                    if (BNodeInfo::GetTrackerIcon(&ref, icon, B_MINI_ICON) != B_OK) { delete icon; icon = nullptr; }
                    fResultsList->AddRow(new QueryResultRow(ref, icon, ref.name, dir, (off_t)sz, false, snip));
                }
                EnableUpdates();
                fResultsList->Invalidate();
                BString st; st.SetToFormat(TR("Znaleziono w treści: %d plików%s"), (int)cnt, cnt >= 250 ? " (limit 250)" : "");
                fStatus->SetText(st.String());
                break;
            }
            case 'open': {
                QueryResultRow* row = dynamic_cast<QueryResultRow*>(fResultsList->CurrentSelection());
                if (row != nullptr) {
                    if (row->IsDir()) _SendToMain(row->Ref());
                    else { entry_ref r = row->Ref(); be_roster->Launch(&r); }
                }
                break;
            }
            case 'goto': {
                QueryResultRow* row = dynamic_cast<QueryResultRow*>(fResultsList->CurrentSelection());
                if (row != nullptr) { _SendToMain(row->Ref()); PostMessage(B_QUIT_REQUESTED); }
                break;
            }
            default: BWindow::MessageReceived(msg); break;
        }
    }

private:
    void _SendToMain(const entry_ref& ref) { BMessage m('exto'); m.AddRef("refs", &ref); fMainWindow.SendMessage(&m); }

    void _RunQuery()
    {
        BString term(fSearchInput->Text());
        if (term.Length() == 0) return;
        fResultsList->Clear(); fMatchPreview->SetText(TR("Dopasowana linia: —"));
        int32 found = 0; const int32 kMaxResults = 300;
        BVolumeRoster volRoster; BVolume vol;
        while (volRoster.GetNextVolume(&vol) == B_OK && found < kMaxResults) {
            if (!vol.IsPersistent() || !vol.KnowsQuery()) continue;
            BQuery query; query.SetVolume(&vol); query.PushAttr("name");
            query.PushString(term.String(), true); query.PushOp(B_CONTAINS);
            if (query.Fetch() == B_OK) {
                entry_ref ref;
                while (query.GetNextRef(&ref) == B_OK && found < kMaxResults) {
                    BPath p(&ref); if (BString(p.Path()).FindFirst("/Trash/") >= 0) continue;
                    BPath parent; p.GetParent(&parent);
                    BEntry e(&ref, true); bool isDir = (e.InitCheck() == B_OK && e.IsDirectory());
                    off_t sz = 0; if (!isDir) e.GetSize(&sz);
                    BBitmap* icon = new BBitmap(BRect(0, 0, 15, 15), B_RGBA32);
                    if (BNodeInfo::GetTrackerIcon(&ref, icon, B_MINI_ICON) != B_OK) { delete icon; icon = nullptr; }
                    fResultsList->AddRow(new QueryResultRow(ref, icon, ref.name, parent.Path(), sz, isDir));
                    found++;
                }
            }
        }
        BString st; st.SetToFormat(TR("Znaleziono: %d elementów%s"), (int)found, found >= kMaxResults ? " (limit 300)" : "");
        fStatus->SetText(st.String());
    }

    static void _ScanDirRecursive(const BString& dir, const BString& term, bool caseSens,
                                  int32& found, int32* cancelPtr, BMessenger win, BMessage& batchMsg)
    {
        if (atomic_get(cancelPtr) || found >= 250) return;
        DIR* d = opendir(dir.String());
        if (d == nullptr) return;
        struct dirent* dp;
        while ((dp = readdir(d)) != nullptr && !atomic_get(cancelPtr) && found < 250) {
            if (dp->d_name[0] == '\0' || strcmp(dp->d_name, ".") == 0 || strcmp(dp->d_name, "..") == 0) continue;
            if (strcmp(dp->d_name, ".git") == 0) continue;
            BPath full(dir.String(), dp->d_name);
            struct stat st;
            if (lstat(full.Path(), &st) != 0) continue;
            if (S_ISDIR(st.st_mode)) {
                _ScanDirRecursive(BString(full.Path()), term, caseSens, found, cancelPtr, win, batchMsg);
            } else if (S_ISREG(st.st_mode) && st.st_size > 0 && st.st_size <= 4 * 1024 * 1024) {
                std::ifstream f(full.Path(), std::ios::binary);
                if (!f.is_open()) continue;
                std::string line; int lineNo = 0;
                while (std::getline(f, line) && lineNo < 20000) {
                    lineNo++;
                    if (line.find('\0') != std::string::npos) break;
                    BString bl(line.c_str());
                    int32 pos = caseSens ? bl.FindFirst(term) : bl.IFindFirst(term);
                    if (pos >= 0) {
                        entry_ref ref;
                        if (get_ref_for_path(full.Path(), &ref) == B_OK) {
                            bl.Trim();
                            if (bl.Length() > 85) { bl.Truncate(85); bl << "..."; }
                            BString snip; snip.SetToFormat("[linia %d] %s", lineNo, bl.String());
                            batchMsg.AddRef("refs", &ref);
                            batchMsg.AddString("dir", dir.String());
                            batchMsg.AddInt64("sz", st.st_size);
                            batchMsg.AddString("snip", snip.String());
                            found++;
                            if (found % 10 == 0) {
                                BMessage prog('cntf'); prog.AddInt32("cnt", found);
                                win.SendMessage(&prog);
                            }
                        }
                        break;
                    }
                }
            }
        }
        closedir(d);
    }

    void _RunContentSearch()
    {
        BString term(fSearchInput->Text()), root(fDirCtrl->Text());
        if (term.Length() == 0 || root.Length() == 0) return;
        fResultsList->Clear(); fMatchPreview->SetText(TR("Dopasowana linia: —"));
        atomic_set(&fCancelFlag, 0); fSearching = true; fSearchBtn->SetLabel("Stop");
        fStatus->SetText(TR("Przeszukiwanie zawartości plików..."));
        struct Job { BMessenger win; BString root, term; bool caseSens; int32* cancelPtr; };
        Job* j = new Job{ BMessenger(this), root, term, (fCaseChk->Value() == 1), &fCancelFlag };
        thread_id tid = spawn_thread([](void* d) -> int32 {
            Job* job = (Job*)d; int32 found = 0;
            BMessage dn('cntd');
            _ScanDirRecursive(job->root, job->term, job->caseSens, found, job->cancelPtr, job->win, dn);
            dn.AddInt32("cnt", found); job->win.SendMessage(&dn);
            delete job; return 0;
        }, "bemanfm_grep", B_LOW_PRIORITY, j);
        if (tid >= 0) resume_thread(tid); else { delete j; fSearching = false; fSearchBtn->SetLabel(TR("Szukaj")); }
    }

    BMessenger fMainWindow;
    bool fContentMode; int32 fCancelFlag; bool fSearching;
    BPopUpMenu* fModeMenu; BTextControl *fSearchInput, *fDirCtrl;
    BCheckBox* fCaseChk; BButton* fSearchBtn;
    BColumnListView* fResultsList; BStringView *fMatchPreview, *fStatus;
};
#endif
