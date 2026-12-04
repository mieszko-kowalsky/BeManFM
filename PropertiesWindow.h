#include <AppFileInfo.h>
#ifndef PROPERTIESWINDOW_H
#define PROPERTIESWINDOW_H

#include <Window.h>
#include <Bitmap.h>
#include <Button.h>
#include <CheckBox.h>
#include <Directory.h>
#include <Entry.h>
#include <File.h>
#include <FilePanel.h>
#include <LayoutBuilder.h>
#include <MenuField.h>
#include <MimeType.h>
#include <Node.h>
#include <NodeInfo.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <Roster.h>
#include <String.h>
#include <StringView.h>
#include <TextControl.h>
#include <View.h>
#include "IconMenuItem.h"
#include "MimeHelper.h"
#include <sys/stat.h>
#include <time.h>

class BigIconView : public BView {
public:
    BigIconView(BBitmap* icon)
        : BView("big_icon", B_WILL_DRAW), fIcon(icon)
    {
        SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
        SetExplicitMinSize(BSize(52, 52));
        SetExplicitMaxSize(BSize(52, 52));
    }
    virtual ~BigIconView() { delete fIcon; }
    virtual void Draw(BRect)
    {
        if (fIcon != nullptr) {
            SetDrawingMode(B_OP_ALPHA);
            SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
            DrawBitmap(fIcon, BPoint(2, 2));
            SetDrawingMode(B_OP_COPY);
        }
    }
private:
    BBitmap* fIcon;
};

