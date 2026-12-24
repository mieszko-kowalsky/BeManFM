#include <AppFileInfo.h>
#ifndef PROPERTIESWINDOW_H
#define PROPERTIESWINDOW_H

#include <Window.h>
#include <Bitmap.h>
#include <Button.h>
#include <CheckBox.h>
#include <Clipboard.h>
#include <OS.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <Directory.h>
#include <Entry.h>
#include <File.h>
#include <FilePanel.h>
#include <FindDirectory.h>
#include <LayoutBuilder.h>
#include <MenuField.h>
#include <MimeType.h>
#include <Node.h>
#include <NodeInfo.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <Roster.h>
#include <ColumnListView.h>
#include <ColumnTypes.h>
#include <fs_attr.h>
#include <String.h>
#include <StringView.h>
#include <TextControl.h>
#include <View.h>
#include "IconMenuItem.h"
#include "MimeHelper.h"
#include "Lang.h"
#include <sys/stat.h>
#include <time.h>


namespace BeManHash {

struct MD5Ctx { uint32_t state[4]; uint64_t count; uint8_t buffer[64]; };

inline void MD5Transform(uint32_t state[4], const uint8_t block[64])
{
    static const uint32_t k[64] = {
        0xd76aa478,0xe8c7b756,0x242070db,0xc1bdceee,0xf57c0faf,0x4787c62a,0xa8304613,0xfd469501,
        0x698098d8,0x8b44f7af,0xffff5bb1,0x895cd7be,0x6b901122,0xfd987193,0xa679438e,0x49b40821,
        0xf61e2562,0xc040b340,0x265e5a51,0xe9b6c7aa,0xd62f105d,0x02441453,0xd8a1e681,0xe7d3fbc8,
        0x21e1cde6,0xc33707d6,0xf4d50d87,0x455a14ed,0xa9e3e905,0xfcefa3f8,0x676f02d9,0x8d2a4c8a,
        0xfffa3942,0x8771f681,0x6d9d6122,0xfde5380c,0xa4beea44,0x4bdecfa9,0xf6bb4b60,0xbebfbc70,
        0x289b7ec6,0xeaa127fa,0xd4ef3085,0x04881d05,0xd9d4d039,0xe6db99e5,0x1fa27cf8,0xc4ac5665,
        0xf4292244,0x432aff97,0xab9423a7,0xfc93a039,0x655b59c3,0x8f0ccc92,0xffeff47d,0x85845dd1,
        0x6fa87e4f,0xfe2ce6e0,0xa3014314,0x4e0811a1,0xf7537e82,0xbd3af235,0x2ad7d2bb,0xeb86d391
    };
    static const uint8_t s[64] = {
        7,12,17,22,7,12,17,22,7,12,17,22,7,12,17,22,5,9,14,20,5,9,14,20,5,9,14,20,5,9,14,20,
        4,11,16,23,4,11,16,23,4,11,16,23,4,11,16,23,6,10,15,21,6,10,15,21,6,10,15,21,6,10,15,21
    };
    uint32_t m[16];
    for (int i = 0; i < 16; i++)
        m[i] = (uint32_t)block[i*4] | ((uint32_t)block[i*4+1] << 8) | ((uint32_t)block[i*4+2] << 16) | ((uint32_t)block[i*4+3] << 24);
    uint32_t a = state[0], b = state[1], c = state[2], d = state[3];
    for (int i = 0; i < 64; i++) {
        uint32_t f, g;
        if (i < 16) { f = (b & c) | (~b & d); g = i; }
        else if (i < 32) { f = (d & b) | (~d & c); g = (5 * i + 1) % 16; }
        else if (i < 48) { f = b ^ c ^ d; g = (3 * i + 5) % 16; }
        else { f = c ^ (b | ~d); g = (7 * i) % 16; }
        uint32_t tmp = d; d = c; c = b;
        uint32_t x = a + f + k[i] + m[g];
        b = b + ((x << s[i]) | (x >> (32 - s[i]))); a = tmp;
    }
    state[0] += a; state[1] += b; state[2] += c; state[3] += d;
}

inline void MD5Init(MD5Ctx& ctx) {
    ctx.state[0] = 0x67452301; ctx.state[1] = 0xefcdab89; ctx.state[2] = 0x98badcfe; ctx.state[3] = 0x10325476; ctx.count = 0;
}

inline void MD5Update(MD5Ctx& ctx, const uint8_t* data, size_t len) {
    size_t idx = (size_t)(ctx.count & 63); ctx.count += len; size_t i = 0;
    if (idx > 0 && idx + len >= 64) { memcpy(ctx.buffer + idx, data, 64 - idx); MD5Transform(ctx.state, ctx.buffer); i = 64 - idx; idx = 0; }
    while (i + 64 <= len) { MD5Transform(ctx.state, data + i); i += 64; }
    if (i < len) memcpy(ctx.buffer + idx, data + i, len - i);
}

inline BString MD5Final(MD5Ctx& ctx) {
    uint64_t bits = ctx.count * 8; uint8_t pad = 0x80; MD5Update(ctx, &pad, 1); pad = 0;
    while ((ctx.count & 63) != 56) MD5Update(ctx, &pad, 1);
    uint8_t lb[8]; for (int i = 0; i < 8; i++) lb[i] = (uint8_t)((bits >> (i * 8)) & 0xff);
    MD5Update(ctx, lb, 8); char hex[33];
    for (int i = 0; i < 4; i++)
        snprintf(hex + i*8, 9, "%02x%02x%02x%02x", (unsigned)(ctx.state[i]&0xff), (unsigned)((ctx.state[i]>>8)&0xff), (unsigned)((ctx.state[i]>>16)&0xff), (unsigned)((ctx.state[i]>>24)&0xff));
    return BString(hex);
}

struct SHA256Ctx { uint32_t state[8]; uint64_t count; uint8_t buffer[64]; };

inline void SHA256Transform(uint32_t state[8], const uint8_t block[64])
{
    static const uint32_t k[64] = {
        0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
        0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
        0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
        0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
        0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
        0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
        0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
        0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
    };
    uint32_t w[64];
    for (int i = 0; i < 16; i++)
        w[i] = ((uint32_t)block[i*4] << 24) | ((uint32_t)block[i*4+1] << 16) | ((uint32_t)block[i*4+2] << 8) | (uint32_t)block[i*4+3];
    auto rotr = [](uint32_t x, uint32_t n) { return (x >> n) | (x << (32 - n)); };
    for (int i = 16; i < 64; i++) {
        uint32_t s0 = rotr(w[i-15], 7) ^ rotr(w[i-15], 18) ^ (w[i-15] >> 3);
        uint32_t s1 = rotr(w[i-2], 17) ^ rotr(w[i-2], 19) ^ (w[i-2] >> 10);
        w[i] = w[i-16] + s0 + w[i-7] + s1;
    }
    uint32_t a = state[0], b = state[1], c = state[2], d = state[3], e = state[4], f = state[5], g = state[6], h = state[7];
    for (int i = 0; i < 64; i++) {
        uint32_t S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25), ch = (e & f) ^ (~e & g), t1 = h + S1 + ch + k[i] + w[i];
        uint32_t S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22), maj = (a & b) ^ (a & c) ^ (b & c), t2 = S0 + maj;
        h = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
    }
    state[0] += a; state[1] += b; state[2] += c; state[3] += d; state[4] += e; state[5] += f; state[6] += g; state[7] += h;
}

