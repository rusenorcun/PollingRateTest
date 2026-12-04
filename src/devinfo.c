/*
 * Polling Rate Test - cihaz tespiti / device identification
 */
#include "app.h"
#include <winioctl.h> /* WIN32_LEAN_AND_MEAN bunu disarida birakir; usbioctl.h icin gerekli */
#include <usbioctl.h>

/* ======================================================================
 *  Cihaz bilgisi
 * ====================================================================== */
typedef struct { USHORT vid; const WCHAR *name; } VendorEntry;
static const VendorEntry kVendors[] = {
    {0x046D, L"Logitech"},      {0x1532, L"Razer"},        {0x1038, L"SteelSeries"},
    {0x1B1C, L"Corsair"},       {0x3367, L"Endgame Gear"}, {0x1AF3, L"ZOWIE"},
    {0x1E7D, L"ROCCAT"},        {0x0B05, L"ASUS"},         {0x045E, L"Microsoft"},
    {0x05AC, L"Apple"},         {0x0951, L"HyperX"},       {0x03F0, L"HP / HyperX"},
    {0x361D, L"Finalmouse"},    {0x17EF, L"Lenovo"},       {0x413C, L"Dell"},
    {0x2516, L"Cooler Master"}, {0x0738, L"Mad Catz"},     {0x2717, L"Xiaomi"},
    {0x3434, L"Keychron"},      {0x1E4E, L"Cubeternet"},   {0x0458, L"Genius (KYE)"},
    {0x046A, L"Cherry"},        {0x04F2, L"Chicony"},      {0x093A, L"PixArt (OEM)"},
    {0x258A, L"SinoWealth (OEM)"}, {0x25A7, L"Areson (OEM)"}, {0x1915, L"Nordic Semiconductor (OEM)"},
    {0x04D9, L"Holtek (OEM)"},  {0x0C45, L"Microdia (OEM)"}, {0x1D57, L"Xenta (OEM)"},
    {0x24AE, L"Rapoo"},         {0x2EA8, L"Fantech"},      {0x0E8F, L"GreenAsia"},
    {0x1BCF, L"Sunplus"},       {0x10C4, L"Silicon Labs (OEM)"}, {0x0461, L"Primax"},
    {0x3938, L"MOSART (OEM)"},  {0x248A, L"Telink (OEM)"}, {0x1EA7, L"SHARKOON / OEM"},
    /* kumanda ureticileri / gamepad vendors (SDL usb_ids.h ile karsilastirildi) */
    {0x054C, L"Sony"},          {0x057E, L"Nintendo"},     {0x2DC8, L"8BitDo"},
    {0x0F0D, L"HORI"},          {0x0E6F, L"PDP"},          {0x24C6, L"PowerA"},
    {0x20D6, L"PowerA"},        {0x3537, L"GameSir"},      {0x0079, L"DragonRise (OEM)"},
    {0x2563, L"ShanWan (OEM)"}, {0x20BC, L"ShanWan (OEM)"}, {0x28DE, L"Valve"},
    {0x044F, L"Thrustmaster"},  {0x146B, L"Nacon"},        {0x3285, L"Nacon"},
    {0x2C22, L"Qanba"},         {0x10F5, L"Turtle Beach"},
    {0x0C12, L"Zeroplus"},      {0x2E24, L"Hyperkin"},     {0x33DF, L"Mayflash"},
    {0x37D7, L"Flydigi"},       {0x358A, L"Backbone"},     {0x9886, L"ASTRO Gaming"},
    {0x1949, L"Amazon"},        {0x18D1, L"Google"},       {0x0955, L"NVIDIA"},
    {0x06A3, L"Saitek"},        {0x12BA, L"Sony (SCEA)"},  {0x1BAD, L"Harmonix"},
    {0x1430, L"RedOctane"},     {0x3958, L"RedOctane"},    {0x3651, L"CRKD"},
    {0x33DD, L"ZUIKI"},         {0x38D2, L"AndGamer"},     {0x162E, L"Joytech"},
    {0x11C9, L"Nacon"},
};

/* ----------------------------------------------------------------------
 *  Kumanda tanima / controller identification
 *
 *  1) Elle secilmis adlar (asagida) - en okunur adlar.
 *  2) SDL'in denetleyici listesinden uretilen tablo (padlist.h, ~560 model).
 *  3) Ikisinde de yoksa: bilinen uretici -> HID urun adi ya da "<Uretici> kumanda",
 *     bilinmeyen uretici -> "Bilinmeyen kumanda". Olcum her durumda yapilir.
 * ---------------------------------------------------------------------- */
#include "padlist.h"

