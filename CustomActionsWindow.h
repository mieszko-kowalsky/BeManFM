#ifndef CUSTOMACTIONSWINDOW_H
#define CUSTOMACTIONSWINDOW_H

#include <Window.h>
#include "Lang.h"
#include <Button.h>
#include <CheckBox.h>
#include <LayoutBuilder.h>
#include <ListView.h>
#include <ScrollView.h>
#include <StringView.h>
#include <TextControl.h>
#include "CustomActions.h"

class CustomActionsWindow : public BWindow {
public:
    CustomActionsWindow()
        : BWindow(BRect(160, 120, 740, 500), TR("Własne akcje użytkownika"), B_TITLED_WINDOW,
                  B_AUTO_UPDATE_SIZE_LIMITS | B_CLOSE_ON_ESCAPE),
          fCurrentIdx(-1)
    {
        fActions = CustomActions::Load();

        fListView = new BListView("act_list");
        fListView->SetSelectionMessage(new BMessage('slac'));
        BScrollView* listScroll = new BScrollView("act_scroll", fListView, 0, false, true);
        listScroll->SetExplicitMinSize(BSize(170, 200));

        BButton* addBtn = new BButton("add", "Dodaj", new BMessage('adac'));
        fDelBtn = new BButton("del", TR("Usuń"), new BMessage('dlac'));
        fDelBtn->SetEnabled(false);

        fNameCtrl = new BTextControl("aname", "Nazwa w menu:", "", new BMessage('edac'));
        fCmdCtrl = new BTextControl("acmd", "Polecenie:", "", new BMessage('edac'));
        fPatCtrl = new BTextControl("apat", "Wzorzec (np. * lub *.png;*.jpg):", "*", new BMessage('edac'));
        fFilesChk = new BCheckBox("aff", TR("Dla plików"), new BMessage('edac'));
        fDirsChk = new BCheckBox("afd", TR("Dla folderów"), new BMessage('edac'));

        BButton* cancelBtn = new BButton("cancel", TR("Anuluj"), new BMessage(B_QUIT_REQUESTED));
        BButton* saveBtn = new BButton("save", "Zapisz i zamknij", new BMessage('svac'));
        SetDefaultButton(saveBtn);

        BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING)
            .SetInsets(B_USE_DEFAULT_SPACING)
            .AddGroup(B_HORIZONTAL, B_USE_DEFAULT_SPACING)
                .AddGroup(B_VERTICAL, B_USE_SMALL_SPACING)
                    .Add(listScroll, 1.0f)
                    .AddGroup(B_HORIZONTAL, B_USE_SMALL_SPACING)
                        .Add(addBtn)
                        .Add(fDelBtn)
                    .End()
                .End()
                .AddGroup(B_VERTICAL, B_USE_SMALL_SPACING)
                    .Add(fNameCtrl)
                    .Add(fCmdCtrl)
                    .Add(fPatCtrl)
                    .AddGroup(B_HORIZONTAL, B_USE_DEFAULT_SPACING)
                        .Add(fFilesChk)
                        .Add(fDirsChk)
                        .AddGlue()
                    .End()
                    .Add(new BStringView("", "Znaczniki: %f (plik), %F (zaznaczone), %n (nazwa), %d (katalog)"))
                    .AddGlue()
                .End()
            .End()
            .AddGroup(B_HORIZONTAL)
                .AddGlue()
                .Add(cancelBtn)
                .Add(saveBtn)
            .End()
        .End();

        _RebuildList();
        _SetEditorEnabled(false);
        if (!fActions.empty()) fListView->Select(0);
    }

    virtual void MessageReceived(BMessage* msg)
    {
        switch (msg->what) {
            case 'slac': {
                _CommitCurrent();
                int32 idx = fListView->CurrentSelection();
                fCurrentIdx = idx;
                if (idx >= 0 && idx < (int32)fActions.size()) {
                    _SetEditorEnabled(true);
                    fNameCtrl->SetText(fActions[idx].name.String());
                    fCmdCtrl->SetText(fActions[idx].command.String());
                    fPatCtrl->SetText(fActions[idx].pattern.String());
                    fFilesChk->SetValue(fActions[idx].forFiles ? 1 : 0);
                    fDirsChk->SetValue(fActions[idx].forDirs ? 1 : 0);
                } else {
                    _SetEditorEnabled(false);
                }
                break;
            }
            case 'edac':
                _CommitCurrent();
                break;
            case 'adac': {
                _CommitCurrent();
                fActions.push_back({ "Nowa akcja", "Terminal -w %d", "*", true, true });
                _RebuildList();
                fListView->Select((int32)fActions.size() - 1);
                fNameCtrl->MakeFocus(true);
                break;
            }
            case 'dlac': {
                int32 idx = fListView->CurrentSelection();
                if (idx >= 0 && idx < (int32)fActions.size()) {
                    fActions.erase(fActions.begin() + idx);
                    fCurrentIdx = -1;
                    _RebuildList();
                    if (!fActions.empty()) fListView->Select(idx > 0 ? idx - 1 : 0);
                    else _SetEditorEnabled(false);
                }
                break;
            }
            case 'svac':
                _CommitCurrent();
                CustomActions::Save(fActions);
                PostMessage(B_QUIT_REQUESTED);
                break;
            default:
                BWindow::MessageReceived(msg);
                break;
        }
    }

private:
    void _SetEditorEnabled(bool en)
    {
        fDelBtn->SetEnabled(en);
        fNameCtrl->SetEnabled(en);
        fCmdCtrl->SetEnabled(en);
        fPatCtrl->SetEnabled(en);
        fFilesChk->SetEnabled(en);
        fDirsChk->SetEnabled(en);
    }

    void _CommitCurrent()
    {
        if (fCurrentIdx < 0 || fCurrentIdx >= (int32)fActions.size()) return;
        CustomAction& a = fActions[fCurrentIdx];
        a.name = fNameCtrl->Text();
        a.command = fCmdCtrl->Text();
        a.pattern = fPatCtrl->Text();
        a.forFiles = (fFilesChk->Value() == 1);
        a.forDirs = (fDirsChk->Value() == 1);
        BStringItem* it = dynamic_cast<BStringItem*>(fListView->ItemAt(fCurrentIdx));
        if (it != nullptr) {
            it->SetText(a.name.Length() > 0 ? a.name.String() : "(bez nazwy)");
            fListView->InvalidateItem(fCurrentIdx);
        }
    }

    void _RebuildList()
    {
        while (fListView->CountItems() > 0)
            delete fListView->RemoveItem((int32)0);
        for (const auto& a : fActions)
            fListView->AddItem(new BStringItem(a.name.Length() > 0 ? a.name.String() : "(bez nazwy)"));
    }

    std::vector<CustomAction> fActions;
    int32 fCurrentIdx;
    BListView* fListView;
    BButton* fDelBtn;
    BTextControl *fNameCtrl, *fCmdCtrl, *fPatCtrl;
    BCheckBox *fFilesChk, *fDirsChk;
};
#endif
