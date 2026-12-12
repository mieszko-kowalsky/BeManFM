#ifndef BULKRENAMEWINDOW_H
#define BULKRENAMEWINDOW_H

#include <Window.h>
#include "Lang.h"
#include <Button.h>
#include <CheckBox.h>
#include <ColumnListView.h>
#include <ColumnTypes.h>
#include <Entry.h>
#include <stdio.h>
#include <LayoutBuilder.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <String.h>
#include <StringView.h>
#include <TextControl.h>
#include <algorithm>
#include <cctype>
#include <regex>
#include <vector>

class RenamePreviewRow : public BRow {
public:
    RenamePreviewRow(const char* oldName, const char* newName)
        : BRow()
    {
        SetField(new BStringField(oldName), 0);
        SetField(new BStringField(newName), 1);
    }
};

class BulkRenameWindow : public BWindow {
public:
    BulkRenameWindow(const std::vector<entry_ref>& refs, BMessenger targetPane)
        : BWindow(BRect(160, 120, 760, 600), "Masowa zmiana nazw (Thunar-style)", B_TITLED_WINDOW,
                  B_AUTO_UPDATE_SIZE_LIMITS | B_CLOSE_ON_ESCAPE),
          fRefs(refs), fTargetPane(targetPane), fMode(0), fScope(0)
    {
        std::sort(fRefs.begin(), fRefs.end(), [](const entry_ref& a, const entry_ref& b) {
            return strcasecmp(a.name, b.name) < 0;
        });
        // Tryb operacji
        BPopUpMenu* modeMenu = new BPopUpMenu("mode");
        modeMenu->AddItem(new BMenuItem(TR("Znajdź i zamień (tekst / Regex)"), new BMessage('md00')));
        modeMenu->AddItem(new BMenuItem(TR("Numerowanie (%n = numer, %o = oryginał)"), new BMessage('md01')));
        modeMenu->AddItem(new BMenuItem("Wstaw tekst na pozycji", new BMessage('md02')));
        modeMenu->AddItem(new BMenuItem(TR("Zmiana wielkości liter"), new BMessage('md03')));
        modeMenu->ItemAt(0)->SetMarked(true);
        fModeField = new BMenuField("mode_field", "Operacja:", modeMenu);

        // Zakres (tylko nazwa / tylko rozszerzenie / całość)
        BPopUpMenu* scopeMenu = new BPopUpMenu("scope");
        scopeMenu->AddItem(new BMenuItem("Tylko nazwa (bez rozszerzenia)", new BMessage('sc00')));
        scopeMenu->AddItem(new BMenuItem(TR("Cała nazwa z rozszerzeniem"), new BMessage('sc01')));
        scopeMenu->AddItem(new BMenuItem("Tylko rozszerzenie", new BMessage('sc02')));
        scopeMenu->ItemAt(0)->SetMarked(true);
        fScopeField = new BMenuField("scope_field", "Zastosuj do:", scopeMenu);

        // Pola parametrów (dynamicznie dopasowywane opisami)
        fParam1 = new BTextControl("p1", "Szukaj:", "", new BMessage('prev'));
        fParam1->SetModificationMessage(new BMessage('prev'));
        fParam2 = new BTextControl("p2", TR("Zamień na:"), "", new BMessage('prev'));
        fParam2->SetModificationMessage(new BMessage('prev'));

        fUseRegex = new BCheckBox("regex", TR("Wyrażenie regularne (Regex)"), new BMessage('prev'));
        fCaseSensitive = new BCheckBox("case", TR("Uwzględniaj wielkość liter"), new BMessage('prev'));
        fCaseSensitive->SetValue(1);

        fNumStart = new BTextControl("nstart", "Start od:", "1", new BMessage('prev'));
        fNumStart->SetModificationMessage(new BMessage('prev'));
        fNumDigits = new BTextControl("ndigits", "Liczba cyfr (zera):", "3", new BMessage('prev'));
        fNumDigits->SetModificationMessage(new BMessage('prev'));
        fStripOldNum = new BCheckBox("stripnum", TR("Zastąp stary numer na końcu"), new BMessage('prev'));
        fStripOldNum->SetValue(1);

        // Tabela podglądu na żywo
        fPreviewList = new BColumnListView("preview", 0, B_FANCY_BORDER, true);
        fPreviewList->SetExplicitMinSize(BSize(540, 230));
        fPreviewList->AddColumn(new BStringColumn("Obecna nazwa", 260, 100, 600, B_TRUNCATE_MIDDLE), 0);
        fPreviewList->AddColumn(new BStringColumn(TR("Nowa nazwa (podgląd)"), 260, 100, 600, B_TRUNCATE_MIDDLE), 1);

        fStatusLabel = new BStringView("status", "");

        BButton* cancelBtn = new BButton("cancel", TR("Anuluj"), new BMessage(B_QUIT_REQUESTED));
        BButton* applyBtn = new BButton("apply", TR("Zmień nazwy"), new BMessage('aply'));
        SetDefaultButton(applyBtn);

        BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING)
            .SetInsets(B_USE_DEFAULT_SPACING)
            .AddGroup(B_HORIZONTAL, B_USE_DEFAULT_SPACING)
                .Add(fModeField)
                .Add(fScopeField)
            .End()
            .AddGroup(B_HORIZONTAL, B_USE_DEFAULT_SPACING)
                .Add(fParam1, 1.0f)
                .Add(fParam2, 1.0f)
            .End()
            .AddGroup(B_HORIZONTAL, B_USE_DEFAULT_SPACING)
                .Add(fUseRegex)
                .Add(fCaseSensitive)
                .Add(fStripOldNum)
                .Add(fNumStart)
                .Add(fNumDigits)
            .End()
            .Add(fPreviewList, 1.0f)
            .AddGroup(B_HORIZONTAL)
                .Add(fStatusLabel)
                .AddGlue()
                .Add(cancelBtn)
                .Add(applyBtn)
            .End()
        .End();