class PropertiesWindow : public BWindow {
public:
    PropertiesWindow(const entry_ref& ref)
        : BWindow(BRect(200, 150, 650, 560), "Właściwości", B_TITLED_WINDOW,
                  B_NOT_RESIZABLE | B_AUTO_UPDATE_SIZE_LIMITS | B_CLOSE_ON_ESCAPE),
          fRef(ref), fAppPanel(nullptr)
    {
        BEntry entry(&fRef);
        BPath path(&fRef);
        BPath parentPath;
        path.GetParent(&parentPath);

        BBitmap* icon = new BBitmap(BRect(0, 0, 47, 47), B_RGBA32);
        if (BNodeInfo::GetTrackerIcon(&fRef, icon, (icon_size)48) != B_OK) {
            delete icon;
            icon = nullptr;
        }

        fNameControl = new BTextControl("name", "Nazwa:", fRef.name, nullptr);

        BString sizeStr;
        if (entry.IsDirectory()) {
            BDirectory dir(&entry);
            sizeStr.SetToFormat("Folder (%d elementów)", dir.CountEntries());
        } else {
            off_t sz = 0;
            entry.GetSize(&sz);
            if (sz < 1024) sizeStr.SetToFormat("%" B_PRIdOFF " B", sz);
            else if (sz < 1024 * 1024) sizeStr.SetToFormat("%.2f KB (%" B_PRIdOFF " B)", sz / 1024.0, sz);
            else sizeStr.SetToFormat("%.2f MB (%" B_PRIdOFF " B)", sz / (1024.0 * 1024.0), sz);
        }

        time_t mtime = 0, crtime = 0;
        entry.GetModificationTime(&mtime);
        entry.GetCreationTime(&crtime);
        char modBuf[64], creBuf[64];
        strftime(modBuf, sizeof(modBuf), "%Y-%m-%d %H:%M:%S", localtime(&mtime));
        strftime(creBuf, sizeof(creBuf), "%Y-%m-%d %H:%M:%S", localtime(&crtime));

        char mimeStr[B_MIME_TYPE_LENGTH];
        MimeHelper::DetectMime(fRef, mimeStr, sizeof(mimeStr));
        fMimeControl = new BTextControl("mime", "Typ MIME:", mimeStr, nullptr);
        BButton* detectBtn = new BButton("detect", "Wykryj", new BMessage('dtct'));

        fAppMenu = new BPopUpMenu("(domyślna systemowa)");
        fAppMenuField = new BMenuField("app_field", "Otwieraj za pomocą:", fAppMenu);
        _PopulateAppsForMime(mimeStr);
        BButton* chooseAppBtn = new BButton("choose_app", "Wybierz inną...", new BMessage('chap'));
        fApplyGlobalMime = new BCheckBox("global_mime", "Zastosuj dla wszystkich plików tego typu MIME w systemie", nullptr);
        fApplyGlobalMime->SetValue(1);

        struct stat st;
        mode_t perms = 0644;
        if (entry.GetStat(&st) == B_OK) perms = st.st_mode;

        fUR = new BCheckBox("ur", "Odczyt", nullptr); fUR->SetValue((perms & S_IRUSR) ? 1 : 0);
        fUW = new BCheckBox("uw", "Zapis", nullptr);  fUW->SetValue((perms & S_IWUSR) ? 1 : 0);
        fUX = new BCheckBox("ux", "Wykonywanie", nullptr); fUX->SetValue((perms & S_IXUSR) ? 1 : 0);

        fGR = new BCheckBox("gr", "Odczyt", nullptr); fGR->SetValue((perms & S_IRGRP) ? 1 : 0);
        fGW = new BCheckBox("gw", "Zapis", nullptr);  fGW->SetValue((perms & S_IWGRP) ? 1 : 0);
        fGX = new BCheckBox("gx", "Wykonywanie", nullptr); fGX->SetValue((perms & S_IXGRP) ? 1 : 0);

        fOR = new BCheckBox("or", "Odczyt", nullptr); fOR->SetValue((perms & S_IROTH) ? 1 : 0);
        fOW = new BCheckBox("ow", "Zapis", nullptr);  fOW->SetValue((perms & S_IWOTH) ? 1 : 0);
        fOX = new BCheckBox("ox", "Wykonywanie", nullptr); fOX->SetValue((perms & S_IXOTH) ? 1 : 0);

        BButton* cancelBtn = new BButton("cancel", "Anuluj", new BMessage(B_QUIT_REQUESTED));
        BButton* saveBtn = new BButton("save", "Zastosuj i zamknij", new BMessage('save'));
        SetDefaultButton(saveBtn);

        BString title;
        title.SetToFormat("Właściwości: %s", fRef.name);
        SetTitle(title.String());

        BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING)
            .SetInsets(B_USE_DEFAULT_SPACING)
            .AddGroup(B_HORIZONTAL, B_USE_DEFAULT_SPACING)
                .Add(new BigIconView(icon))
                .Add(fNameControl)
            .End()
            .AddGrid(B_USE_SMALL_SPACING, B_USE_SMALL_SPACING)
                .Add(new BStringView("", "Lokalizacja:"), 0, 0)
                .Add(new BStringView("", parentPath.Path()), 1, 0)
                .Add(new BStringView("", "Rozmiar:"), 0, 1)
                .Add(new BStringView("", sizeStr.String()), 1, 1)
                .Add(new BStringView("", "Utworzono:"), 0, 2)
                .Add(new BStringView("", creBuf), 1, 2)
                .Add(new BStringView("", "Zmodyfikowano:"), 0, 3)
                .Add(new BStringView("", modBuf), 1, 3)
            .End()
            .AddGroup(B_HORIZONTAL, B_USE_SMALL_SPACING)
                .Add(fMimeControl)
                .Add(detectBtn)
            .End()
            .AddGroup(B_HORIZONTAL, B_USE_SMALL_SPACING)
                .Add(fAppMenuField)
                .Add(chooseAppBtn)
            .End()
            .Add(fApplyGlobalMime)
            .Add(new BStringView("", "Uprawnienia (POSIX):"))
            .AddGrid(B_USE_SMALL_SPACING, 2)
                .Add(new BStringView("", "Właściciel:"), 0, 0)
                .Add(fUR, 1, 0).Add(fUW, 2, 0).Add(fUX, 3, 0)
                .Add(new BStringView("", "Grupa:"), 0, 1)
                .Add(fGR, 1, 1).Add(fGW, 2, 1).Add(fGX, 3, 1)
                .Add(new BStringView("", "Inni:"), 0, 2)
                .Add(fOR, 1, 2).Add(fOW, 2, 2).Add(fOX, 3, 2)
            .End()
            .AddGroup(B_HORIZONTAL)
                .AddGlue()
                .Add(cancelBtn)
                .Add(saveBtn)
            .End()
        .End();
    }

    virtual ~PropertiesWindow() { delete fAppPanel; }

    virtual void MessageReceived(BMessage* msg)
    {
        if (msg->what == 'dtct') {
            BPath p(&fRef);
            update_mime_info(p.Path(), false, true, true);
            BNode node(&fRef);
            BNodeInfo info(&node);
            char mimeStr[B_MIME_TYPE_LENGTH];
            if (info.GetType(mimeStr) == B_OK) {
                fMimeControl->SetText(mimeStr);
                _PopulateAppsForMime(mimeStr);
            }
        } else if (msg->what == 'chap') {
            if (fAppPanel == nullptr) {
                entry_ref appsDir;
                get_ref_for_path("/boot/system/apps", &appsDir);
                fAppPanel = new BFilePanel(B_OPEN_PANEL, new BMessenger(this), &appsDir, B_FILE_NODE, false);
                fAppPanel->Window()->SetTitle("Wybierz aplikację dla pliku");
            }
            fAppPanel->Show();
        } else if (msg->what == B_REFS_RECEIVED) {
            entry_ref appRef;
            if (msg->FindRef("refs", &appRef) == B_OK) {
                BFile appFile(&appRef, B_READ_ONLY);
                BAppFileInfo appInfo(&appFile);
                char sig[B_MIME_TYPE_LENGTH];
                if (appInfo.GetSignature(sig) == B_OK) {
                    _AddOrSelectApp(sig, appRef.name, &appRef);
                }
            }
        } else if (msg->what == 'save') {
            BEntry entry(&fRef);
            if (entry.InitCheck() == B_OK) {
                BNode node(&entry);
                BNodeInfo info(&node);
                const char* mimeText = fMimeControl->Text();
                if (strlen(mimeText) > 0)
                    info.SetType(mimeText);

                BMenuItem* marked = fAppMenu->FindMarked();
                const char* chosenSig = nullptr;
                if (marked != nullptr && marked->Message() != nullptr)
                    marked->Message()->FindString("sig", &chosenSig);

                if (chosenSig != nullptr && strlen(chosenSig) > 0) {
                    if (fApplyGlobalMime->Value() && strlen(mimeText) > 0) {
                        BMimeType mime(mimeText);
                        if (!mime.IsInstalled()) mime.Install();
                        mime.SetPreferredApp(chosenSig);
                        info.SetPreferredApp(nullptr);
                    } else {
                        info.SetPreferredApp(chosenSig);
                    }
                } else {
                    info.SetPreferredApp(nullptr);
                }

                mode_t newPerms = 0;
                if (fUR->Value()) newPerms |= S_IRUSR;
                if (fUW->Value()) newPerms |= S_IWUSR;
                if (fUX->Value()) newPerms |= S_IXUSR;
                if (fGR->Value()) newPerms |= S_IRGRP;
                if (fGW->Value()) newPerms |= S_IWGRP;
                if (fGX->Value()) newPerms |= S_IXGRP;
                if (fOR->Value()) newPerms |= S_IROTH;
                if (fOW->Value()) newPerms |= S_IWOTH;
                if (fOX->Value()) newPerms |= S_IXOTH;
                entry.SetPermissions(newPerms);

                const char* newName = fNameControl->Text();
                if (strlen(newName) > 0 && strcmp(newName, fRef.name) != 0)
                    entry.Rename(newName);
            }
            PostMessage(B_QUIT_REQUESTED);
        } else {
            BWindow::MessageReceived(msg);
        }
    }

