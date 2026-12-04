#ifndef CUSTOMACTIONS_H
#define CUSTOMACTIONS_H

#include <Entry.h>
#include <File.h>
#include <FindDirectory.h>
#include <Message.h>
#include <Path.h>
#include <String.h>
#include <fnmatch.h>
#include <stdlib.h>
#include <vector>

struct CustomAction {
    BString name;
    BString command;
    BString pattern;
    bool forFiles;
    bool forDirs;
};

namespace CustomActions {

inline BString ShellEscape(const char* s)
{
    BString out("'");
    if (s != nullptr) {
        for (const char* p = s; *p != '\0'; p++) {
            if (*p == '\'') out << "'\\''";
            else out << *p;
        }
    }
    out << "'";
    return out;
}

inline std::vector<CustomAction> Load()
{
    std::vector<CustomAction> list;
    BPath path;
    if (find_directory(B_USER_SETTINGS_DIRECTORY, &path) != B_OK) return list;
    path.Append("BeManFM_actions");
    BFile file(path.Path(), B_READ_ONLY);
    if (file.InitCheck() != B_OK) return list;
    BMessage msg;
    if (msg.Unflatten(&file) == B_OK) {
        BString name, cmd, pat;
        bool ff = true, fd = false;
        for (int32 i = 0; msg.FindString("name", i, &name) == B_OK; i++) {
            msg.FindString("cmd", i, &cmd);
            if (msg.FindString("pat", i, &pat) != B_OK || pat.Length() == 0) pat = "*";
            if (msg.FindBool("ff", i, &ff) != B_OK) ff = true;
            if (msg.FindBool("fd", i, &fd) != B_OK) fd = false;
            list.push_back({ name, cmd, pat, ff, fd });
        }
    }
    return list;
}

inline void Save(const std::vector<CustomAction>& list)
{
    BPath path;
    if (find_directory(B_USER_SETTINGS_DIRECTORY, &path) != B_OK) return;
    path.Append("BeManFM_actions");
    BFile file(path.Path(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
    if (file.InitCheck() != B_OK) return;
    BMessage msg('cact');
    for (const auto& a : list) {
        msg.AddString("name", a.name.String());
        msg.AddString("cmd", a.command.String());
        msg.AddString("pat", a.pattern.Length() > 0 ? a.pattern.String() : "*");
        msg.AddBool("ff", a.forFiles);
        msg.AddBool("fd", a.forDirs);
    }
    msg.Flatten(&file);
}

inline bool MatchesPatternList(const char* fileName, const BString& patterns)
{
    if (patterns.Length() == 0 || patterns == "*") return true;
    BString copy(patterns);
    char* saveptr = nullptr;
    char* tok = strtok_r(copy.LockBuffer(0), ";,", &saveptr);
    bool matched = false;
    while (tok != nullptr) {
        while (*tok == ' ') tok++;
        if (*tok != '\0' && fnmatch(tok, fileName, FNM_CASEFOLD) == 0) {
            matched = true;
            break;
        }
        tok = strtok_r(nullptr, ";,", &saveptr);
    }
    copy.UnlockBuffer();
    return matched;
}

inline bool MatchesSelection(const CustomAction& act, const std::vector<entry_ref>& refs, const entry_ref& curDir)
{
    if (refs.empty()) {
        if (!act.forDirs) return false;
        return MatchesPatternList(curDir.name, act.pattern);
    }
    for (const auto& r : refs) {
        BEntry e(&r, true);
        bool isDir = (e.InitCheck() == B_OK && e.IsDirectory());
        if (isDir && !act.forDirs) return false;
        if (!isDir && !act.forFiles) return false;
        if (!MatchesPatternList(r.name, act.pattern)) return false;
    }
    return true;
}

inline void Execute(const CustomAction& act, const std::vector<entry_ref>& refs, const entry_ref& curDir)
{
    BPath dirPath(&curDir);
    BString escDir = ShellEscape(dirPath.Path());
    BString firstFile = refs.empty() ? escDir : ShellEscape(BPath(&refs[0]).Path());
    BString firstName = refs.empty() ? ShellEscape(curDir.name) : ShellEscape(refs[0].name);
    BString allFiles;
    if (refs.empty()) {
        allFiles = escDir;
    } else {
        for (size_t i = 0; i < refs.size(); i++) {
            if (i > 0) allFiles << " ";
            allFiles << ShellEscape(BPath(&refs[i]).Path());
        }
    }

    BString cmd(act.command);
    cmd.ReplaceAll("%F", allFiles.String());
    cmd.ReplaceAll("%f", firstFile.String());
    cmd.ReplaceAll("%n", firstName.String());
    cmd.ReplaceAll("%d", escDir.String());

    BString fullCmd;
    fullCmd.SetToFormat("cd %s && (%s) &", escDir.String(), cmd.String());
    int rc = system(fullCmd.String());
    (void)rc;
}

} // namespace CustomActions
#endif
