#include "App.h"
#include <Entry.h>
#include <Path.h>
#include <AboutWindow.h>
#include "Lang.h"

App::App()
    : BApplication("application/x-vnd.BeManFM"),
      fMainWindow(nullptr),
      fOpenedExternal(false)
{
    fMainWindow = new MainWindow();
}

void App::AboutRequested()
{
    BAboutWindow* about = new BAboutWindow("BeManFM", "application/x-vnd.BeManFM");
    about->SetVersion("1.3.4");
    about->AddDescription(TR("Natywny, lekki menedżer plików dla systemu Haiku (inspirowany PCManFM), oferujący tryb dwupanelowy (F3), karty, drzewo katalogów, szybkie filtrowanie oraz pełną obsługę typów MIME i atrybutów BFS."));
    about->AddCopyright(2026, "Mieszko Kowalsky <mieszko.kowalsky@gmail.com>");
    const char* extra[] = {
        TR("Skróty klawiszowe:"),
        TR("  F3 — Tryb dwupanelowy   |   F5 / F6 — Kopiuj / Przenieś między panelami"),
        TR("  Ctrl+T / Ctrl+W — Nowa / Zamknij kartę   |   Ctrl+F — Filtruj pliki"),
        TR("  Alt+I — Właściwości pliku i powiązania MIME   |   Delete — Usuń"),
        nullptr
    };
    about->AddExtraInfo(extra[0]);
    for (int i = 1; extra[i] != nullptr; i++)
        about->AddExtraInfo(extra[i]);
    about->Show();
}

void App::ReadyToRun()
{
    if (fMainWindow != nullptr)
        fMainWindow->Show();
}

void App::RefsReceived(BMessage* message)
{
    if (fMainWindow == nullptr) return;
    if (fMainWindow->Lock()) {
        entry_ref ref;
        for (int32 i = 0; message->FindRef("refs", i, &ref) == B_OK; i++) {
            bool useNewTab = fOpenedExternal || (i > 0);
            fMainWindow->OpenExternalRef(ref, useNewTab);
            fOpenedExternal = true;
        }
        fMainWindow->Unlock();
    }
}

void App::ArgvReceived(int32 argc, char** argv)
{
    if (fMainWindow == nullptr || argc <= 1) return;
    BMessage refsMsg(B_REFS_RECEIVED);
    BPath cwd;
    const char* cwdStr = nullptr;
    if (CurrentMessage() != nullptr && CurrentMessage()->FindString("cwd", &cwdStr) == B_OK)
        cwd.SetTo(cwdStr);

    int32 added = 0;
    for (int32 i = 1; i < argc; i++) {
        BPath path;
        if (argv[i][0] == '/')
            path.SetTo(argv[i]);
        else if (cwd.InitCheck() == B_OK)
            path.SetTo(cwd.Path(), argv[i]);
        else
            path.SetTo(argv[i]);

        entry_ref ref;
        if (get_ref_for_path(path.Path(), &ref) == B_OK) {
            refsMsg.AddRef("refs", &ref);
            added++;
        }
    }
    if (added > 0)
        RefsReceived(&refsMsg);
}

void App::MessageReceived(BMessage* message)
{
    if (message->what == 'rfrp' && fMainWindow != nullptr)
        fMainWindow->PostMessage(message);
    else
        BApplication::MessageReceived(message);
}