inline void SHA256Init(SHA256Ctx& ctx) {
    ctx.state[0]=0x6a09e667; ctx.state[1]=0xbb67ae85; ctx.state[2]=0x3c6ef372; ctx.state[3]=0xa54ff53a;
    ctx.state[4]=0x510e527f; ctx.state[5]=0x9b05688c; ctx.state[6]=0x1f83d9ab; ctx.state[7]=0x5be0cd19; ctx.count=0;
}

inline void SHA256Update(SHA256Ctx& ctx, const uint8_t* data, size_t len) {
    size_t idx = (size_t)(ctx.count & 63); ctx.count += len; size_t i = 0;
    if (idx > 0 && idx + len >= 64) { memcpy(ctx.buffer + idx, data, 64 - idx); SHA256Transform(ctx.state, ctx.buffer); i = 64 - idx; idx = 0; }
    while (i + 64 <= len) { SHA256Transform(ctx.state, data + i); i += 64; }
    if (i < len) memcpy(ctx.buffer + idx, data + i, len - i);
}

inline BString SHA256Final(SHA256Ctx& ctx) {
    uint64_t bits = ctx.count * 8; uint8_t pad = 0x80; SHA256Update(ctx, &pad, 1); pad = 0;
    while ((ctx.count & 63) != 56) SHA256Update(ctx, &pad, 1);
    uint8_t lb[8]; for (int i = 0; i < 8; i++) lb[i] = (uint8_t)((bits >> ((7 - i) * 8)) & 0xff);
    SHA256Update(ctx, lb, 8); char hex[65];
    for (int i = 0; i < 8; i++) snprintf(hex + i*8, 9, "%08x", (unsigned)ctx.state[i]);
    return BString(hex);
}
} // namespace BeManHash

