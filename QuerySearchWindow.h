#ifndef QUERYSEARCHWINDOW_H
#define QUERYSEARCHWINDOW_H

#include <Window.h>
#include <Bitmap.h>
#include <Button.h>
#include <ColumnListView.h>
#include <ColumnTypes.h>
#include <Entry.h>
#include <LayoutBuilder.h>
#include <Messenger.h>
#include <NodeInfo.h>
#include <Path.h>
#include <Query.h>
#include <Roster.h>
#include <String.h>
#include <StringView.h>
#include <TextControl.h>
#include <Volume.h>
#include <VolumeRoster.h>

class QueryResultRow : public BRow {
public:
    QueryResultRow(const entry_ref& ref, BBitmap* icon, const char* name, const char* folderPath, off_t size, bool isDir)
        : BRow(), fRef(ref), fIsDir(isDir)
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

private:
    entry_ref fRef;
    bool fIsDir;
};

class QuerySearchWindow : public BWindow {
public:
    QuerySearchWindow(BMessenger mainWin)
        : BWindow(BRect(150, 120, 820, 560), "Wyszukiwanie BFS (BQuery)", B_TITLED_WINDOW,
                  B_AUTO_UPDATE_SIZE_LIMITS | B_CLOSE_ON_ESCAPE),
          fMainWindow(mainWin)
    {
        fSearchInput = new BTextControl("q_input", "Szukaj nazwy:", "", new BMessage('find'));
        BButton* searchBtn = new BButton("q_btn", "Szukaj w BFS", new BMessage('find'));
        SetDefaultButton(searchBtn);

        fResultsList = new BColumnListView("q_results", 0, B_FANCY_BORDER, true);
        fResultsList->SetExplicitMinSize(BSize(620, 300));
        fResultsList->SetInvocationMessage(new BMessage('open'));
        fResultsList->AddColumn(new BBitmapColumn("Ikona", 24, 24, 24, B_ALIGN_CENTER), 0);
        fResultsList->AddColumn(new BStringColumn("Nazwa", 200, 80, 500, B_TRUNCATE_MIDDLE), 1);
        fResultsList->AddColumn(new BStringColumn("Lokalizacja", 290, 100, 700, B_TRUNCATE_MIDDLE), 2);
        fResultsList->AddColumn(new BStringColumn("Rozmiar", 85, 50, 180, B_ALIGN_RIGHT), 3);

        fStatus = new BStringView("q_status", "Wpisz fragment nazwy pliku (np. BeManFM lub *.png) i naciśnij Enter.");
        BButton* gotoBtn = new BButton("q_goto", "Pokaż w BeManFM", new BMessage('goto'));
        BButton* closeBtn = new BButton("q_close", "Zamknij", new BMessage(B_QUIT_REQUESTED));

        BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING)
            .SetInsets(B_USE_DEFAULT_SPACING)
            .AddGroup(B_HORIZONTAL, B_USE_SMALL_SPACING)
                .Add(fSearchInput, 1.0f)
                .Add(searchBtn, 0.0f)
            .End()
            .Add(fResultsList, 1.0f)
            .AddGroup(B_HORIZONTAL)
                .Add(fStatus)
                .AddGlue()
                .Add(gotoBtn)
                .Add(closeBtn)
            .End()
        .End();

        fSearchInput->MakeFocus(true);
    }

    virtual void MessageReceived(BMessage* msg)
    {
        switch (msg->what) {
            case 'find':
                _RunQuery();
                break;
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
                if (row != nullptr) {
                    _SendToMain(row->Ref());
                    PostMessage(B_QUIT_REQUESTED);
                }
                break;
            }
            default:
                BWindow::MessageReceived(msg);
                break;
        }
    }

private:
    void _SendToMain(const entry_ref& ref)
    {
        BMessage m('exto');
        m.AddRef("refs", &ref);
        fMainWindow.SendMessage(&m);
    }

    void _RunQuery()
    {
        BString term(fSearchInput->Text());
        if (term.Length() == 0) return;

        fResultsList->Clear();
        int32 found = 0;
        const int32 kMaxResults = 300;

        BVolumeRoster volRoster;
        BVolume vol;
        while (volRoster.GetNextVolume(&vol) == B_OK && found < kMaxResults) {
            if (!vol.IsPersistent() || !vol.KnowsQuery()) continue;

            BQuery query;
            query.SetVolume(&vol);
            query.PushAttr("name");
            query.PushString(term.String(), true);
            query.PushOp(B_CONTAINS);

            if (query.Fetch() == B_OK) {
                entry_ref ref;
                while (query.GetNextRef(&ref) == B_OK && found < kMaxResults) {
                    BPath p(&ref);
                    if (BString(p.Path()).FindFirst("/Trash/") >= 0) continue;

                    BPath parent;
                    p.GetParent(&parent);
                    BEntry e(&ref, true);
                    bool isDir = (e.InitCheck() == B_OK && e.IsDirectory());
                    off_t sz = 0;
                    if (!isDir) e.GetSize(&sz);

                    BBitmap* icon = new BBitmap(BRect(0, 0, 15, 15), B_RGBA32);
                    if (BNodeInfo::GetTrackerIcon(&ref, icon, B_MINI_ICON) != B_OK) {
                        delete icon;
                        icon = nullptr;
                    }
                    fResultsList->AddRow(new QueryResultRow(ref, icon, ref.name, parent.Path(), sz, isDir));
                    found++;
                }
            }
        }

        BString st;
        st.SetToFormat("Znaleziono: %d elementów%s", (int)found, found >= kMaxResults ? " (limit 300)" : "");
        fStatus->SetText(st.String());
    }

    BMessenger fMainWindow;
    BTextControl* fSearchInput;
    BColumnListView* fResultsList;
    BStringView* fStatus;
};
#endif
