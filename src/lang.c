/*
 * Polling Rate Test - dil secimi / language selection
 */
#include "app.h"

AppLang g_lang = APPLANG_EN;

#define APP_STR_EN(id, en, tr) en,
#define APP_STR_TR(id, en, tr) tr,
static const WCHAR *const kStrings[APPLANG_COUNT][STR_COUNT] = {
    {APP_STRINGS(APP_STR_EN)},
    {APP_STRINGS(APP_STR_TR)},
};
#undef APP_STR_EN
#undef APP_STR_TR

/* Windows goruntuleme dili Turkce ise Turkce, aksi halde Ingilizce. */
void InitLang(void) {
    LANGID id = GetUserDefaultUILanguage();
    g_lang = (PRIMARYLANGID(id) == LANG_TURKISH) ? APPLANG_TR : APPLANG_EN;
}

const WCHAR *Tr(StrId id) {
    if ((unsigned)id >= STR_COUNT) return L"";
    return kStrings[g_lang][id];
}