class BfsAttrsWindow : public BWindow {
public:
    BfsAttrsWindow(const entry_ref& ref)
        : BWindow(BRect(220, 160, 740, 500), TR("Atrybuty BFS"), B_TITLED_WINDOW, B_CLOSE_ON_ESCAPE),
          fRef(ref)
    {
        BString title;
        title.SetToFormat("Atrybuty BFS: %s", fRef.name);
        SetTitle(title.String());

        fList = new BColumnListView("bfs_list", 0, B_FANCY_BORDER, true);
        fList->SetExplicitMinSize(BSize(480, 180));
        fList->SetSelectionMessage(new BMessage('slat'));
        fList->AddColumn(new BStringColumn(TR("Nazwa atrybutu"), 170, 80, 400, B_TRUNCATE_END), 0);
        fList->AddColumn(new BStringColumn(TR("Typ"), 70, 50, 150, B_ALIGN_LEFT), 1);
        fList->AddColumn(new BStringColumn(TR("Wartość"), 230, 80, 600, B_TRUNCATE_END), 2);

        fAttrName = new BTextControl("aname", TR("Nazwa:"), "", nullptr);
        fAttrVal = new BTextControl("aval", TR("Wartość (tekst):"), "", nullptr);
        BButton* setBtn = new BButton("aset", TR("Dodaj / Zapisz"), new BMessage('svat'));
        fDelBtn = new BButton("adel", TR("Usuń zaznaczony"), new BMessage('dlat'));
        fDelBtn->SetEnabled(false);
        BButton* closeBtn = new BButton("aclose", TR("Zamknij"), new BMessage(B_QUIT_REQUESTED));

        BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING)
            .SetInsets(B_USE_DEFAULT_SPACING)
            .Add(fList, 1.0f)
            .AddGroup(B_HORIZONTAL, B_USE_SMALL_SPACING)
                .Add(fAttrName, 0.45f)
                .Add(fAttrVal, 0.55f)
                .Add(setBtn, 0.0f)
            .End()
            .AddGroup(B_HORIZONTAL)
                .Add(fDelBtn)
                .AddGlue()
                .Add(closeBtn)
            .End()
        .End();

        _Reload();
    }

    virtual void MessageReceived(BMessage* msg)
    {
        if (msg->what == 'slat') {
            BRow* row = fList->CurrentSelection();
            fDelBtn->SetEnabled(row != nullptr);
            if (row != nullptr) {
                BStringField* nf = dynamic_cast<BStringField*>(row->GetField(0));
                BStringField* vf = dynamic_cast<BStringField*>(row->GetField(2));
                if (nf != nullptr) fAttrName->SetText(nf->String());
                if (vf != nullptr && strncmp(vf->String(), "<dane binarne", 13) != 0)
                    fAttrVal->SetText(vf->String());
            }
        } else if (msg->what == 'svat') {
            BString nm(fAttrName->Text()), vl(fAttrVal->Text());
            if (nm.Length() > 0) {
                BNode node(&fRef);
                if (node.InitCheck() == B_OK) {
                    node.WriteAttrString(nm.String(), &vl);
                    _Reload();
                }
            }
        } else if (msg->what == 'dlat') {
            BRow* row = fList->CurrentSelection();
            if (row != nullptr) {
                BStringField* nf = dynamic_cast<BStringField*>(row->GetField(0));
                if (nf != nullptr) {
                    BNode node(&fRef);
                    if (node.InitCheck() == B_OK) {
                        node.RemoveAttr(nf->String());
                        _Reload();
                    }
                }
            }
        } else {
            BWindow::MessageReceived(msg);
        }
    }

private:
    static BString _TypeToString(type_code t)
    {
        if (t == B_STRING_TYPE) return "STRING";
        if (t == B_MIME_STRING_TYPE) return "MIME";
        if (t == B_INT32_TYPE) return "INT32";
        if (t == B_INT64_TYPE) return "INT64";
        if (t == B_BOOL_TYPE) return "BOOL";
        if (t == B_FLOAT_TYPE) return "FLOAT";
        if (t == B_DOUBLE_TYPE) return "DOUBLE";
        char fourcc[5] = {
            (char)((t >> 24) & 0xff), (char)((t >> 16) & 0xff),
            (char)((t >> 8) & 0xff), (char)(t & 0xff), 0
        };
        for (int i = 0; i < 4; i++) if (fourcc[i] < 32 || fourcc[i] > 126) return "RAW";
        return BString(fourcc);
    }

    void _Reload()
    {
        fList->Clear();
        fDelBtn->SetEnabled(false);
        BNode node(&fRef);
        if (node.InitCheck() != B_OK) return;
        char name[B_ATTR_NAME_LENGTH];
        node.RewindAttrs();
        while (node.GetNextAttrName(name) == B_OK) {
            attr_info info;
            if (node.GetAttrInfo(name, &info) != B_OK) continue;
            BString valStr;
            if (info.type == B_STRING_TYPE || info.type == B_MIME_STRING_TYPE) {
                BString s;
                if (node.ReadAttrString(name, &s) == B_OK) valStr = s;
            } else if (info.type == B_INT32_TYPE && info.size == 4) {
                int32 v = 0; node.ReadAttr(name, info.type, 0, &v, 4);
                valStr.SetToFormat("%" B_PRId32, v);
            } else if (info.type == B_INT64_TYPE && info.size == 8) {
                int64 v = 0; node.ReadAttr(name, info.type, 0, &v, 8);
                valStr.SetToFormat("%" B_PRId64, v);
            } else if (info.type == B_BOOL_TYPE && info.size == 1) {
                bool v = false; node.ReadAttr(name, info.type, 0, &v, 1);
                valStr = v ? "true" : "false";
            } else {
                valStr.SetToFormat("<dane binarne: %" B_PRIdOFF " B>", info.size);
            }
            BRow* row = new BRow();
            row->SetField(new BStringField(name), 0);
            row->SetField(new BStringField(_TypeToString(info.type).String()), 1);
            row->SetField(new BStringField(valStr.String()), 2);
            fList->AddRow(row);
        }
    }

    entry_ref fRef;
    BColumnListView* fList;
    BTextControl *fAttrName, *fAttrVal;
    BButton* fDelBtn;
};