        _UpdateModeUI();
        _RefreshPreview();
    }

    virtual void MessageReceived(BMessage* msg)
    {
        switch (msg->what) {
            case 'md00': fMode = 0; _UpdateModeUI(); _RefreshPreview(); break;
            case 'md01': fMode = 1; _UpdateModeUI(); _RefreshPreview(); break;
            case 'md02': fMode = 2; _UpdateModeUI(); _RefreshPreview(); break;
            case 'md03': fMode = 3; _UpdateModeUI(); _RefreshPreview(); break;
            case 'sc00': fScope = 0; _RefreshPreview(); break;
            case 'sc01': fScope = 1; _RefreshPreview(); break;
            case 'sc02': fScope = 2; _RefreshPreview(); break;
            case 'prev': _RefreshPreview(); break;
            case 'aply': _ApplyRename(); fTargetPane.SendMessage('rfrp'); PostMessage(B_QUIT_REQUESTED); break;
            default: BWindow::MessageReceived(msg); break;
        }
    }

private:
    void _UpdateModeUI()
    {
        fUseRegex->SetEnabled(fMode == 0);
        fCaseSensitive->SetEnabled(fMode == 0);
        fNumStart->SetEnabled(fMode == 1);
        fNumDigits->SetEnabled(fMode == 1);
        fStripOldNum->SetEnabled(fMode == 1);
        fParam2->SetEnabled(fMode == 0 || fMode == 2);

        if (fMode == 0) {
            fParam1->SetLabel("Szukaj:");
            fParam2->SetLabel(TR("Zamień na (puste = wytnij):"));
        } else if (fMode == 1) {
            fParam1->SetLabel("Wzorzec (%n, %o):");
            if (strlen(fParam1->Text()) == 0) fParam1->SetText("%o_%n");
            fParam2->SetLabel(TR("(nieużywane):"));
        } else if (fMode == 2) {
            fParam1->SetLabel("Tekst do wstawienia:");
            fParam2->SetLabel(TR("Pozycja (0 = początek, -1 = koniec):"));
            if (strlen(fParam2->Text()) == 0) fParam2->SetText("0");
        } else if (fMode == 3) {
            fParam1->SetLabel("Tryb (lower / upper / title / cap):");
            if (strlen(fParam1->Text()) == 0) fParam1->SetText("lower");
            fParam2->SetLabel(TR("(nieużywane):"));
        }
    }

    BString _TransformPart(const BString& input, int32 index, const BString& origStem)
    {
        if (fMode == 0) {
            // Znajdź i zamień (tekst lub Regex)
            const char* findStr = fParam1->Text();
            const char* repStr = fParam2->Text();
            if (strlen(findStr) == 0) return input;

            if (fUseRegex->Value()) {
                try {
                    std::regex::flag_type flags = std::regex::ECMAScript;
                    if (!fCaseSensitive->Value()) flags |= std::regex::icase;
                    std::regex re(findStr, flags);
                    std::string out = std::regex_replace(std::string(input.String()), re, std::string(repStr));
                    return BString(out.c_str());
                } catch (...) {
                    fStatusLabel->SetText(TR("Błąd składni wyrażenia regularnego!"));
                    return input;
                }
            } else {
                BString res(input);
                if (fCaseSensitive->Value())
                    res.ReplaceAll(findStr, repStr);
                else
                    res.IReplaceAll(findStr, repStr);
                return res;
            }
        } else if (fMode == 1) {
            // Numerowanie (%n, %o)
            int32 startVal = atoi(fNumStart->Text());
            int32 digits = atoi(fNumDigits->Text());
            if (digits < 1) digits = 1;
            if (digits > 10) digits = 10;

            char fmt[16], numBuf[32];
            snprintf(fmt, sizeof(fmt), "%%0%dd", (int)digits);
            snprintf(numBuf, sizeof(numBuf), fmt, (int)(startVal + index));

            BString cleanStem(origStem);
            if (fStripOldNum != nullptr && fStripOldNum->Value()) {
                // Usuwamy cyfry z końca nazwy oraz ewentualny separator (_, -, ., spacja) przed nimi
                int32 len = cleanStem.Length();
                int32 pos = len;
                while (pos > 0 && isdigit((unsigned char)cleanStem[pos - 1]))
                    pos--;
                if (pos < len && pos > 0) {
                    if (pos > 1 && (cleanStem[pos - 1] == '_' || cleanStem[pos - 1] == '-'
                        || cleanStem[pos - 1] == '.' || cleanStem[pos - 1] == ' ')) {
                        pos--;
                    }
                    cleanStem.Truncate(pos);
                }
            }

            BString pat(fParam1->Text());
            if (pat.Length() == 0) pat = "%n";
            pat.ReplaceAll("%n", numBuf);
            pat.ReplaceAll("%o", cleanStem.String());
            return pat;
        } else if (fMode == 2) {
            // Wstaw na pozycji
            BString ins(fParam1->Text());
            int32 pos = atoi(fParam2->Text());
            BString res(input);
            if (pos < 0 || pos >= res.Length()) {
                if (pos == -1) res.Append(ins);
                else {
                    int32 p = res.Length() + pos + 1;
                    if (p < 0) p = 0;
                    res.Insert(ins, p);
                }
            } else {
                res.Insert(ins, pos);
            }
            return res;
        } else if (fMode == 3) {
            // Wielkość liter
            BString modeStr(fParam1->Text());
            modeStr.ToLower();
            std::string s(input.String());
            if (modeStr == "upper") {
                for (char& c : s) c = std::toupper((unsigned char)c);
            } else if (modeStr == "cap") {
                for (char& c : s) c = std::tolower((unsigned char)c);
                if (!s.empty()) s[0] = std::toupper((unsigned char)s[0]);
            } else if (modeStr == "title") {
                bool newWord = true;
                for (char& c : s) {
                    if (std::isspace((unsigned char)c) || c == '_' || c == '-') newWord = true;
                    else if (newWord) { c = std::toupper((unsigned char)c); newWord = false; }
                    else c = std::tolower((unsigned char)c);
                }
            } else {
                for (char& c : s) c = std::tolower((unsigned char)c);
            }
            return BString(s.c_str());
        }
        return input;
    }

    BString _ComputeNewName(const entry_ref& ref, int32 index)
    {
        BString full(ref.name);
        BEntry entry(&ref, true);
        bool isDir = (entry.InitCheck() == B_OK && entry.IsDirectory());

        BString stem(full), ext("");
        if (!isDir) {
            int32 dot = full.FindLast('.');
            if (dot > 0) {
                full.CopyInto(stem, 0, dot);
                full.CopyInto(ext, dot, full.Length() - dot);
            }
        }

        if (fScope == 1 || isDir) {
            return _TransformPart(full, index, stem);
        } else if (fScope == 2) {
            BString cleanExt(ext);
            if (cleanExt.StartsWith(".")) cleanExt.Remove(0, 1);
            BString newExt = _TransformPart(cleanExt, index, cleanExt);
            BString res(stem);
            if (newExt.Length() > 0) { res << "." << newExt; }
            return res;
        } else {
            BString newStem = _TransformPart(stem, index, stem);
            newStem << ext;
            return newStem;
        }
    }

    void _RefreshPreview()
    {
        fStatusLabel->SetText("");
        fPreviewList->Clear();
        fNewNames.clear();

        int32 changedCount = 0;
        for (size_t i = 0; i < fRefs.size(); i++) {
            BString nn = _ComputeNewName(fRefs[i], (int32)i);
            if (nn.Length() == 0) nn = fRefs[i].name;
            fNewNames.push_back(nn);
            if (nn != fRefs[i].name) changedCount++;
            fPreviewList->AddRow(new RenamePreviewRow(fRefs[i].name, nn.String()));
        }

        if (strlen(fStatusLabel->Text()) == 0) {
            BString st;
            st.SetToFormat(TR("Do zmiany: %d z %zu elementów"), (int)changedCount, fRefs.size());
            fStatusLabel->SetText(st.String());
        }
    }

    void _ApplyRename()
    {
        if (fRefs.empty()) return;
        BPath firstPath(&fRefs[0]);
        BPath parentPath;
        if (firstPath.GetParent(&parentPath) != B_OK) return;
        BDirectory parentDir(parentPath.Path());
        if (parentDir.InitCheck() != B_OK) return;

        // Najpierw próbujemy bezpośredniej zmiany nazwy dla plików bez kolizji docelowej
        std::vector<size_t> deferred;
        for (size_t i = 0; i < fRefs.size(); i++) {
            if (fNewNames[i] == fRefs[i].name) continue;
            if (!parentDir.Contains(fNewNames[i].String())) {
                BPath oldP(parentPath.Path(), fRefs[i].name);
                BPath newP(parentPath.Path(), fNewNames[i].String());
                rename(oldP.Path(), newP.Path());
            } else {
                deferred.push_back(i);
            }
        }

        // Dwuetapowo przez nazwę tymczasową (bez kropki!) tylko dla plików z realną kolizją
        std::vector<BString> tempNames(deferred.size(), BString(""));
        for (size_t k = 0; k < deferred.size(); k++) {
            size_t i = deferred[k];
            BString tmp;
            tmp.SetToFormat("__bmfmtmp_%d_%s", (int)i, fRefs[i].name);
            BPath oldP(parentPath.Path(), fRefs[i].name);
            BPath tmpP(parentPath.Path(), tmp.String());
            if (rename(oldP.Path(), tmpP.Path()) == 0)
                tempNames[k] = tmp;
        }
        for (size_t k = 0; k < deferred.size(); k++) {
            if (tempNames[k].Length() == 0) continue;
            size_t i = deferred[k];
            BPath tmpP(parentPath.Path(), tempNames[k].String());
            BPath newP(parentPath.Path(), fNewNames[i].String());
            rename(tmpP.Path(), newP.Path());
        }
    }

    std::vector<entry_ref> fRefs;
    BMessenger fTargetPane;
    std::vector<BString> fNewNames;
    int32 fMode;
    int32 fScope;

    BMenuField* fModeField;
    BMenuField* fScopeField;
    BTextControl* fParam1;
    BTextControl* fParam2;
    BCheckBox* fUseRegex;
    BCheckBox* fCaseSensitive;
    BTextControl* fNumStart;
    BTextControl* fNumDigits;
    BCheckBox* fStripOldNum;
    BColumnListView* fPreviewList;
    BStringView* fStatusLabel;
};
#endif