typedef struct { USHORT vid, pid; unsigned char family; const WCHAR *mfg, *name; } PadEntry;
static const PadEntry kPads[] = {
    {0x054C, 0x0CE6, PADT_PS5, L"Sony", L"DualSense Wireless Controller"},
    {0x054C, 0x0DF2, PADT_PS5, L"Sony", L"DualSense Edge Wireless Controller"},
    {0x054C, 0x0E5F, PADT_PS5, L"Sony", L"Access Controller"},
    {0x054C, 0x05C4, PADT_PS4, L"Sony", L"DualShock 4 (CUH-ZCT1)"},
    {0x054C, 0x09CC, PADT_PS4, L"Sony", L"DualShock 4 (CUH-ZCT2)"},
    {0x054C, 0x0BA0, PADT_PS4, L"Sony", L"DualShock 4 USB Wireless Adaptor"},
    {0x054C, 0x0268, PADT_PS3, L"Sony", L"DualShock 3 / Sixaxis"},
    {0x045E, 0x028E, PADT_XBOX360, L"Microsoft", L"Xbox 360 Controller"},
    {0x045E, 0x0719, PADT_XBOX360, L"Microsoft", L"Xbox 360 Wireless Receiver"},
    {0x045E, 0x02D1, PADT_XBOXONE, L"Microsoft", L"Xbox One Controller"},
    {0x045E, 0x02DD, PADT_XBOXONE, L"Microsoft", L"Xbox One Controller"},
    {0x045E, 0x02EA, PADT_XBOXONE, L"Microsoft", L"Xbox One S Controller"},
    {0x045E, 0x02E0, PADT_XBOXONE, L"Microsoft", L"Xbox One S Controller"},
    {0x045E, 0x02FD, PADT_XBOXONE, L"Microsoft", L"Xbox One S Controller"},
    {0x045E, 0x02FF, PADT_XBOXONE, L"Microsoft", L"Xbox Wireless Controller"},
    {0x045E, 0x02E6, PADT_XBOXONE, L"Microsoft", L"Xbox Wireless Controller (adapter)"},
    {0x045E, 0x02FE, PADT_XBOXONE, L"Microsoft", L"Xbox Wireless Controller (adapter)"},
    {0x045E, 0x091E, PADT_XBOXONE, L"Microsoft", L"Xbox Wireless Controller (adapter)"},
    {0x045E, 0x02E3, PADT_XBOXONE, L"Microsoft", L"Xbox Elite Controller"},
    {0x045E, 0x0B00, PADT_XBOXONE, L"Microsoft", L"Xbox Elite Series 2 Controller"},
    {0x045E, 0x0B05, PADT_XBOXONE, L"Microsoft", L"Xbox Elite Series 2 Controller"},
    {0x045E, 0x0B22, PADT_XBOXONE, L"Microsoft", L"Xbox Elite Series 2 Controller"},
    {0x045E, 0x0B12, PADT_XBOXONE, L"Microsoft", L"Xbox Series X|S Controller"},
    {0x045E, 0x0B13, PADT_XBOXONE, L"Microsoft", L"Xbox Series X|S Controller"},
    {0x057E, 0x2009, PADT_SWITCH, L"Nintendo", L"Switch Pro Controller"},
    {0x057E, 0x2006, PADT_SWITCH, L"Nintendo", L"Joy-Con (L)"},
    {0x057E, 0x2007, PADT_SWITCH, L"Nintendo", L"Joy-Con (R)"},
    {0x28DE, 0x1205, PADT_STEAM, L"Valve", L"Steam Deck Controller"},
};

/* Bulursa adi (name) ve aileyi (family) doldurur; mfg yalnizca elle secilmis listede vardir. */
static int LookupPad(USHORT vid, USHORT pid, WCHAR *name, int nameLen, const WCHAR **mfg, int *family) {
    *mfg = NULL;
    for (size_t i = 0; i < sizeof(kPads) / sizeof(kPads[0]); i++)
        if (kPads[i].vid == vid && kPads[i].pid == pid) {
            wcsncpy_s(name, nameLen, kPads[i].name, _TRUNCATE);
            *mfg = kPads[i].mfg;
            *family = kPads[i].family;
            return 1;
        }
    /* padlist.h VID, PID sirali: ikili arama */
    size_t lo = 0, hi = sizeof(kPadList) / sizeof(kPadList[0]);
    unsigned key = ((unsigned)vid << 16) | pid;
    while (lo < hi) {
        size_t mid = (lo + hi) / 2;
        unsigned k = ((unsigned)kPadList[mid].vid << 16) | kPadList[mid].pid;
        if (k == key) {
            const PadListEntry *e = &kPadList[mid];
            *family = e->family;
            name[0] = 0;
            if (e->name) MultiByteToWideChar(CP_UTF8, 0, e->name, -1, name, nameLen);
            name[nameLen - 1] = 0;
            if (!name[0]) {
                static const WCHAR *fam[PADT_COUNT] = {L"", L"Xbox 360", L"Xbox One", L"PS3", L"PS4", L"PS5",
                                                       L"Switch", L"Steam", L""};
                if (fam[e->family][0]) swprintf_s(name, nameLen, Tr(STR_D_COMPAT_FMT), fam[e->family]);
                else return 0;
            }
            return 1;
        }
        if (k < key) lo = mid + 1;
        else hi = mid;
    }
    return 0;
}

