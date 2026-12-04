#ifndef FILEOPS_H
#define FILEOPS_H

#include <Directory.h>
#include <Entry.h>
#include <File.h>
#include <FindDirectory.h>
#include <Node.h>
#include <Path.h>
#include <String.h>
#include <fs_attr.h>
#include <stdio.h>
#include <stdlib.h>

namespace FileOps {

inline bool IsSameOrSubdir(const entry_ref& srcRef, const entry_ref& destDirRef)
{
    BPath srcPath(&srcRef);
    BPath dstPath(&destDirRef);
    if (srcPath.InitCheck() != B_OK || dstPath.InitCheck() != B_OK) return false;
    BString s(srcPath.Path());
    BString d(dstPath.Path());
    if (s == d) return true;
    s << "/";
    return d.StartsWith(s);
}

inline bool IsInTrash(const entry_ref& ref)
{
    BPath trashPath, itemPath(&ref);
    if (find_directory(B_TRASH_DIRECTORY, &trashPath) != B_OK) return false;
    BString tStr(trashPath.Path());
    BString iStr(itemPath.Path());
    return (iStr == tStr || iStr.StartsWith(tStr << "/"));
}

inline void CopyAttributes(BNode& src, BNode& dst)
{
    char attrName[B_ATTR_NAME_LENGTH];
    src.RewindAttrs();
    while (src.GetNextAttrName(attrName) == B_OK) {
        attr_info info;
        if (src.GetAttrInfo(attrName, &info) == B_OK && info.size >= 0 && info.size < 1024 * 1024) {
            void* buf = malloc(info.size > 0 ? info.size : 1);
            if (buf != nullptr) {
                ssize_t r = src.ReadAttr(attrName, info.type, 0, buf, info.size);
                if (r >= 0) dst.WriteAttr(attrName, info.type, 0, buf, r);
                free(buf);
            }
        }
    }
}

inline status_t CopyEntry(const entry_ref& srcRef, const entry_ref& destDirRef)
{
    BEntry srcEntry(&srcRef, false);
    if (srcEntry.InitCheck() != B_OK) return B_ENTRY_NOT_FOUND;

    BDirectory destDir(&destDirRef);
    if (destDir.InitCheck() != B_OK) return B_BAD_VALUE;

    // Blokada kopiowania folderu do samego siebie lub podkatalogu
    if (srcEntry.IsDirectory() && IsSameOrSubdir(srcRef, destDirRef))
        return B_BAD_VALUE;

    BString destName(srcRef.name);
    if (destDir.Contains(destName.String())) {
        BString base(destName), ext("");
        int32 dot = base.FindLast('.');
        if (!srcEntry.IsDirectory() && dot > 0) {
            destName.CopyInto(base, 0, dot);
            destName.CopyInto(ext, dot, destName.Length() - dot);
        }
        int32 n = 2;
        do {
            destName.SetToFormat("%s (kopia %" B_PRId32 ")%s", base.String(), n++, ext.String());
        } while (destDir.Contains(destName.String()));
    }

    if (srcEntry.IsDirectory()) {
        BDirectory newDir;
        status_t err = destDir.CreateDirectory(destName.String(), &newDir);
        if (err != B_OK) return err;
        BNode sNode(&srcEntry);
        CopyAttributes(sNode, newDir);

        entry_ref newDirRef;
        BEntry newDirEntry(&destDir, destName.String());
        newDirEntry.GetRef(&newDirRef);

        BDirectory srcDir(&srcEntry);
        BEntry child;
        while (srcDir.GetNextEntry(&child) == B_OK) {
            entry_ref childRef;
            if (child.GetRef(&childRef) == B_OK)
                CopyEntry(childRef, newDirRef);
        }
        return B_OK;
    } else {
        BFile srcFile(&srcEntry, B_READ_ONLY);
        if (srcFile.InitCheck() != B_OK) return srcFile.InitCheck();

        BString tmpName;
        tmpName.SetToFormat(".bemanfm_cp_%d_%s", (int)rand(), destName.String());

        BFile dstFile(&destDir, tmpName.String(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
        if (dstFile.InitCheck() != B_OK) return dstFile.InitCheck();

        const size_t kBufSize = 65536;
        char* buf = new char[kBufSize];
        ssize_t bytesRead;
        while ((bytesRead = srcFile.Read(buf, kBufSize)) > 0) {
            dstFile.Write(buf, bytesRead);
        }
        delete[] buf;

        CopyAttributes(srcFile, dstFile);
        dstFile.Unset();

        BEntry tmpEntry(&destDir, tmpName.String());
        return tmpEntry.Rename(destName.String(), true);
    }
}

inline status_t RemoveRecursive(const entry_ref& ref)
{
    BEntry entry(&ref, false);
    if (entry.InitCheck() != B_OK) return B_ENTRY_NOT_FOUND;
    if (entry.IsDirectory()) {
        BDirectory dir(&entry);
        BEntry child;
        while (dir.GetNextEntry(&child) == B_OK) {
            entry_ref childRef;
            if (child.GetRef(&childRef) == B_OK)
                RemoveRecursive(childRef);
        }
    }
    return entry.Remove();
}

inline status_t MoveEntry(const entry_ref& srcRef, const entry_ref& destDirRef)
{
    BEntry srcEntry(&srcRef, false);
    if (srcEntry.InitCheck() != B_OK) return B_ENTRY_NOT_FOUND;

    if (srcEntry.IsDirectory() && IsSameOrSubdir(srcRef, destDirRef))
        return B_BAD_VALUE;

    BDirectory destDir(&destDirRef);
    if (destDir.InitCheck() != B_OK) return B_BAD_VALUE;

    if (!destDir.Contains(srcRef.name)) {
        if (srcEntry.MoveTo(&destDir) == B_OK) return B_OK;
    }
    status_t err = CopyEntry(srcRef, destDirRef);
    if (err == B_OK) return RemoveRecursive(srcRef);
    return err;
}

inline status_t MoveToTrash(const entry_ref& srcRef)
{
    BPath trashPath;
    if (find_directory(B_TRASH_DIRECTORY, &trashPath, true) != B_OK) return B_ERROR;
    entry_ref trashRef;
    if (get_ref_for_path(trashPath.Path(), &trashRef) != B_OK) return B_ERROR;
    BPath origPath(&srcRef);
    BEntry entry(&srcRef, false);
    if (entry.InitCheck() == B_OK) {
        BNode node(&entry);
        BString pStr(origPath.Path());
        node.WriteAttrString("_trk/original_path", &pStr);
    }
    return MoveEntry(srcRef, trashRef);
}

inline status_t RestoreFromTrash(const entry_ref& trashItemRef)
{
    BEntry entry(&trashItemRef, false);
    if (entry.InitCheck() != B_OK) return B_ENTRY_NOT_FOUND;
    BNode node(&entry);
    BString origPathStr;
    if (node.ReadAttrString("_trk/original_path", &origPathStr) != B_OK || origPathStr.Length() == 0)
        return B_NAME_NOT_FOUND;
    BPath origPath(origPathStr.String()), parentPath;
    if (origPath.GetParent(&parentPath) != B_OK) return B_ERROR;
    entry_ref parentRef;
    if (get_ref_for_path(parentPath.Path(), &parentRef) != B_OK) return B_ERROR;
    node.RemoveAttr("_trk/original_path");
    return MoveEntry(trashItemRef, parentRef);
}

inline status_t CopyFromTemplate(const entry_ref& tplRef, const entry_ref& destDirRef, BString& outCreatedName)
{
    BDirectory destDir(&destDirRef);
    if (destDir.InitCheck() != B_OK) return B_ERROR;
    BString baseName(tplRef.name);
    BString candidate(baseName);
    int32 counter = 2;
    while (destDir.Contains(candidate.String())) {
        candidate.SetToFormat("%s %" B_PRId32, baseName.String(), counter++);
    }
    status_t err = CopyEntry(tplRef, destDirRef);
    if (err == B_OK) {
        if (candidate != baseName) {
            BEntry created(&destDir, baseName.String());
            if (created.InitCheck() == B_OK) created.Rename(candidate.String());
        }
        outCreatedName = candidate;
    }
    return err;
}

} // namespace FileOps
#endif
