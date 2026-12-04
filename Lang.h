#ifndef LANG_H
#define LANG_H

#include <LocaleRoster.h>
#include <Message.h>
#include <String.h>
#include <map>
#include <string>

namespace Lang {

inline BString& SettingCode()
{
    static BString code("auto");
    return code;
}

inline BString& ActiveCode()
{
    static BString active("pl");
    return active;
}

inline void DetectSystemLanguage()
{
    if (SettingCode() != "auto") {
        ActiveCode() = SettingCode();
        return;
    }
    BMessage langs;
    if (BLocaleRoster::Default()->GetPreferredLanguages(&langs) == B_OK) {
        const char* first = nullptr;
        if (langs.FindString("language", 0, &first) == B_OK && first != nullptr) {
            BString sys(first);
            sys.ToLower();
            if (sys.StartsWith("pl")) { ActiveCode() = "pl"; return; }
            if (sys.StartsWith("de")) { ActiveCode() = "de"; return; }
            if (sys.StartsWith("fr")) { ActiveCode() = "fr"; return; }
            if (sys.StartsWith("es")) { ActiveCode() = "es"; return; }
            ActiveCode() = "en";
            return;
        }
    }
    ActiveCode() = "en";
}

inline void SetLanguage(const char* code)
{
    BString c(code != nullptr ? code : "auto");
    if (c != "auto" && c != "pl" && c != "en" && c != "de" && c != "fr" && c != "es")
        c = "en";
    SettingCode() = c;
    DetectSystemLanguage();
}

struct Entry { const char* en; const char* de; const char* fr; const char* es; };

inline const std::map<std::string, Entry>& Dict()
{
    static const std::map<std::string, Entry> d = {
        // Menu główne
        { "Plik", { "File", "Datei", "Fichier", "Archivo" } },
        { "Edycja", { "Edit", "Bearbeiten", "Édition", "Editar" } },
        { "Widok", { "View", "Ansicht", "Affichage", "Ver" } },
        { "Zakładki", { "Bookmarks", "Lesezeichen", "Signets", "Marcadores" } },
        { "Pomoc", { "Help", "Hilfe", "Aide", "Ayuda" } },
        { "Język / Language", { "Language", "Sprache / Language", "Langue / Language", "Idioma / Language" } },
        { "Automatyczny (System)", { "Automatic (System)", "Automatisch (System)", "Automatique (Système)", "Automático (Sistema)" } },

        // Menu Plik
        { "Nowa karta", { "New Tab", "Neuer Tab", "Nouvel onglet", "Nueva pestaña" } },
        { "Zamknij kartę", { "Close Tab", "Tab schließen", "Fermer l'onglet", "Cerrar pestaña" } },
        { "Nowy folder...", { "New Folder...", "Neuer Ordner...", "Nouveau dossier...", "Nueva carpeta..." } },
        { "Szukaj w systemie (BFS)...", { "Find in System (BFS)...", "Im System suchen (BFS)...", "Rechercher (BFS)...", "Buscar en sistema (BFS)..." } },
        { "Właściwości...", { "Properties...", "Eigenschaften...", "Propriétés...", "Propiedades..." } },
        { "Zamknij", { "Quit", "Beenden", "Quitter", "Salir" } },

        // Menu Edycja
        { "Zaznacz wszystko", { "Select All", "Alles auswählen", "Tout sélectionner", "Seleccionar todo" } },
        { "Zaznacz według wzorca...", { "Select by Pattern...", "Nach Muster auswählen...", "Sélectionner par motif...", "Seleccionar por patrón..." } },
        { "Odwróć zaznaczenie", { "Invert Selection", "Auswahl umkehren", "Inverser la sélection", "Invertir selección" } },
        { "Wytnij", { "Cut", "Ausschneiden", "Couper", "Cortar" } },
        { "Kopiuj", { "Copy", "Kopieren", "Copier", "Copiar" } },
        { "Kopiuj ścieżkę", { "Copy Path", "Pfad kopieren", "Copier le chemin", "Copiar ruta" } },
        { "Utwórz dowiązanie symboliczne", { "Create Symbolic Link", "Symbolischen Link erstellen", "Créer un lien symbolique", "Crear enlace simbólico" } },
        { "Utwórz dowiązanie w drugim panelu", { "Create Link in Other Pane", "Link in anderem Panel erstellen", "Créer un lien dans l'autre panneau", "Crear enlace en el otro panel" } },
        { "Wklej", { "Paste", "Einfügen", "Coller", "Pegar" } },
        { "Kopiuj do drugiego panelu (F5)", { "Copy to Other Pane (F5)", "In anderes Panel kopieren (F5)", "Copier vers l'autre panneau (F5)", "Copiar al otro panel (F5)" } },
        { "Przenieś do drugiego panelu (F6)", { "Move to Other Pane (F6)", "In anderes Panel verschieben (F6)", "Déplacer vers l'autre panneau (F6)", "Mover al otro panel (F6)" } },
        { "Zmień nazwę...", { "Rename...", "Umbenennen...", "Renommer...", "Renombrar..." } },
        { "Masowa zmiana nazw...", { "Bulk Rename...", "Massenumbenennung...", "Renommage en masse...", "Renombrado masivo..." } },
        { "Konfiguruj własne akcje...", { "Configure Custom Actions...", "Benutzerdefinierte Aktionen...", "Configurer les actions...", "Configurar acciones..." } },
        { "Przenieś do Kosza", { "Move to Trash", "In den Papierkorb", "Mettre à la corbeille", "Mover a la papelera" } },

        // Menu Widok
        { "Tryb dwupanelowy (F3)", { "Dual-Pane Mode (F3)", "Zweifenstermodus (F3)", "Mode double panneau (F3)", "Modo doble panel (F3)" } },
        { "Porównaj katalogi", { "Compare Directories", "Verzeichnisse vergleichen", "Comparer les dossiers", "Comparar directorios" } },
        { "Synchronizuj katalogi...", { "Synchronize Directories...", "Verzeichnisse synchronisieren...", "Synchroniser les dossiers...", "Sincronizar directorios..." } },
        { "Pasek narzędzi", { "Toolbar", "Werkzeugleiste", "Barre d'outils", "Barra de herramientas" } },
        { "Domyślna zakładka boczna", { "Default Sidebar Tab", "Standard-Seitenleiste", "Onglet latéral par défaut", "Pestaña lateral predeterminada" } },
        { "Miejsca", { "Places", "Orte", "Emplacements", "Lugares" } },
        { "Drzewo katalogów", { "Directory Tree", "Verzeichnisbaum", "Arborescence", "Árbol de directorios" } },
        { "Rozmiar ikon paska", { "Toolbar Icon Size", "Symbolgröße", "Taille des icônes", "Tamaño de iconos" } },
        { "Małe (16 px)", { "Small (16 px)", "Klein (16 px)", "Petites (16 px)", "Pequeños (16 px)" } },
        { "Średnie (24 px)", { "Medium (24 px)", "Mittel (24 px)", "Moyennes (24 px)", "Medianos (24 px)" } },
        { "Duże (32 px)", { "Large (32 px)", "Groß (32 px)", "Grandes (32 px)", "Grandes (32 px)" } },
        { "Lista szczegółowa", { "Detailed List", "Detaillierte Liste", "Liste détaillée", "Lista detallada" } },
        { "Ikony", { "Icons", "Symbole", "Icônes", "Iconos" } },
        { "Widok startowy", { "Startup View", "Startansicht", "Vue au démarrage", "Vista inicial" } },
        { "Przywracaj poprzednią sesję", { "Restore Previous Session", "Vorherige Sitzung wiederherstellen", "Restaurer la session précédente", "Restaurar sesión anterior" } },
        { "Siatka ikon (katalogi/ikony)", { "Icon Grid", "Symbolraster", "Grille d'icônes", "Cuadrícula de iconos" } },
        { "Sortuj według", { "Sort By", "Sortieren nach", "Trier par", "Ordenar por" } },
        { "Nazwa", { "Name", "Name", "Nom", "Nombre" } },
        { "Rozmiar", { "Size", "Größe", "Taille", "Tamaño" } },
        { "Typ pliku (MIME)", { "File Type (MIME)", "Dateityp (MIME)", "Type de fichier (MIME)", "Tipo de archivo (MIME)" } },
        { "Data modyfikacji", { "Modification Date", "Änderungsdatum", "Date de modification", "Fecha de modificación" } },
        { "Malejąco", { "Descending", "Absteigend", "Décroissant", "Descendente" } },
        { "Katalogi na początku", { "Folders First", "Ordner zuerst", "Dossiers en premier", "Carpetas primero" } },
        { "Pokaż ukryte pliki", { "Show Hidden Files", "Versteckte Dateien anzeigen", "Afficher les fichiers cachés", "Mostrar archivos ocultos" } },
        { "Pokazuj miniatury obrazów", { "Show Image Thumbnails", "Bildvorschauen anzeigen", "Afficher les miniatures", "Mostrar miniaturas de imagen" } },
        { "Filtruj pliki...", { "Filter Files...", "Dateien filtern...", "Filtrer les fichiers...", "Filtrar archivos..." } },
        { "Edytuj ścieżkę", { "Edit Location", "Pfad bearbeiten", "Modifier l'emplacement", "Editar ruta" } },
        { "Odśwież zawartość", { "Refresh", "Aktualisieren", "Actualiser", "Actualizar" } },

        // Menu Zakładki i Pomoc
        { "Dodaj bieżący katalog", { "Add Current Folder", "Aktuellen Ordner hinzufügen", "Ajouter le dossier actuel", "Añadir carpeta actual" } },
        { "Usuń zakładkę", { "Remove Bookmark", "Lesezeichen entfernen", "Supprimer le signet", "Eliminar marcador" } },
        { "O programie BeManFM...", { "About BeManFM...", "Über BeManFM...", "À propos de BeManFM...", "Acerca de BeManFM..." } },

        // Lewy panel
        { "POŁOŻENIA", { "PLACES", "ORTE", "EMPLACEMENTS", "LUGARES" } },
        { "ZAKŁADKI", { "BOOKMARKS", "LESEZEICHEN", "SIGNETS", "MARCADORES" } },
        { "URZĄDZENIA I DYSKI", { "DEVICES & DISKS", "GERÄTE & LAUFWERKE", "PÉRIPHÉRIQUES", "DISPOSITIVOS Y DISCOS" } },
        { "Katalog domowy", { "Home", "Persönlicher Ordner", "Dossier personnel", "Carpeta personal" } },
        { "Pulpit", { "Desktop", "Schreibtisch", "Bureau", "Escritorio" } },
        { "Kosz", { "Trash", "Papierkorb", "Corbeille", "Papelera" } },
        { "Drzewo", { "Tree", "Baum", "Arbre", "Árbol" } },

        // Menu kontekstowe
        { "Otwórz", { "Open", "Öffnen", "Ouvrir", "Abrir" } },
        { "Szybki podgląd (Spacja)", { "Quick Preview (Space)", "Schnellvorschau (Leertaste)", "Aperçu rapide (Espace)", "Vista rápida (Espacio)" } },
        { "Otwórz za pomocą", { "Open With", "Öffnen mit", "Ouvrir avec", "Abrir con" } },
        { "Spakuj do archiwum...", { "Compress to Archive...", "In Archiv packen...", "Compresser...", "Comprimir en archivo..." } },
        { "Rozpakuj...", { "Extract...", "Entpacken...", "Extraire...", "Extraer..." } },
        { "Podziel plik na części...", { "Split File...", "Datei teilen...", "Diviser le fichier...", "Dividir archivo..." } },
        { "Scal części pliku (.001)...", { "Combine File Parts (.001)...", "Dateiteile zusammenfügen (.001)...", "Assembler les parties (.001)...", "Unir partes de archivo (.001)..." } },
        { "Nowy", { "New", "Neu", "Nouveau", "Nuevo" } },
        { "Otwórz Terminal tutaj", { "Open Terminal Here", "Terminal hier öffnen", "Ouvrir un terminal ici", "Abrir terminal aquí" } },
        { "Przywróć z Kosza", { "Restore from Trash", "Wiederherstellen", "Restaurer", "Restaurar" } },
        { "Usuń trwale", { "Delete Permanently", "Endgültig löschen", "Supprimer définitivement", "Eliminar permanentemente" } },
        { "Usuń trwale (pomiń Kosz)", { "Delete Permanently (Skip Trash)", "Endgültig löschen", "Supprimer définitivement", "Eliminar permanentemente" } },
        { "Opróżnij Kosz", { "Empty Trash", "Papierkorb leeren", "Vider la corbeille", "Vaciar papelera" } }
    };
    return d;
}

inline const char* Tr(const char* plKey)
{
    if (plKey == nullptr) return "";
    const BString& lang = ActiveCode();
    if (lang == "pl") return plKey;

    const auto& d = Dict();
    auto it = d.find(plKey);
    if (it == d.end()) return plKey;

    if (lang == "de") return it->second.de;
    if (lang == "fr") return it->second.fr;
    if (lang == "es") return it->second.es;
    return it->second.en;
}

} // namespace Lang

#define TR(x) Lang::Tr(x)

#endif
