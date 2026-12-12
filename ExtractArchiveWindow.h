#ifndef EXTRACTARCHIVEWINDOW_H
#define EXTRACTARCHIVEWINDOW_H

#include <Window.h>
#include "Lang.h"
#include <Button.h>
#include <CheckBox.h>
#include <FilePanel.h>
#include <LayoutBuilder.h>
#include <Messenger.h>
#include <Path.h>
#include <String.h>
#include <StringView.h>
#include <TextControl.h>
#include "ArchiveHelper.h"

class ExtractArchiveWindow : public BWindow {
public:
    ExtractArchiveWindow(const entry_ref& archRef, const entry_ref& currentDir, BMessenger mainWin)
        : BWindow(BRect(200, 160, 650, 390), "Rozpakuj archiwum", B_TITLED_WINDOW,
                  B_NOT_RESIZABLE | B_AUTO_UPDATE_SIZE_LIMITS | B_CLOSE_ON_ESCAPE),
          fArchRef(archRef), fMainWin(mainWin), fFolderPanel(nullptr)
    {
        fEncrypted = ArchiveHelper::IsArchiveEncrypted(fArchRef);
        BPath curPath(&currentDir);

        BString titleStr;
        titleStr.SetToFormat("Archiwum: %s", fArchRef.name);

        fDestControl = new BTextControl("dest_dir", "Rozpakuj do:", curPath.Path(), nullptr);
        fDestControl->SetExplicitMinSize(BSize(300, B_SIZE_UNSET));
        BButton* browseBtn = new BButton("browse", TR("Przeglądaj..."), new BMessage('brws'));

        fSubfolderCheck = new BCheckBox("subfld", TR("Utwórz podkatalog o nazwie archiwum"), nullptr);
        fSubfolderCheck->SetValue(1);

        BString pwNoteStr = fEncrypted
            ? TR("To archiwum jest zaszyfrowane — wpisz hasło:")
            : TR("Hasło (opcjonalnie, jeśli archiwum jest zaszyfrowane):");
        BStringView* pwNote = new BStringView("pw_note", pwNoteStr.String());
        if (fEncrypted)
            pwNote->SetHighColor(200, 50, 40);

        fPasswordControl = new BTextControl("pw_extr", TR("Hasło:"), "", nullptr);
        fPasswordControl->TextView()->HideTyping(true);

        BButton* cancelBtn = new BButton("cancel", TR("Anuluj"), new BMessage(B_QUIT_REQUESTED));
        BButton* extractBtn = new BButton("extract", "Rozpakuj", new BMessage('doex'));
        SetDefaultButton(extractBtn);

        BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING)
            .SetInsets(B_USE_DEFAULT_SPACING)
            .Add(new BStringView("arch_lbl", titleStr.String()))
            .AddGroup(B_HORIZONTAL, B_USE_SMALL_SPACING)
                .Add(fDestControl, 1.0f)
                .Add(browseBtn, 0.0f)
            .End()
            .Add(fSubfolderCheck)
            .Add(pwNote)
            .Add(fPasswordControl)
            .AddGroup(B_HORIZONTAL)
                .AddGlue()
                .Add(cancelBtn)
                .Add(extractBtn)
            .End()
        .End();

        if (fEncrypted) fPasswordControl->MakeFocus(true);
        else fDestControl->MakeFocus(true);
    }

    virtual ~ExtractArchiveWindow() { delete fFolderPanel; }

    virtual void MessageReceived(BMessage* msg)
    {
        switch (msg->what) {
            case 'brws': {
                if (fFolderPanel == nullptr) {
                    fFolderPanel = new BFilePanel(B_OPEN_PANEL, new BMessenger(this), nullptr,
                        B_DIRECTORY_NODE, false, new BMessage('flds'));
                }
                fFolderPanel->Show();
                break;
            }
            case 'flds': {
                entry_ref dirRef;
                if (msg->FindRef("refs", &dirRef) == B_OK) {
                    BPath p(&dirRef);
                    if (p.InitCheck() == B_OK) fDestControl->SetText(p.Path());
                }
                break;
            }
            case 'doex': {
                BMessage runMsg('xarc');
                runMsg.AddRef("refs", &fArchRef);
                runMsg.AddString("dest", fDestControl->Text());
                runMsg.AddBool("sub", fSubfolderCheck->Value() == 1);
                runMsg.AddString("pass", fPasswordControl->Text());
                fMainWin.SendMessage(&runMsg);
                PostMessage(B_QUIT_REQUESTED);
                break;
            }
            default: BWindow::MessageReceived(msg); break;
        }
    }

private:
    entry_ref fArchRef;
    BMessenger fMainWin;
    bool fEncrypted;
    BFilePanel* fFolderPanel;
    BTextControl* fDestControl;
    BCheckBox* fSubfolderCheck;
    BTextControl* fPasswordControl;
};
#endif