int IsPadUsage(USHORT page, USHORT usage) {
    return page == 0x01 && (usage == 0x04 || usage == 0x05 || usage == 0x08);
}

/* HID tanimlayicisindaki giris dugmesi sayisi (Button sayfasi 0x09). */
static int CountPadButtons(HANDLE h) {
    UINT sz = 0;
    if (GetRawInputDeviceInfoW(h, RIDI_PREPARSEDDATA, NULL, &sz) != 0 || sz == 0 || sz > 64 * 1024) return 0;
    PHIDP_PREPARSED_DATA pp = (PHIDP_PREPARSED_DATA)malloc(sz);
    if (!pp) return 0;
    int n = 0;
    if (GetRawInputDeviceInfoW(h, RIDI_PREPARSEDDATA, pp, &sz) != (UINT)-1) {
        HIDP_CAPS caps;
        if (HidP_GetCaps(pp, &caps) == HIDP_STATUS_SUCCESS && caps.NumberInputButtonCaps > 0 &&
            caps.NumberInputButtonCaps <= 64) {
            HIDP_BUTTON_CAPS bc[64];
            USHORT nb = caps.NumberInputButtonCaps;
            if (HidP_GetButtonCaps(HidP_Input, bc, &nb, pp) == HIDP_STATUS_SUCCESS)
                for (USHORT i = 0; i < nb; i++) {
                    if (bc[i].UsagePage != 0x09) continue;
                    if (bc[i].IsRange) n += bc[i].Range.UsageMax - bc[i].Range.UsageMin + 1;
                    else n++;
                }
        }
    }
    free(pp);
    return n > 0 && n < 256 ? n : 0;
}

static const WCHAR *VendorName(USHORT vid) {
    for (size_t i = 0; i < sizeof(kVendors) / sizeof(kVendors[0]); i++)
        if (kVendors[i].vid == vid) return kVendors[i].name;
    return NULL;
}

static void Trim(WCHAR *s) {
    size_t n = wcslen(s);
    while (n > 0 && (s[n - 1] == L' ' || s[n - 1] == L'\t' || s[n - 1] == L'\r' || s[n - 1] == L'\n')) s[--n] = 0;
    size_t i = 0;
    while (s[i] == L' ' || s[i] == L'\t') i++;
    if (i) memmove(s, s + i, (wcslen(s + i) + 1) * sizeof(WCHAR));
}

static int IsGeneric(const WCHAR *s) {
    static const WCHAR *g[] = {
        L"HID-compliant mouse", L"HID uyumlu fare", L"USB Input Device", L"USB Giriş Aygıtı",
        L"USB Composite Device", L"USB Bileşik Aygıt", L"HID-compliant device", L"HID uyumlu aygıt",
        L"HID-compliant vendor-defined device", L"Mouse", L"USB Mouse", L"Generic USB Hub",
        L"HID-compliant game controller", L"HID uyumlu oyun denetleyicisi", L"Game Controller",
        L"Wireless Controller", NULL};
    if (!s || !s[0]) return 1;
    for (int i = 0; g[i]; i++)
        if (_wcsicmp(s, g[i]) == 0) return 1;
    return 0;
}

int ContainsI(const WCHAR *hay, const WCHAR *needle) {
    if (!hay || !needle || !needle[0]) return 0;
    size_t hn = wcslen(hay), nn = wcslen(needle);
    for (size_t i = 0; i + nn <= hn; i++)
        if (_wcsnicmp(hay + i, needle, nn) == 0) return 1;
    return 0;
}

static unsigned ParseHex4(const WCHAR *p, int *ok) {
    unsigned v = 0;
    *ok = 0;
    for (int i = 0; i < 4; i++) {
        WCHAR c = p[i];
        unsigned d;
        if (c >= L'0' && c <= L'9') d = c - L'0';
        else if (c >= L'a' && c <= L'f') d = c - L'a' + 10;
        else if (c >= L'A' && c <= L'F') d = c - L'A' + 10;
        else return 0;
        v = v * 16 + d;
    }
    *ok = 1;
    return v;
}

static const WCHAR *FindI(const WCHAR *hay, const WCHAR *needle) {
    size_t hn = wcslen(hay), nn = wcslen(needle);
    for (size_t i = 0; i + nn <= hn; i++)
        if (_wcsnicmp(hay + i, needle, nn) == 0) return hay + i;
    return NULL;
}

static void ParseIdsFromPath(Dev *d) {
    const WCHAR *p;
    int ok1 = 0, ok2 = 0;
    unsigned v = 0, pp = 0;
    if ((p = FindI(d->path, L"VID_")) != NULL) {
        v = ParseHex4(p + 4, &ok1);
        const WCHAR *q = FindI(p, L"PID_");
        if (q) pp = ParseHex4(q + 4, &ok2);
    } else if ((p = FindI(d->path, L"VID&")) != NULL && wcslen(p) >= 12) {
        /* Bluetooth: _VID&0002046d_PID&b023 (uzunluk kontrolu: dizgi sonunu asma) */
        v = ParseHex4(p + 8, &ok1);
        const WCHAR *q = FindI(p, L"PID&");
        if (q) pp = ParseHex4(q + 4, &ok2);
    }
    if (ok1) {
        d->vid = (USHORT)v;
        d->pid = ok2 ? (USHORT)pp : 0;
        d->hasIds = 1;
    }
}

