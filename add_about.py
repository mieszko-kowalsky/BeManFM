# 1. App.h i App.cpp - obsługa natywnego BAboutWindow (B_ABOUT_REQUESTED)
with open("App.h", "r", encoding="utf-8") as f:
    ah = f.read()

ah = ah.replace("virtual void    ReadyToRun();",
                "virtual void    ReadyToRun();\n    virtual void    AboutRequested();")
with open("App.h", "w", encoding="utf-8") as f:
    f.write(ah)

with open("App.cpp", "r", encoding="utf-8") as f:
    acpp = f.read()

acpp = acpp.replace('#include <Path.h>', '#include <Path.h>\n#include <AboutWindow.h>')

about_impl = """void App::AboutRequested()
{
    BAboutWindow* about = new BAboutWindow("BeManFM", "application/x-vnd.BeManFM");
    about->AddDescription("Natywny, lekki menedżer plików dla systemu Haiku (inspirowany PCManFM), "
        "oferujący tryb dwupanelowy (F3), karty, drzewo katalogów, szybkie filtrowanie "
        "oraz pełną obsługę typów MIME i atrybutów BFS.");
    about->AddCopyright(2026, "BeManFM Project");
    const char* extra[] = {
        "Skróty klawiszowe:",
        "  F3 — Tryb dwupanelowy   |   F5 / F6 — Kopiuj / Przenieś między panelami",
        "  Ctrl+T / Ctrl+W — Nowa / Zamknij kartę   |   Ctrl+F — Filtruj pliki",
        "  Alt+I — Właściwości pliku i powiązania MIME   |   Delete — Usuń",
        nullptr
    };
    about->AddExtraInfo(extra[0]);
    for (int i = 1; extra[i] != nullptr; i++)
        about->AddExtraInfo(extra[i]);
    about->Show();
}

void App::ReadyToRun()"""

assert "void App::ReadyToRun()" in acpp
acpp = acpp.replace("void App::ReadyToRun()", about_impl)
with open("App.cpp", "w", encoding="utf-8") as f:
    f.write(acpp)

# 2. MainWindow.cpp - dodanie menu "Pomoc -> O programie BeManFM..." z ikoną aplikacji
with open("MainWindow.cpp", "r", encoding="utf-8") as f:
    wcpp = f.read()

old_view_end = """    viewMenu->AddItem(fHiddenMenuItem);
    fMenuBar->AddItem(viewMenu);"""

new_help_menu = """    viewMenu->AddItem(fHiddenMenuItem);
    fMenuBar->AddItem(viewMenu);

    BMenu* helpMenu = new BMenu("Pomoc");
    helpMenu->AddItem(new IconMenuItem("O programie BeManFM...", new BMessage(B_ABOUT_REQUESTED),
        SystemIcons::LoadFromApp("application/x-vnd.BeManFM", 16)));
    helpMenu->SetTargetForItems(be_app);
    fMenuBar->AddItem(helpMenu);"""

assert old_view_end in wcpp
wcpp = wcpp.replace(old_view_end, new_help_menu)

with open("MainWindow.cpp", "w", encoding="utf-8") as f:
    f.write(wcpp)

print("Menu 'Pomoc -> O programie BeManFM...' oraz BAboutWindow dodane! Kompiluję...")
