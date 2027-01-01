// Enlace de iluminación. El 6LS conserva Q, el encendido de la torreta y el audio.
// El observador no genera teclas ni reclama una torreta apagada.
#ifndef LL_LINK
#define LL_LINK
#include "favorites.h"
enum { CAB_LIGHT=10 };
typedef struct {
    Ref car;
    uint64_t model, poll, rapid, confirm, check;
    int bar, favorite;
    bool active, pair, help, pause, monitor;
    bool cached;
    Evidence history;
    int choice, pending;
    uint64_t activateAt;
} LinkState;
static LinkState ls={.bar=-1,.monitor=true};
static void linkMsg(const char *fmt,...){
    char msg[144];
    va_list args;va_start(args,fmt);vsnprintf(msg,sizeof msg,tr(fmt),args);va_end(args);
    advise(msg);
}
// La orden de patrón solo se deshace si la torreta sigue encendida con
// nuestro patrón. Un apagado, otro patrón o un bloqueo externo prevalecen.
static void detachLight(int i){
    Trial t=lab.output[i];
    if(!t.kind)return;
    if(t.kind==MODE){
        lab.output[i]=(Trial){0};
        Ref v=lab.vehicle;
        if(sameCar(&lab,&bus) && barOn(v)==1 && activeMode(v,&bus)==i+1 &&
           t.previousMode>=1 && t.previousMode<=4 && canMode() &&
           present(v,map[t.previousMode-1].id)==1 &&
           held(v,map[t.previousMode-1].id)==0 && held(v,map[i].id)==0){
            selectPattern(v,t.previousMode);
        }
    }else releaseOne(i);
    if(lab.use[i]==REQUESTED)lab.use[i]=INTERRUPTED;
    lab.dirty=true;
}
static void dropLink(void){
    if(!ls.active)return;
    for(int i=N-1;i>=0;i--)detachLight(i);
    ls.active=ls.pair=false;
    ls.choice=ls.pending=0;
    if(sameCar(&lab,&bus))sample(&lab,&bus,false);
}
static void closeLink(void){
    dropLink();
    if(!visible && valid(lab.vehicle) && !preset.selected && !outputs())leaveCar();
}
static void resetTracker(void){
    bool monitor=ls.monitor;
    ls=(LinkState){.bar=-1,.monitor=monitor};
}
static bool targetReady(void){
    return usable && lab.scanned && !fleet && !lab.trial.kind && !lab.lock &&
        !preset.selected && lab.model==ls.model && equalRef(lab.vehicle,ls.car) &&
        sameCar(&lab,&bus) && barOn(lab.vehicle)==1 && emergency();
}
// Las órdenes en marcha solo existen con la torreta ya activa y una unidad
// verificada. No usan startTest(), que continúa exigiendo vehículo detenido.
static bool linkedLight(int i,uint64_t now){
    if(i<0 || i>=N || lab.output[i].kind || !targetReady() || !freeGroup(i))return false;
    Ref v=lab.vehicle;
    Trial t={.pos=i,.before=0,.want=1,.initialBar=1,.start=now,.lastPoll=now};
    if(i<4){
        int m=activeMode(v,&bus);
        if(m<1 || m>4 || m==i+1 || !canMode())return false;
        for(int j=0;j<PATTERNS;j++)if(lab.rows[j].has==1 && held(v,map[j].id)!=0)return false;
        t.kind=MODE;t.previousMode=m;
        selectPattern(v,i+1);
    }else{
        if(!(i==TURN_L || i==TURN_R || i==HIGH_BEAM || i==FOG_LIGHT || i==CAB_LIGHT || i>=AUXILIARY))return false;
        if(!canForce())return false;
        t.kind=SINGLE;
        forceGroup(v,map[i].id,1);
    }
    lab.output[i]=t;
    lab.use[i]=REQUESTED;
    lab.dirty=true;
    lab.cursor=i;
    info("Enlace · orden %08X",map[i].id);
    return true;
}
static void clearTurns(void){
    ls.pair=false;
    detachLight(TURN_L);detachLight(TURN_R);
}
static bool bothTurns(uint64_t now){
    if(!freeGroup(TURN_L)||!freeGroup(TURN_R))return false;
    if(!linkedLight(TURN_L,now))return false;
    if(!linkedLight(TURN_R,now)){detachLight(TURN_L);return false;}
    ls.pair=true;
    return true;
}
static int extraLights(uint64_t now){
    int n=0;
    for(int i=AUXILIARY;i<N;i++)if(scoreOf(i)>0 && linkedLight(i,now))n++;
    return n;
}
static void runLinkedProfile(int choice,uint64_t now){
    if(!targetReady() || !equalRef(myCar(),lab.vehicle))return;
    ls.choice=choice;
    ls.pending=0;
    ls.check=now+125;
    lab.lastPreset=choice;lab.previousReports=preset.history.count;
    memset(lab.use,0,sizeof lab.use);
    lab.dirty=true;
    int current=activeMode(lab.vehicle,&bus);
    int wanted=choice-1;
    // Preferencia explícita. Si no es posible, conservar el patrón de 6LS.
    if(current>=1 && current<=4){
        if(current==choice || !linkedLight(wanted,now))lab.use[current-1]=ALREADY_ON;
    }
    switch(choice){
        case TRAFFIC: bothTurns(now);break;
        case SCENE: linkedLight(HIGH_BEAM,now);linkedLight(FOG_LIGHT,now);break;
        case BOOST: extraLights(now);break;
        default:break;
    }
    info("Enlace · %s · torreta previa %d · %d solicitudes",tr(presetName[choice]),current,outputs());
    if(outputs())linkMsg("%s · Activando luces. Num / para ver los controles.",tr(presetName[choice]));
    else if(current==choice)linkMsg("%s · Torreta %d de 6LS. Num / para controles.",tr(presetName[choice]),choice);
    else linkMsg("%s · Se conserva la torreta de 6LS. Sin grupos adicionales.",tr(presetName[choice]));
}
static void toggleExtra(int key,uint64_t now){
    if(!targetReady() || !equalRef(myCar(),lab.vehicle))return;
    if(ls.pending){advise("Espera a que termine el cambio de perfil.");return;}
    ls.check=now+125;
    if(key==VK_NUMPAD0+5){
        bool off=ls.pair;
        clearTurns();
        if(off)advise("Intermitentes liberadas.");
        else advise(bothTurns(now)?"Intermitentes solicitadas.":"Se necesitan las dos direccionales libres.");
    }else if(key==VK_ADD || key==VK_SUBTRACT){
        int i=key==VK_ADD?TURN_R:TURN_L;
        bool off=lab.output[i].kind && !ls.pair;
        clearTurns();
        if(off)advise("Direccional liberada.");
        else linkMsg("%s · %s",tr(map[i].name),tr(linkedLight(i,now)?"Solicitada":"No disponible"));
    }else if(key==VK_NUMPAD0+9){
        bool off=false;
        for(int i=AUXILIARY;i<N;i++)if(lab.output[i].kind){off=true;detachLight(i);}
        if(off)advise("Se liberaron los auxiliares.");
        else if(!extraLights(now))advise("Sin auxiliares libres con lectura y marca Visible.");
        else advise("Auxiliares solicitados.");
    }else{
        int i=key==VK_NUMPAD0+6?HIGH_BEAM:key==VK_NUMPAD0+7?FOG_LIGHT:CAB_LIGHT;
        if(lab.output[i].kind){detachLight(i);linkMsg("%s · Control liberado.",tr(map[i].name));}
        else linkMsg("%s · %s",tr(map[i].name),tr(linkedLight(i,now)?"Activación solicitada":"Ocupada o no disponible"));
    }
}
static void watchLink(uint64_t now){
    if(!ls.active)return;
    if(!targetReady() || !equalRef(myCar(),lab.vehicle)){
        closeLink();return;
    }
    if(ls.pending){
        if(now>=ls.activateAt)runLinkedProfile(ls.pending,now);
        return;
    }
    if(now<ls.check)return;
    ls.check=now+150;
    bool missed=false;
    for(int i=0;i<N;i++){
        Trial *t=&lab.output[i];
        if(!t->kind)continue;
        int on=state(lab.vehicle,map[i].id);
        int lock=held(lab.vehicle,map[i].id);
        bool ok=on==1 && (t->kind==MODE ? lock==0 && activeMode(lab.vehicle,&bus)==i+1 : lock==1);
        if(ok){
            if(!t->matches){
                t->matches=1;lab.use[i]=ANSWERED;lab.dirty=true;
                info("Enlace · lectura %08X",map[i].id);
            }
            continue;
        }
        if(!t->matches && now-t->start<650)continue;
        lab.use[i]=t->matches?INTERRUPTED:NOT_ANSWERED;
        missed=true;
        if(t->kind==MODE){
            // Dejar íntegro el cambio de patrón de OVER RIDE o de otro controlador.
            lab.output[i]=(Trial){0};lab.dirty=true;
        }else if(ls.pair && (i==TURN_L || i==TURN_R))clearTurns();
        else detachLight(i);
    }
    if(missed)advise("Un grupo no respondió o cambió de control. No se repetirá.");
}
// Se usan solo códigos del teclado numérico. No se intercepta Q ni la fila superior.
static const int padKeys[]={VK_NUMPAD0,VK_NUMPAD0+1,VK_NUMPAD0+2,VK_NUMPAD0+3,VK_NUMPAD0+4,
    VK_NUMPAD0+5,VK_NUMPAD0+6,VK_NUMPAD0+7,VK_NUMPAD0+8,VK_NUMPAD0+9,VK_ADD,VK_SUBTRACT,VK_MULTIPLY,VK_DIVIDE};
