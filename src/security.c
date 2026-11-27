/*
 * Polling Rate Test - DLL guvenligi / secure DLL loading
 */
#include "app.h"

/* DLL'leri yalnizca System32'den yukle (DLL planting / hijacking korumasi).
 * Exe ornegin Indirilenler klasorundeyken oraya birakilmis sahte bir
 * hid.dll / dwmapi.dll'in yuklenmesini engeller. */
HMODULE LoadSystemDll(const WCHAR *name) {
    WCHAR path[MAX_PATH];
    UINT n = GetSystemDirectoryW(path, MAX_PATH);
    if (n == 0 || n >= MAX_PATH - 32) return NULL;
    if (wcscat_s(path, MAX_PATH, L"\\") != 0 || wcscat_s(path, MAX_PATH, name) != 0) return NULL;
    return LoadLibraryExW(path, NULL, 0);
}

void SecureDllSearch(void) {
    HMODULE k = GetModuleHandleW(L"kernel32.dll");
    typedef BOOL(WINAPI * PFN_SDDD)(DWORD);
    PFN_SDDD pSet = k ? (PFN_SDDD)GetProcAddress(k, "SetDefaultDllDirectories") : NULL;
    if (pSet) pSet(0x00000800 /* LOAD_LIBRARY_SEARCH_SYSTEM32 */);
    SetDllDirectoryW(L""); /* gecerli dizini arama yolundan cikar */
    /* Gecikmeli yuklenen DLL'leri tam yoldan onceden yukle; boylece eski
     * Windows surumlerinde de exe klasorundeki kopyalar kullanilmaz. */
    LoadSystemDll(L"hid.dll");
    LoadSystemDll(L"cfgmgr32.dll");
}
