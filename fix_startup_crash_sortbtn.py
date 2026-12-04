# 1. IconGridView.h - strażnik Window() == nullptr w _NotifySelChanged()
with open("IconGridView.h", "r", encoding="utf-8") as f:
    gh = f.read()

old_notify = """    void _NotifySelChanged()
    {
        BView* p = Parent();"""

new_notify = """    void _NotifySelChanged()
    {
        if (Window() == nullptr) return;
        BView* p = Parent();"""

assert old_notify in gh
gh = gh.replace(old_notify, new_notify)
with open("IconGridView.h", "w", encoding="utf-8") as f:
    f.write(gh)

# 2. FilePane.cpp - pewna inicjalizacja fSortBtn i dodanie go do paska nawigacyjnego panelu
with open("FilePane.cpp", "r", encoding="utf-8") as f:
    cpp = f.read()

cpp = cpp.replace("fIconsViewBtn(nullptr),", "fIconsViewBtn(nullptr),\n      fSortBtn(nullptr),")

if 'new IconButton("sort_btn"' not in cpp:
    target_btn = 'fIconsViewBtn = new IconButton("icons_btn", ICON_VIEW_ICONS, "Widok siatki ikon", new BMessage(MSG_PANE_VIEW_ICONS));'
    assert target_btn in cpp
    cpp = cpp.replace(target_btn, target_btn + '\n    fSortBtn = new IconButton("sort_btn", ICON_SORT, "Sortowanie zawartości panelu", new BMessage(MSG_PANE_SORT_MENU));')

if '.Add(fSortBtn)' not in cpp:
    cpp = cpp.replace('.Add(fIconsViewBtn)', '.Add(fIconsViewBtn)\n        .Add(fSortBtn)')

if 'fSortBtn->SetTarget(this);' not in cpp:
    cpp = cpp.replace('fIconsViewBtn->SetTarget(this);', 'fIconsViewBtn->SetTarget(this);\n    if (fSortBtn != nullptr) fSortBtn->SetTarget(this);')

with open("FilePane.cpp", "w", encoding="utf-8") as f:
    f.write(cpp)

print("Naprawiono inicjalizację fSortBtn oraz _NotifySelChanged()! Kompiluję...")
