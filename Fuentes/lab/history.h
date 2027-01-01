// Solo se usan observaciones del mismo modelo. El historial nunca emite órdenes.
#ifndef ELSVI_HISTORY
#define ELSVI_HISTORY
#include <wchar.h>
typedef struct { int seen[N]; int result[N]; int count; } Evidence;

#if !defined(LL_TEST) || defined(LL_HISTORY_TEST)
enum { HIST_FILES=12, HIST_NAMES=2048, HIST_LIMIT=24576 };
// Lector del formato fijo de report(). Solo admite cadenas sin escapes y los
// campos del laboratorio, en su orden original. Nunca interpreta texto libre.
static bool histTake(const char **p,const char *token){
    *p+=strspn(*p," \r\t\n");
    size_t len=strlen(token);
    if(strncmp(*p,token,len))return false;
    *p+=len;return true;
}
static int histChoice(const char **p,const char *const list[],size_t count){
    if(!histTake(p,"\""))return -1;
    for(size_t i=0;i<count;i++){
        size_t n=strlen(list[i]);
        if(!strncmp(*p,list[i],n) && (*p)[n]=='"'){*p+=n+1;return (int)i;}
    }
    return -1;
}
static bool histString(const char **p){
    if(!histTake(p,"\""))return false;
    size_t n=strcspn(*p,"\"\\");
    if(n>128 || (*p)[n]!='"')return false;
    for(size_t j=0;j<n;j++)if((unsigned char)(*p)[j]<32)return false;
    *p+=n+1;return true;
}
static bool histNumber(const char **p,uint32_t max){
    *p+=strspn(*p," \r\t\n");
    size_t n=strspn(*p,"0123456789");
    if(!n || n>10 || (n>1 && **p=='0'))return false;
    uint64_t val=0;
    for(size_t j=0;j<n;j++)val=val*10+(unsigned)((*p)[j]-'0');
    *p+=n;return val<=max;
}
// Se procesa del más reciente al más antiguo. No mezclar filas de un archivo truncado.
static bool histMerge(const char *p,size_t len,uint64_t model,Evidence *dst){
    if(!model || !len || len>=HIST_LIMIT || memchr(p,0,len) || p[len])return false;
    Evidence candidate={0};bool useful=false;
    char field[100];
    #define TAKE(token) do{ if(!histTake(&p,token))return false; }while(0)
    #define CHOICE(list) histChoice(&p,list,COUNT(list))
    TAKE("{");
    bool legacy=histTake(&p,"\"formato\":\"LeonidaLuces/1\",");
    if(!legacy)TAKE("\"formato\":\"ELSVI/1\",");
    TAKE("\"fecha\":\"");
    const char *dateMask="####-##-##T##:##:##";
    for(;*dateMask;dateMask++,p++){
        if(*dateMask=='#'?(*p<'0'||*p>'9'):(*p!=*dateMask))return false;
    }
    if(*p=='Z')p++;
    TAKE("\",");
    snprintf(field,sizeof field,"\"modelo\":\"0x%016llX\",",(unsigned long long)model);
    TAKE(field);
    snprintf(field,sizeof field,"\"juego\":%u,",(unsigned)BUILD_TARGET);
    TAKE(field);TAKE("\"puente\":\"0x");
    size_t hex=strspn(p,"0123456789ABCDEF");
    if(hex<6||hex>8)return false;
    p+=hex;TAKE("\",");TAKE("\"controladores\":");
    if(!histString(&p))return false;
    TAKE(",");
    int version=0; // Los informes 1.0.0 no incluían una clave de versión.
    if(histTake(&p,"\"version\":")){
        if(!legacy){TAKE("\"1.3.1\",");version=3;}
        else if(histTake(&p,"\"1.1.0\","))version=1;
        else if(histTake(&p,"\"1.2.0\","))version=2;
        else if(histTake(&p,"\"1.3.0\","))version=3;
        else return false;
        TAKE("\"recorrido\":");
        if(CHOICE(routes)<0)return false;
        TAKE(",");TAKE("\"pruebasAutomaticas\":");
        if(!histNumber(&p,N))return false;
        TAKE(",");
        if(version>=2){
            TAKE("\"perfil\":");
            if(CHOICE(presetName)<0)return false;
            TAKE(",");TAKE("\"informesPrevios\":");
            if(!histNumber(&p,UINT32_MAX))return false;
            TAKE(",");
        }
    }
    if(!legacy && !version)return false;
    TAKE("\"canales\":[");
    for(int i=0;i<N;i++){
        if(i)TAKE(",");
        snprintf(field,sizeof field,"{\"nombre\":\"%s\",\"id\":\"0x%08X\",\"disponible\":",map[i].name,map[i].id);
        TAKE(field);
        bool has=histTake(&p,"true");
        if(!has&&!histTake(&p,"false")&&!histTake(&p,"null"))return false;
        TAKE(",\"encendido\":");
        if(!histTake(&p,"true")&&!histTake(&p,"false")&&!histTake(&p,"null"))return false;
        TAKE(",\"cambios\":");
        if(!histNumber(&p,UINT32_MAX))return false;
        TAKE(",\"prueba\":");int test=CHOICE(testText);
        TAKE(",\"visual\":");int seen=CHOICE(eyeText);
        TAKE(",\"restauracion\":");int reset=CHOICE(resetText);
        if(test<0 || seen<0 || reset<0)return false;
        if(version){
            TAKE(",\"automatico\":");
            if(CHOICE(actions)<0)return false;
        }
        if(version>=2){
            TAKE(",\"uso\":");
            if(CHOICE(useText)<0)return false;
        }
        TAKE("}");
        if(!has || i==OFF_STATE || (test!=READBACK && test!=UNCONFIRMED) ||
           (reset!=RESTORED && reset!=RELEASED))continue;
        candidate.seen[i]=seen;
        candidate.result[i]=test;
        useful=true;
    }
    TAKE("]");TAKE("}");TAKE("");
    #undef TAKE
    #undef CHOICE
    if(*p || !useful)return false;
    for(int i=0;i<N;i++){
        if(dst->seen[i]==PENDING)dst->seen[i]=candidate.seen[i];
        if(dst->result[i]==NONE)dst->result[i]=candidate.result[i];
    }
    dst->count++;
    return true;
}

