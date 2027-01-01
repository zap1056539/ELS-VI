// Una preferencia por modelo. El valor 0 es interno y significa solo lectura.
#ifndef ELSVI_FAVORITES
#define ELSVI_FAVORITES
#define FAV_TAG "ELSVI/Perfil/1 "
#define LEGACY_FAV_TAG "LeonidaLuces/Perfil/1 "
enum { FAV_BYTES=sizeof(FAV_TAG "0000000000000000 1\r\n")-1, FAV_DIGIT=FAV_BYTES-3 };
enum { LEGACY_FAV_BYTES=sizeof(LEGACY_FAV_TAG "0000000000000000 1\r\n")-1 };
static bool favoriteLine(char *line,uint64_t model,int choice){
    return model && choice>=RESPONSE && choice<=BOOST &&
        snprintf(line,FAV_BYTES+1,FAV_TAG "%016llX %d\r\n",(unsigned long long)model,choice)==FAV_BYTES;
}
static int favoriteParse(const char *data,size_t n,uint64_t model){
    if(n!=FAV_BYTES)return PRESET_NONE;
    int choice=data[FAV_DIGIT]-'0';
    char expected[FAV_BYTES+1];
    return favoriteLine(expected,model,choice) && !memcmp(data,expected,n) ? choice : PRESET_NONE;
}
// Cada formato tiene su propio largo. No se reescribe el registro anterior.
static int legacyFavoriteParse(const char *data,size_t n,uint64_t model){
    if(n!=LEGACY_FAV_BYTES||memcmp(data,LEGACY_FAV_TAG,sizeof(LEGACY_FAV_TAG)-1))return PRESET_NONE;
    char line[FAV_BYTES]=FAV_TAG;
    memcpy(line+sizeof(FAV_TAG)-1,data+sizeof(LEGACY_FAV_TAG)-1,FAV_BYTES-(sizeof(FAV_TAG)-1));
    return favoriteParse(line,FAV_BYTES,model);
}
#ifndef LL_TEST
#define FAV_DIR DATA L"\\Perfiles"
#define LEGACY_FAV_DIR LEGACY_DATA L"\\Perfiles"
static int legacyFavoriteRead(uint64_t model){
    if(!model||!guarded()||!dirOK(LEGACY_DATA,false)||!dirOK(LEGACY_FAV_DIR,false))return PRESET_NONE;
    wchar_t path[MAX_PATH];
    int n=swprintf(path,COUNT(path),LEGACY_FAV_DIR L"\\Perfil-%016llX.txt",(unsigned long long)model);
    if(n<0||n>=MAX_PATH)return PRESET_NONE;
    HANDLE h=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,NULL);
    if(h==INVALID_HANDLE_VALUE)return PRESET_NONE;
    char line[LEGACY_FAV_BYTES];DWORD bytes=0;
    BY_HANDLE_FILE_INFORMATION entry;
    const DWORD skip=FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_OFFLINE|FILE_ATTRIBUTE_DEVICE;
    bool ok=GetFileType(h)==FILE_TYPE_DISK && GetFileInformationByHandle(h,&entry) &&
        !(entry.dwFileAttributes&skip) && entry.nNumberOfLinks==1 && !entry.nFileSizeHigh &&
        entry.nFileSizeLow==LEGACY_FAV_BYTES && ReadFile(h,line,LEGACY_FAV_BYTES,&bytes,NULL);
    return CloseHandle(h)&&ok?legacyFavoriteParse(line,bytes,model):PRESET_NONE;
}
// Un registro ilegible se conserva con otro nombre. Nunca se reemplaza una copia.
static bool setAside(const wchar_t *path){
    wchar_t copy[MAX_PATH];
    for(int i=1;i<=9;i++){
        int n=swprintf(copy,COUNT(copy),L"%ls.%d.bak",path,i);
        if(n<0||n>=MAX_PATH)return false;
        if(MoveFileExW(path,copy,0))return true;
        if(GetLastError()!=ERROR_ALREADY_EXISTS)return false;
    }
    return false;
}
// El mismo identificador de archivo se usa para validar y cambiar un único dígito.
// Abrir en modo lectura no crea archivos ni carpetas.
static int favoriteOpen(uint64_t model,int choice,bool *damaged){
    bool saveChoice=choice!=PRESET_NONE;
    *damaged=false;
    if(!model||!guarded()||!dirOK(DATA,saveChoice)||!dirOK(FAV_DIR,saveChoice))return PRESET_NONE;
    wchar_t path[MAX_PATH];
    int k=swprintf(path,COUNT(path),FAV_DIR L"\\Perfil-%016llX.txt",(unsigned long long)model);
    if(k<0||k>=MAX_PATH)return PRESET_NONE;
    DWORD access=GENERIC_READ|(saveChoice?GENERIC_WRITE:0);
    HANDLE h=CreateFileW(path,access,saveChoice?0:FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,NULL);
    bool fresh=false;
    if(h==INVALID_HANDLE_VALUE && saveChoice && GetLastError()==ERROR_FILE_NOT_FOUND){
        h=CreateFileW(path,access|DELETE,0,NULL,CREATE_NEW,FILE_FLAG_OPEN_REPARSE_POINT,NULL);
        fresh=true;
    }
    if(h==INVALID_HANDLE_VALUE)return PRESET_NONE;
    BY_HANDLE_FILE_INFORMATION entry;
    const DWORD skip=FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_OFFLINE|FILE_ATTRIBUTE_DEVICE;
    bool safe=GetFileType(h)==FILE_TYPE_DISK && GetFileInformationByHandle(h,&entry) &&
        !(entry.dwFileAttributes&skip) && entry.nNumberOfLinks==1 && !entry.nFileSizeHigh;
    int result=PRESET_NONE;
    DWORD bytes=0;
    char line[FAV_BYTES+1];
    if(fresh){
        if(safe && !entry.nFileSizeLow && favoriteLine(line,model,choice) &&
           WriteFile(h,line,FAV_BYTES,&bytes,NULL) && bytes==FAV_BYTES)result=choice;
        else{
            FILE_DISPOSITION_INFO discard={TRUE};
            SetFileInformationByHandle(h,FileDispositionInfo,&discard,sizeof discard);
        }
    }else if(safe && entry.nFileSizeLow!=FAV_BYTES)*damaged=true;
    else if(safe && ReadFile(h,line,FAV_BYTES,&bytes,NULL)){
        result=favoriteParse(line,bytes,model);
        *damaged=!result;
        if(saveChoice && result && result!=choice){
            char digit=(char)('0'+choice);
            result=SetFilePointer(h,FAV_DIGIT,NULL,FILE_BEGIN)==FAV_DIGIT &&
                WriteFile(h,&digit,1,&bytes,NULL) && bytes==1 ? choice : PRESET_NONE;
        }
    }
    if(*damaged && saveChoice){
        // Solo se aparta un archivo normal. Los enlaces siguen sin tocarse.
        CloseHandle(h);
        *damaged=setAside(path);
        return PRESET_NONE;
    }
    return CloseHandle(h)?result:PRESET_NONE;
}
static int favoriteAccess(uint64_t model,int choice){
    bool damaged=false;
    int result=favoriteOpen(model,choice,&damaged);
    return choice && damaged ? favoriteOpen(model,choice,&damaged) : result;
}
#else
// El simulador usa el mismo formato sin acceder al sistema de archivos.
static struct {uint64_t model;size_t len;char line[FAV_BYTES+1];} simulatedFavorites[64];
static char simulatedLegacyFavorite[LEGACY_FAV_BYTES+1];
static char simulatedDamaged[FAV_BYTES+1];
static int legacyFavoriteRead(uint64_t model){
    return legacyFavoriteParse(simulatedLegacyFavorite,strlen(simulatedLegacyFavorite),model);
}
static int favoriteAccess(uint64_t model,int choice){
    if(!model)return PRESET_NONE;
    for(size_t i=0;i<COUNT(simulatedFavorites);i++){
        if(simulatedFavorites[i].model!=model){
            if(simulatedFavorites[i].model)continue;
            if(!choice||!favoriteLine(simulatedFavorites[i].line,model,choice))return PRESET_NONE;
            simulatedFavorites[i].model=model;simulatedFavorites[i].len=FAV_BYTES;
            return choice;
        }
        int old=favoriteParse(simulatedFavorites[i].line,simulatedFavorites[i].len,model);
        if(!old && choice){
            memcpy(simulatedDamaged,simulatedFavorites[i].line,sizeof simulatedDamaged);
            simulatedFavorites[i].len=FAV_BYTES;
            return favoriteLine(simulatedFavorites[i].line,model,choice)?choice:PRESET_NONE;
        }
        if(!choice||choice==old)return old;
        simulatedFavorites[i].line[FAV_DIGIT]=(char)('0'+choice);
        return choice;
    }
    return PRESET_NONE;
}
#endif
static int favoriteRead(uint64_t model){
    int choice=favoriteAccess(model,PRESET_NONE);
    if(!choice)choice=legacyFavoriteRead(model);
    return choice?choice:RESPONSE;
}
static bool favoriteSave(uint64_t model,int choice){
    return model && choice>=RESPONSE && choice<=BOOST && favoriteAccess(model,choice)==choice;
}
#endif
