// gcc -std=c11 -Wall -Wextra -Werror lab/test_history.c -lm -o salida/test_history
// Los argumentos opcionales son informes simulados de test_engine.c, desde 1.0 hasta 1.3.
#define LL_TEST
#define LL_HISTORY_TEST
#define main engine_main
#include "test_engine.c"
#undef main
#include "history.h"

static void filenames(void){
    HistName names[HIST_FILES];int n=0;
    const wchar_t *bad[]={L"",L"20270101-",L"20270101-153511-001-0.json",L"20270101-153511-010-1.json:extra",
        L"20270101-153511-001-12345678901.json",L"20270101-153511-001-../a.json",L"20270101-153511-001-1.json.txt"};
    for(size_t i=0;i<COUNT(bad);i++)histSelect(names,&n,bad[i],false);
    CHECK(!n);
    for(int i=1;i<30;i++){
        wchar_t suffix[40];
        CHECK(swprintf(suffix,COUNT(suffix),L"20270101-153511-001-%d.json",i)>0);
        histSelect(names,&n,suffix,false);histSelect(names,&n,suffix,true);
    }
    CHECK(n==HIST_FILES && !wcscmp(names[0].suffix,L"20270101-153511-001-29.json"));
    CHECK(!wcscmp(names[n-1].suffix,L"20270101-153511-001-18.json"));
    CHECK(!names[0].legacy);
    histSelect(names,&n,L"20270101-153511-002-1.json",true);
    CHECK(!wcscmp(names[0].suffix,L"20270101-153511-002-1.json") && names[0].legacy);
    histSelect(names,&n,L"20270101-153511-002-1.json",false);
    CHECK(!names[0].legacy && !names[1].legacy && n==HIST_FILES);
}
static bool merge(Evidence *e){
    int n=report(&s,stamp,json,sizeof json);
    CHECK(n>0);
    return histMerge(json,(size_t)n,modelId,e);
}
static void versions(void){
    Evidence e={0};
    init();scan(LEFT);
    CHECK(!merge(&e)&&!e.count);
    s.rows[LEFT]=(Reading){.has=1,.test=UNCONFIRMED,.reset=RELEASED};
    s.rows[RIGHT]=(Reading){.has=1,.test=READBACK,.seen=NO_CHANGE,.reset=RESTORED};
    s.rows[BEAM]=(Reading){.has=1,.test=CANCELLED,.seen=VISIBLE,.reset=RESTORED};
    s.rows[CABIN]=(Reading){.has=1,.test=READBACK,.seen=VISIBLE,.reset=REVIEW};
    s.rows[BRAKE]=(Reading){.has=0,.test=READBACK,.seen=VISIBLE,.reset=RESTORED};
    s.rows[OFF_STATE]=(Reading){.has=1,.test=READBACK,.seen=VISIBLE,.reset=RESTORED};
    CHECK(merge(&e) && e.count==1);
    for(int i=0;i<N;i++)if(i!=LEFT&&i!=RIGHT)CHECK(!e.seen[i]&&!e.result[i]);
    s.rows[LEFT].test=READBACK;s.rows[LEFT].seen=s.rows[RIGHT].seen=VISIBLE;
    CHECK(merge(&e) && e.count==2);
    CHECK(e.result[LEFT]==UNCONFIRMED&&e.seen[LEFT]==VISIBLE);
    CHECK(e.result[RIGHT]==READBACK&&e.seen[RIGHT]==NO_CHANGE);
    // El identificador anterior era más largo. Rehacer la muestra de la 1.3.0.
    const char current[]="ELSVI/1", legacy[]="LeonidaLuces/1";
    char *tag=strstr(json,current);CHECK(tag);
    CHECK(strlen(json)+sizeof legacy<sizeof json);
    memmove(tag+sizeof legacy-1,tag+sizeof current-1,strlen(tag+sizeof current-1)+1);
    memcpy(tag,legacy,sizeof legacy-1);
    CHECK(!histMerge(json,strlen(json),modelId,&e));
    char *version=strstr(json,"1.3.1");CHECK(version);version[4]='0';
    e=(Evidence){0};
    CHECK(histMerge(json,strlen(json),modelId,&e)&&e.count==1);
    CHECK(e.seen[LEFT]==VISIBLE&&e.result[RIGHT]==READBACK);
    // Las versiones 1.2 y 1.3 comparten los mismos campos.
    version[2]='2';
    e=(Evidence){0};
    CHECK(histMerge(json,strlen(json),modelId,&e)&&e.count==1);
    CHECK(e.seen[LEFT]==VISIBLE&&e.result[RIGHT]==READBACK);
    // Convertir la muestra actual a los campos exactos de la 1.1, luego a la 1.0.
    for(int v=1;v>=0;v--){
        char *p=strstr(json,v?"  \"perfil\":":"  \"version\":");
        char *to=strstr(json,"  \"canales\":");
        CHECK(p&&to&&to>p);
        memmove(p,to,strlen(to)+1);
        if(v){p=strstr(json,"1.2.0");CHECK(p);p[2]='1';}
        for(int i=0;i<N;i++){
            p=strstr(json,v?",\"uso\":":",\"automatico\":");
            CHECK(p);to=strchr(p,'}');CHECK(to);
            memmove(p,to,strlen(to)+1);
        }
        e=(Evidence){0};
        CHECK(histMerge(json,strlen(json),modelId,&e)&&e.count==1);
        CHECK(e.seen[LEFT]==VISIBLE&&e.result[RIGHT]==READBACK);
    }
    simulatedHistory=e;
    readHistory(0,&e);CHECK(!e.count);
    readHistory(modelId,&e);CHECK(e.count==1&&e.seen[LEFT]==VISIBLE);
}
static void invalid(void){
    Evidence e={0};
    CHECK(merge(&e));size_t n=strlen(json);
    CHECK(!histMerge(json,n,modelId+1,&e));
    CHECK(!histMerge(json,HIST_LIMIT,modelId,&e));
    const char *broken[]={"ELSVI/1","1794606036","1.3.1","Torreta 1","0xD3E033B7",
                          "Lectura confirmada","Visible","Estado previo","Auxiliar 10","0x3C4FC2DA"};
    for(size_t i=0;i<COUNT(broken);i++){
        char *p=strstr(json,broken[i]);CHECK(p);char orig=*p;
        *p='?';CHECK(!histMerge(json,n,modelId,&e));
        *p=0;CHECK(!histMerge(json,n,modelId,&e));
        *p=orig;
    }
    for(size_t k=0;k<n-2;k++){
        char orig=json[k];json[k]=0;
        CHECK(!histMerge(json,k,modelId,&e));json[k]=orig;
    }
    strcat(json,"{}");CHECK(!histMerge(json,n+2,modelId,&e));
    CHECK(e.count==1);
}
int main(int argc,char **argv){
    filenames();versions();invalid();
    for(int i=1;i<argc;i++){
        Evidence e={0};FILE *in=fopen(argv[i],"rb");CHECK(in);
        size_t n=fread(json,1,sizeof json-1,in);CHECK(feof(in)&&!fclose(in));
        json[n]=0;CHECK(histMerge(json,n,modelId,&e)&&e.count==1&&e.result[LEFT]==READBACK);
    }
    puts("OK. Historial de ELS VI 1.3.1 y modelos anteriores desde 1.0, integridad y prioridad de marcas.");
    return 0;
}