typedef struct { GUID fmtid; ULONG pid; } MyPropKey;
typedef CONFIGRET(WINAPI *PFN_CM_Get_DevNode_PropertyW)(DEVINST, const void *, ULONG *, PBYTE, PULONG, ULONG);

/* "\\?\HID#VID_xxxx&PID_yyyy#7&abc&0&0000#{guid}" -> "HID\VID_xxxx&PID_yyyy\7&abc&0&0000" */
static int LocateDevNode(const WCHAR *path, DEVINST *dn) {
    if (wcslen(path) < 5) return 0;
    WCHAR id[600];
    wcsncpy_s(id, 600, path + 4, _TRUNCATE);
    WCHAR *last = wcsrchr(id, L'#');
    if (last && last[1] == L'{') *last = 0;
    for (WCHAR *c = id; *c; c++)
        if (*c == L'#') *c = L'\\';
    return CM_Locate_DevNodeW(dn, id, CM_LOCATE_DEVNODE_NORMAL) == CR_SUCCESS ||
           CM_Locate_DevNodeW(dn, id, CM_LOCATE_DEVNODE_PHANTOM) == CR_SUCCESS;
}

/* Bir aygit kimligindeki VID/PID: "VID_045E&PID_0B12" (USB) ya da
 * "VID&02045E_PID&0B13" (Bluetooth: 2 haneli kaynak + 4 haneli VID). */
static int ParseVidPid(const WCHAR *id, USHORT *vid, USHORT *pid) {
    const WCHAR *v = FindI(id, L"VID_"), *q;
    int ok1 = 0, ok2 = 0;
    unsigned a = 0, b = 0;
    if (v) a = ParseHex4(v + 4, &ok1);
    else if ((v = FindI(id, L"VID&")) != NULL && wcslen(v) >= 10) a = ParseHex4(v + 6, &ok1);
    if (!ok1 || (q = FindI(v, L"PID")) == NULL || wcslen(q) < 8) return 0;
    b = ParseHex4(q + 4, &ok2); /* "PID_" ve "PID&" ikisi de 4 karakter */
    if (!ok2) return 0;
    *vid = (USHORT)a;
    *pid = (USHORT)b;
    return 1;
}

/* Xbox protokolundeki (GIP) kumandalar - Microsoft ve lisansli ureticiler
 * (PowerA, PDP, 8BitDo ...) - HID tarafinda sanal bir cihaz olarak gorunur:
 * "HID\VID_045E&PID_02FF&IG_00". Gercek model aygit agacinda ust dugumdedir:
 * ornegin USB\VID_045E&PID_0B12 (Series X|S, kablolu) ya da Xbox Wireless
 * adaptoru. Ilk farkli VID/PID dondurulur. */
static int RealXInputIds(const WCHAR *path, USHORT *vid, USHORT *pid) {
    DEVINST dn;
    if (!LocateDevNode(path, &dn)) return 0;
    for (int level = 0; level < 5; level++) {
        DEVINST parent;
        if (CM_Get_Parent(&parent, dn, 0) != CR_SUCCESS) break;
        dn = parent;
        WCHAR id[400];
        if (CM_Get_Device_IDW(dn, id, 400, 0) != CR_SUCCESS) break;
        USHORT v, p;
        if (!ParseVidPid(id, &v, &p)) continue;
        if (v == 0x045E && p == 0x02FF) continue;
        if (v == 0 && p == 0) continue;
        *vid = v;
        *pid = p;
        return 1;
    }
    return 0;
}

/* ----------------------------------------------------------------------
 *  USB sorgulama siniri / USB polling limit
 *
 *  Cihazin USB tanimlayicisindaki kesme uc noktalari (bInterval) ve hat hizi,
 *  host'un cihazi en sik ne kadar sorgulayabilecegini belirler: Full-Speed
 *  (USB 1.1) cihaz en fazla 1000 Hz, High-Speed cihaz 8000 Hz. Bu, zaman
 *  damgalarindan bagimsiz, kesin bir ust sinirdir. Hub'a USBView'in kullandigi
 *  salt okunur IOCTL ile sorulur; yonetici izni gerekmez. Bluetooth vb.
 *  cihazlarda USB atasi yoktur, sinir bilinmez (0).
 * ---------------------------------------------------------------------- */
static const GUID kGuidUsbHub = {0xf18a0e88, 0xc30c, 0x11d0, {0x88, 0x15, 0x00, 0xa0, 0xc9, 0x06, 0xbe, 0xd8}};

