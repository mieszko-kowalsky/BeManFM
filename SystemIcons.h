#ifndef SYSTEMICONS_H
#define SYSTEMICONS_H

#include <Bitmap.h>
#include <Entry.h>
#include <File.h>
#include <IconUtils.h>
#include <MimeType.h>
#include <NodeInfo.h>
#include <Resources.h>
#include <Roster.h>

namespace SystemIcons {

inline BBitmap* LoadFromTrackerRes(const char* resName, int32 size)
{
    BFile file("/boot/system/lib/libtracker.so", B_READ_ONLY);
    if (file.InitCheck() != B_OK) return nullptr;
    BResources res;
    if (res.SetTo(&file) != B_OK) return nullptr;

    size_t dataSize = 0;
    const void* data = res.LoadResource('VICN', resName, &dataSize);
    if (data == nullptr || dataSize == 0) return nullptr;

    BBitmap* bmp = new BBitmap(BRect(0, 0, size - 1, size - 1), B_RGBA32);
    if (BIconUtils::GetVectorIcon((const uint8*)data, dataSize, bmp) != B_OK) {
        delete bmp;
        return nullptr;
    }
    return bmp;
}

inline BBitmap* LoadFromApp(const char* appSig, int32 size)
{
    entry_ref ref;
    if (be_roster->FindApp(appSig, &ref) != B_OK) return nullptr;
    BBitmap* bmp = new BBitmap(BRect(0, 0, size - 1, size - 1), B_RGBA32);
    if (BNodeInfo::GetTrackerIcon(&ref, bmp, (icon_size)size) != B_OK) {
        delete bmp;
        return nullptr;
    }
    return bmp;
}

inline BBitmap* LoadFromMime(const char* mimeStr, int32 size)
{
    BBitmap* bmp = new BBitmap(BRect(0, 0, size - 1, size - 1), B_RGBA32);
    BMimeType m(mimeStr);
    if (m.GetIcon(bmp, (icon_size)size) != B_OK) {
        delete bmp;
        return nullptr;
    }
    return bmp;
}

inline BBitmap* GetHomeIcon(int32 size)
{
    BBitmap* bmp = LoadFromTrackerRes("R_HomeDirIcon", size);
    if (bmp != nullptr) return bmp;
    return LoadFromMime("application/x-vnd.Be-directory", size);
}

} // namespace SystemIcons
#endif