class BigIconView : public BView {
public:
    BigIconView(BBitmap* icon)
        : BView("big_icon", B_WILL_DRAW), fIcon(icon)
    {
        SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
        SetExplicitMinSize(BSize(52, 52));
        SetExplicitMaxSize(BSize(52, 52));
    }
    virtual ~BigIconView() { delete fIcon; }
    virtual void Draw(BRect)
    {
        if (fIcon != nullptr) {
            SetDrawingMode(B_OP_ALPHA);
            SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
            DrawBitmap(fIcon, BPoint(2, 2));
            SetDrawingMode(B_OP_COPY);
        }
    }
private:
    BBitmap* fIcon;
};

class PropertiesWindow : public BWindow {
public:
    PropertiesWindow(const entry_ref& ref)
        : BWindow(BRect(200, 150, 650, 560), TR("Właściwości"), B_TITLED_WINDOW,
                  B_NOT_RESIZABLE | B_AUTO_UPDATE_SIZE_LIMITS | B_CLOSE_ON_ESCAPE),
          fRef(ref), fAppPanel(nullptr), fIsFile(false), fCalcHashBtn(nullptr), fMd5Control(nullptr), fSha256Control(nullptr), fCopyMd5Btn(nullptr), fCopyShaBtn(nullptr)
    {
        BEntry entry(&fRef);
        BPath path(&fRef);
        BPath parentPath;
        path.GetParent(&parentPath);

        BBitmap* icon = new BBitmap(BRect(0, 0, 47, 47), B_RGBA32);
        if (BNodeInfo::GetTrackerIcon(&fRef, icon, (icon_size)48) != B_OK) {
            delete icon;
            icon = nullptr;
        }

        fNameControl = new BTextControl("name", TR("Nazwa:"), fRef.name, nullptr);

        BString sizeStr;
        if (entry.IsDirectory()) {
            BDirectory dir(&entry);
            sizeStr.SetToFormat(TR("Folder (%d elementów)"), dir.CountEntries());
        } else {
            fIsFile = true;
            off_t sz = 0;
            entry.GetSize(&sz);
            if (sz < 1024) sizeStr.SetToFormat("%" B_PRIdOFF " B", sz);
            else if (sz < 1024 * 1024) sizeStr.SetToFormat("%.2f KB (%" B_PRIdOFF " B)", sz / 1024.0, sz);
            else sizeStr.SetToFormat("%.2f MB (%" B_PRIdOFF " B)", sz / (1024.0 * 1024.0), sz);
        }

        time_t mtime = 0, crtime = 0;
        entry.GetModificationTime(&mtime);
        entry.GetCreationTime(&crtime);
        char modBuf[64], creBuf[64];
        strftime(modBuf, sizeof(modBuf), "%Y-%m-%d %H:%M:%S", localtime(&mtime));
        strftime(creBuf, sizeof(creBuf), "%Y-%m-%d %H:%M:%S", localtime(&crtime));

        char mimeStr[B_MIME_TYPE_LENGTH];
        MimeHelper::DetectMime(fRef, mimeStr, sizeof(mimeStr));
        fMimeControl = new BTextControl("mime", TR("Typ MIME:"), mimeStr, nullptr);
        BButton* detectBtn = new BButton("detect", TR("Wykryj"), new BMessage('dtct'));

        fAppMenu = new BPopUpMenu(TR("(domyślna systemowa)"));
        fAppMenuField = new BMenuField("app_field", TR("Otwieraj za pomocą:"), fAppMenu);
        _PopulateAppsForMime(mimeStr);
        BButton* chooseAppBtn = new BButton("choose_app", TR("Wybierz inną..."), new BMessage('chap'));
        fApplyGlobalMime = new BCheckBox("global_mime", TR("Zastosuj dla wszystkich plików tego typu MIME w systemie"), nullptr);
        fApplyGlobalMime->SetValue(1);

        struct stat st;
        mode_t perms = 0644;
        if (entry.GetStat(&st) == B_OK) perms = st.st_mode;

        fUR = new BCheckBox("ur", TR("Odczyt"), nullptr); fUR->SetValue((perms & S_IRUSR) ? 1 : 0);
        fUW = new BCheckBox("uw", TR("Zapis"), nullptr);  fUW->SetValue((perms & S_IWUSR) ? 1 : 0);
        fUX = new BCheckBox("ux", TR("Wykonywanie"), nullptr); fUX->SetValue((perms & S_IXUSR) ? 1 : 0);

        fGR = new BCheckBox("gr", TR("Odczyt"), nullptr); fGR->SetValue((perms & S_IRGRP) ? 1 : 0);
        fGW = new BCheckBox("gw", TR("Zapis"), nullptr);  fGW->SetValue((perms & S_IWGRP) ? 1 : 0);
        fGX = new BCheckBox("gx", TR("Wykonywanie"), nullptr); fGX->SetValue((perms & S_IXGRP) ? 1 : 0);

        fOR = new BCheckBox("or", TR("Odczyt"), nullptr); fOR->SetValue((perms & S_IROTH) ? 1 : 0);
        fOW = new BCheckBox("ow", TR("Zapis"), nullptr);  fOW->SetValue((perms & S_IWOTH) ? 1 : 0);
        fOX = new BCheckBox("ox", TR("Wykonywanie"), nullptr); fOX->SetValue((perms & S_IXOTH) ? 1 : 0);

        BButton* cancelBtn = new BButton("cancel", TR("Anuluj"), new BMessage(B_QUIT_REQUESTED));
        BButton* saveBtn = new BButton("save", TR("Zastosuj i zamknij"), new BMessage('save'));
        SetDefaultButton(saveBtn);

        BString title;
        title.SetToFormat(TR("Właściwości: %s"), fRef.name);
        SetTitle(title.String());

        BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING)
            .SetInsets(B_USE_DEFAULT_SPACING)
            .AddGroup(B_HORIZONTAL, B_USE_DEFAULT_SPACING)
                .Add(new BigIconView(icon))
                .Add(fNameControl)
            .End()
            .AddGrid(B_USE_SMALL_SPACING, B_USE_SMALL_SPACING)
                .Add(new BStringView("", TR("Lokalizacja:")), 0, 0)
                .Add(new BStringView("", parentPath.Path()), 1, 0)
                .Add(new BStringView("", TR("Rozmiar:")), 0, 1)
                .Add(new BStringView("", sizeStr.String()), 1, 1)
                .Add(new BStringView("", TR("Utworzono:")), 0, 2)
                .Add(new BStringView("", creBuf), 1, 2)
                .Add(new BStringView("", TR("Zmodyfikowano")), 0, 3)
                .Add(new BStringView("", modBuf), 1, 3)
            .End()
            .AddGroup(B_HORIZONTAL, B_USE_SMALL_SPACING)
                .Add(fMimeControl)
                .Add(detectBtn)
            .End()
            .AddGroup(B_HORIZONTAL, B_USE_SMALL_SPACING)
                .Add(fAppMenuField)
                .Add(chooseAppBtn)
            .End()
            .Add(fApplyGlobalMime)
            .AddGroup(B_HORIZONTAL)
                .Add(new BStringView("", TR("Uprawnienia (POSIX):")))
                .AddGlue()
                .Add(new BButton("bfs_attrs", TR("Atrybuty BFS..."), new BMessage('bfsa')))
            .End()
            .AddGrid(B_USE_SMALL_SPACING, 2)
                .Add(new BStringView("", TR("Właściciel:")), 0, 0)
                .Add(fUR, 1, 0).Add(fUW, 2, 0).Add(fUX, 3, 0)
                .Add(new BStringView("", TR("Grupa:")), 0, 1)
                .Add(fGR, 1, 1).Add(fGW, 2, 1).Add(fGX, 3, 1)
                .Add(new BStringView("", TR("Inni:")), 0, 2)
                .Add(fOR, 1, 2).Add(fOW, 2, 2).Add(fOX, 3, 2)
            .End()
            .AddGroup(B_HORIZONTAL)
                .AddGlue()
                .Add(cancelBtn)
                .Add(saveBtn)
            .End()
        .End();
        if (fIsFile) {
            fCalcHashBtn = new BButton("calc_hash", "Oblicz sumy kontrolne (MD5 / SHA-256)", new BMessage('chsh'));
            fMd5Control = new BTextControl("md5_val", "MD5:", "—", nullptr);
            fMd5Control->TextView()->MakeEditable(false);
            fSha256Control = new BTextControl("sha_val", "SHA-256:", "—", nullptr);
            fSha256Control->TextView()->MakeEditable(false);
            fCopyMd5Btn = new BButton("cp_md5", "Kopiuj", new BMessage('cpmd')); fCopyMd5Btn->SetEnabled(false);
            fCopyShaBtn = new BButton("cp_sha", "Kopiuj", new BMessage('cpsh')); fCopyShaBtn->SetEnabled(false);
            BGroupLayout* root = dynamic_cast<BGroupLayout*>(GetLayout());
            if (root != nullptr) {
                int32 idx = root->CountItems() - 1;
                BView* row1 = BLayoutBuilder::Group<>(B_HORIZONTAL, B_USE_SMALL_SPACING).Add(new BStringView("", "Sumy kontrolne:")).AddGlue().Add(fCalcHashBtn).View();
                BView* row2 = BLayoutBuilder::Group<>(B_HORIZONTAL, B_USE_SMALL_SPACING).Add(fMd5Control).Add(fCopyMd5Btn).View();
                BView* row3 = BLayoutBuilder::Group<>(B_HORIZONTAL, B_USE_SMALL_SPACING).Add(fSha256Control).Add(fCopyShaBtn).View();
                root->AddView(idx, row1); root->AddView(idx + 1, row2); root->AddView(idx + 2, row3);
            }
        }
    }

    virtual ~PropertiesWindow() { delete fAppPanel; }

    virtual void MessageReceived(BMessage* msg)
    {
        if (msg->what == 'bfsa') {
            BfsAttrsWindow* bw = new BfsAttrsWindow(fRef);
            bw->CenterIn(Frame());
            bw->Show();
        } else if (msg->what == 'chsh' && fIsFile) {
            fCalcHashBtn->SetEnabled(false); fMd5Control->SetText("Obliczanie..."); fSha256Control->SetText("Obliczanie...");
            struct Job { BMessenger win; BString path; };
            Job* j = new Job{ BMessenger(this), BString(BPath(&fRef).Path()) };
            thread_id tid = spawn_thread([](void* d) -> int32 {
                Job* job = (Job*)d; FILE* fp = fopen(job->path.String(), "rb");
                BMessage res('hsdn');
                if (fp != nullptr) {
                    BeManHash::MD5Ctx m; BeManHash::SHA256Ctx s; BeManHash::MD5Init(m); BeManHash::SHA256Init(s);
                    uint8_t buf[65536]; size_t n;
                    while ((n = fread(buf, 1, sizeof(buf), fp)) > 0) { BeManHash::MD5Update(m, buf, n); BeManHash::SHA256Update(s, buf, n); }
                    fclose(fp); res.AddBool("ok", true); res.AddString("md5", BeManHash::MD5Final(m).String()); res.AddString("sha", BeManHash::SHA256Final(s).String());
                }
                job->win.SendMessage(&res); delete job; return 0;
            }, "bemanfm_hash", B_LOW_PRIORITY, j);
            if (tid >= 0) resume_thread(tid); else delete j;
        } else if (msg->what == 'hsdn') {
            fCalcHashBtn->SetEnabled(true); bool ok = false;
            if (msg->FindBool("ok", &ok) == B_OK && ok) {
                const char *m = "", *s = ""; msg->FindString("md5", &m); msg->FindString("sha", &s);
                fMd5Control->SetText(m); fSha256Control->SetText(s); fCopyMd5Btn->SetEnabled(true); fCopyShaBtn->SetEnabled(true);
            } else { fMd5Control->SetText(TR("Błąd odczytu")); fSha256Control->SetText(TR("Błąd odczytu")); }
        } else if (msg->what == 'cpmd' || msg->what == 'cpsh') {
            const char* t = (msg->what == 'cpmd') ? fMd5Control->Text() : fSha256Control->Text();
            if (be_clipboard->Lock()) { be_clipboard->Clear(); be_clipboard->Data()->AddData("text/plain", B_MIME_TYPE, t, strlen(t)); be_clipboard->Commit(); be_clipboard->Unlock(); }
        } else if (msg->what == 'slap') {
            const char* sig = nullptr;
            if (msg->FindString("sig", &sig) == B_OK)
                fSelectedSig = sig;
            else
                fSelectedSig = "";
        } else if (msg->what == 'dtct') {
            BPath p(&fRef);
            update_mime_info(p.Path(), false, true, true);
            BNode node(&fRef);
            BNodeInfo info(&node);
            char mimeStr[B_MIME_TYPE_LENGTH];
            if (info.GetType(mimeStr) == B_OK) {
                fMimeControl->SetText(mimeStr);
                _PopulateAppsForMime(mimeStr);
            }
        } else if (msg->what == 'chap') {
            if (fAppPanel == nullptr) {
                entry_ref appsDir;
                get_ref_for_path("/boot/system/apps", &appsDir);
                fAppPanel = new BFilePanel(B_OPEN_PANEL, new BMessenger(this), &appsDir, B_FILE_NODE, false);
                fAppPanel->Window()->SetTitle(TR("Wybierz aplikację dla pliku"));
            }
            fAppPanel->Show();
        } else if (msg->what == B_REFS_RECEIVED) {
            entry_ref appRef;
            if (msg->FindRef("refs", &appRef) == B_OK) {
                BEntry resolved(&appRef, true);
                entry_ref realRef = appRef;
                if (resolved.InitCheck() == B_OK)
                    resolved.GetRef(&realRef);
                BFile appFile(&realRef, B_READ_ONLY);
                BAppFileInfo appInfo(&appFile);
                char sig[B_MIME_TYPE_LENGTH];
                if (appInfo.GetSignature(sig) == B_OK && strlen(sig) > 0) {
                    _AddOrSelectApp(sig, realRef.name, &realRef);
                }
            }
        } else if (msg->what == 'save') {
            BEntry entry(&fRef);
            if (entry.InitCheck() == B_OK) {
                BNode node(&entry);
                BNodeInfo info(&node);
                BString mimeStr(fMimeControl->Text());
                mimeStr.Trim();
                if (mimeStr.Length() > 0)
                    info.SetType(mimeStr.String());

                const char* chosenSig = fSelectedSig.String();
                if (strlen(chosenSig) == 0) {
                    BMenuItem* marked = fAppMenu->FindMarked();
                    if (marked != nullptr && marked->Message() != nullptr)
                        marked->Message()->FindString("sig", &chosenSig);
                }

                if (chosenSig != nullptr && strlen(chosenSig) > 0) {
                    if (fApplyGlobalMime->Value() == B_CONTROL_ON && mimeStr.Length() > 0) {
                        auto applyMimePref = [](const char* mType, const char* appSig) {
                            BMimeType mt(mType);
                            if (mt.InitCheck() == B_OK) {
                                if (!mt.IsInstalled()) mt.Install();
                                mt.SetPreferredApp(appSig);
                            }
                            BPath mp;
                            if (find_directory(B_USER_SETTINGS_DIRECTORY, &mp) == B_OK) {
                                mp.Append("beos_mime");
                                BString rel(mType);
                                int32 slash = rel.FindFirst('/');
                                if (slash > 0) {
                                    BString dirPart;
                                    rel.CopyInto(dirPart, 0, slash);
                                    mp.Append(dirPart.String());
                                    create_directory(mp.Path(), 0755);
                                    mp.Append(rel.String() + slash + 1);
                                } else {
                                    mp.Append(rel.String());
                                }
                                BFile mf(mp.Path(), B_READ_WRITE | B_CREATE_FILE);
                                if (mf.InitCheck() == B_OK)
                                    mf.WriteAttr("META:PREF_APP", B_MIME_STRING_TYPE, 0, appSig, strlen(appSig) + 1);
                            }
                        };
                        applyMimePref(mimeStr.String(), chosenSig);
                        if (mimeStr.ICompare("text/plain") == 0)
                            applyMimePref("text", chosenSig);
                        node.RemoveAttr("BEOS:PREF_APP");
                    } else {
                        info.SetPreferredApp(chosenSig);
                    }
                } else {
                    node.RemoveAttr("BEOS:PREF_APP");
                }

                mode_t newPerms = 0;
                if (fUR->Value()) newPerms |= S_IRUSR;
                if (fUW->Value()) newPerms |= S_IWUSR;
                if (fUX->Value()) newPerms |= S_IXUSR;
                if (fGR->Value()) newPerms |= S_IRGRP;
                if (fGW->Value()) newPerms |= S_IWGRP;
                if (fGX->Value()) newPerms |= S_IXGRP;
                if (fOR->Value()) newPerms |= S_IROTH;
                if (fOW->Value()) newPerms |= S_IWOTH;
                if (fOX->Value()) newPerms |= S_IXOTH;
                entry.SetPermissions(newPerms);

                const char* newName = fNameControl->Text();
                if (strlen(newName) > 0 && strcmp(newName, fRef.name) != 0)
                    entry.Rename(newName);
            }
            PostMessage(B_QUIT_REQUESTED);
        } else {
            BWindow::MessageReceived(msg);
        }
    }

