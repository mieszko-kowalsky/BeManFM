with open("FilePane.cpp", "r", encoding="utf-8") as f:
    cpp = f.read()

# 1. Dodajemy FileSizeField i FileSizeColumn (sortowanie numeryczne po bajtach z zachowaniem czytelnych etykiet!)
size_col_cls = """class FileSizeField : public BStringField {
public:
    FileSizeField(const char* label, off_t bytes)
        : BStringField(label), fBytes(bytes) {}
    off_t Bytes() const { return fBytes; }
private:
    off_t fBytes;
};

class FileSizeColumn : public BStringColumn {
public:
    FileSizeColumn(const char* title, float width, float minWidth, float maxWidth, alignment align)
        : BStringColumn(title, width, minWidth, maxWidth, B_TRUNCATE_END, align) {}
    virtual int CompareFields(BField* field1, BField* field2)
    {
        FileSizeField* f1 = dynamic_cast<FileSizeField*>(field1);
        FileSizeField* f2 = dynamic_cast<FileSizeField*>(field2);
        if (f1 != nullptr && f2 != nullptr) {
            if (f1->Bytes() < f2->Bytes()) return -1;
            if (f1->Bytes() > f2->Bytes()) return 1;
            return 0;
        }
        return BStringColumn::CompareFields(field1, field2);
    }
};

FileRow::FileRow"""

assert "FileRow::FileRow" in cpp
cpp = cpp.replace("FileRow::FileRow", size_col_cls)

# 2. Używamy FileSizeField w FileRow::FileRow
old_row_size = """    if (isDir) {
        SetField(new BStringField("<Folder>"), 2);
    } else {
        BString sizeStr;
        if (size < 1024) sizeStr.SetToFormat("%" B_PRIdOFF " B", size);
        else if (size < 1024 * 1024) sizeStr.SetToFormat("%.1f KB", size / 1024.0);
        else if (size < 1024 * 1024 * 1024) sizeStr.SetToFormat("%.1f MB", size / (1024.0 * 1024.0));
        else sizeStr.SetToFormat("%.2f GB", size / (1024.0 * 1024.0 * 1024.0));
        SetField(new BStringField(sizeStr.String()), 2);
    }"""

new_row_size = """    if (isDir) {
        SetField(new FileSizeField("<Folder>", -1), 2);
    } else {
        BString sizeStr;
        if (size < 1024) sizeStr.SetToFormat("%" B_PRIdOFF " B", size);
        else if (size < 1024 * 1024) sizeStr.SetToFormat("%.1f KB", size / 1024.0);
        else if (size < 1024 * 1024 * 1024) sizeStr.SetToFormat("%.1f MB", size / (1024.0 * 1024.0));
        else sizeStr.SetToFormat("%.2f GB", size / (1024.0 * 1024.0 * 1024.0));
        SetField(new FileSizeField(sizeStr.String(), size), 2);
    }"""

assert old_row_size in cpp
cpp = cpp.replace(old_row_size, new_row_size)

# 3. Włączamy SetSortingEnabled(true) i FileSizeColumn w konstruktorze FilePane
old_cols = """    fFileList->SetSortingEnabled(false);
    fFileList->SetInvocationMessage(new BMessage(MSG_PANE_INVOKED));
    fFileList->SetSelectionMessage(new BMessage(MSG_PANE_SEL_CHANGE));
    fFileList->AddColumn(new BBitmapColumn("Ikona", 24, 24, 24, B_ALIGN_CENTER), 0);
    fFileList->AddColumn(new BStringColumn("Nazwa", 240, 80, 800, B_TRUNCATE_MIDDLE), 1);
    fFileList->AddColumn(new BStringColumn("Rozmiar", 85, 50, 200, B_ALIGN_RIGHT), 2);
    fFileList->AddColumn(new BStringColumn("Typ pliku (MIME)", 190, 70, 500, B_TRUNCATE_END), 3);"""

new_cols = """    fFileList->SetSortingEnabled(true);
    fFileList->SetInvocationMessage(new BMessage(MSG_PANE_INVOKED));
    fFileList->SetSelectionMessage(new BMessage(MSG_PANE_SEL_CHANGE));
    BColumn* iconCol = new BBitmapColumn("Ikona", 24, 24, 24, B_ALIGN_CENTER);
    iconCol->SetShowHeading(false);
    BColumn* nameCol = new BStringColumn("Nazwa", 240, 80, 800, B_TRUNCATE_MIDDLE);
    BColumn* sizeCol = new FileSizeColumn("Rozmiar", 85, 50, 200, B_ALIGN_RIGHT);
    BColumn* typeCol = new BStringColumn("Typ pliku (MIME)", 190, 70, 500, B_TRUNCATE_END);
    fFileList->AddColumn(iconCol, 0);
    fFileList->AddColumn(nameCol, 1);
    fFileList->AddColumn(sizeCol, 2);
    fFileList->AddColumn(typeCol, 3);
    fFileList->SetSortColumn(nameCol, false, true);"""

assert old_cols in cpp
cpp = cpp.replace(old_cols, new_cols)

with open("FilePane.cpp", "w", encoding="utf-8") as f:
    f.write(cpp)

print("Sortowanie po kliknięciu w kolumny Nazwa, Rozmiar (numerycznie!) i Typ włączone! Kompiluję...")
