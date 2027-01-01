// Languages shared by the module and the installer. English is the default.
#ifndef ELSVI_LANGID
#define ELSVI_LANGID
enum { LANG_ES, LANG_EN, LANG_DE, LANG_FR, LANG_PT, LANG_COUNT };
// Language.txt holds one of these two-letter codes.
static const char langCodes[LANG_COUNT][3]={"es","en","de","fr","pt"};
#ifndef LL_LANG
#define LL_LANG LANG_EN
#endif
static int language=LL_LANG;
static inline int langFromCode(const char *s){
    for(int i=0;i<LANG_COUNT;i++)
        if((s[0]|32)==langCodes[i][0] && (s[1]|32)==langCodes[i][1])return i;
    return -1;
}
// Primary part of a Windows LANGID. Any other language falls back to English.
static inline int langFromWindows(unsigned id){
    switch(id&0x3ff){
        case 0x0a: return LANG_ES;
        case 0x07: return LANG_DE;
        case 0x0c: return LANG_FR;
        case 0x16: return LANG_PT;
        default: return LANG_EN;
    }
}
#endif