private:
    void _AddOrSelectApp(const char* sig, const char* label, const entry_ref* appRef)
    {
        for (int32 i = 0; i < fAppMenu->CountItems(); i++) {
            BMenuItem* it = fAppMenu->ItemAt(i);
            const char* existingSig = nullptr;
            if (it != nullptr && it->Message() != nullptr && it->Message()->FindString("sig", &existingSig) == B_OK) {
                if (strcmp(existingSig, sig) == 0) {
                    it->SetMarked(true);
                    return;
                }
            }
        }
        BMessage* m = new BMessage('slap');
        m->AddString("sig", sig);
        BBitmap* icon = (appRef != nullptr) ? IconMenuItem::IconForRef(*appRef) : nullptr;
        BMenuItem* newItem = new IconMenuItem(label, m, icon);
        fAppMenu->AddItem(newItem);
        newItem->SetMarked(true);
        _FitMenuFieldWidth();
    }

    void _PopulateAppsForMime(const char* mimeStr)
    {
        while (fAppMenu->CountItems() > 0)
            delete fAppMenu->RemoveItem((int32)0);

        BMessage* defMsg = new BMessage('slap');
        defMsg->AddString("sig", "");
        BMenuItem* defItem = new BMenuItem("(domyślna systemowa)", defMsg);
        fAppMenu->AddItem(defItem);
        defItem->SetMarked(true);

        char prefSig[B_MIME_TYPE_LENGTH] = "";
        BNode node(&fRef);
        BNodeInfo info(&node);
        if (info.GetPreferredApp(prefSig) != B_OK) {
            BMimeType mime(mimeStr);
            mime.GetPreferredApp(prefSig);
        }

        BMimeType mime(mimeStr);
        BMessage apps;
        if (mime.GetSupportingApps(&apps) == B_OK) {
            fAppMenu->AddSeparatorItem();
            const char* sig;
            for (int32 i = 0; apps.FindString("applications", i, &sig) == B_OK; i++) {
                entry_ref appRef;
                if (be_roster->FindApp(sig, &appRef) == B_OK) {
                    BMessage* m = new BMessage('slap');
                    m->AddString("sig", sig);
                    BMenuItem* item = new IconMenuItem(appRef.name, m, IconMenuItem::IconForRef(appRef));
                    fAppMenu->AddItem(item);
                    if (strcmp(sig, prefSig) == 0)
                        item->SetMarked(true);
                }
            }
        }

        if (strlen(prefSig) > 0) {
            entry_ref prefRef;
            if (be_roster->FindApp(prefSig, &prefRef) == B_OK)
                _AddOrSelectApp(prefSig, prefRef.name, &prefRef);
        }
        _FitMenuFieldWidth();
    }

    void _FitMenuFieldWidth()
    {
        if (fAppMenuField == nullptr || fAppMenu == nullptr) return;
        float maxItemW = be_plain_font->StringWidth("(domyślna systemowa)");
        for (int32 i = 0; i < fAppMenu->CountItems(); i++) {
            BMenuItem* it = fAppMenu->ItemAt(i);
            if (it != nullptr && it->Label() != nullptr) {
                float w = be_plain_font->StringWidth(it->Label()) + 24.0f;
                if (w > maxItemW) maxItemW = w;
            }
        }
        float labelW = be_plain_font->StringWidth("Otwieraj za pomocą:") + 16.0f;
        float totalW = labelW + maxItemW + 36.0f;
        if (totalW > 460.0f) totalW = 460.0f;
        fAppMenuField->SetExplicitMinSize(BSize(totalW, B_SIZE_UNSET));
        fAppMenuField->SetExplicitMaxSize(BSize(totalW, B_SIZE_UNSET));
    }

    entry_ref fRef;
    BTextControl* fNameControl;
    BTextControl* fMimeControl;
    BPopUpMenu* fAppMenu;
    BMenuField* fAppMenuField;
    BCheckBox* fApplyGlobalMime;
    BFilePanel* fAppPanel;
    BCheckBox *fUR, *fUW, *fUX, *fGR, *fGW, *fGX, *fOR, *fOW, *fOX;
};
#endif