/* Bir USB dugumunun boot protokolu: uyumlu kimlikte "Class_03&SubClass_01&Prot_01"
 * (klavye) ya da "...Prot_02" (fare). Yoksa 0. */
static int BootProtocol(DEVINST dn) {
    WCHAR ids[1024];
    ULONG sz = sizeof(ids) - 2 * sizeof(WCHAR), type = 0;
    memset(ids, 0, sizeof ids);
    if (CM_Get_DevNode_Registry_PropertyW(dn, CM_DRP_COMPATIBLEIDS, &type, ids, &sz, 0) != CR_SUCCESS) return 0;
    for (const WCHAR *s = ids; *s && s < ids + 1022; s += wcslen(s) + 1) {
        if (FindI(s, L"Class_03&SubClass_01&Prot_01")) return DEVFN_KEYBOARD;
        if (FindI(s, L"Class_03&SubClass_01&Prot_02")) return DEVFN_MOUSE;
    }
    return 0;
}

/* Cihazin asil islevi. Fareler makro icin klavye, klavyeler de mouse arayuzu
 * acar; cogu cihaz ikisini de "boot" olarak bildirir (orn. Viper V4 Pro: MI_00
 * fare, MI_02 klavye; Pro Type Ultra: MI_00 klavye, MI_02 fare). Asil islev
 * USB geleneginde ILK arayuzde durur: en kucuk MI numarali boot arayuzu esas
 * alinir. Bilinemezse 0 (cihaz her iki sekmede de gosterilir). */
static int UsbPrimaryFunction(DEVINST usbDev) {
    int bestMi = 1000, fn = 0;
    DEVINST ch;
    if (CM_Get_Child(&ch, usbDev, 0) == CR_SUCCESS) {
        do {
            WCHAR id[400];
            if (CM_Get_Device_IDW(ch, id, 400, 0) != CR_SUCCESS) continue;
            const WCHAR *mi = FindI(id, L"&MI_");
            if (!mi) continue;
            int miNo = (int)wcstol(mi + 4, NULL, 16);
            int p = BootProtocol(ch);
            if (p && miNo < bestMi) { bestMi = miNo; fn = p; }
        } while (CM_Get_Sibling(&ch, ch, 0) == CR_SUCCESS);
    }
    if (!fn) fn = BootProtocol(usbDev); /* tek arayuzlu (composite olmayan) cihaz */
    return fn;
}