// El sufijo contiene fecha-hora-milisegundos-secuencia. No aceptar rutas ni flujos alternos.
typedef struct {wchar_t suffix[40];bool legacy;} HistName;
static void histSelect(HistName names[HIST_FILES],int *n,const wchar_t *suffix,bool legacy){
    const wchar_t *p=suffix;
    const int widths[]={8,6,3};
    for(int i=0;i<3;i++){
        for(int j=0;j<widths[i];j++,p++)if(*p<L'0'||*p>L'9')return;
        if(*p++!=L'-')return;
    }
    size_t digits=wcsspn(p,L"0123456789");
    if(!digits||digits>10||*p==L'0'||wcscmp(p+digits,L".json"))return;
    int i=0;
    for(;i<*n;i++){
        const wchar_t *s=names[i].suffix;
        int order=wcsncmp(s,suffix,20);
        if(!order)order=(int)wcslen(s)-(int)wcslen(suffix);
        if(!order)order=wcscmp(s,suffix);
        if(!order){if(!legacy)names[i].legacy=false;return;}
        if(order<0)break;
    }
    if(i>=HIST_FILES)return;
    if(*n<HIST_FILES)++*n;
    for(int k=*n-1;k>i;k--)names[k]=names[k-1];
    wcscpy(names[i].suffix,suffix);
    names[i].legacy=legacy;
}
#endif
#ifndef LL_TEST
#define LEGACY_FOLDER LEGACY_DATA L"\\Informes"
static const DWORD histSkip=FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_OFFLINE|FILE_ATTRIBUTE_DEVICE;
static void histCollect(const wchar_t *prefix,bool legacy,HistName *names,int *n){
    const wchar_t *folder=legacy?LEGACY_FOLDER:FOLDER;
    if(!dirOK(legacy?LEGACY_DATA:DATA,false)||!dirOK(folder,false))return;
    wchar_t path[MAX_PATH];
    size_t size=wcslen(prefix);
    if(swprintf(path,COUNT(path),L"%ls\\%ls*.json",folder,prefix)<0)return;
    HistName batch[HIST_FILES];int count=0,scanned=0;
    WIN32_FIND_DATAW entry;
    HANDLE find=FindFirstFileW(path,&entry);
    if(find==INVALID_HANDLE_VALUE)return;
    do{
        if(++scanned>HIST_NAMES){FindClose(find);return;}
        if(!(entry.dwFileAttributes&histSkip) && !entry.nFileSizeHigh && entry.nFileSizeLow<HIST_LIMIT &&
           !wcsncmp(entry.cFileName,prefix,size))histSelect(batch,&count,entry.cFileName+size,legacy);
    }while(FindNextFileW(find,&entry));
    DWORD code=GetLastError();
    FindClose(find);
    if(code!=ERROR_NO_MORE_FILES)return;
    for(int i=0;i<count;i++)histSelect(names,n,batch[i].suffix,legacy);
}
// Ambas carpetas comparten el límite de doce informes. No se crean carpetas al consultar.
static void readHistory(uint64_t model,Evidence *dst){
    *dst=(Evidence){0};
    if(!model||!guarded())return;
    wchar_t prefix[40],path[MAX_PATH];
    if(swprintf(prefix,COUNT(prefix),L"Patrulla-%016llX-",(unsigned long long)model)!=26)return;
    HistName names[HIST_FILES];int n=0;
    histCollect(prefix,false,names,&n);
    histCollect(prefix,true,names,&n);
    static char text[HIST_LIMIT];
    for(int i=0;i<n;i++){
        const wchar_t *folder=names[i].legacy?LEGACY_FOLDER:FOLDER;
        if(swprintf(path,COUNT(path),L"%ls\\%ls%ls",folder,prefix,names[i].suffix)<0)continue;
        HANDLE f=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,NULL);
        if(f==INVALID_HANDLE_VALUE)continue;
        BY_HANDLE_FILE_INFORMATION file;
        DWORD got=0;
        bool ok=GetFileType(f)==FILE_TYPE_DISK && GetFileInformationByHandle(f,&file) &&
            !(file.dwFileAttributes&histSkip) && file.nNumberOfLinks==1 && !file.nFileSizeHigh &&
            file.nFileSizeLow>0 && file.nFileSizeLow<HIST_LIMIT &&
            ReadFile(f,text,file.nFileSizeLow,&got,NULL) && got==file.nFileSizeLow;
        CloseHandle(f);
        if(ok){text[got]=0;histMerge(text,got,model,dst);}
    }
}
#else
static Evidence simulatedHistory;
static void readHistory(uint64_t model,Evidence *dst){*dst=model?simulatedHistory:(Evidence){0};}
#endif
#endif
