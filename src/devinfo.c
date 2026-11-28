/*
 * Polling Rate Test - cihaz tespiti / device identification
 */
#include "app.h"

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
};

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
        L"HID-compliant vendor-defined device", L"Mouse", L"USB Mouse", L"Generic USB Hub", NULL};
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

static void BusReportedDesc(const WCHAR *path, WCHAR *out, int outLen) {
    out[0] = 0;
    static PFN_CM_Get_DevNode_PropertyW pGet = NULL;
    static int tried = 0;
    if (!tried) {
        tried = 1;
        HMODULE m = LoadSystemDll(L"cfgmgr32.dll");
        if (m) pGet = (PFN_CM_Get_DevNode_PropertyW)GetProcAddress(m, "CM_Get_DevNode_PropertyW");
    }
    /* "\\?\HID#VID_xxxx&PID_yyyy#7&abc&0&0000#{guid}" -> "HID\VID_xxxx&PID_yyyy\7&abc&0&0000" */
    if (wcslen(path) < 5) return;
    WCHAR id[600];
    wcsncpy_s(id, 600, path + 4, _TRUNCATE);
    WCHAR *last = wcsrchr(id, L'#');
    if (last && last[1] == L'{') *last = 0;
    for (WCHAR *c = id; *c; c++)
        if (*c == L'#') *c = L'\\';

    DEVINST dn;
    if (CM_Locate_DevNodeW(&dn, id, CM_LOCATE_DEVNODE_NORMAL) != CR_SUCCESS &&
        CM_Locate_DevNodeW(&dn, id, CM_LOCATE_DEVNODE_PHANTOM) != CR_SUCCESS)
        return;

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

    /* uretici */
    const WCHAR *vn = d->hasIds ? VendorName(d->vid) : NULL;
    if (!d->mfg[0] && vn) wcsncpy_s(d->mfg, 128, vn, _TRUNCATE);
    if (!d->mfg[0]) wcscpy_s(d->mfg, 128, Tr(STR_D_UNKNOWN_MFG));

    /* baglanti */
    if (FindI(d->path, L"{00001812-") || FindI(d->path, L"BTHLE")) wcscpy_s(d->conn, 32, L"Bluetooth LE");
    else if (FindI(d->path, L"{00001124-") || FindI(d->path, L"BTHENUM")) wcscpy_s(d->conn, 32, L"Bluetooth");
    else if (FindI(d->path, L"RDP_") || FindI(d->path, L"TERMINPUT")) wcscpy_s(d->conn, 32, Tr(STR_D_CONN_RDP));
    else if (FindI(d->path, L"HID#VID_")) wcscpy_s(d->conn, 32, L"USB");
    else if (FindI(d->path, L"ACPI") || FindI(d->path, L"PNP0F")) wcscpy_s(d->conn, 32, Tr(STR_D_CONN_PS2));
    else if (FindI(d->path, L"HID#")) wcscpy_s(d->conn, 32, L"HID");
    else wcscpy_s(d->conn, 32, Tr(STR_D_CONN_OTHER));

    if (!d->name[0]) {
        const WCHAR *kind = d->type == RIM_TYPEKEYBOARD ? Tr(STR_D_KIND_KB) : Tr(STR_D_KIND_MOUSE);
        if (FindI(d->path, L"RDP_") || FindI(d->path, L"TERMINPUT")) swprintf_s(d->name, 160, Tr(STR_D_RDP_FMT), kind);
        else if (vn) swprintf_s(d->name, 160, L"%s %s", vn, kind);
        else if (d->hasIds) swprintf_s(d->name, 160, L"HID %s %04X:%04X", kind, d->vid, d->pid);
        else if (d->type == RIM_TYPEKEYBOARD && FindI(d->path, L"ACPI")) wcscpy_s(d->name, 160, Tr(STR_D_INTERNAL_KB));
        else swprintf_s(d->name, 160, Tr(STR_D_UNKNOWN_FMT), kind);
    }
}
