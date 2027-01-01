// ELS VI · Laboratorio de iluminación nativa. Solo modo historia.
#ifndef LL_TEST
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif
#include <wchar.h>
#include "engine.h"

#ifndef LL_TEST
#define DLL __declspec(dllimport)
DLL void scriptRegister(HMODULE,void (*)(void));
DLL void scriptUnregister(HMODULE);
DLL void scriptWait(DWORD);
DLL void unloadHandlerRegister(HMODULE,void (*)(void));
DLL void nativeInit(uint64_t);
DLL void nativePush64(uint64_t);
DLL uint64_t *nativeCall(void);
DLL BOOL nativeExists(uint64_t);
DLL uint32_t getGameVersion(void);
DLL uint32_t getHookVersion(void);
DLL void logLine(const char *);
DLL void drawRect(float,float,float,float,uint32_t);
DLL void drawText(const char *,float,float,float,uint32_t,int);
DLL void showNotification(const char *);
DLL void blockGameKey(int);
#endif
#include "bridge.h"

#define LOG "[ELSVI] "
#define ROOT L"D:\\Tequila"
#define DATA ROOT L"\\ELSVI"
#define LEGACY_DATA ROOT L"\\LeonidaLuces"
#define FOLDER DATA L"\\Informes"
#define PLUG ROOT L"\\plugins"
static Lab lab;
static bool visible, usable, configured;
static uint32_t build,hook;
static uint64_t nextSample, nextCar, recheck;
static float lastSpeed;
static int reversing=-1;
static bool down[256];
static char message[128],json[24576];
static void info(const char *fmt,...){
    char line[450]=LOG;
    va_list ap; va_start(ap,fmt);
    vsnprintf(line+sizeof(LOG)-1,sizeof(line)-sizeof(LOG)+1,tr(fmt),ap);va_end(ap);
    logLine(line);
}
static void notify(const char *text){
    char line[220];
    snprintf(line,sizeof line,LOG "%s",tr(text));
    showNotification(line);
}
static void modules(char *out){
    *out=0;
    if(GetModuleHandleW(L"LPDFR.asi"))strcat(out,"LPDFR");
    if(GetModuleHandleW(L"6LS.asi")||GetModuleHandleW(L"6LS.dll"))strcat(out,*out?", 6LS":"6LS");
    if(GetModuleHandleW(L"ViceNativeELS.asi"))strcat(out,*out?", ViceNativeELS":"ViceNativeELS");
    if(!*out)strcpy(out,"Sin módulo identificado");
}
#ifndef LL_TEST
static unsigned long seq;
static bool dirOK(const wchar_t *path,bool create){
    DWORD a=GetFileAttributesW(path);
    if(a==INVALID_FILE_ATTRIBUTES && create){
        if(!CreateDirectoryW(path,NULL)&&GetLastError()!=ERROR_ALREADY_EXISTS)return false;
        a=GetFileAttributesW(path);
    }
    return a!=INVALID_FILE_ATTRIBUTES && (a&FILE_ATTRIBUTE_DIRECTORY) && !(a&FILE_ATTRIBUTE_REPARSE_POINT);
}
static bool guarded(void){
    return dirOK(ROOT,false)&&dirOK(PLUG,false)&&
        GetFileAttributesW(ROOT L"\\vodka.exe")==INVALID_FILE_ATTRIBUTES&&
        GetFileAttributesW(ROOT L"\\vodka-launcher.exe")==INVALID_FILE_ATTRIBUTES&&
        GetFileAttributesW(ROOT L"\\vodka-native.exe")==INVALID_FILE_ATTRIBUTES;
}
// The Windows display language applies unless ELSVI\Language.txt holds a code.
static void loadLanguage(void){
    language=langFromWindows(GetUserDefaultUILanguage());
    if(!guarded()||!dirOK(DATA,false))return;
    HANDLE f=CreateFileW(DATA L"\\Language.txt",GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,NULL);
    if(f==INVALID_HANDLE_VALUE)return;
    char code[2];DWORD got=0;
    BY_HANDLE_FILE_INFORMATION file;
    if(GetFileType(f)==FILE_TYPE_DISK && GetFileInformationByHandle(f,&file) &&
       !(file.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)) &&
       ReadFile(f,code,sizeof code,&got,NULL) && got==sizeof code){
        int chosen=langFromCode(code);
        if(chosen>=0)language=chosen;
    }
    CloseHandle(f);
}
// Un informe nuevo por captura. CREATE_NEW evita sobrescribir informes, enlaces o archivos ajenos.
static bool save(void){
    if(!lab.scanned||lab.trial.kind)return false;
    SYSTEMTIME st;GetLocalTime(&st);char date[50];
    snprintf(date,sizeof date,"%04d-%02d-%02dT%02d:%02d:%02d",st.wYear,st.wMonth,st.wDay,st.wHour,st.wMinute,st.wSecond);
    int n=report(&lab,date,json,sizeof json);
    bool done=false;
    bool hasTests=lab.route!=ROUTE_NONE;
    for(int i=0;i<N;i++)if(lab.rows[i].test!=NONE)hasTests=true;
    const wchar_t *prefix=hasTests ? L"Patrulla" : lab.lastPreset ? L"Perfil" : L"Lectura";
    if(n>0 && guarded() && dirOK(DATA,true) && dirOK(FOLDER,true)){
        for(int attempt=0;attempt<10;attempt++){
            wchar_t path[MAX_PATH];
            int r=swprintf(path,COUNT(path),FOLDER L"\\%ls-%016llX-%04d%02d%02d-%02d%02d%02d-%03d-%lu.json",
                prefix,(unsigned long long)lab.model,st.wYear,st.wMonth,st.wDay,st.wHour,st.wMinute,st.wSecond,st.wMilliseconds,++seq);
            if(r<0 || r>=MAX_PATH)break;
            HANDLE f=CreateFileW(path,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
            if(f==INVALID_HANDLE_VALUE){if(GetLastError()==ERROR_FILE_EXISTS)continue;break;}
            DWORD written=0;
            done=WriteFile(f,json,(DWORD)n,&written,NULL) && written==(DWORD)n;
            if(!CloseHandle(f))done=false;
            if(!done)DeleteFileW(path);
            break;
        }
    }
    info("Informe %s | modelo %016llX | %d / %d",tr(done?"guardado":"no guardado"),(unsigned long long)lab.model,detected(&lab),N);
    if(done){lab.dirty=false;note(&lab,"Informe guardado en ELSVI / Informes.");}
    else{note(&lab,"No se pudo escribir el informe en Tequila.");notify("No se pudo guardar el informe. Revisa los permisos de la carpeta.");}
    return done;
}
#else
static void loadLanguage(void){}
static bool save(void){
    if(report(&lab,"2027-01-01T15:00:00",json,sizeof json)<0)return false;
    saves++;lab.dirty=false;return true;
}
#endif
static void finish(bool cancel){
    if(!lab.trial.kind)return;
    int idx=lab.trial.pos;
    stopTest(&lab,&bus,cancel);
    Reading a=lab.rows[idx];
    info("%08X | %s | %s",map[idx].id,tr(testText[a.test]),tr(resetText[a.reset]));
    if(a.reset==REVIEW||a.reset==UNCHECKED)notify("Revisa las luces de la unidad. No se confirmó el estado anterior.");
}
#include "patrol.h"
#include "presets.h"
static void dropLink(void);
static bool linked(void);
static int linkedChoice(void);
static void leaveCar(void){
    dropLink();
    autoInterrupt();
    endPreset();
    memset(&preset,0,sizeof preset);
    releaseAll();
    if(lab.dirty && lab.scanned)save();
    memset(&lab,0,sizeof lab);
    lastSpeed=-1;reversing=-1;recheck=0;
}
static void beforeUnload(void){
    dropLink();
    // La descarga tiene un presupuesto breve. Nunca se llama a nativas desde DllMain.
    if(lab.trial.kind)stopTest(&lab,&bus,true);
    endPreset();
    releaseAll();
    fleet=false;visible=false;
}
static bool foreground(void){
    HWND w=GetForegroundWindow(); DWORD owner=0;
    if(w)GetWindowThreadProcessId(w,&owner);
    return owner==GetCurrentProcessId();
}
static bool edge(int key){
    bool isDown=(GetAsyncKeyState(key)&0x8000)!=0, hit=isDown&&!down[key];
    down[key]=isDown;
    return hit;
}
static bool ctrl(void){return (GetAsyncKeyState(VK_CONTROL)&0x8000)!=0;}
static const int keys[]={VK_UP,VK_DOWN,VK_PRIOR,VK_NEXT,VK_LEFT,VK_RIGHT,VK_RETURN,VK_BACK,VK_ESCAPE,VK_HOME,VK_END};
static void inputs(bool *hits){
    for(size_t k=0;k<COUNT(keys);k++){
        int v=keys[k];hits[v]=edge(v);blockGameKey(v);
    }
}
static void configure(void){
    configured=true;
    loadLanguage();
    build=getGameVersion();hook=getHookVersion();
    memset(avail,0,sizeof avail);
    usable=build==BUILD_TARGET && discover();
    if(build!=BUILD_TARGET)snprintf(message,sizeof message,tr("Versión %u sin validar. Se requiere 1.0.2.1."),(unsigned)build);
    else if(!usable)strcpy(message,tr("Faltan funciones para identificar al conductor."));
    else strcpy(message,tr("Siéntate al volante de una patrulla."));
    info("1.3.1 | juego %u | puente 0x%06X | detectar %d, leer %d, grupo %d, modo %d",
         (unsigned)build,(unsigned)hook,avail[HAVE],avail[ON],canForce(),canMode());
}
// Interfaz independiente de la resolución. Ancho en unidades de altura del área del juego.
static float ratio=.5625f;
static float X(float u){return .023f+ratio*u;}
static void box(float u,float y,float width,float h,uint32_t color){
    drawRect(X(u),.051f+y,width*ratio,h,color);
}
static void tx(float u,float y,float size,uint32_t color,int align,const char *s){
    drawText(tr(s),X(u),.051f+y,size,color,align);
}
#define WHITE 0xF1F7FAFFu
#define STEEL 0xA3B7C8FFu
#define MINT 0x66E3C3FFu
#define AMBER 0xFFC380FFu
#define FADE 0x8298ACFFu
#define DARK 0x08141EF7u
#define INK 0x102331FFu
#define WIDTH .525f
enum {PAGE=9};
static void render(uint64_t now){
    char line[192];
    bool ready=lab.scanned,active=lab.trial.kind!=0;
    float h=ready?.786f:.201f;
    box(.004f,.005f,WIDTH,h,0x00000050u);
    box(0,0,WIDTH,h,DARK);
    box(0,0,WIDTH,.003f,MINT);
    box(.017f,.022f,.006f,.022f,0x60A7FAFF);
    box(.026f,.022f,.006f,.022f,MINT);
    tx(.044f,.017f,.022f,WHITE,0,"ELS VI");
    if(lab.sweeping)snprintf(line,sizeof line,"AUTO   %02d / %d",lab.next,N);
    else if(linked())snprintf(line,sizeof line,"Q   /   %s",tr(linkedChoice()?presetName[linkedChoice()]:"Extras"));
    else if(preset.selected)snprintf(line,sizeof line,"%s    /    %d",tr(presetName[preset.selected]),outputs());
    else if(outputs())snprintf(line,sizeof line,tr("EN USO   %d"),outputs());
    else strcpy(line,active?"PRUEBA ACTIVA":fleet?"AUTO  ·  FLOTA":"LABORATORIO   1.3.1");
    tx(.507f,.021f,.014f,active?AMBER:MINT,2,line);
    if(!ready){
        tx(.018f,.078f,.0165f,usable?WHITE:AMBER,0,message);
        tx(.018f,.133f,.0145f,STEEL,0,usable?"El escaneo inicia al detectar al conductor.":"Verifica el puente de ViceHook y la versión del juego.");
        tx(.018f,.162f,.0145f,MINT,0,fleet?"Retroceso   Detener automático":"Ctrl + F8   Cerrar");
        return;
    }
    snprintf(line,sizeof line,tr("UNIDAD   %016llX"),(unsigned long long)lab.model);
    tx(.018f,.061f,.0153f,STEEL,0,line);
    if(!isfinite(lastSpeed)||lastSpeed<0)strcpy(line,"SIN VELOCIDAD");
    else if(stable(&lab,now))strcpy(line,"DETENIDA");
    else if(reversing==1)strcpy(line,"EN REVERSA");
    else snprintf(line,sizeof line,"%.1f km/h",lastSpeed*3.6);
    tx(.507f,.061f,.0153f,stable(&lab,now)?MINT:AMBER,2,line);
    int base=(lab.cursor/PAGE)*PAGE;
    box(0,.094f,WIDTH,.035f,INK);
    snprintf(line,sizeof line,tr("CANALES   %d / %d"),detected(&lab),N);
    tx(.018f,.102f,.014f,STEEL,0,line);
    tx(.344f,.102f,.014f,STEEL,2,"ESTADO");
    snprintf(line,sizeof line,tr("VISUAL    %d/3"),base/PAGE+1);
    tx(.507f,.102f,.014f,STEEL,2,line);
    for(int j=0;j<PAGE && base+j<N;j++){
        int i=base+j;Reading r=lab.rows[i];
        float y=.132f+.0345f*j;
        bool sel=lab.cursor==i;
        if(sel){box(.006f,y,.513f,.0335f,0x1D4052FF);box(.006f,y,.003f,.0335f,MINT);}
        else if(j%2)box(.006f,y,.513f,.0335f,0xFFFFFF06);
        tx(.018f,y+.007f,.0163f,r.has==1||sel?WHITE:FADE,0,map[i].name);
        const char *stateName=lab.output[i].kind?(lab.output[i].matches?"En uso":"Activando"):r.has<0?"Sin dato":r.has==0?"Ausente":r.on<0?"Detectado":r.on?"Encendida":"Apagada";
        tx(.344f,y+.007f,.0153f,r.on==1?MINT:r.has==1?WHITE:FADE,2,stateName);
        tx(.507f,y+.007f,.0153f,r.seen==VISIBLE?MINT:r.seen?AMBER:STEEL,2,
            r.seen?eyeText[r.seen]:r.test?"Pendiente":"—");
    }
    int idx=lab.cursor;Reading r=lab.rows[idx];
    box(.006f,.451f,.513f,.104f,INK);
    snprintf(line,sizeof line,tr("0x%08X   /   %u cambios   /   %s"),map[idx].id,r.changes,
        tr(idx==OFF_STATE?"Solo lectura":idx>=AUXILIARY||idx==4?"Experimental":idx<PATTERNS?"Torreta":"Vehículo"));
    tx(.018f,.461f,.015f,STEEL,0,line);
    if(active){
        double remaining=(double)HOLD_MS-(double)(now-lab.trial.start);
        if(remaining<0)remaining=0;
        snprintf(line,sizeof line,tr("%s   %.1f s      Retroceso para cancelar"),tr(lab.trial.kind==MODE?"Cambio de patrón":lab.trial.want?"Encendiendo":"Apagando"),remaining/1000.);
        tx(.018f,.496f,.017f,AMBER,0,line);
        box(.018f,.537f,.488f,.004f,0x335264FF);
        if(remaining>0)box(.018f,.537f,.488f*(float)(remaining/HOLD_MS),.004f,AMBER);
    }else{
        tx(.018f,.49f,strlen(lab.status)>58?.0124f:.0146f,lab.lock?AMBER:WHITE,0,lab.status);
        if(linked())snprintf(line,sizeof line,tr("Enlace   /   %s   /   Num 0 para liberar"),tr(useText[lab.use[idx]]));
        else if(lab.output[idx].kind)strcpy(line,"Ctrl + Enter para liberar este grupo.");
        else if(r.automatic!=WAITING && r.automatic!=DONE)snprintf(line,sizeof line,tr("Automático   /   %s"),tr(actions[r.automatic]));
        else snprintf(line,sizeof line,"%s    /    %s",tr(testText[r.test]),tr(r.reset?resetText[r.reset]:"Observa la patrulla"));
        tx(.018f,.518f,.0146f,r.reset==REVIEW?AMBER:MINT,0,line);
    }
    tx(.018f,.571f,.015f,MINT,0,"Ctrl + Inicio   Automático       Retroceso   Detener");
    tx(.018f,.602f,.015f,WHITE,0,"Ctrl + Enter   Activar / soltar       Ctrl + Fin   Soltar todo");
    tx(.018f,.633f,.0148f,STEEL,0,"↑ ↓   Elegir     Enter   Probar     ←   Sin cambio     →   Visible");
    tx(.018f,.664f,.0148f,STEEL,0,"Inicio   Explorar      Fin   Guardar      Ctrl + F8   Panel");
    box(.006f,.703f,.513f,.069f,INK);
    tx(.018f,.713f,.0153f,MINT,0,"Q   6LS       Num 1 a 4   Perfiles       Num /   Ayuda");
    if(linked())strcpy(line,"Num 0   Soltar       Num *   Enlace automático");
    else if(preset.selected)snprintf(line,sizeof line,tr("%s   /   %d informes previos   /   %s"),tr(presetName[preset.selected]),
        preset.history.count,tr(preset.announced?"En uso":"Preparando"));
    else strcpy(line,"Respuesta     ·     Tránsito     ·     Escena     ·     Refuerzo");
    tx(.018f,.742f,.0143f,STEEL,0,line);
    if(lab.sweeping){
        box(.017f,.696f,.49f,.004f,0x335264FF);
        if(lab.next)box(.017f,.696f,.49f*((float)lab.next/N),.004f,MINT);
    }
}
static void refreshWindow(void){
    RECT rc;
    if(GetClientRect(GetForegroundWindow(),&rc)&&rc.right>200&&rc.bottom>200){
        ratio=(float)rc.bottom/(float)rc.right;if(ratio>1.f)ratio=1.f;
    }
}
static void switchInput(bool open){
    visible=open;
    if(!open){fleet=false;leaveCar();return;}
    configure();
    refreshWindow();
    nextCar=0;nextSample=0;
    for(size_t j=0;j<COUNT(keys);j++)down[keys[j]]=(GetAsyncKeyState(keys[j])&0x8000)!=0;
}
static void observe(uint64_t now){
    Ref v=myCar();
    uint64_t m=valid(v)?modelID(v):0;
    if(!m||!equalRef(v,lab.vehicle)||m!=lab.model){
        if(valid(lab.vehicle))leaveCar();
        if(!visible)return;
        if(m){
            char mods[96];modules(mods);
            beginCar(&lab,&bus,v,m,build,hook,mods);
            info("Unidad %016llX | %d/%d grupos | %s",(unsigned long long)m,detected(&lab),N,mods);
            lab.waiting=fleet;
            lab.due=now+2100;
            recheck=now+1800;
            nextSample=now;
        }
    }
    if(lab.scanned){
        lastSpeed=speedMS(v);stationary(&lab,lastSpeed,now);
        if(now>=nextSample){
            reversing=sense(REVERSE,v,0,0);
            bool scan=recheck && now>=recheck && !lab.trial.kind;
            if(scan)recheck=0;
            sample(&lab,&bus,scan);
            nextSample=now+220;
        }
    }
    nextCar=now+100;
}
#include "link.h"
static bool linked(void){return ls.active;}
static int linkedChoice(void){return ls.pending?ls.pending:ls.choice;}
static void loop(uint64_t now){
    static bool away;
    if(!foreground()){
        if(visible||ls.active||preset.selected||outputs())switchInput(false);
        resetTracker();
        away=true;return;
    }
    if(away){
        // Ignorar teclas que permanecían pulsadas mientras se usaba otra ventana.
        for(size_t k=0;k<COUNT(padKeys);k++)down[padKeys[k]]=(GetAsyncKeyState(padKeys[k])&0x8000)!=0;
        down['Q']=(GetAsyncKeyState('Q')&0x8000)!=0;
        away=false;
    }
    bool hot=edge(VK_F8),alt=edge(VK_F9),quick=edge(VK_F10),next=edge(VK_F11);
    bool control=ctrl(),q=edge('Q');
    int key=readPad(control);
    bool endHeld=control && (GetAsyncKeyState(VK_END)&0x8000);
    bool reserved=endHeld || (control && (hot||alt||quick||next));
    trackLights(now,key,q,reserved);
    if(ls.help)drawHelp();
    bool heldLights=ls.active||preset.selected||outputs();
    if(!visible && !hot && !alt && !quick && !next && !heldLights)return;
    if((hot||alt)&&control){
        blockGameKey(hot?VK_F8:VK_F9);
        if(visible && heldLights){
            visible=false;fleet=false;
            notify("Control en uso. Ctrl + Fin para liberar las luces.");
            return;
        }
        if(visible){switchInput(false);return;}
        if(heldLights){
            visible=true;refreshWindow();
            for(size_t j=0;j<COUNT(keys);j++)down[keys[j]]=(GetAsyncKeyState(keys[j])&0x8000)!=0;
        }else switchInput(true);
    }
    if(ls.active && (quick||next) && control && !endHeld){
        blockGameKey(quick?VK_F10:VK_F11);
        if(quick){
            ls.pause=true;ls.confirm=0;closeLink();
            advise("Perfil liberado. La torreta queda a cargo de 6LS.");
        }else if(barOn(ls.car)==1 && equalRef(myCar(),ls.car)){
            int choice=linkedChoice()%BOOST+1;
            beginLink(choice,0,now);
        }
        return;
    }
    // Un atajo puede abrir una sesión sin abrir el panel de diagnóstico.
    if((quick||next) && control && !(GetAsyncKeyState(VK_END)&0x8000)){
        blockGameKey(quick?VK_F10:VK_F11);
        bool silent=!visible;
        if(silent && !heldLights)switchInput(true);
        if(usable)observe(now);
        if(silent)visible=false;
        if(!usable)advise(message);
        else schedulePreset(now,!quick && next);
        if(!visible && !preset.selected && !outputs())leaveCar();
        if(visible)render(now);
        return;
    }
    if(!visible){
        if(heldLights){
            if(edge(VK_END)&&control){
                blockGameKey(VK_END);switchInput(false);
                notify("Se soltaron los controles del laboratorio.");return;
            }
            if(ls.active)return;
            if(now>=nextCar)observe(now);
            watchOutputs(now,preset.selected!=0);
            checkPreset(now);
            if(!outputs() && !preset.selected && valid(lab.vehicle))leaveCar();
        }
        return;
    }
    bool hits[256]={false};inputs(hits);
    if(hits[VK_ESCAPE]){switchInput(false);return;}
    if(!usable){render(now);return;}
    if(now>=nextCar || hits[VK_RETURN] || hits[VK_HOME] || hits[VK_END] || lab.trial.kind ||
       (lab.sweeping && now>=lab.due))observe(now);
    if(!ls.active)watchOutputs(now,preset.selected!=0);
    if(hits[VK_END] && control){
        ls.confirm=0;ls.pause=ls.bar==1;
        dropLink();
        endPreset();
        if(fleet)autoStop("Cancelado.");
        else finish(true);
        releaseAll();
        if(!lab.lock)note(&lab,"Todos los controles del laboratorio se soltaron.");
        render(now);return;
    }
    if(ls.active){
        if(hits[VK_BACK]){ls.pause=true;dropLink();note(&lab,"Control devuelto a 6LS.");}
        else if(hits[VK_END]){sample(&lab,&bus,false);save();}
        else if(hits[VK_HOME]||hits[VK_RETURN])note(&lab,"Num 0 libera el perfil antes de probar.");
        else{
            int delta=hits[VK_DOWN]-hits[VK_UP]+PAGE*(hits[VK_NEXT]-hits[VK_PRIOR]);
            if(delta)lab.cursor=(lab.cursor+delta+N)%N;
        }
        render(now);return;
    }
    if(preset.selected){
        if(hits[VK_BACK])cancelPreset("Perfil desactivado.");
        else{
            checkPreset(now);
            if(hits[VK_END]){sample(&lab,&bus,false);save();}
            else if(hits[VK_RETURN] || hits[VK_HOME])note(&lab,"Sal del perfil con Ctrl + F10 antes de probar.");
            else{
                int delta=hits[VK_DOWN]-hits[VK_UP]+PAGE*(hits[VK_NEXT]-hits[VK_PRIOR]);
                if(delta)lab.cursor=(lab.cursor+delta+N)%N;
            }
        }
        render(now);return;
    }
    if(hits[VK_BACK] && fleet){autoStop("Cancelado.");render(now);return;}
    if(!lab.scanned){
        if(hits[VK_HOME] && control)fleet=!fleet;
        render(now);return;
    }
    if(control&&hits[VK_HOME]){
        if(!lab.trial.kind||fleet)armFleet(now);
        render(now);return;
    }
    if(fleet && (lab.sweeping||lab.waiting)){
        if(hits[VK_RETURN] && lab.sweeping)autoStop("Cancelado.");
        else autoRun(now);
        render(now);return;
    }
    if(lab.trial.kind){
        int i=lab.trial.pos;
        if(hits[VK_BACK]||hits[VK_RETURN])finish(true);
        else{
            testTick(&lab,&bus,now,true);
            if(!lab.trial.kind){
                Reading a=lab.rows[i];info("%08X | %s | %s",map[i].id,tr(testText[a.test]),tr(resetText[a.reset]));
                if(a.reset==REVIEW||a.reset==UNCHECKED)notify("Revisa el estado de las luces.");
            }
        }
    }else if(hits[VK_RETURN]&&control){
        fleet=false;activate(now);
    }else{
        int delta=hits[VK_DOWN]-hits[VK_UP]+PAGE*(hits[VK_NEXT]-hits[VK_PRIOR]);
        if(delta){
            lab.cursor=(lab.cursor+delta+N)%N;
            note(&lab,lab.rows[lab.cursor].has!=1?"Este grupo no se detectó en la unidad.":lab.cursor==OFF_STATE?"Solo lectura.":lab.cursor>=AUXILIARY?"Grupo sin identificar. Observa qué luz cambia.":"Pulsa Enter con la unidad detenida y sin sirena.");
        }else if(hits[VK_HOME]){
            sample(&lab,&bus,true);note(&lab,"Exploración actualizada. Se conservan tus marcas.");
        }else if(hits[VK_END]){sample(&lab,&bus,false);save();}
        else if(hits[VK_LEFT]||hits[VK_RIGHT])markSeen(&lab,hits[VK_RIGHT]?VISIBLE:NO_CHANGE);
        else if(hits[VK_RETURN]){
            if(outputs())note(&lab,"Primero suelta los controles con Ctrl + Fin.");
            else if(startTest(&lab,&bus,now))info("Inicio %08X | vía %d",map[lab.cursor].id,lab.trial.kind);
        }
    }
    render(now);
}
#ifndef LL_TEST
static void run(void){
    scriptWait(1000);
    loadLanguage();
    info("1.3.1 iniciado | Ctrl + F8 | juego %u | ViceHook %06X",(unsigned)getGameVersion(),(unsigned)getHookVersion());
    notify("Enlace con la torreta listo. Q de 6LS · Num / para ayuda.");
    for(;;){loop(GetTickCount64());scriptWait(0);}
}
BOOL WINAPI DllMain(HINSTANCE mod,DWORD reason,LPVOID unused){
    (void)unused;
    if(reason==DLL_PROCESS_ATTACH){
        scriptRegister(mod,run);unloadHandlerRegister(mod,beforeUnload);
    }else if(reason==DLL_PROCESS_DETACH)scriptUnregister(mod);
    return TRUE;
}
#endif