private:
    void _AddOrSelectApp(const char* sig, const char* label, const entry_ref* appRef)
    {
        fSelectedSig = sig;
        for (int32 i = 0; i < fAppMenu->CountItems(); i++) {
            BMenuItem* it = fAppMenu->ItemAt(i);
            if (it == nullptr) continue;
            const char* existingSig = nullptr;
            bool match = (it->Message() != nullptr
                && it->Message()->FindString("sig", &existingSig) == B_OK
                && strcmp(existingSig, sig) == 0);
            it->SetMarked(match);
            if (match) return;
        }
        BMessage* m = new BMessage('slap');
        m->AddString("sig", sig);
        BBitmap* icon = (appRef != nullptr) ? IconMenuItem::IconForRef(*appRef) : nullptr;
        BMenuItem* newItem = new IconMenuItem(label, m, icon);
        fAppMenu->AddItem(newItem);
        newItem->SetTarget(this);
        newItem->SetMarked(true);
        _FitMenuFieldWidth();
    }

    void _PopulateAppsForMime(const char* mimeStr)
    {
        while (fAppMenu->CountItems() > 0)
            delete fAppMenu->RemoveItem((int32)0);

        BMessage* defMsg = new BMessage('slap');
        defMsg->AddString("sig", "");
        BMenuItem* defItem = new BMenuItem(TR("(domyślna systemowa)"), defMsg);
        fAppMenu->AddItem(defItem);
        defItem->SetMarked(true);

        char prefSig[B_MIME_TYPE_LENGTH] = "";
        BNode node(&fRef);
        BNodeInfo info(&node);
        if (info.GetPreferredApp(prefSig) != B_OK || strlen(prefSig) == 0) {
            if (!MimeHelper::ReadUserMimePref(mimeStr, prefSig, sizeof(prefSig))) {
                BMimeType mime(mimeStr);
                if (mime.GetPreferredApp(prefSig) != B_OK || strlen(prefSig) == 0) {
                    BString m(mimeStr);
                    int32 slash = m.FindFirst('/');
                    if (slash > 0) {
                        BString superStr;
                        m.CopyInto(superStr, 0, slash);
                        if (!MimeHelper::ReadUserMimePref(superStr.String(), prefSig, sizeof(prefSig))) {
                            BMimeType super(superStr.String());
                            super.GetPreferredApp(prefSig);
                        }
                    }
                }
            }
        }

        BMimeType mime(mimeStr);
        BMessage apps;
        if (mime.GetSupportingApps(&apps) == B_OK) {
            fAppMenu->AddSeparatorItem();
            const char* sig;
            for (int32 i = 0; apps.FindString("applications", i, &sig) == B_OK; i++) {
                entry_ref appRef;
                if (be_roster->FindApp(sig, &appRef) == B_OK) {
                    BMessage* m = new BMessage('slap');
                    m->AddString("sig", sig);
                    BMenuItem* item = new IconMenuItem(appRef.name, m, IconMenuItem::IconForRef(appRef));
                    fAppMenu->AddItem(item);
                    if (strcmp(sig, prefSig) == 0)
                        item->SetMarked(true);
                }
            }
        }

        if (strlen(prefSig) > 0) {
            entry_ref prefRef;
            if (be_roster->FindApp(prefSig, &prefRef) == B_OK)
                _AddOrSelectApp(prefSig, prefRef.name, &prefRef);
        }
        fSelectedSig = prefSig;
        fAppMenu->SetRadioMode(true);
        fAppMenu->SetTargetForItems(this);
        _FitMenuFieldWidth();
    }

    void _FitMenuFieldWidth()
    {
        if (fAppMenuField == nullptr || fAppMenu == nullptr) return;
        float maxItemW = be_plain_font->StringWidth(TR("(domyślna systemowa)"));
        for (int32 i = 0; i < fAppMenu->CountItems(); i++) {
            BMenuItem* it = fAppMenu->ItemAt(i);
            if (it != nullptr && it->Label() != nullptr) {
                float w = be_plain_font->StringWidth(it->Label()) + 24.0f;
                if (w > maxItemW) maxItemW = w;
            }
        }
        float labelW = be_plain_font->StringWidth(TR("Otwieraj za pomocą:")) + 16.0f;
        float totalW = labelW + maxItemW + 36.0f;
        if (totalW > 460.0f) totalW = 460.0f;
        fAppMenuField->SetExplicitMinSize(BSize(totalW, B_SIZE_UNSET));
        fAppMenuField->SetExplicitMaxSize(BSize(totalW, B_SIZE_UNSET));
    }

    entry_ref fRef;
    BTextControl* fNameControl;
    BTextControl* fMimeControl;
    BPopUpMenu* fAppMenu;
    BString fSelectedSig;
    BMenuField* fAppMenuField;
    BCheckBox* fApplyGlobalMime;
    BFilePanel* fAppPanel;
    BCheckBox *fUR, *fUW, *fUX, *fGR, *fGW, *fGX, *fOR, *fOW, *fOX;
    bool fIsFile; BButton *fCalcHashBtn; BTextControl *fMd5Control, *fSha256Control; BButton *fCopyMd5Btn, *fCopyShaBtn;
};
#endif
