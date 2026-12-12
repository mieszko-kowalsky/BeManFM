#ifndef CREATEARCHIVEWINDOW_H
#define CREATEARCHIVEWINDOW_H

#include <Window.h>
#include "Lang.h"
#include <Button.h>
#include <CheckBox.h>
#include <LayoutBuilder.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <Messenger.h>
#include <PopUpMenu.h>
#include <String.h>
#include <StringView.h>
#include <TextControl.h>
#include "ArchiveHelper.h"
#include <vector>

class CreateArchiveWindow : public BWindow {
public:
    CreateArchiveWindow(const std::vector<entry_ref>& refs, const entry_ref& destDir, BMessenger mainWin)
        : BWindow(BRect(200, 160, 620, 390), TR("Utwórz archiwum"), B_TITLED_WINDOW,
                  B_NOT_RESIZABLE | B_AUTO_UPDATE_SIZE_LIMITS | B_CLOSE_ON_ESCAPE),
          fRefs(refs), fDestDir(destDir), fMainWin(mainWin), fSelectedFmt(0), fLevel(1)
    {
        fFormats = ArchiveHelper::AvailableFormats();
        fBaseName = ArchiveHelper::SuggestBaseName(fRefs, fDestDir);

        BString initName(fBaseName);
        if (!fFormats.empty()) initName << fFormats[0].ext;

        fNameControl = new BTextControl("arch_name", "Nazwa archiwum:", initName.String(), nullptr);
        fNameControl->SetExplicitMinSize(BSize(340, B_SIZE_UNSET));

        BPopUpMenu* fmtMenu = new BPopUpMenu("fmt_menu");
        for (size_t i = 0; i < fFormats.size(); i++) {
            BMessage* m = new BMessage('fmtc');
            m->AddInt32("idx", (int32)i);
            BMenuItem* item = new BMenuItem(fFormats[i].label.String(), m);
            if (i == 0) item->SetMarked(true);
            fmtMenu->AddItem(item);
        }
        fFmtField = new BMenuField("fmt_field", "Format:", fmtMenu);

        BPopUpMenu* lvlMenu = new BPopUpMenu("lvl_menu");
        lvlMenu->AddItem(new BMenuItem("Bez kompresji (tylko spakuj)", new BMessage('lvl0')));
        BMenuItem* normItem = new BMenuItem("Normalna", new BMessage('lvl1'));
        normItem->SetMarked(true);
        lvlMenu->AddItem(normItem);
        lvlMenu->AddItem(new BMenuItem("Maksymalna", new BMessage('lvl2')));
        fLvlField = new BMenuField("lvl_field", "Kompresja:", lvlMenu);

        fUsePassword = new BCheckBox("use_pw", TR("Zabezpiecz hasłem"), new BMessage('pwcb'));
        fPasswordControl = new BTextControl("pw_input", TR("Hasło:"), "", nullptr);
        fPasswordControl->TextView()->HideTyping(true);
        fPasswordControl->SetEnabled(false);

        BString infoStr;
        infoStr.SetToFormat(TR("Wybrano elementów: %zu"), fRefs.size());

        BButton* cancelBtn = new BButton("cancel", TR("Anuluj"), new BMessage(B_QUIT_REQUESTED));
        BButton* createBtn = new BButton("create", TR("Utwórz archiwum"), new BMessage('mkac'));
        SetDefaultButton(createBtn);

        BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING)
            .SetInsets(B_USE_DEFAULT_SPACING)
            .Add(fNameControl)
            .AddGroup(B_HORIZONTAL, B_USE_DEFAULT_SPACING).Add(fFmtField).Add(fLvlField).End()
            .AddGroup(B_HORIZONTAL, B_USE_DEFAULT_SPACING).Add(fUsePassword).Add(fPasswordControl, 1.0f).End()
            .AddGroup(B_HORIZONTAL).Add(new BStringView("cnt", infoStr.String())).AddGlue().Add(cancelBtn).Add(createBtn).End()
        .End();

        _UpdatePasswordUI();
        fNameControl->MakeFocus(true);
    }

    virtual void MessageReceived(BMessage* msg)
    {
        switch (msg->what) {
            case 'fmtc': {
                int32 idx = 0;
                if (msg->FindInt32("idx", &idx) == B_OK && idx >= 0 && idx < (int32)fFormats.size()) {
                    BString cur(fNameControl->Text());
                    if (fSelectedFmt >= 0 && fSelectedFmt < (int32)fFormats.size()) {
                        const BString& oldExt = fFormats[fSelectedFmt].ext;
                        if (cur.EndsWith(oldExt)) cur.Truncate(cur.Length() - oldExt.Length());
                    }
                    fSelectedFmt = idx;
                    cur << fFormats[fSelectedFmt].ext;
                    fNameControl->SetText(cur.String());
                    _UpdatePasswordUI();
                }
                break;
            }
            case 'lvl0': fLevel = 0; break;
            case 'lvl1': fLevel = 1; break;
            case 'lvl2': fLevel = 2; break;
            case 'pwcb':
                fPasswordControl->SetEnabled(fUsePassword->Value() == 1);
                if (fUsePassword->Value() == 1) fPasswordControl->MakeFocus(true);
                break;
            case 'mkac': {
                if (fFormats.empty()) break;
                BString finalName(fNameControl->Text());
                if (finalName.Length() == 0) finalName = fBaseName;
                const auto& fmt = fFormats[fSelectedFmt];
                if (!finalName.EndsWith(fmt.ext)) finalName << fmt.ext;

                BMessage runMsg('arcg');
                runMsg.AddString("name", finalName.String());
                runMsg.AddString("fmt", fmt.id.String());
                runMsg.AddInt32("level", fLevel);
                if (fmt.supportsPassword && fUsePassword->Value() == 1)
                    runMsg.AddString("pass", fPasswordControl->Text());
                runMsg.AddRef("dest", &fDestDir);
                for (const auto& r : fRefs) runMsg.AddRef("refs", &r);

                fMainWin.SendMessage(&runMsg);
                PostMessage(B_QUIT_REQUESTED);
                break;
            }
            default: BWindow::MessageReceived(msg); break;
        }
    }

private:
    void _UpdatePasswordUI()
    {
        bool canPw = (!fFormats.empty() && fFormats[fSelectedFmt].supportsPassword);
        fUsePassword->SetEnabled(canPw);
        if (!canPw) { fUsePassword->SetValue(0); fPasswordControl->SetEnabled(false); }
        else { fPasswordControl->SetEnabled(fUsePassword->Value() == 1); }
    }

    std::vector<entry_ref> fRefs;
    entry_ref fDestDir;
    BMessenger fMainWin;
    std::vector<ArchiveFormat> fFormats;
    BString fBaseName;
    int32 fSelectedFmt;
    int32 fLevel;
    BTextControl* fNameControl;
    BMenuField* fFmtField;
    BMenuField* fLvlField;
    BCheckBox* fUsePassword;
    BTextControl* fPasswordControl;
};
#endif
