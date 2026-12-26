# BeManFM 1.3.6

**BeManFM** is a lightweight, fast, native dual-pane file manager for **Haiku**, built directly on the Haiku C++ API (`libbe`, `libtracker`, `libtranslation`) and inspired by PCManFM and Thunar.

## Key Features

- **Single & Dual-Pane Modes (`F3`):** Side-by-side dual-pane layout with `Tab` pane switching, `Ctrl+U` pane swap, `F5` (Copy) and `F6` (Move) shortcuts, and conflict rename support (`Copy as...`).
- **Directory Comparison & Synchronization:** Compare directories across panes or launch the interactive **Directory Sync Wizard** (bidirectional newest, one-way, or mirror sync).
- **Tabbed Browsing & Session Restore (`Ctrl+T` / `Ctrl+W` / `Ctrl+Shift+T`):** Multiple tabs per pane with independent history (`Alt+Left` / `Alt+Right`), middle-click folder opening, reopen closed tab, and automatic session persistence.
- **Clickable Breadcrumb Bar (`Ctrl+L`):** Interactive path buttons for instant parent navigation with seamless text-entry toggle.
- **Organized Sidebar:** Places, persistent Bookmarks (`Ctrl+D`), automatic device/partition mounting & safe background unmounting, and expandable Directory Tree.
- **Detailed List & Icon Grid Views:** Sortable columns (Name, numerical Size, MIME Type, Modification Date), on-demand cached image thumbnails, dynamic grid zoom (status bar zoom slider, `Ctrl + Mouse Wheel`, `Ctrl++`/`Ctrl+-`/`Ctrl+0`), two-line wrapped labels, rubber-band selection, and live selection size calculation.
- **Live Filtering & Content Search:** Instant type-ahead filtering (`Ctrl+F` / `Esc`), pattern selection (`Ctrl+S`), and native BFS query + recursive text-in-files search (`Ctrl+Shift+F`).
- **Quick Preview (`Space`):** Instant preview for images, archive contents (`.zip`, `.7z`, `.tar.*`, `.hpkg`), and plain text / source code files.
- **Properties, Checksums & BFS Attributes (`Alt+I`):** Background MD5 & SHA-256 checksum calculator, POSIX permissions, MIME/app associations, and a full **BFS Extended Attributes** viewer/editor.
- **Thunar-Style Bulk Rename (`F2` / `Ctrl+E`) & Custom Actions:** Live regex/text bulk renaming plus user-defined shell actions (`%f`, `%F`, `%n`, `%d`) in the context menu.
- **Archive & File Split/Combine Tools:** Create/extract `.zip`, `.7z`, `.tar.gz`, and `.tar.xz` archives, plus split/combine large files (`.001`) with transfer speed (`MB/s`) and ETA progress bars.
- **Multi-Language UI:** Automatic system language detection (`BLocaleRoster`) with runtime switching between **English, Polski, Deutsch, Français, and Español**.

## Building from Source

```bash
make
```

To build a native Haiku `.hpkg` package:

```bash
make package
```

## License

Released under the [MIT License](LICENSE).
