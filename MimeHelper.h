#ifndef MIMEHELPER_H
#define MIMEHELPER_H

#include <Entry.h>
#include <MimeType.h>
#include <Node.h>
#include <NodeInfo.h>
#include <Path.h>
#include <String.h>
#include <string.h>

#include <Message.h>
#include <Roster.h>
#include <File.h>
#include <FindDirectory.h>

namespace MimeHelper {

inline void DetectMime(const entry_ref& ref, char* outMime, size_t maxLen)
{
    strlcpy(outMime, "application/octet-stream", maxLen);
    BNode node(&ref);
    BNodeInfo info(&node);
    char buf[B_MIME_TYPE_LENGTH] = "";
    if (info.GetType(buf) == B_OK && strlen(buf) > 0 && strcmp(buf, "application/octet-stream") != 0) {
        strlcpy(outMime, buf, maxLen);
        return;
    }

    BPath path(&ref);
    BMimeType guessed;
    if (path.InitCheck() == B_OK && BMimeType::GuessMimeType(path.Path(), &guessed) == B_OK
        && guessed.Type() != nullptr && strcmp(guessed.Type(), "application/octet-stream") != 0) {
        strlcpy(outMime, guessed.Type(), maxLen);
        return;
    }

    BString name(ref.name);
    name.ToLower();
    if (name.EndsWith(".jpg") || name.EndsWith(".jpeg")) strlcpy(outMime, "image/jpeg", maxLen);
    else if (name.EndsWith(".png")) strlcpy(outMime, "image/png", maxLen);
    else if (name.EndsWith(".webp")) strlcpy(outMime, "image/webp", maxLen);
    else if (name.EndsWith(".gif")) strlcpy(outMime, "image/gif", maxLen);
    else if (name.EndsWith(".svg")) strlcpy(outMime, "image/svg+xml", maxLen);
    else if (name.EndsWith(".txt") || name.EndsWith(".md") || name.EndsWith(".log")) strlcpy(outMime, "text/plain", maxLen);
    else if (name.EndsWith(".cpp") || name.EndsWith(".h") || name.EndsWith(".c")) strlcpy(outMime, "text/x-source-code", maxLen);
    else if (name.EndsWith(".mp3")) strlcpy(outMime, "audio/mpeg", maxLen);
    else if (name.EndsWith(".flac")) strlcpy(outMime, "audio/x-flac", maxLen);
    else if (name.EndsWith(".mp4") || name.EndsWith(".mkv") || name.EndsWith(".avi")) strlcpy(outMime, "video/x-msvideo", maxLen);
    else if (name.EndsWith(".zip") || name.EndsWith(".tar") || name.EndsWith(".xz") || name.EndsWith(".gz")) strlcpy(outMime, "application/zip", maxLen);
    else if (name.EndsWith(".pdf")) strlcpy(outMime, "application/pdf", maxLen);
}

inline bool ReadUserMimePref(const char* mType, char* outSig, size_t maxLen)
{
    if (mType == nullptr || mType[0] == '\0')
        return false;
    BPath mp;
    if (find_directory(B_USER_SETTINGS_DIRECTORY, &mp) != B_OK)
        return false;
    mp.Append("beos_mime");
    mp.Append(mType);
    BFile mf(mp.Path(), B_READ_ONLY);
    if (mf.InitCheck() != B_OK)
        return false;
    memset(outSig, 0, maxLen);
    ssize_t n = mf.ReadAttr("META:PREF_APP", B_MIME_STRING_TYPE, 0, outSig, maxLen - 1);
    if (n > 0) {
        outSig[maxLen - 1] = '\0';
        return strlen(outSig) > 0;
    }
    return false;
}

inline status_t LaunchRef(const entry_ref& ref)
{
    char prefSig[B_MIME_TYPE_LENGTH] = "";
    BNode node(&ref);
    BNodeInfo info(&node);
    if (info.GetPreferredApp(prefSig) != B_OK || strlen(prefSig) == 0) {
        char mimeStr[B_MIME_TYPE_LENGTH];
        DetectMime(ref, mimeStr, sizeof(mimeStr));
        if (!ReadUserMimePref(mimeStr, prefSig, sizeof(prefSig))) {
            BMimeType mime(mimeStr);
            if (mime.GetPreferredApp(prefSig) != B_OK || strlen(prefSig) == 0) {
                BString m(mimeStr);
                int32 slash = m.FindFirst('/');
                if (slash > 0) {
                    BString superStr;
                    m.CopyInto(superStr, 0, slash);
                    if (!ReadUserMimePref(superStr.String(), prefSig, sizeof(prefSig))) {
                        BMimeType super(superStr.String());
                        super.GetPreferredApp(prefSig);
                    }
                }
            }
        }
    }

    if (strlen(prefSig) > 0) {
        BMessage refsMsg(B_REFS_RECEIVED);
        refsMsg.AddRef("refs", &ref);
        status_t prefErr = be_roster->Launch(prefSig, &refsMsg);
        if (prefErr == B_OK || prefErr == B_ALREADY_RUNNING)
            return prefErr;
        BPath path(&ref);
        if (path.InitCheck() == B_OK) {
            const char* args[1] = { path.Path() };
            prefErr = be_roster->Launch(prefSig, 1, (char**)args);
            if (prefErr == B_OK || prefErr == B_ALREADY_RUNNING)
                return prefErr;
        }
    }

    status_t err = be_roster->Launch(&ref);
    if (err == B_OK || err == B_ALREADY_RUNNING)
        return err;

    char mimeStr[B_MIME_TYPE_LENGTH];
    DetectMime(ref, mimeStr, sizeof(mimeStr));
    if (strcmp(mimeStr, "application/octet-stream") == 0)
        return err;

    BMimeType mime(mimeStr);
    char appSig[B_MIME_TYPE_LENGTH] = "";
    if (mime.GetPreferredApp(appSig) != B_OK || strlen(appSig) == 0) {
        BMessage apps;
        if (mime.GetSupportingApps(&apps) == B_OK) {
            const char* firstSig = nullptr;
            if (apps.FindString("applications", 0, &firstSig) == B_OK && firstSig != nullptr)
                strlcpy(appSig, firstSig, sizeof(appSig));
        }
    }

    if (strlen(appSig) > 0) {
        BPath path(&ref);
        if (path.InitCheck() == B_OK) {
            const char* args[1] = { path.Path() };
            status_t launchErr = be_roster->Launch(appSig, 1, (char**)args);
            if (launchErr == B_OK || launchErr == B_ALREADY_RUNNING)
                return launchErr;
        }
        BMessage refsMsg(B_REFS_RECEIVED);
        refsMsg.AddRef("refs", &ref);
        return be_roster->Launch(appSig, &refsMsg);
    }
    return err;
}

} // namespace MimeHelper
#endif
