#ifndef ARCHIVEHELPER_H
#define ARCHIVEHELPER_H

#include <Directory.h>
#include <Entry.h>
#include <Path.h>
#include <String.h>
#include <unistd.h>
#include <stdlib.h>
#include <vector>

struct ArchiveFormat {
    BString label;
    BString ext;
    BString id;
    bool supportsPassword;
};

namespace ArchiveHelper {

inline bool HasTool(const char* name)
{
    BString p1("/bin/"); p1 << name;
    if (access(p1.String(), X_OK) == 0) return true;
    BString p2("/boot/system/bin/"); p2 << name;
    if (access(p2.String(), X_OK) == 0) return true;
    BString p3("/boot/home/config/non-packaged/bin/"); p3 << name;
    if (access(p3.String(), X_OK) == 0) return true;
    return false;
}

inline std::vector<ArchiveFormat> AvailableFormats()
{
    std::vector<ArchiveFormat> list;
    if (HasTool("zip")) list.push_back({ "ZIP (.zip)", ".zip", "zip", true });
    if (HasTool("7z")) list.push_back({ "7-Zip (.7z)", ".7z", "7z", true });
    if (HasTool("tar")) {
        list.push_back({ "TAR.GZ (.tar.gz)", ".tar.gz", "targz", false });
        if (HasTool("xz")) list.push_back({ "TAR.XZ (.tar.xz)", ".tar.xz", "tarxz", false });
    }
    return list;
}

inline bool IsArchiveFile(const char* fileName)
{
    BString s(fileName);
    s.ToLower();
    return s.EndsWith(".zip") || s.EndsWith(".tar.gz") || s.EndsWith(".tgz")
        || s.EndsWith(".tar.xz") || s.EndsWith(".txz") || s.EndsWith(".tar.bz2")
        || s.EndsWith(".tbz2") || s.EndsWith(".tar") || s.EndsWith(".7z");
}

inline BString ShellEscape(const char* str)
{
    BString out("'");
    for (const char* p = str; *p != '\0'; p++) {
        if (*p == '\'') out << "'\\''";
        else out << *p;
    }
    out << "'";
    return out;
}

inline BString SuggestBaseName(const std::vector<entry_ref>& refs, const entry_ref& destDirRef)
{
    BPath dirPath(&destDirRef);
    BString baseName;
    if (refs.size() == 1) {
        baseName = refs[0].name;
        BEntry e(&refs[0], false);
        if (e.InitCheck() == B_OK && !e.IsDirectory()) {
            int32 dot = baseName.FindLast('.');
            if (dot > 0) baseName.Truncate(dot);
        }
    } else {
        baseName = dirPath.Leaf();
        if (baseName.Length() == 0) baseName = "archiwum";
    }
    return baseName;
}

inline int CreateCustomArchive(const std::vector<entry_ref>& refs, const entry_ref& destDirRef,
                               const char* archiveFileName, const char* formatId,
                               int32 level, const char* password)
{
    if (refs.empty()) return -1;
    BPath dirPath(&destDirRef);
    if (dirPath.InitCheck() != B_OK) return -1;

    BString filesArg;
    for (const auto& r : refs) filesArg << " " << ShellEscape(r.name);

    BString cmd;
    cmd << "cd " << ShellEscape(dirPath.Path()) << " && ";
    BString escOut = ShellEscape(archiveFileName);
    BString fmt(formatId);
    bool hasPass = (password != nullptr && strlen(password) > 0);

    if (fmt == "zip") {
        const char* lvlFlag = (level == 0) ? "-0" : ((level == 2) ? "-9" : "-6");
        cmd << "zip -r -q " << lvlFlag;
        if (hasPass) cmd << " -P " << ShellEscape(password);
        cmd << " " << escOut << filesArg;
    } else if (fmt == "7z") {
        const char* lvlFlag = (level == 0) ? "-mx=0" : ((level == 2) ? "-mx=9" : "-mx=5");
        cmd << "7z a -bd " << lvlFlag;
        if (hasPass) { BString pArg("-p"); pArg << password; cmd << " " << ShellEscape(pArg.String()); }
        cmd << " " << escOut << filesArg << " >/dev/null";
    } else if (fmt == "targz") {
        const char* gzipOpt = (level == 0) ? "GZIP=-1 " : ((level == 2) ? "GZIP=-9 " : "");
        cmd << gzipOpt << "tar -czf " << escOut << filesArg;
    } else if (fmt == "tarxz") {
        const char* xzOpt = (level == 0) ? "XZ_OPT=-0 " : ((level == 2) ? "XZ_OPT=-9 " : "");
        cmd << xzOpt << "tar -cJf " << escOut << filesArg;
    } else return -1;

    return system(cmd.String());
}

inline BString StripArchiveExt(const char* fileName)
{
    BString s(fileName);
    BString low(s);
    low.ToLower();
    const char* exts[] = { ".tar.gz", ".tar.xz", ".tar.bz2", ".tgz", ".txz", ".tbz2", ".zip", ".7z", ".tar", nullptr };
    for (int i = 0; exts[i] != nullptr; i++) {
        if (low.EndsWith(exts[i])) {
            s.Truncate(s.Length() - strlen(exts[i]));
            return s;
        }
    }
    return s;
}

inline bool IsArchiveEncrypted(const entry_ref& archiveRef)
{
    BPath archPath(&archiveRef);
    if (archPath.InitCheck() != B_OK) return false;
    BString escArch = ShellEscape(archPath.Path());
    BString name(archiveRef.name);
    name.ToLower();

    BString cmd;
    if (HasTool("7z") && (name.EndsWith(".7z") || name.EndsWith(".zip"))) {
        cmd << "7z l -slt -p'' " << escArch << " 2>&1";
    } else if (HasTool("unzip") && name.EndsWith(".zip")) {
        cmd << "unzip -Z -v " << escArch << " 2>&1";
    } else {
        return false;
    }

    FILE* fp = popen(cmd.String(), "r");
    if (fp == nullptr) return false;
    bool encrypted = false;
    char buf[512];
    while (fgets(buf, sizeof(buf), fp) != nullptr) {
        BString line(buf);
        if (line.IFindFirst("Encrypted = +") >= 0
            || line.IFindFirst("file security status:           encrypted") >= 0
            || line.IFindFirst("Wrong password") >= 0
            || line.IFindFirst("Can not open encrypted archive") >= 0) {
            encrypted = true;
        }
    }
    int rc = pclose(fp);
    if (rc != 0 && name.EndsWith(".7z")) encrypted = true;
    return encrypted;
}

inline int ExtractArchive(const entry_ref& archiveRef, const char* destDirPath,
                          bool createSubfolder, const char* password)
{
    BPath archPath(&archiveRef);
    if (archPath.InitCheck() != B_OK || destDirPath == nullptr || strlen(destDirPath) == 0)
        return -1;

    BPath finalDir(destDirPath);
    if (createSubfolder)
        finalDir.Append(StripArchiveExt(archiveRef.name).String());

    BString name(archiveRef.name);
    name.ToLower();
    BString escDest = ShellEscape(finalDir.Path());
    BString escArch = ShellEscape(archPath.Path());
    const char* pw = (password != nullptr) ? password : "";

    BString cmd;
    cmd << "mkdir -p " << escDest << " && cd " << escDest << " && ";

    if (name.EndsWith(".zip")) {
        cmd << "unzip -o -P " << ShellEscape(pw) << " " << escArch << " </dev/null 2>&1";
    } else if (name.EndsWith(".7z")) {
        BString pArg("-p"); pArg << pw;
        cmd << "7z x -y " << ShellEscape(pArg.String()) << " " << escArch << " </dev/null 2>&1";
    } else {
        cmd << "tar -xf " << escArch << " </dev/null 2>&1";
    }

    FILE* fp = popen(cmd.String(), "r");
    if (fp == nullptr) return -1;

    bool wrongPw = false;
    char buf[512];
    while (fgets(buf, sizeof(buf), fp) != nullptr) {
        BString line(buf);
        if (line.IFindFirst("Wrong password") >= 0
            || line.IFindFirst("incorrect password") >= 0
            || line.IFindFirst("Data Error in encrypted file") >= 0
            || line.IFindFirst("Can not open encrypted archive") >= 0) {
            wrongPw = true;
        }
    }
    int status = pclose(fp);
    if (status != 0 || wrongPw) {
        if (createSubfolder)
            rmdir(finalDir.Path());
        return wrongPw ? -2 : -1;
    }
    return 0;
}

inline BString ListArchiveContents(const entry_ref& archiveRef)
{
    BPath archPath(&archiveRef);
    if (archPath.InitCheck() != B_OK) return "";
    BString name(archiveRef.name);
    name.ToLower();
    BString escArch = ShellEscape(archPath.Path());
    BString cmd;

    if (name.EndsWith(".hpkg") && HasTool("package")) {
        cmd << "package list " << escArch << " 2>&1";
    } else if (name.EndsWith(".zip")) {
        if (HasTool("unzip")) cmd << "unzip -l " << escArch << " 2>&1";
        else if (HasTool("7z")) cmd << "7z l -p'' " << escArch << " 2>&1";
    } else if (name.EndsWith(".7z")) {
        if (HasTool("7z")) cmd << "7z l -p'' " << escArch << " 2>&1";
    } else if (IsArchiveFile(archiveRef.name) && HasTool("tar")) {
        cmd << "tar -tvf " << escArch << " 2>&1";
    }

    if (cmd.Length() == 0) return "";
    FILE* fp = popen(cmd.String(), "r");
    if (fp == nullptr) return "";

    BString out;
    char buf[512];
    int lines = 0;
    while (fgets(buf, sizeof(buf), fp) != nullptr) {
        out << buf;
        if (++lines >= 1500) {
            out << "\n... (wyświetlono pierwsze 1500 pozycji) ...\n";
            break;
        }
    }
    pclose(fp);
    return out;
}

} // namespace ArchiveHelper
#endif
