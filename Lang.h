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
        { "Katalog domowy (/boot/home)", { "Home Directory (/boot/home)", "Benutzerverzeichnis (/boot/home)", "Dossier personnel (/boot/home)", "Carpeta personal (/boot/home)" } },
        { "Nowa karta (Ctrl+T)", { "New Tab (Ctrl+T)", "Neuer Tab (Ctrl+T)", "Nouvel onglet (Ctrl+T)", "Nueva pestaña (Ctrl+T)" } },
        { "Nowy folder (F7)", { "New Folder (F7)", "Neuer Ordner (F7)", "Nouveau dossier (F7)", "Nueva carpeta (F7)" } },
        { "Wytnij (Ctrl+X)", { "Cut (Ctrl+X)", "Ausschneiden (Ctrl+X)", "Couper (Ctrl+X)", "Cortar (Ctrl+X)" } },
        { "Kopiuj (Ctrl+C)", { "Copy (Ctrl+C)", "Kopieren (Ctrl+C)", "Copier (Ctrl+C)", "Copiar (Ctrl+C)" } },
        { "Wklej (Ctrl+V)", { "Paste (Ctrl+V)", "Einfügen (Ctrl+V)", "Coller (Ctrl+V)", "Pegar (Ctrl+V)" } },
        { "Tryb dwupanelowy (F3)", { "Dual-Pane Mode (F3)", "Zweifenstermodus (F3)", "Mode double panneau (F3)", "Modo doble panel (F3)" } },
        { "Dodaj bieżący katalog do zakładek", { "Bookmark Current Directory", "Aktuelles Verzeichnis zu Lesezeichen hinzufügen", "Ajouter le dossier aux signets", "Añadir carpeta a marcadores" } },
        { "Zakładki (ulubione foldery)", { "Bookmarks (Favorite Folders)", "Lesezeichen (Favoriten)", "Signets (dossiers favoris)", "Marcadores (carpetas favoritas)" } },
        { "Wstecz (Alt+Lewo)", { "Back (Alt+Left)", "Zurück (Alt+Links)", "Précédent (Alt+Gauche)", "Atrás (Alt+Izquierda)" } },
        { "Dalej (Alt+Prawo)", { "Forward (Alt+Right)", "Vorwärts (Alt+Rechts)", "Suivant (Alt+Droite)", "Adelante (Alt+Derecha)" } },
                { "Wstecz (Alt+Strzałka w lewo)", { "Back (Alt+Left Arrow)", "Zurück (Alt+Pfeil links)", "Précédent (Alt+Flèche gauche)", "Atrás (Alt+Flecha izquierda)" } },
        { "Dalej (Alt+Strzałka w prawo)", { "Forward (Alt+Right Arrow)", "Vorwärts (Alt+Pfeil rechts)", "Suivant (Alt+Flèche droite)", "Adelante (Alt+Flecha derecha)" } },
        { "Odśwież zawartość panelu (Ctrl+R)", { "Refresh Pane Contents (Ctrl+R)", "Panelinhalt aktualisieren (Ctrl+R)", "Actualiser le contenu du panneau (Ctrl+R)", "Actualizar contenido del panel (Ctrl+R)" } },
        { "Katalog nadrzędny (Backspace)", { "Parent Directory (Backspace)", "Übergeordnetes Verzeichnis (Rücktaste)", "Dossier parent (Retour arrière)", "Directorio superior (Retroceso)" } },
        { "Odśwież (Ctrl+R)", { "Refresh (Ctrl+R)", "Aktualisieren (Ctrl+R)", "Actualiser (Ctrl+R)", "Actualizar (Ctrl+R)" } },
        { "Lista szczegółowa (Alt+1)", { "Detailed List (Alt+1)", "Detailansicht (Alt+1)", "Liste détaillée (Alt+1)", "Lista detallada (Alt+1)" } },
        { "Siatka ikon (Alt+2)", { "Icon Grid (Alt+2)", "Symbolansicht (Alt+2)", "Grille d'icônes (Alt+2)", "Cuadrícula de iconos (Alt+2)" } },
        { "Sortowanie zawartości panelu", { "Sort Pane Contents", "Panelinhalt sortieren", "Trier le contenu du panneau", "Ordenar contenido del panel" } },
        { "Ukryj pasek filtrowania (Esc)", { "Hide Filter Bar (Esc)", "Filterleiste ausblenden (Esc)", "Masquer la barre de filtre (Échap)", "Ocultar barra de filtro (Esc)" } },
        { "Nowy folder...", { "New Folder...", "Neuer Ordner...", "Nouveau dossier...", "Nueva carpeta..." } },
        { "Szukaj w systemie (BFS)...", { "Find in BFS...", "In BFS suchen...", "Rechercher dans BFS...", "Buscar en BFS..." } },
        { "Właściwości...", { "Properties...", "Eigenschaften...", "Propriétés...", "Propiedades..." } },
        { "Właściwości", { "Properties", "Eigenschaften", "Propriétés", "Propiedades" } },
        { "Proszę czekać...", { "Please wait...", "Bitte warten...", "Veuillez patienter...", "Por favor espere..." } },
        { "(brak skojarzonych aplikacji)", { "(no associated applications)", "(keine verknüpften Anwendungen)", "(aucune application associée)", "(sin aplicaciones asociadas)" } },
        { "Kopiuj do drugiego panelu (F5)", { "Copy to Other Pane (F5)", "In anderes Panel kopieren (F5)", "Copier vers l'autre panneau (F5)", "Copiar al otro panel (F5)" } },
        { "Przenieś do drugiego panelu (F6)", { "Move to Other Pane (F6)", "In anderes Panel verschieben (F6)", "Déplacer vers l'autre panneau (F6)", "Mover al otro panel (F6)" } },
        { "Wytnij", { "Cut", "Ausschneiden", "Couper", "Cortar" } },
        { "Zmień nazwę...", { "Rename...", "Umbenennen...", "Renommer...", "Renommer..." } },
        { "Przenieś do Kosza", { "Move to Trash", "In den Papierkorb verschieben", "Déplacer vers la corbeille", "Mover a la papelera" } },
        { "Wklej", { "Paste", "Einfügen", "Coller", "Pegar" } },
        { "Nazwa", { "Name", "Name", "Nom", "Nombre" } },
        { "Rozmiar", { "Size", "Größe", "Taille", "Tamaño" } },
        { "Zmodyfikowano", { "Modified", "Geändert", "Modifié", "Modificado" } },
        { "Filtruj:", { "Filter:", "Filter:", "Filtrer :", "Filtrar:" } },
        { "Malejąco", { "Descending", "Absteigend", "Décroissant", "Descendente" } },
        { "Katalogi na początku", { "Folders First", "Ordner zuerst", "Dossiers en premier", "Carpetas primero" } },
        { "Rozmiar ikon siatki", { "Grid Icon Size", "Symbolgröße im Raster", "Taille des icônes de grille", "Tamaño de iconos de cuadrícula" } },
        { "Miejsca", { "Places", "Orte", "Emplacements", "Lugares" } },
        { "Drzewo", { "Tree", "Baum", "Arborescence", "Árbol" } },
        { "[zamontuj]", { "[mount]", "[einhängen]", "[monter]", "[montar]" } },
        { "%s (%s) [zamontuj]", { "%s (%s) [mount]", "%s (%s) [einhängen]", "%s (%s) [monter]", "%s (%s) [montar]" } },
        { "   |   Zaznaczono: %zu (%s%s)", { "   |   Selected: %zu (%s%s)", "   |   Ausgewählt: %zu (%s%s)", "   |   Sélectionnés : %zu (%s%s)", "   |   Seleccionados: %zu (%s%s)" } },
        { "   |   Zaznaczono: %" B_PRId32 " (%s)", { "   |   Selected: %" B_PRId32 " (%s)", "   |   Ausgewählt: %" B_PRId32 " (%s)", "   |   Sélectionnés : %" B_PRId32 " (%s)", "   |   Seleccionados: %" B_PRId32 " (%s)" } },
        { "Elementów: %d (%d folderów, %d plików)", { "Items: %d (%d folders, %d files)", "Elemente: %d (%d Ordner, %d Dateien)", "Éléments : %d (%d dossiers, %d fichiers)", "Elementos: %d (%d carpetas, %d archivos)" } },
        { "Wolne miejsce: %.1f GB z %.1f GB", { "Free space: %.1f GB of %.1f GB", "Freier Speicher: %.1f GB von %.1f GB", "Espace libre : %.1f Go sur %.1f Go", "Espacio libre: %.1f GB de %.1f GB" } },
        { "Wyszukiwanie plików i treści", { "Find Files & Content", "Dateien & Inhalte suchen", "Rechercher fichiers et contenu", "Buscar archivos y contenido" } },
        { "Tryb:", { "Mode:", "Modus:", "Mode :", "Modo:" } },
        { "Nazwa pliku (BFS)", { "File Name (BFS)", "Dateiname (BFS)", "Nom de fichier (BFS)", "Nombre de archivo (BFS)" } },
        { "Tekst wewnątrz plików", { "Text Inside Files", "Text in Dateien", "Texte dans les fichiers", "Texto dentro de archivos" } },
        { "Szukaj:", { "Search:", "Suchen:", "Rechercher :", "Buscar:" } },
        { "Szukaj", { "Search", "Suchen", "Rechercher", "Buscar" } },
        { "W katalogu:", { "In folder:", "Im Ordner:", "Dans le dossier :", "En carpeta:" } },
        { "Uwzględniaj wielkość liter", { "Match case", "Groß-/Kleinschreibung", "Respecter la casse", "Coincidir mayúsculas" } },
        { "Lokalizacja", { "Location", "Ort", "Emplacement", "Ubicación" } },
        { "Dopasowana linia: —", { "Matched line: —", "Gefundene Zeile: —", "Ligne correspondante : —", "Línea coincidente: —" } },
        { "Wpisz fragment nazwy lub tekstu i naciśnij Enter.", { "Enter part of a file name or text and press Enter.", "Teil eines Dateinamens oder Textes eingeben und Enter drücken.", "Saisissez une partie du nom ou du texte et appuyez sur Entrée.", "Escriba parte del nombre o texto y pulse Enter." } },
        { "Pokaż w BeManFM", { "Show in BeManFM", "In BeManFM anzeigen", "Afficher dans BeManFM", "Mostrar en BeManFM" } },
        { "Zamknij", { "Close", "Schließen", "Fermer", "Cerrar" } },
        { "Nazwa:", { "Name:", "Name:", "Nom :", "Nombre:" } },
        { "Lokalizacja:", { "Location:", "Ort:", "Emplacement :", "Ubicación:" } },
        { "Rozmiar:", { "Size:", "Größe:", "Taille :", "Tamaño:" } },
        { "Utworzono:", { "Created:", "Erstellt:", "Créé :", "Creado:" } },
        { "Typ MIME:", { "MIME Type:", "MIME-Typ:", "Type MIME :", "Tipo MIME:" } },
        { "Wykryj", { "Detect", "Erkennen", "Détecter", "Detectar" } },
        { "Otwieraj za pomocą:", { "Open with:", "Öffnen mit:", "Ouvrir avec :", "Abrir con:" } },
        { "(domyślna systemowa)", { "(system default)", "(Systemstandard)", "(par défaut du système)", "(predeterminada del sistema)" } },
        { "Wybierz inną...", { "Choose Other...", "Andere wählen...", "Choisir une autre...", "Elegir otra..." } },
        { "Zastosuj dla wszystkich plików tego typu MIME w systemie", { "Apply to all files of this MIME type system-wide", "Systemweit für alle Dateien dieses MIME-Typs übernehmen", "Appliquer à tous les fichiers de ce type MIME", "Aplicar a todos los archivos de este tipo MIME" } },
        { "Uprawnienia (POSIX):", { "Permissions (POSIX):", "Berechtigungen (POSIX):", "Permissions (POSIX) :", "Permisos (POSIX):" } },
        { "Atrybuty BFS...", { "BFS Attributes...", "BFS-Attribute...", "Attributs BFS...", "Atributos BFS..." } },
        { "Właściciel:", { "Owner:", "Eigentümer:", "Propriétaire :", "Propietario:" } },
        { "Grupa:", { "Group:", "Gruppe:", "Groupe :", "Grupo:" } },
        { "Inni:", { "Others:", "Andere:", "Autres :", "Otros:" } },
        { "Odczyt", { "Read", "Lesen", "Lecture", "Lectura" } },
        { "Zapis", { "Write", "Schreiben", "Écriture", "Escritura" } },
        { "Wykonywanie", { "Execute", "Ausführen", "Exécution", "Ejecución" } },
        { "Zastosuj i zamknij", { "Apply & Close", "Übernehmen & Schließen", "Appliquer et fermer", "Aplicar y cerrar" } },
        { "Anuluj", { "Cancel", "Abbrechen", "Annuler", "Cancelar" } },
        { "Atrybuty BFS", { "BFS Attributes", "BFS-Attribute", "Attributs BFS", "Atributos BFS" } },
        { "Nazwa atrybutu", { "Attribute Name", "Attributname", "Nom de l'attribut", "Nombre del atributo" } },
        { "Typ", { "Type", "Typ", "Type", "Tipo" } },
        { "Wartość", { "Value", "Wert", "Valeur", "Valor" } },
        { "Wartość (tekst):", { "Value (text):", "Wert (Text):", "Valeur (texte) :", "Valor (texto):" } },
        { "Dodaj / Zapisz", { "Add / Save", "Hinzufügen / Speichern", "Ajouter / Enregistrer", "Añadir / Guardar" } },
        { "Usuń zaznaczony", { "Remove Selected", "Ausgewähltes entfernen", "Supprimer la sélection", "Eliminar seleccionado" } },
        { "Folder (%d elementów)", { "Folder (%d items)", "Ordner (%d Elemente)", "Dossier (%d éléments)", "Carpeta (%d elementos)" } },
        { "Nowy folder", { "New Folder", "Neuer Ordner", "Nouveau dossier", "Nueva carpeta" } },
        { "Zmień nazwę", { "Rename", "Umbenennen", "Renommer", "Renombrar" } },
        { "Usuń z zakładek", { "Remove from Bookmarks", "Aus Lesezeichen entfernen", "Supprimer des signets", "Eliminar de marcadores" } },
        { "Właściwości: %s", { "Properties: %s", "Eigenschaften: %s", "Propriétés : %s", "Propiedades: %s" } },
        { "Błąd odczytu", { "Read error", "Lesefehler", "Erreur de lecture", "Error de lectura" } },
        { "Wybierz aplikację dla pliku", { "Choose Application for File", "Anwendung für Datei wählen", "Choisir une application pour le fichier", "Elegir aplicación para el archivo" } },
        { "Wczytywanie zawartości: %s ...", { "Loading contents: %s ...", "Inhalt wird geladen: %s ...", "Chargement du contenu : %s ...", "Cargando contenido: %s ..." } },
        { "Szybki podgląd", { "Quick Preview", "Schnellvorschau", "Aperçu rapide", "Vista rápida" } },
        { "Podgląd: %s", { "Preview: %s", "Vorschau: %s", "Aperçu : %s", "Vista previa: %s" } },
        { "Brak podglądu dla tego typu pliku.\nŚcieżka: %s", { "No preview available for this file type.\nPath: %s", "Keine Vorschau für diesen Dateityp verfügbar.\nPfad: %s", "Aucun aperçu disponible pour ce type de fichier.\nChemin : %s", "No hay vista previa disponible para este tipo de archivo.\nRuta: %s" } },
        { "Otwórz w aplikacji", { "Open in Application", "In Anwendung öffnen", "Ouvrir dans l'application", "Abrir en aplicación" } },
        { "Oba katalogi zawierają identyczne elementy.", { "Both directories contain identical items.", "Beide Verzeichnisse enthalten identische Elemente.", "Les deux dossiers contiennent des éléments identiques.", "Ambos directorios contienen elementos idénticos." } },
        { "Odmontowywanie „%s” — trwa zapisywanie bufora danych na dysk, proszę czekać...", { "Unmounting “%s” — flushing data buffer to disk, please wait...", "„%s“ wird ausgehängt — Datenpuffer wird auf Datenträger geschrieben, bitte warten...", "Démontage de « %s » — écriture du cache sur le disque, veuillez patienter...", "Desmontando «%s» — vaciando búfer de datos al disco, por favor espere..." } },
        { "Nie udało się odmontować wolumenu „%s”.\nUpewnij się, że żaden program nie używa otwartych plików na tym dysku.", { "Failed to unmount volume “%s”.\nMake sure no program is using open files on this drive.", "Volume „%s“ konnte nicht ausgehängt werden.\nStellen Sie sicher, dass kein Programm geöffnete Dateien auf diesem Laufwerk verwendet.", "Impossible de démonter le volume « %s ».\nAssurez-vous qu'aucun programme n'utilise de fichiers ouverts sur ce disque.", "No se pudo desmontar el volumen «%s».\nAsegúrese de que ningún programa esté usando archivos abiertos en esta unidad." } },
        { "Błąd odmontowywania", { "Unmount Error", "Fehler beim Aushängen", "Erreur de démontage", "Error al desmontar" } },
        { "Podane hasło dla archiwum „%s” jest niepoprawne!", { "The password entered for archive “%s” is incorrect!", "Das eingegebene Passwort für das Archiv „%s“ ist falsch!", "Le mot de passe saisi pour l'archive « %s » est incorrect !", "¡La contraseña introducida para el archivo «%s» es incorrecta!" } },
        { "Niepoprawne hasło", { "Incorrect Password", "Falsches Passwort", "Mot de passe incorrect", "Contraseña incorrecta" } },
        { "Operacja na archiwum „%s” zakończyła się błędem.", { "Operation on archive “%s” failed with an error.", "Vorgang für Archiv „%s“ ist mit einem Fehler fehlgeschlagen.", "L'opération sur l'archive « %s » a échoué avec une erreur.", "La operación en el archivo «%s» falló con un error." } },
        { "Błąd archiwum", { "Archive Error", "Archivfehler", "Erreur d'archive", "Error de archivo" } },
        { "Czy na pewno chcesz trwale usunąć całą zawartość Kosza?", { "Are you sure you want to permanently empty the Trash?", "Möchten Sie den Papierkorb wirklich endgültig leeren?", "Voulez-vous vraiment vider définitivement la corbeille ?", "¿Está seguro de que desea vaciar permanentemente la papelera?" } },
        { "Co zrobić z elementem „%s”?", { "What would you like to do with “%s”?", "Was möchten Sie mit „%s“ tun?", "Que voulez-vous faire avec « %s » ?", "¿Qué desea hacer con «%s»?" } },
        { "Co zrobić z zaznaczonymi elementami (%zu)?", { "What would you like to do with the selected items (%zu)?", "Was möchten Sie mit den ausgewählten Elementen (%zu) tun?", "Que voulez-vous faire avec les éléments sélectionnés (%zu) ?", "¿Qué desea hacer con los elementos seleccionados (%zu)?" } },
        { "Czy na pewno chcesz trwale usunąć zaznaczone elementy?", { "Are you sure you want to permanently delete the selected items?", "Möchten Sie die ausgewählten Elemente wirklich endgültig löschen?", "Voulez-vous vraiment supprimer définitivement les éléments sélectionnés ?", "¿Está seguro de que desea eliminar permanentemente los elementos seleccionados?" } },
        { "Pomiń", { "Skip", "Überspringen", "Ignorer", "Omitir" } },
        { "Zmień nazwy", { "Rename", "Umbenennen", "Renommer", "Renombrar" } },
        { "Przenoszenie plików...", { "Moving files...", "Dateien werden verschoben...", "Déplacement des fichiers...", "Moviendo archivos..." } },
        { "Przenoszenie do Kosza...", { "Moving to Trash...", "In den Papierkorb verschieben...", "Déplacement vers la corbeille...", "Moviendo a la papelera..." } },
        { "Usuwanie plików...", { "Deleting files...", "Dateien werden gelöscht...", "Suppression des fichiers...", "Eliminando archivos..." } },
        { "Usuwanie w toku...", { "Deletion in progress...", "Löschvorgang läuft...", "Suppression en cours...", "Eliminación en curso..." } },
        { "Kopiowanie plików...", { "Copying files...", "Dateien werden kopiert...", "Copie des fichiers...", "Copiando archivos..." } },
        { "Przygotowywanie listy plików...", { "Preparing file list...", "Dateiliste wird vorbereitet...", "Préparation de la liste des fichiers...", "Preparando lista de archivos..." } },
        { "Postęp: ", { "Progress: ", "Fortschritt: ", "Progression : ", "Progreso: " } },
        { "%s „%s” już istnieje w katalogu docelowym.\nCzy chcesz %s?", { "%s “%s” already exists in the destination folder.\nDo you want to %s?", "%s „%s“ existiert bereits im Zielordner.\nMöchten Sie %s?", "%s « %s » existe déjà dans le dossier de destination.\nVoulez-vous %s ?", "%s «%s» ya existe en la carpeta de destino.\n¿Desea %s?" } },
        { "scalić katalogi i nadpisać pliki", { "merge folders and overwrite files", "Ordner zusammenführen und Dateien überschreiben", "fusionner les dossiers et écraser les fichiers", "combinar carpetas y sobrescribir archivos" } },
        { "nadpisać istniejący plik", { "overwrite the existing file", "die vorhandene Datei überschreiben", "écraser le fichier existant", "sobrescribir el archivo existente" } },
        { "W katalogu docelowym istnieje już %zu elementów o takich samych nazwach (np. „%s”).\nCo zrobić?", { "%zu items with the same names already exist in the destination folder (e.g., “%s”).\nWhat would you like to do?", "Im Zielordner existieren bereits %zu Elemente mit gleichen Namen (z. B. „%s“).\nWas möchten Sie tun?", "%zu éléments portant le même nom existent déjà dans le dossier de destination (ex. « %s »).\nQue faire ?", "Ya existen %zu elementos con los mismos nombres en la carpeta de destino (p. ej., «%s»).\n¿Qué desea hacer?" } },
        { "  |  %.1f MB/s  |  Pozostało: %d:%02d:%02d", { "  |  %.1f MB/s  |  Remaining: %d:%02d:%02d", "  |  %.1f MB/s  |  Verbleibend: %d:%02d:%02d", "  |  %.1f Mo/s  |  Restant : %d:%02d:%02d", "  |  %.1f MB/s  |  Restante: %d:%02d:%02d" } },
        { "  |  %.1f MB/s  |  Pozostało: %02d:%02d", { "  |  %.1f MB/s  |  Remaining: %02d:%02d", "  |  %.1f MB/s  |  Verbleibend: %02d:%02d", "  |  %.1f Mo/s  |  Restant : %02d:%02d", "  |  %.1f MB/s  |  Restante: %02d:%02d" } },
        { "Utwórz archiwum", { "Create Archive", "Archiv erstellen", "Créer une archive", "Crear archivo" } },
        { "Zabezpiecz hasłem", { "Protect with password", "Mit Passwort schützen", "Protéger par mot de passe", "Proteger con contraseña" } },
        { "Hasło:", { "Password:", "Passwort:", "Mot de passe :", "Contraseña:" } },
        { "Wybrano elementów: %zu", { "Selected items: %zu", "Ausgewählte Elemente: %zu", "Éléments sélectionnés : %zu", "Elementos seleccionados: %zu" } },
        { "Przeglądaj...", { "Browse...", "Durchsuchen...", "Parcourir...", "Examinar..." } },
        { "Utwórz podkatalog o nazwie archiwum", { "Create subfolder named after archive", "Unterordner mit Archivnamen erstellen", "Créer un sous-dossier portant le nom de l'archive", "Crear subcarpeta con el nombre del archivo" } },
        { "To archiwum jest zaszyfrowane — wpisz hasło:", { "This archive is encrypted — enter password:", "Dieses Archiv ist verschlüsselt — Passwort eingeben:", "Cette archive est chiffrée — saisissez le mot de passe :", "Este archivo está cifrado — introduzca la contraseña:" } },
        { "Hasło (opcjonalnie, jeśli archiwum jest zaszyfrowane):", { "Password (optional, if archive is encrypted):", "Passwort (optional, falls Archiv verschlüsselt ist):", "Mot de passe (facultatif, si l'archive est chiffrée) :", "Contraseña (opcional, si el archivo está cifrado):" } },
        { "Podziel plik na części", { "Split File into Parts", "Datei in Teile aufteilen", "Diviser le fichier en parties", "Dividir archivo en partes" } },
        { "Plik źródłowy: %s (%.2f MB)", { "Source file: %s (%.2f MB)", "Quelldatei: %s (%.2f MB)", "Fichier source : %s (%.2f Mo)", "Archivo de origen: %s (%.2f MB)" } },
        { "Rozmiar części (MB):", { "Part size (MB):", "Teilgröße (MB):", "Taille de partie (Mo) :", "Tamaño de parte (MB):" } },
        { "Postęp dzielenia:", { "Splitting progress:", "Aufteilungsfortschritt:", "Progression de la division :", "Progreso de división:" } },
        { "Scal części pliku", { "Combine File Parts", "Dateiteile zusammenfügen", "Assembler les parties du fichier", "Unir partes de archivo" } },
        { "Znaleziono części: %d (łącznie %.2f MB)", { "Parts found: %d (total %.2f MB)", "Gefundene Teile: %d (gesamt %.2f MB)", "Parties trouvées : %d (total %.2f Mo)", "Partes encontradas: %d (total %.2f MB)" } },
        { "Postęp scalania:", { "Combining progress:", "Zusammenfügungsfortschritt:", "Progression de l'assemblage :", "Progreso de unión:" } },
        { "Operacja została przerwana lub wystąpił błąd zapisu.", { "Operation was aborted or a write error occurred.", "Vorgang wurde abgebrochen oder ein Schreibfehler ist aufgetreten.", "L'opération a été interrompue ou une erreur d'écriture s'est produite.", "La operación fue cancelada o ocurrió un error de escritura." } },
        { "%.1f MB/s | Pozostało: %d:%02d:%02d", { "%.1f MB/s | Remaining: %d:%02d:%02d", "%.1f MB/s | Verbleibend: %d:%02d:%02d", "%.1f Mo/s | Restant : %d:%02d:%02d", "%.1f MB/s | Restante: %d:%02d:%02d" } },
        { "%.1f MB/s | Pozostało: %02d:%02d", { "%.1f MB/s | Remaining: %02d:%02d", "%.1f MB/s | Verbleibend: %02d:%02d", "%.1f Mo/s | Restant : %02d:%02d", "%.1f MB/s | Restante: %02d:%02d" } },
        { "Błąd", { "Error", "Fehler", "Erreur", "Error" } },
        { "Podaj dodatni rozmiar części w MB.", { "Enter a positive part size in MB.", "Geben Sie eine positive Teilgröße in MB ein.", "Saisissez une taille de partie positive en Mo.", "Introduzca un tamaño de parte positivo en MB." } },
        { "Zbyt mały rozmiar części (>999 plików).", { "Part size too small (>999 files).", "Teilgröße zu klein (>999 Dateien).", "Taille de partie trop petite (>999 fichiers).", "Tamaño de parte demasiado pequeño (>999 archivos)." } },
        { "Znajdź i zamień (tekst / Regex)", { "Find and Replace (Text / Regex)", "Suchen und Ersetzen (Text / Regex)", "Rechercher et remplacer (Texte / Regex)", "Buscar y reemplazar (Texto / Regex)" } },
        { "Numerowanie (%n = numer, %o = oryginał)", { "Numbering (%n = number, %o = original)", "Nummerierung (%n = Nummer, %o = Original)", "Numérotation (%n = numéro, %o = original)", "Numeración (%n = número, %o = original)" } },
        { "Zmiana wielkości liter", { "Change Case", "Groß-/Kleinschreibung ändern", "Changer la casse", "Cambiar mayúsculas/minúsculas" } },
        { "Cała nazwa z rozszerzeniem", { "Full name including extension", "Vollständiger Name inkl. Erweiterung", "Nom complet avec extension", "Nombre completo con extensión" } },
        { "Zamień na:", { "Replace with:", "Ersetzen durch:", "Remplacer par :", "Reemplazar con:" } },
        { "Wyrażenie regularne (Regex)", { "Regular expression (Regex)", "Regulärer Ausdruck (Regex)", "Expression régulière (Regex)", "Expresión regular (Regex)" } },
        { "Zastąp stary numer na końcu", { "Replace trailing number", "Nachgestellte Nummer ersetzen", "Remplacer le numéro final", "Reemplazar número final" } },
        { "Nowa nazwa (podgląd)", { "New Name (Preview)", "Neuer Name (Vorschau)", "Nouveau nom (Aperçu)", "Nuevo nombre (Vista previa)" } },
        { "Zamień na (puste = wytnij):", { "Replace with (empty = remove):", "Ersetzen durch (leer = entfernen):", "Remplacer par (vide = supprimer) :", "Reemplazar con (vacío = eliminar):" } },
        { "(nieużywane):", { "(unused):", "(unbenutzt):", "(inutilisé) :", "(sin usar):" } },
        { "Pozycja (0 = początek, -1 = koniec):", { "Position (0 = start, -1 = end):", "Position (0 = Anfang, -1 = Ende):", "Position (0 = début, -1 = fin) :", "Posición (0 = inicio, -1 = fin):" } },
        { "Błąd składni wyrażenia regularnego!", { "Regular expression syntax error!", "Syntaxfehler im regulären Ausdruck!", "Erreur de syntaxe dans l'expression régulière !", "¡Error de sintaxis en la expresión regular!" } },
        { "Do zmiany: %d z %zu elementów", { "To rename: %d of %zu items", "Umzubenennen: %d von %zu Elementen", "À renommer : %d sur %zu éléments", "A renombrar: %d de %zu elementos" } },
        { "Własne akcje użytkownika", { "Custom User Actions", "Benutzerdefinierte Aktionen", "Actions personnalisées", "Acciones personalizadas" } },
        { "Usuń", { "Remove", "Entfernen", "Supprimer", "Eliminar" } },
        { "Dla plików", { "For files", "Für Dateien", "Pour les fichiers", "Para archivos" } },
        { "Dla folderów", { "For folders", "Für Ordner", "Pour les dossiers", "Para carpetas" } },
        { "X Usuń z prawego", { "X Delete from right", "X Rechts löschen", "X Supprimer à droite", "X Eliminar de la derecha" } },
        { "= Pomiń", { "= Skip", "= Überspringen", "= Ignorer", "= Omitir" } },
        { "Synchronizacja katalogów", { "Synchronize Directories", "Verzeichnisse synchronisieren", "Synchroniser les dossiers", "Sincronizar directorios" } },
        { "Zmień akcję wiersza", { "Toggle Row Action", "Zeilenaktion umschalten", "Changer l'action de la ligne", "Cambiar acción de fila" } },
        { "Trwa synchronizacja katalogów...", { "Synchronizing directories...", "Verzeichnisse werden synchronisiert...", "Synchronisation des dossiers...", "Sincronizando directorios..." } },
        { "Zakończono synchronizację (wykonano operacji: %d).", { "Synchronization complete (operations performed: %d).", "Synchronisierung abgeschlossen (durchgeführte Vorgänge: %d).", "Synchronisation terminée (opérations effectuées : %d).", "Sincronización completada (operaciones realizadas: %d)." } },
        { "Katalogi są identyczne — brak różnic do synchronizacji.", { "Directories are identical — no differences to sync.", "Verzeichnisse sind identisch — keine Unterschiede.", "Les dossiers sont identiques — aucune différence à synchroniser.", "Los directorios son idénticos — no hay diferencias." } },
        { "Różnic: %d | Zaplanowanych akcji: %d", { "Differences: %d | Planned actions: %d", "Unterschiede: %d | Geplante Aktionen: %d", "Différences : %d | Actions prévues : %d", "Diferencias: %d | Acciones planificadas: %d" } },
        { "Znaleziono w treści: %d plików%s", { "Found in content: %d files%s", "Im Inhalt gefunden: %d Dateien%s", "Trouvé dans le contenu : %d fichiers%s", "Encontrado en contenido: %d archivos%s" } },
        { "Znaleziono: %d elementów%s", { "Found: %d items%s", "Gefunden: %d Elemente%s", "Trouvé : %d éléments%s", "Encontrado: %d elementos%s" } },
        { "Przeszukiwanie zawartości plików...", { "Searching file contents...", "Dateiinhalte werden durchsucht...", "Recherche dans le contenu des fichiers...", "Buscando en el contenido de archivos..." } },
        { "%s (dowiązanie)", { "%s (link)", "%s (Verknüpfung)", "%s (lien)", "%s (enlace)" } },
        { "%s (dowiązanie %d)", { "%s (link %d)", "%s (Verknüpfung %d)", "%s (lien %d)", "%s (enlace %d)" } },
        { "Natywny, lekki menedżer plików dla systemu Haiku (inspirowany PCManFM), oferujący tryb dwupanelowy (F3), karty, drzewo katalogów, szybkie filtrowanie oraz pełną obsługę typów MIME i atrybutów BFS.",
          { "A native, lightweight file manager for Haiku (inspired by PCManFM), featuring dual-pane mode (F3), tabs, directory tree, live filtering, and full MIME type and BFS attribute support.",
            "Ein nativer, schlanker Dateimanager für Haiku (inspiriert von PCManFM) mit Zweifenstermodus (F3), Tabs, Verzeichnisbaum, Schnellfilter sowie voller Unterstützung für MIME-Typen und BFS-Attribute.",
            "Un gestionnaire de fichiers natif et léger pour Haiku (inspiré de PCManFM), offrant un mode double panneau (F3), des onglets, une arborescence, un filtrage rapide et la gestion complète des types MIME et attributs BFS.",
            "Un gestor de archivos nativo y ligero para Haiku (inspirado en PCManFM), con modo de doble panel (F3), pestañas, árbol de directorios, filtrado rápido y soporte completo para tipos MIME y atributos BFS." } },
        { "Skróty klawiszowe:", { "Keyboard Shortcuts:", "Tastenkürzel:", "Raccourcis clavier :", "Atajos de teclado:" } },
        { "  F3 — Tryb dwupanelowy   |   F5 / F6 — Kopiuj / Przenieś między panelami",
          { "  F3 — Dual-pane mode   |   F5 / F6 — Copy / Move between panes",
            "  F3 — Zweifenstermodus   |   F5 / F6 — Kopieren / Verschieben zwischen Panels",
            "  F3 — Mode double panneau   |   F5 / F6 — Copier / Déplacer entre panneaux",
            "  F3 — Modo doble panel   |   F5 / F6 — Copiar / Mover entre paneles" } },
        { "  Ctrl+T / Ctrl+W — Nowa / Zamknij kartę   |   Ctrl+F — Filtruj pliki",
          { "  Ctrl+T / Ctrl+W — New / Close tab   |   Ctrl+F — Filter files",
            "  Ctrl+T / Ctrl+W — Neuer / Tab schließen   |   Ctrl+F — Dateien filtern",
            "  Ctrl+T / Ctrl+W — Nouvel / Fermer onglet   |   Ctrl+F — Filtrer les fichiers",
            "  Ctrl+T / Ctrl+W — Nueva / Cerrar pestaña   |   Ctrl+F — Filtrar archivos" } },
        { "  Alt+I — Właściwości pliku i powiązania MIME   |   Delete — Usuń",
          { "  Alt+I — File properties & MIME associations   |   Delete — Delete",
            "  Alt+I — Dateieigenschaften & MIME-Zuordnungen   |   Entf — Löschen",
            "  Alt+I — Propriétés du fichier et associations MIME   |   Suppr — Supprimer",
            "  Alt+I — Propiedades del archivo y asociaciones MIME   |   Supr — Eliminar" } },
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
