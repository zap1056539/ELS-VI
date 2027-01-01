// Perfiles locales. Un informe anterior solo orienta la selección.
// Se comprueban el vehículo y sus grupos actuales antes de cualquier orden.
#ifndef LL_PRESETS
#define LL_PRESETS
#include "history.h"
typedef struct {
    Evidence history;
    bool loaded, pending, announced, alternative;
    int selected, bar;
    uint64_t due, poll;
} Preset;
static Preset preset;
enum { TURN_L=5, TURN_R=6, HIGH_BEAM=7, FOG_LIGHT=13 };

static void advise(const char *msg){
    char text[220];
    snprintf(text,sizeof text,"%s",tr(msg));
    note(&lab,"%s",text);
    snprintf(text,sizeof text,LOG "%s",lab.status);
    showNotification(text);
}
static void endPreset(void){
    if(!preset.selected)return;
    preset.selected=0;
    preset.pending=false;
    for(int i=0;i<N;i++)if(lab.use[i]==REQUESTED)lab.use[i]=INTERRUPTED;
    releaseAll();
}
static void cancelPreset(const char *reason){
    endPreset();
    advise(lab.lock?"Verifica las luces antes de continuar.":reason);
}
// El dato más específico de la unidad actual prevalece sobre la sesión anterior.
// No convertimos una lectura del juego en una marca visual.
static int scoreOf(int i){
    const Reading *r=&lab.rows[i];
    if(r->has!=1 || r->reset==REVIEW || r->reset==UNCHECKED || r->test==CANCELLED)return 0;
    int mark=r->seen ? r->seen : preset.history.seen[i];
    int result=r->test ? r->test : preset.history.result[i];
    if(mark==NO_CHANGE || result==UNCONFIRMED)return 0;
    if(i>=AUXILIARY && !(mark==VISIBLE && result==READBACK))return 0;
    return mark==VISIBLE ? 3 : result==READBACK ? 2 : 1;
}
static bool freeGroup(int i){
    return scoreOf(i)>0 && present(lab.vehicle,map[i].id)==1 &&
        held(lab.vehicle,map[i].id)==0 && state(lab.vehicle,map[i].id)==0;
}
static bool takeGroup(int i,uint64_t now){
    if(!freeGroup(i))return false;
    lab.cursor=i;
    activate(now);
    if(!lab.output[i].kind)return false;
    lab.use[i]=REQUESTED;
    return true;
}
// Los números de torreta son preferencias de diseño. El juego decide el destello.
// No sustituir un patrón ambiguo, superpuesto o reservado por otro complemento.
static int bestBar(int current){
    int best=-1, rank=0;
    for(int i=0;i<PATTERNS;i++){
        if(lab.rows[i].has<0 || (lab.rows[i].has==1 && held(lab.vehicle,map[i].id)!=0))return -1;
    }
    for(int j=0;j<4;j++){
        int i=(preset.selected-1+j)%4;
        int score=scoreOf(i);
        if(!score || lab.use[i]==NOT_ANSWERED || (i!=current-1 && !freeGroup(i)))continue;
        if(i!=current-1 && !(current?canMode():canForce()))continue;
        if(score>rank){rank=score;best=i;}
    }
    return best;
}
static void schedulePreset(uint64_t now,bool next){
    int prev=preset.selected;
    if(prev && !next){cancelPreset("Perfil desactivado. Se devolvió el control.");return;}
    if(!usable || !lab.scanned || !sameCar(&lab,&bus) || !emergency()){
        advise("Necesitas una patrulla compatible y estar al volante.");return;
    }
    if(lab.lock || lab.trial.kind || fleet || (!prev && outputs())){
        advise("Primero detén las pruebas y libera los controles con Ctrl + Fin.");return;
    }
    if(!lab.stopped){advise("Detén la patrulla para elegir un perfil.");return;}
    if(sirenOn(lab.vehicle)!=0){advise("Apaga la sirena antes de elegir el perfil.");return;}
    if(prev)endPreset();
    if(lab.lock){advise("Verifica el último grupo antes de continuar.");return;}
    preset.selected=next?(prev?prev%BOOST+1:TRAFFIC):RESPONSE;
    preset.pending=true;
    preset.poll=0;
    preset.announced=false;
    preset.alternative=false;
    preset.due=now+(prev?350:0);
    note(&lab,"Preparando %s. Mantén la unidad detenida.",tr(presetName[preset.selected]));
    if(!visible && !stable(&lab,now))notify("Preparando luces. Espera un segundo sin avanzar.");
}
static void applyPreset(uint64_t now){
    if(!lab.stopped){cancelPreset("Se canceló el perfil al mover la unidad.");return;}
    if(now<preset.due || !stable(&lab,now))return;
    if(!sameCar(&lab,&bus)||!equalRef(myCar(),lab.vehicle)||sirenOn(lab.vehicle)!=0){
        cancelPreset("Cambió el vehículo o la sirena.");return;
    }
    stationary(&lab,speedMS(lab.vehicle),now);
    if(!stable(&lab,now)){cancelPreset("Se movió la unidad. Perfil cancelado.");return;}
    sample(&lab,&bus,true);
    if(!emergency()||!avail[ON]||!avail[LOCKED]){
        cancelPreset("Sin control verificable para esta patrulla.");return;
    }
    int bar=barOn(lab.vehicle), current=activeMode(lab.vehicle,&bus);
    if(bar<0 || current<0 || (bar && (current<1||current>4)) || (!bar && current!=0)){
        cancelPreset("Torreta incierta. Apaga las luces con su control habitual.");return;
    }
    if(!preset.loaded){
        readHistory(lab.model,&preset.history);
        preset.loaded=true;
    }
    preset.bar=bar;
    preset.pending=false;
    lab.lastPreset=preset.selected;
    lab.previousReports=preset.history.count;
    lab.dirty=true;
    memset(lab.use,0,sizeof lab.use);
    int best=bestBar(current);
    int cursor=lab.cursor;
    if(best>=0){
        if(current==best+1)lab.use[best]=ALREADY_ON;
        else if(!takeGroup(best,now))best=-1;
    }
    if(preset.selected==TRAFFIC && freeGroup(TURN_L) && freeGroup(TURN_R)){
        if(takeGroup(TURN_L,now) && !takeGroup(TURN_R,now)){
            releaseOne(TURN_L);
            lab.use[TURN_L]=INTERRUPTED;
        }
    }else if(preset.selected==SCENE){
        takeGroup(HIGH_BEAM,now);
        takeGroup(FOG_LIGHT,now);
    }else if(preset.selected==BOOST){
        for(int i=AUXILIARY;i<N;i++)if(scoreOf(i)>0)takeGroup(i,now);
    }
    lab.cursor=best>=0?best:cursor;
    if(best<0)for(int i=0;i<N;i++)if(lab.output[i].kind){lab.cursor=i;break;}
    info("Perfil %s | %d informes de modelo | torreta %d | %d órdenes",
         tr(presetName[lab.lastPreset]),lab.previousReports,best+1,outputs());
    if(!outputs() && best<0){
        cancelPreset("Sin grupos libres para este perfil. Prueba la torreta con Q en 6LS.");return;
    }
    note(&lab,"%s. Comprobando la respuesta de la unidad.",tr(presetName[preset.selected]));
}
// El perfil nunca vuelve a imponer un ajuste perdido. Se devuelve el control
// ante un cambio externo y se mantienen juntas ambas direccionales.
static void checkPreset(uint64_t now){
    if(!preset.selected)return;
    if(preset.pending){applyPreset(now);return;}
    if(now<preset.poll)return;
    preset.poll=now+150;
    if(!sameCar(&lab,&bus) || barOn(lab.vehicle)!=preset.bar || sirenOn(lab.vehicle)!=0){
        cancelPreset("Cambio de torreta o sirena. Perfil detenido.");return;
    }
    int ok=0,external=0,waiting=0,pattern=0;
    bool lost=false;
    for(int i=0;i<N;i++){
        int *u=&lab.use[i];
        if(*u==ALREADY_ON){
            if(activeMode(lab.vehicle,&bus)!=i+1){*u=INTERRUPTED;lost=true;}
            else {external++;pattern=i+1;}
        }else if(*u==REQUESTED || *u==ANSWERED){
            if(!lab.output[i].kind){
                if(*u==ANSWERED){*u=INTERRUPTED;lost=true;}
                else *u=NOT_ANSWERED;
                lab.dirty=true;
            }else if(lab.output[i].matches){
                if(*u!=ANSWERED)lab.dirty=true;
                *u=ANSWERED;
                ok++;
                if(i<4)pattern=i+1;
            }else waiting++;
        }
    }
    if(lost || lab.lock){cancelPreset("Cambió el control de una luz. Perfil detenido.");return;}
    if(waiting)return;
    if(preset.selected==TRAFFIC && !!lab.output[TURN_L].kind != !!lab.output[TURN_R].kind){
        int i=lab.output[TURN_L].kind?TURN_L:TURN_R;
        releaseOne(i);
        lab.use[i]=INTERRUPTED;
        ok--;
    }
    if(lab.lock){cancelPreset("Comprueba las luces de la unidad.");return;}
    // Una sola alternativa si el juego ignoró por completo la primera solicitud.
    // Exige lectura de apagado, sin bloqueo, sin otro patrón ni sirena y al volante.
    if(!pattern && !preset.bar && !preset.announced && !preset.alternative){
        int failed=-1;
        for(int i=0;i<4;i++)if(lab.use[i]==NOT_ANSWERED)failed=i;
        if(failed>=0 && stable(&lab,now) && equalRef(myCar(),lab.vehicle)){
            preset.alternative=true;
            stationary(&lab,speedMS(lab.vehicle),now);
            if(stable(&lab,now) && freeGroup(failed) && activeMode(lab.vehicle,&bus)==0){
                int other=bestBar(0);
                if(other>=0 && takeGroup(other,now)){
                    info("El grupo %d no respondió. Alternativa %d.",failed+1,other+1);
                    return;
                }
            }
        }
    }
    if(!ok && !external){cancelPreset("Ningún grupo respondió. Prueba con Q en 6LS.");return;}
    if(!preset.announced){
        char text[128];
        preset.announced=true;
        if(ok==0)snprintf(text,sizeof text,tr("%s · Torreta %d ya encendida. Conserva su control."),tr(presetName[preset.selected]),pattern);
        else if(pattern)snprintf(text,sizeof text,tr("%s · Torreta %d · %d grupos en uso. Ctrl + F10 para salir."),tr(presetName[preset.selected]),pattern,ok);
        else snprintf(text,sizeof text,tr("%s · Sin torreta · %d grupos en uso. Ctrl + F10 para salir."),tr(presetName[preset.selected]),ok);
        advise(text);
    }
}
#endif
