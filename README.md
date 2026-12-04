# BeManFM 1.2

**BeManFM** is a lightweight, fast, native dual-pane file manager for **Haiku**, built directly on the Haiku C++ API (`libbe`, `libtracker`, `libtranslation`) and inspired by PCManFM and Thunar.

## Key Features

- **Single & Dual-Pane Modes (`F3`):** Switch seamlessly between a single file view and a side-by-side dual-pane layout with `F5` (Copy) and `F6` (Move) shortcuts.
- **Tabbed Browsing (`Ctrl+T` / `Ctrl+W`):** Multiple tabs per pane with independent navigation history (`Alt+Left` / `Alt+Right`) and middle-click folder opening.
- **Organized Sidebar:**
  - **Places & Bookmarks (`Ctrl+D`):** Quick access to Home, Desktop, Trash (with live empty/full icon & context menu), and persistent user bookmarks.
  - **Devices & Disks:** Automatic detection, mounting, and safe background unmounting of partitions.
  - **Directory Tree:** Full-height expandable folder tree (`Places` / `Tree` switcher tabs).
- **Detailed List & Icon Grid Views:** Sortable columns (Name, numerical Size, MIME Type), rubber-band mouse selection, and live selection size calculation in the status bar.
- **Live Filtering & Search:** Instant type-ahead file filtering (`Ctrl+F` / `Esc`) and native BFS indexed query search (`Ctrl+Shift+F`).
- **Quick Preview (`Space`):** Instant preview for images (via Haiku Translation Kit) and plain text / source code files.
- **Thunar-Style Bulk Rename (`F2` / `Ctrl+E`):** Live two-column preview supporting text replacement, ECMAScript regular expressions (`std::regex`), re-numbering with zero-padding, text insertion, and case conversion.
- **Archive Manager Integration:** Create and extract `.zip`, `.7z`, `.tar.gz`, and `.tar.xz` archives with compression level selection and password encryption/detection.
- **Non-Blocking Background Operations:** Multi-threaded file copy/move with progress bar (`BStatusBar`), conflict resolution dialog, and background busy status bar.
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
