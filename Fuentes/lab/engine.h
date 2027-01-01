// ELS VI 1.3.1 | Motor independiente de Windows para el laboratorio.
#ifndef ELSVI_ENGINE
#define ELSVI_ENGINE
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <math.h>
#include "lang.h"
#define BUILD_TARGET 1794606036u
#define HOLD_MS 3000u
#define STILL_MS 1000u
#define COUNT(a) (sizeof(a)/sizeof((a)[0]))
typedef struct { uint64_t a, b; } Ref;
typedef struct { uint32_t id; const char *name; } Channel;
/* Identificadores públicos de grupos, no de LED. Referencias en FUENTES.md.
   Las primeras cinco entradas corresponden a los modos 1 a 5 del vehículo. */
static const Channel map[] = {
    {0x4033CB99u,"Torreta 1"}, {0xD3E033B7u,"Torreta 2"},
    {0x30A142F2u,"Torreta 3"}, {0x4B149EA1u,"Torreta 4"},
    {0x27C96086u,"Torreta 5 · posible cruce"},
    {0xE91D4563u,"Direccional izquierda"}, {0xF9C8D7FCu,"Direccional derecha"},
    {0xE3A0BAC9u,"Luces altas"}, {0xC6A2C4F2u,"Luces bajas"},
    {0x6D5BC0DCu,"Luz de freno"}, {0xBD3F844Bu,"Luz de cabina"},
    {0x82C20DEFu,"Posición"}, {0x3EDD8F5Cu,"Luces de día"},
    {0x9A7EC23Cu,"Niebla"}, {0xDB343CA9u,"Faros · grupo general"},
    {0x964DEABDu,"Estado de apagado"}, {0x5D24F2B3u,"Letrero de taxi"},
    {0x45497C0Du,"Auxiliar 01"}, {0x557DF5F6u,"Auxiliar 02"},
    {0x6AD8E078u,"Auxiliar 03"}, {0xC933E605u,"Auxiliar 04"},
    {0x7D431096u,"Auxiliar 05"}, {0x46772250u,"Auxiliar 06"},
    {0x2A4E5201u,"Auxiliar 07"}, {0xA9C5BA9Eu,"Auxiliar 08"},
    {0xE8752627u,"Auxiliar 09"}, {0x3C4FC2DAu,"Auxiliar 10"}
};
enum { N = COUNT(map), PATTERNS = 5, OFF_STATE = 15, AUXILIARY = 17 };
enum { NONE, READBACK, UNCONFIRMED, CANCELLED };
enum { PENDING, VISIBLE, NO_CHANGE };
enum { UNTRIED, RESTORED, RELEASED, REVIEW, UNCHECKED };
enum { IDLE, SINGLE, MODE };
enum { PRESET_NONE, RESPONSE, TRAFFIC, SCENE, BOOST };
enum { SKIPPED, REQUESTED, ANSWERED, NOT_ANSWERED, ALREADY_ON, INTERRUPTED };
static const char *const presetName[]={"Ninguno","Respuesta","Tránsito","Escena","Refuerzo"};
static const char *const useText[]={"Sin solicitar","Solicitado","Respondió","Sin respuesta","Ya encendida","Interrumpido"};
static const char *const testText[] = {"Sin probar","Lectura confirmada","Sin confirmar","Interrumpida"};
static const char *const eyeText[] = {"Pendiente","Visible","Sin cambio"};
static const char *const resetText[] = {"Sin probar","Estado previo","Liberado","Revisar","Sin verificar"};
enum { ROUTE_NONE, ROUTE_PART, ROUTE_OK };
enum { WAITING, DONE, ABSENT, READONLY, NO_DATA, BUSY, UNSUPPORTED, HALTED };
static const char *const routes[]={"Manual","Automático parcial","Automático completo"};
static const char *const actions[]={"Sin probar","Probado","No detectado","Solo lectura","Sin dato","Canal reservado","Control no disponible","Interrumpido"};
typedef struct {
    int has, on, test, seen, reset;
    int automatic;
    unsigned changes;
} Reading;
typedef struct {
    int kind, pos, before, want, previousMode, initialBar;
    unsigned matches;
    uint64_t start, lastPoll;
} Trial;
typedef struct {
    Ref vehicle;
    uint64_t model;
    uint32_t game, hook;
    char mods[96];
    Reading rows[N];
    Trial trial;
    Trial output[N];
    int route, next, tested, savedMark;
    int lastPreset, previousReports, use[N];
    uint64_t due, checkOutput;
    bool sweeping, waiting;
    int cursor;
    bool dirty, stopped, lock, scanned;
    uint64_t stoppedSince;
    char status[144];
} Lab;
// Las consultas con tres estados devuelven -1 si la llamada no está disponible.
typedef struct {
    bool (*alive)(Ref);
    uint64_t (*model)(Ref);
    int (*has)(Ref,uint32_t);
    int (*on)(Ref,uint32_t);
    int (*forced)(Ref,uint32_t);
    int (*bar)(Ref);
    int (*sound)(Ref);
    bool (*canForce)(void);
    bool (*canMode)(void);
    void (*force)(Ref,uint32_t,int);
    void (*release)(Ref,uint32_t);
    void (*mode)(Ref,int);
} Bus;
static inline bool equalRef(Ref a, Ref b){return a.a==b.a && a.b==b.b;}
static inline bool valid(Ref a){return a.a || a.b;}
static void note(Lab *s, const char *fmt, ...){
    va_list ap; va_start(ap,fmt); vsnprintf(s->status,sizeof s->status,tr(fmt),ap); va_end(ap);
}
static bool sameCar(const Lab *s,const Bus *b){
    return valid(s->vehicle) && s->model && b->alive(s->vehicle) && b->model(s->vehicle)==s->model;
}
static void sample(Lab *s,const Bus *b,bool scan){
    for(int i=0;i<N;i++){
        Reading *r=&s->rows[i];
        if(scan) r->has=b->has(s->vehicle,map[i].id);
        int v=r->has==1 ? b->on(s->vehicle,map[i].id) : -1;
        if(s->scanned && r->on>=0 && v>=0 && v!=r->on){
            ++r->changes;
            s->dirty=true;
        }
        r->on=v;
    }
    if(scan){s->dirty=true; s->scanned=true;}
}
static int detected(const Lab *s){
    int n=0;
    for(int i=0;i<N;i++) n+=s->rows[i].has==1;
    return n;
}
static void beginCar(Lab *s,const Bus *b,Ref v,uint64_t model,uint32_t build,uint32_t hook,const char *mods){
    memset(s,0,sizeof *s);
    s->vehicle=v; s->model=model; s->game=build; s->hook=hook;
    snprintf(s->mods,sizeof s->mods,"%s",mods);
    for(int i=0;i<N;i++) s->rows[i].has=s->rows[i].on=-1;
    if(build!=BUILD_TARGET||!sameCar(s,b)){note(s,"Vehículo o versión sin identificar."); return;}
    sample(s,b,true);
    for(int i=0;i<N;i++) if(s->rows[i].has==1){s->cursor=i;break;}
    if(!detected(s)) note(s,"Sin canales detectados. Revisa el puente y vuelve a explorar.");
    else note(s,"Lectura en vivo. Elige un canal para probarlo.");
}
static void stationary(Lab *s,float speed,uint64_t now){
    if(!isfinite(speed)||speed<0.f||speed>0.15f){s->stopped=false;return;}
    if(!s->stopped){s->stopped=true;s->stoppedSince=now;}
}
static bool stable(const Lab *s,uint64_t now){return s->stopped && now-s->stoppedSince>=STILL_MS;}
// Una bandera 5 puede venir junto con la 1. Ninguna otra combinación se supone inequívoca.
static int activeMode(Ref v,const Bus *b){
    int mask=0;
    for(int j=0;j<PATTERNS;j++){
        int h=b->has(v,map[j].id);
        if(h<0)return -1;
        if(!h)continue;
        int a=b->on(v,map[j].id);
        if(a<0)return -1;
        if(a)mask|=1<<j;
    }
    if(mask==17)return 1;
    for(int j=0;j<PATTERNS;j++)if(mask==(1<<j))return j+1;
    return mask?-1:0;
}
static bool startTest(Lab *s,const Bus *b,uint64_t now){
    if(s->trial.kind || !s->scanned || s->cursor<0 || s->cursor>=N)return false;
    int i=s->cursor; Ref v=s->vehicle; uint32_t id=map[i].id;
    if(s->lock){note(s,"Revisa la restauración antes de volver a abrir.");return false;}
    if(s->game!=BUILD_TARGET||!sameCar(s,b)){note(s,"Vehículo o versión sin identificar.");return false;}
    if(!stable(s,now)){note(s,"Detente un segundo antes de probar.");return false;}
    if(i==OFF_STATE){note(s,"El estado de apagado es de solo lectura.");return false;}
    if(s->rows[i].has!=1||b->has(v,id)!=1){note(s,"Canal no detectado en esta unidad.");return false;}
    int before=b->on(v,id), bar=b->bar(v);
    if(before<0||bar<0||b->sound(v)!=0){note(s,"Apaga la sirena. Se requieren lecturas válidas.");return false;}
    if(b->forced(v,id)!=0){note(s,"Canal reservado o sin lectura de control.");return false;}
    Trial t={.pos=i,.before=before,.want=!before,.initialBar=bar,.start=now,.lastPoll=now};
    if(i<PATTERNS && bar){
        if(i==4){note(s,"Grupo 5 compartido. Apaga la torreta para aislarlo.");return false;}
        int prev=activeMode(v,b);
        if(prev<1 || prev>4 || !b->canMode() || b->forced(v,map[prev-1].id)!=0){
            note(s,"Patrón previo incierto. Apaga la torreta con Q.");return false;
        }
        if(prev==i+1 || before){note(s,"Ya activo. Apaga la torreta para probarlo aislado.");return false;}
        t.kind=MODE; t.previousMode=prev; t.want=1;
    }else{
        if(!b->canForce()){note(s,"Falta control reversible. Solo lectura.");return false;}
        t.kind=SINGLE;
    }
    s->trial=t;
    s->rows[i].test=UNCONFIRMED; s->rows[i].reset=UNCHECKED; s->rows[i].seen=PENDING;
    s->dirty=true;
    if(t.kind==MODE)b->mode(v,i+1);
    else b->force(v,id,t.want);
    note(s,"Prueba temporal en curso.");
    return true;
}
// Solo se toca la referencia original, aunque el conductor cambie de unidad.
// Una orden externa de apagado o cambio de patrón tiene prioridad.
static void stopTest(Lab *s,const Bus *b,bool interrupted){
    Trial t=s->trial;
    if(!t.kind)return;
    Ref v=s->vehicle; int i=t.pos; uint32_t id=map[i].id;
    Reading *r=&s->rows[i];
    r->test=interrupted?CANCELLED:(t.matches>=2?READBACK:UNCONFIRMED);
    r->reset=UNCHECKED;
    if(sameCar(s,b)){
        if(t.kind==SINGLE){
            int held=b->forced(v,id), cur=b->on(v,id);
            // Si la orden activa ya cambió, no soltar el bloqueo de otro módulo.
            bool ours=(held==1 && cur==t.want);
            if(ours){
                b->force(v,id,t.before);
                b->release(v,id);
            }
            int still=b->forced(v,id), state=b->on(v,id);
            if(ours && still==1){b->release(v,id);still=b->forced(v,id);}
            if(still==1)r->reset=REVIEW;
            else if(still==0 && state==t.before)r->reset=RESTORED;
            else if(still==0 && ours)r->reset=RELEASED;
            else if(state!=t.before)r->reset=REVIEW;
        }else{
            int mode=activeMode(v,b);
            if(b->bar(v)==1 && mode==i+1 && b->sound(v)==0 &&
               b->forced(v,id)==0 && b->forced(v,map[t.previousMode-1].id)==0){
                b->mode(v,t.previousMode);
                mode=activeMode(v,b);
            }
            if(mode==t.previousMode)r->reset=RESTORED;
            else if(mode==i+1 && b->bar(v)==1)r->reset=REVIEW;
        }
        sample(s,b,false);
    }
    if(r->reset==REVIEW)s->lock=true;
    s->dirty=true;
    memset(&s->trial,0,sizeof s->trial);
    if(r->reset==REVIEW)note(s,"Revisa las luces. Restauración sin confirmar.");
    else note(s,interrupted?"Se canceló la prueba.":"Marca el cambio con las flechas izquierda o derecha.");
}
static void testTick(Lab *s,const Bus *b,uint64_t now,bool allowed){
    Trial *t=&s->trial;
    if(!t->kind)return;
    if(!allowed||!s->stopped||!sameCar(s,b)){stopTest(s,b,true);return;}
    if(now-t->lastPoll>=100){
        t->lastPoll=now;
        Ref v=s->vehicle;
        int bar=b->bar(v);
        if(bar!=t->initialBar || b->sound(v)!=0){stopTest(s,b,true);return;}
        int state=b->on(v,map[t->pos].id);
        if(t->kind==MODE){
            int m=activeMode(v,b);
            if(m!=t->pos+1 && m!=t->previousMode){stopTest(s,b,true);return;}
            if(m!=t->pos+1)state=-1;
        }
        if(t->matches && state!=t->want){stopTest(s,b,true);return;}
        if(state==t->want)++t->matches;
        else t->matches=0;
    }
    if(now-t->start>=HOLD_MS)stopTest(s,b,false);
}
static void markSeen(Lab *s,int mark){
    Reading *r=&s->rows[s->cursor];
    if(!r->test||r->test==CANCELLED||s->trial.kind){note(s,"Primero realiza una prueba completa.");return;}
    r->seen=r->seen==mark?PENDING:mark;
    s->dirty=true;
    note(s,"Observación visual: %s",tr(eyeText[r->seen]));
}
static const char *tri(int x){return x<0?"null":x?"true":"false";}
// Todos los textos se seleccionan de listas fijas internas (UTF-8).
// Sin tr(): los valores en español forman parte del formato ELSVI/1.
static int report(const Lab *s,const char *date,char *buf,size_t cap){
    if(!s->scanned||s->trial.kind)return -1;
    size_t n=0;
    #define ADD(...) do {int w=snprintf(buf+n,cap-n,__VA_ARGS__);if(w<0 || (size_t)w>=cap-n)return -1;n+=(size_t)w;}while(0)
    ADD("{\n  \"formato\":\"ELSVI/1\",\n  \"fecha\":\"%s\",\n",date);
    ADD("  \"modelo\":\"0x%016llX\",\n  \"juego\":%u,\n  \"puente\":\"0x%06X\",\n",
        (unsigned long long)s->model,(unsigned)s->game,(unsigned)s->hook);
    ADD("  \"controladores\":\"%s\",\n  \"version\":\"1.3.1\",\n  \"recorrido\":\"%s\",\n  \"pruebasAutomaticas\":%d,\n  \"perfil\":\"%s\",\n  \"informesPrevios\":%d,\n  \"canales\":[\n",s->mods,routes[s->route],s->tested,presetName[s->lastPreset],s->previousReports);
    for(int i=0;i<N;i++){
        const Reading *r=&s->rows[i];
        ADD("    {\"nombre\":\"%s\",\"id\":\"0x%08X\",\"disponible\":%s,\"encendido\":%s,"
            "\"cambios\":%u,\"prueba\":\"%s\",\"visual\":\"%s\",\"restauracion\":\"%s\",\"automatico\":\"%s\",\"uso\":\"%s\"}%s\n",
            map[i].name,(unsigned)map[i].id,tri(r->has),tri(r->on),r->changes,
            testText[r->test],eyeText[r->seen],resetText[r->reset],actions[r->automatic],useText[s->use[i]],i==N-1?"":",");
    }
    ADD("  ]\n}\n");
    #undef ADD
    return (int)n;
}
#endif