static void QueryUsbPoll(Dev *d, const WCHAR *path) {
    d->usbMaxHz = 0;
    d->usbSpeed = 0;
    d->primary = 0;
    DEVINST dn;
    if (!LocateDevNode(path, &dn)) return;
    /* HID -> USB arayuzu (MI_xx) -> USB cihazi (hub portunda, "Port_#nnnn") */
    ULONG port = 0;
    DEVINST usbDev = 0;
    for (int level = 0; level < 6 && !port; level++) {
        DEVINST parent;
        if (CM_Get_Parent(&parent, dn, 0) != CR_SUCCESS) return;
        dn = parent;
        WCHAR id[400];
        if (CM_Get_Device_IDW(dn, id, 400, 0) != CR_SUCCESS) return;
        if (_wcsnicmp(id, L"USB\\", 4) != 0) {
            if (_wcsnicmp(id, L"HID\\", 4) == 0) continue;
            return; /* Bluetooth, ACPI ... */
        }
        if (FindI(id, L"ROOT_HUB")) return;
        WCHAR loc[128];
        ULONG sz = sizeof loc, type = 0;
        loc[0] = 0;
        if (CM_Get_DevNode_Registry_PropertyW(dn, CM_DRP_LOCATION_INFORMATION, &type, loc, &sz, 0) != CR_SUCCESS) continue;
        loc[127] = 0;
        const WCHAR *pp = FindI(loc, L"Port_#");
        if (pp) { port = (ULONG)wcstoul(pp + 6, NULL, 10); usbDev = dn; }
    }
    if (!port || !usbDev) return;
    d->primary = (unsigned char)UsbPrimaryFunction(usbDev);
    DEVINST hub;
    WCHAR hubId[400];
    if (CM_Get_Parent(&hub, usbDev, 0) != CR_SUCCESS || CM_Get_Device_IDW(hub, hubId, 400, 0) != CR_SUCCESS) return;
    ULONG len = 0;
    if (CM_Get_Device_Interface_List_SizeW(&len, (LPGUID)&kGuidUsbHub, hubId, 0) != CR_SUCCESS || len < 2 || len > 4096) return;
    WCHAR *list = (WCHAR *)calloc(len, sizeof(WCHAR));
    if (!list) return;
    if (CM_Get_Device_Interface_ListW((LPGUID)&kGuidUsbHub, hubId, list, len, 0) != CR_SUCCESS || !list[0]) { free(list); return; }
    HANDLE h = CreateFileW(list, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    if (h == INVALID_HANDLE_VALUE)
        h = CreateFileW(list, 0, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    free(list);
    if (h == INVALID_HANDLE_VALUE) return;
    enum { NPIPE = 32 };
    DWORD bufLen = (DWORD)(sizeof(USB_NODE_CONNECTION_INFORMATION_EX) + NPIPE * sizeof(USB_PIPE_INFO));
    BYTE *buf = (BYTE *)calloc(1, bufLen);
    if (buf) {
        DWORD got = 0;
        USB_NODE_CONNECTION_INFORMATION_EX *ci = (USB_NODE_CONNECTION_INFORMATION_EX *)buf;
        ci->ConnectionIndex = port;
        BOOL ok = DeviceIoControl(h, IOCTL_USB_GET_NODE_CONNECTION_INFORMATION_EX, buf, bufLen, buf, bufLen, &got, NULL);
        if (!ok) {
            memset(buf, 0, bufLen);
            ci->ConnectionIndex = port;
            ok = DeviceIoControl(h, IOCTL_USB_GET_NODE_CONNECTION_INFORMATION, buf, bufLen, buf, bufLen, &got, NULL);
        }
        if (ok && ci->DeviceDescriptor.idVendor == d->vid && ci->ConnectionStatus == DeviceConnected) {
            int hs = ci->Speed >= UsbHighSpeed;
            double bestUs = 0;
            for (ULONG i = 0; i < ci->NumberOfOpenPipes && i < NPIPE; i++) {
                const USB_ENDPOINT_DESCRIPTOR *e = &ci->PipeList[i].EndpointDescriptor;
                if ((e->bmAttributes & 3) != 3 || !(e->bEndpointAddress & 0x80)) continue; /* yalnizca kesme IN */
                int bi = e->bInterval ? e->bInterval : 1;
                if (hs && bi > 16) bi = 16;
                double us = hs ? 125.0 * (double)(1u << (bi - 1)) : 1000.0 * bi;
                if (bestUs == 0 || us < bestUs) bestUs = us;
            }
            if (bestUs == 0) {
                /* OpenPipes bos donduyse bile Full-Speed/Low-Speed hat siniri kesindir */
                bestUs = hs ? 125.0 : 1000.0;
            }
            if (bestUs > 0) {
                d->usbMaxHz = (int)(1e6 / bestUs + 0.5);
                d->usbSpeed = (unsigned char)(ci->Speed + 1 > 4 ? 4 : ci->Speed + 1);
            }
        }
        free(buf);
    }
    CloseHandle(h);
}

/* Aygit agacinda HID dugumunden yukari cikarak:
 *  - cihazin yazilimsal (sanal) olup olmadigini: Logitech G HUB'in sanal klavyesi,
 *    SuperDisplay / uzak masaustu gibi suruculerin fare-klavyeleri USB, Bluetooth,
 *    ACPI ya da PCI yerine ROOT\ / SWD\ altinda durur;
 *  - ayni fiziksel cihazin arayuzlerini (MI_00, MI_01&Col02 ...) gruplayan ortak ata
 *    dugumu: USB'de bilesik cihaz dugumu, digerlerinde ilk HID olmayan ata. */
static void QueryTopology(Dev *d, const WCHAR *path) {
    d->isVirtual = 0;
    d->group = 0;
    DEVINST dn;
    if (!LocateDevNode(path, &dn)) return;
    DEVINST firstBus = 0;
    for (int level = 0; level < 10; level++) {
        DEVINST parent;
        if (CM_Get_Parent(&parent, dn, 0) != CR_SUCCESS) break;
        dn = parent;
        WCHAR id[400];
        if (CM_Get_Device_IDW(dn, id, 400, 0) != CR_SUCCESS) break;
        if (_wcsnicmp(id, L"HID\\", 4) == 0) continue;
        if (!firstBus) firstBus = dn;
        if (_wcsnicmp(id, L"USB\\", 4) == 0) {
            if (FindI(id, L"&MI_")) continue;            /* USB arayuzu: bilesik cihaza cik */
            if (!FindI(id, L"ROOT_HUB")) d->group = dn;  /* USB cihaz dugumu */
            break;
        }
        if (_wcsnicmp(id, L"ROOT\\", 5) == 0 || _wcsnicmp(id, L"SWD\\", 4) == 0 || _wcsnicmp(id, L"HTREE\\", 6) == 0) {
            d->isVirtual = 1;
            break;
        }
        if (_wcsnicmp(id, L"BTH", 3) == 0 || _wcsnicmp(id, L"ACPI\\", 5) == 0 || _wcsnicmp(id, L"PCI\\", 4) == 0)
            break; /* gercek veri yolu: Bluetooth, dahili (I2C / PS/2) */
    }
    if (!d->group) d->group = (unsigned long)firstBus;
}

/* Yoldaki arayuz numarasi: "...&MI_01&Col02#..." -> 0x0102 (yoksa 0). */
static unsigned short InterfaceRank(const WCHAR *path) {
    unsigned mi = 0, col = 0;
    const WCHAR *p = FindI(path, L"&MI_");
    if (p) mi = (unsigned)wcstoul(p + 4, NULL, 16) & 0xFF;
    p = FindI(path, L"&Col");
    if (p) col = (unsigned)wcstoul(p + 4, NULL, 16) & 0xFF;
    return (unsigned short)((mi << 8) | col);
}

static int IsXboxWirelessReceiver(USHORT vid, USHORT pid) {
    return vid == 0x045E && (pid == 0x02E6 || pid == 0x02FE || pid == 0x091E || pid == 0x0719);
}

static void BusReportedDesc(const WCHAR *path, WCHAR *out, int outLen) {
    out[0] = 0;
    static PFN_CM_Get_DevNode_PropertyW pGet = NULL;
    static int tried = 0;
    if (!tried) {
        tried = 1;
        HMODULE m = LoadSystemDll(L"cfgmgr32.dll");
        if (m) pGet = (PFN_CM_Get_DevNode_PropertyW)GetProcAddress(m, "CM_Get_DevNode_PropertyW");
    }
    DEVINST dn;
    if (!LocateDevNode(path, &dn)) return;

    static const MyPropKey kBusDesc = {{0x540b947e, 0x8b40, 0x45bc, {0xa8, 0xa2, 0x6a, 0x0b, 0x89, 0x4c, 0xbd, 0xa2}}, 4};
    for (int level = 0; level < 4; level++) {
        WCHAR buf[256];
        buf[0] = 0;
        if (pGet) {
            ULONG type = 0, sz = sizeof(buf);
            if (pGet(dn, &kBusDesc, &type, (PBYTE)buf, &sz, 0) == CR_SUCCESS) {
                buf[255] = 0;
                Trim(buf);
                if (!IsGeneric(buf)) { wcsncpy_s(out, outLen, buf, _TRUNCATE); return; }
            }
        }
        ULONG sz2 = sizeof(buf);
        ULONG t2 = 0;
        if (CM_Get_DevNode_Registry_PropertyW(dn, CM_DRP_FRIENDLYNAME, &t2, buf, &sz2, 0) == CR_SUCCESS) {
            buf[255] = 0;
            Trim(buf);
            if (!IsGeneric(buf)) { wcsncpy_s(out, outLen, buf, _TRUNCATE); return; }
        }
        DEVINST parent;
        if (CM_Get_Parent(&parent, dn, 0) != CR_SUCCESS) break;
        dn = parent;
    }
}

void QueryDevInfo(Dev *d) {
    d->name[0] = d->mfg[0] = d->path[0] = 0;
    wcscpy_s(d->conn, 32, L"—");
    d->buttons = 0;
    if (d->h == NULL) {
        wcscpy_s(d->name, 160, Tr(STR_D_VIRTUAL_NAME));
        wcscpy_s(d->mfg, 128, L"Windows (SendInput)");
        wcscpy_s(d->conn, 32, Tr(STR_D_CONN_VIRTUAL));
        d->isVirtual = 1;
        return;
    }
    UINT sz = 600;
    if (GetRawInputDeviceInfoW(d->h, RIDI_DEVICENAME, d->path, &sz) == (UINT)-1) d->path[0] = 0;
    d->path[599] = 0;
    RID_DEVICE_INFO info;
    memset(&info, 0, sizeof info);
    info.cbSize = sizeof info;
    sz = sizeof info;
    if (GetRawInputDeviceInfoW(d->h, RIDI_DEVICEINFO, &info, &sz) != (UINT)-1) {
        if (info.dwType == RIM_TYPEMOUSE) d->buttons = (int)info.mouse.dwNumberOfButtons;
        else if (info.dwType == RIM_TYPEKEYBOARD) d->buttons = (int)info.keyboard.dwNumberOfKeysTotal;
    }
    if (d->type == RIM_PAD) d->buttons = CountPadButtons(d->h);

    WCHAR p[600];
    wcscpy_s(p, 600, d->path);
    if (p[0] == L'\\' && p[1] == L'?' && p[2] == L'?' && p[3] == L'\\') p[1] = L'\\'; /* \??\ -> \\?\ */

    if (p[0]) {
        HANDLE f = CreateFileW(p, 0, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
        if (f != INVALID_HANDLE_VALUE) {
            HIDD_ATTRIBUTES a;
            memset(&a, 0, sizeof a);
            a.Size = sizeof a;
            if (HidD_GetAttributes(f, &a)) {
                d->vid = a.VendorID;
                d->pid = a.ProductID;
                d->hasIds = 1;
            }
            WCHAR s[256];
            memset(s, 0, sizeof s);
            if (HidD_GetProductString(f, s, sizeof(s) - sizeof(WCHAR))) {
                Trim(s);
                if (!IsGeneric(s)) wcsncpy_s(d->name, 160, s, _TRUNCATE);
            }
            memset(s, 0, sizeof s);
            if (HidD_GetManufacturerString(f, s, sizeof(s) - sizeof(WCHAR))) {
                Trim(s);
                if (s[0]) wcsncpy_s(d->mfg, 128, s, _TRUNCATE);
            }
            CloseHandle(f);
        }
        if (!d->hasIds) ParseIdsFromPath(d);
        if (!d->name[0]) BusReportedDesc(p, d->name, 160);
    }

    /* kumanda: bilinen model > bilinen uretici > "Bilinmeyen kumanda".
     * Ad ne olursa olsun olcum ayni sekilde yapilir. */
    int xboxWireless = 0, knownModel = 0;
    if (d->type == RIM_PAD) {
        d->padType = PADT_UNKNOWN;
        d->padXInput = FindI(d->path, L"IG_") != NULL;
        if (d->hasIds) {
            USHORT rv, rp;
            if (d->vid == 0x045E && d->pid == 0x02FF && p[0] && RealXInputIds(p, &rv, &rp)) {
                d->vid = rv;
                d->pid = rp;
            }
            xboxWireless = IsXboxWirelessReceiver(d->vid, d->pid);
            WCHAR nm[160];
            const WCHAR *pm = NULL;
            int fam = PADT_UNKNOWN;
            if (LookupPad(d->vid, d->pid, nm, 160, &pm, &fam)) {
                wcsncpy_s(d->name, 160, nm, _TRUNCATE);
                if (pm) wcsncpy_s(d->mfg, 128, pm, _TRUNCATE);
                d->padType = (unsigned char)fam;
                knownModel = 1;
            }
        }
        if (d->padType == PADT_UNKNOWN && d->padXInput) d->padType = PADT_XBOX360; /* XInput = Xbox 360 protokolu */
        if (!(d->hasIds && VendorName(d->vid)) && !knownModel) {
            /* bilinmeyen marka: cihazin kendi urun adi varsa parantez icinde */
            WCHAR prod[160];
            wcsncpy_s(prod, 160, d->name, _TRUNCATE);
            if (prod[0]) swprintf_s(d->name, 160, Tr(STR_D_UNKNOWN_PAD_FMT), prod);
            else wcscpy_s(d->name, 160, Tr(STR_D_UNKNOWN_PAD));
        }
    }

    /* uretici */
    const WCHAR *vn = d->hasIds ? VendorName(d->vid) : NULL;
    if (!d->mfg[0] && vn) wcsncpy_s(d->mfg, 128, vn, _TRUNCATE);
    if (!d->mfg[0]) wcscpy_s(d->mfg, 128, Tr(STR_D_UNKNOWN_MFG));

    /* baglanti */
    if (FindI(d->path, L"{00001812-") || FindI(d->path, L"BTHLE")) wcscpy_s(d->conn, 32, L"Bluetooth LE");
    else if (FindI(d->path, L"{00001124-") || FindI(d->path, L"BTHENUM")) wcscpy_s(d->conn, 32, L"Bluetooth");
    else if (FindI(d->path, L"RDP_") || FindI(d->path, L"TERMINPUT")) wcscpy_s(d->conn, 32, Tr(STR_D_CONN_RDP));
    else if (xboxWireless) wcscpy_s(d->conn, 32, Tr(STR_D_CONN_XBOX_WL));
    else if (FindI(d->path, L"HID#VID_")) wcscpy_s(d->conn, 32, L"USB");
    else if (FindI(d->path, L"ACPI") || FindI(d->path, L"PNP0F")) wcscpy_s(d->conn, 32, Tr(STR_D_CONN_PS2));
    else if (FindI(d->path, L"HID#")) wcscpy_s(d->conn, 32, L"HID");
    else wcscpy_s(d->conn, 32, Tr(STR_D_CONN_OTHER));

    /* USB sorgulama siniri (yalnizca USB uzerinden bagli cihazlarda bulunur) */
    if (p[0] && d->hasIds) QueryUsbPoll(d, p);
    /* sanal cihaz mi, hangi fiziksel cihazin hangi arayuzu */
    d->iface = InterfaceRank(d->path);
    if (p[0]) QueryTopology(d, p);
    else { d->isVirtual = 0; d->group = 0; }

    if (!d->name[0]) {
        const WCHAR *kind = d->type == RIM_TYPEKEYBOARD ? Tr(STR_D_KIND_KB)
                          : d->type == RIM_PAD        ? Tr(STR_D_KIND_PAD)
                                                      : Tr(STR_D_KIND_MOUSE);
        if (FindI(d->path, L"RDP_") || FindI(d->path, L"TERMINPUT")) swprintf_s(d->name, 160, Tr(STR_D_RDP_FMT), kind);
        else if (vn) swprintf_s(d->name, 160, L"%s %s", vn, kind);
        else if (d->hasIds) swprintf_s(d->name, 160, L"HID %s %04X:%04X", kind, d->vid, d->pid);
        else if (d->type == RIM_TYPEKEYBOARD && FindI(d->path, L"ACPI")) wcscpy_s(d->name, 160, Tr(STR_D_INTERNAL_KB));
        else swprintf_s(d->name, 160, Tr(STR_D_UNKNOWN_FMT), kind);
    }
}