static int readPad(bool control){
    int key=0;
    for(size_t k=0;k<COUNT(padKeys);k++)if(edge(padKeys[k])&&!key)key=padKeys[k];
    if(!key || control || !(GetKeyState(VK_NUMLOCK)&1) ||
       (GetAsyncKeyState(VK_MENU)&0x8000) || (GetAsyncKeyState(VK_SHIFT)&0x8000))return 0;
    return key;
}
static bool compatible(Ref v){
    if(sense(IS_POLICE,v,0,0)==1)return true;
    const uint64_t *p=call(VEH_CLASS,v,0,0,0,0,0);
    if(p && (uint32_t)*p==18)return true;
    for(int i=0;i<PATTERNS;i++)if(present(v,map[i].id)==1)return true;
    return false;
}
static void beginLink(int choice,int extra,uint64_t now){
    if(!ls.active && (outputs() || lab.trial.kind || fleet || preset.selected || lab.lock))return;
    if(!valid(lab.vehicle)){
        char mods[96];modules(mods);
        beginCar(&lab,&bus,ls.car,ls.model,build,hook,mods);
        recheck=now+1800;nextSample=now;nextCar=now;
    }
    if(!targetReady() || !equalRef(myCar(),lab.vehicle))return;
    if(!preset.loaded){
        if(!ls.cached){
            readHistory(lab.model,&ls.history);
            ls.cached=true;
        }
        preset.history=ls.history;
        preset.loaded=true;
    }
    bool changing=ls.active && choice && outputs();
    if(choice && ls.active)dropLink();
    if(lab.lock){advise("Verifica los controles de la patrulla.");return;}
    ls.active=true;
    if(choice){
        if(changing){ls.pending=choice;ls.activateAt=now+165;}
        else runLinkedProfile(choice,now);
    }
    if(extra)toggleExtra(extra,now);
}
static void drawHelp(void){
    float w=.413f*ratio,x=1.f-w-.023f,y=.060f;
    drawRect(x,y,w,.291f,DARK);
    drawRect(x,y,w,.003f,MINT);
    char line[92];
    snprintf(line,sizeof line,"ELS VI  ·  Q  /  %s  ·  %s",tr(ls.monitor?"ENLACE":"MANUAL"),
        tr(ls.pending?presetName[ls.pending]:ls.choice?presetName[ls.choice]:ls.favorite?presetName[ls.favorite]:"Sin perfil"));
    const char *lines[]={line,"1  Respuesta           2  Tránsito","3  Escena                4  Refuerzo",
        "5  Intermitentes       6  Altas","7  Niebla                 8  Cabina","9  Auxiliares            0  Soltar",
        "−  Izquierda             +  Derecha","*  Enlace                 /  Ayuda"};
    for(size_t i=0;i<COUNT(lines);i++)drawText(tr(lines[i]),x+.015f*ratio,y+.016f+.033f*i,.0158f,
        !i?MINT:(i==7?STEEL:WHITE),0);
}
// Se confirma el encendido real, independientemente del orden de ejecución de 6LS.
// Q acelera la consulta, pero la orden viene de la transición de la torreta.
static void trackLights(uint64_t now,int key,bool q,bool reserved){
    if(!configured)configure();
    if(!usable || !avail[BAR])return;
    if(q)ls.rapid=now+950;
    if(!key && !q && now<ls.poll)return;
    Ref car=myCar();
    uint64_t model=valid(car)?modelID(car):0;
    if(!model || !equalRef(car,ls.car) || ls.model!=model){
        if(ls.active)closeLink();
        resetTracker();
        ls.car=car;ls.model=model;
        if(q)ls.rapid=now+950;
    }
    ls.poll=now+(!model?280:ls.active || ls.confirm || now<ls.rapid ? 55:160);
    if(!model)return;
    int bar=barOn(car),old=ls.bar;
    ls.bar=bar;
    if(bar!=1){
        ls.confirm=0;
        if(bar==0)ls.pause=false;
        if(ls.active)closeLink();
    }
    // Volver a leer pruebas posteriores, sin abrir informes en cada pulsación de Q.
    if(lab.trial.kind || fleet){ls.cached=false;preset.loaded=false;}
    bool busy=lab.trial.kind || fleet || preset.selected || (!ls.active && outputs()) || lab.lock;
    if(busy || reserved)ls.confirm=0;
    if(!reserved && !busy && ls.monitor && !ls.pause && !ls.active && bar==1 &&
       (old==0 || (old<0 && q)))ls.confirm=now+80;
    bool ready=ls.confirm && now>=ls.confirm && bar==1;
    if(!key && !ready){
        if(ls.active)watchLink(now);
        return;
    }
    if(ready)ls.confirm=0;
    if(!compatible(car))return;
    if(!ls.favorite)ls.favorite=favoriteRead(model);
    if(key && !reserved)blockGameKey(key);
    if(reserved)return;
    if(key==VK_DIVIDE){
        ls.help=!ls.help;
        if(ls.help)refreshWindow();
        key=0;
    }
    if(key==VK_MULTIPLY){
        ls.monitor=!ls.monitor;
        ls.confirm=0;
        if(!ls.monitor && ls.active)closeLink();
        ls.pause=false;
        if(ls.monitor && bar==1 && !busy)ls.confirm=now+80;
        advise(ls.monitor?"Enlace automático activo.":"Enlace automático en pausa durante esta sesión.");
        return;
    }
    if(key==VK_NUMPAD0){
        ls.confirm=0;ls.pause=bar==1;
        if(ls.active)closeLink();
        if(preset.selected)endPreset();
        if(fleet)autoStop("Cancelado.");
        else finish(true);
        releaseAll();
        if(!visible && valid(lab.vehicle))leaveCar();
        advise("Controles liberados. Q sigue a cargo de 6LS.");
        return;
    }
    if(busy){
        if(key)advise("Detén la prueba o libera controles con Ctrl + Fin.");
        return;
    }
    int choice=0;
    if(key>VK_NUMPAD0 && key<=VK_NUMPAD0+4){
        choice=key-VK_NUMPAD0;
        ls.favorite=choice;
        bool saved=favoriteSave(model,choice);
        if(!saved)notify("No se guardó la preferencia. Se usará en esta unidad.");
        ls.confirm=0;ls.pause=false;
        if(bar!=1){
            linkMsg("%s · %s",tr(presetName[choice]),tr(ls.monitor?"Listo para la próxima Q.":"Activa el enlace con Num *."));
            return;
        }
        key=0;
    }else if(ready || (ls.confirm && bar==1 && key)){
        choice=ls.favorite;ls.confirm=0;
    }
    if(key && bar!=1){advise("Primero enciende la torreta con Q.");return;}
    if((choice || key) && bar==1){
        if(valid(lab.vehicle) && (!equalRef(lab.vehicle,car)||lab.model!=model))leaveCar();
        beginLink(choice,key,now);
    }
    if(ls.active)watchLink(now);
}
#endif
