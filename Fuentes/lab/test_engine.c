/* Ensayo C11 del motor con un vehículo simulado. No carga ViceHook ni usa el juego.
   gcc -std=c11 -Wall -Wextra -Werror lab/test_engine.c -lm -o build/test_engine
   ./build/test_engine [build/test-report.json] */
#include "engine.h"
#include <stdlib.h>

#define CHECK(x) do { if (!(x)) { \
    fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #x); exit(EXIT_FAILURE); \
} } while (0)

enum { LEFT = 5, RIGHT = 6, BEAM = 7, BRAKE = 9, CABIN = 10 };
static const Ref car = {33, 77}, other = {33, 78};
static const uint64_t modelId = UINT64_C(0xFA11000098765432);
static const uint64_t now = UINT64_C(0x100000100);
static const char stamp[] = "2027-01-01T10:30:00Z";
static char json[32768];
static Lab s;
static struct {
    int has[N], on[N], held[N], bar, sound;
    int forces, releases, modes, probes, reads[N];
    uint64_t model;
    bool alive, forceOK, modeOK, alias, ignoreForce, jam;
} f;

static bool alive(Ref v){ return f.alive && equalRef(v,car); }
static uint64_t model(Ref v){ CHECK(alive(v)); return f.model; }
static int indexOf(Ref v,uint32_t id){
    CHECK(alive(v));
    for(int i=0;i<N;++i) if(map[i].id==id) return i;
    CHECK(0); return -1;
}
static int has(Ref v,uint32_t id){ ++f.probes; return f.has[indexOf(v,id)]; }
static int on(Ref v,uint32_t id){
    int i=indexOf(v,id);
    CHECK(f.has[i]==1); ++f.reads[i]; return f.on[i];
}
static int held(Ref v,uint32_t id){ return f.held[indexOf(v,id)]; }
static int bar(Ref v){ CHECK(alive(v)); return f.bar; }
static int sound(Ref v){ CHECK(alive(v)); return f.sound; }
static bool canForce(void){ return f.forceOK; }
static bool canMode(void){ return f.modeOK; }
static void force(Ref v,uint32_t id,int value){
    int i=indexOf(v,id);
    CHECK(f.forceOK && model(v)==modelId && f.has[i]==1);
    ++f.forces;
    if(!f.ignoreForce){ f.on[i]=value; f.held[i]=1; }
}
static void release(Ref v,uint32_t id){
    int i=indexOf(v,id);
    CHECK(f.forceOK && model(v)==modelId);
    ++f.releases;
    if(!f.jam) f.held[i]=0;
}
/* Las intervenciones externas no cuentan como órdenes enviadas por el motor. */
static void externalMode(int n){
    f.bar=n!=0;
    for(int i=0;i<PATTERNS;++i) f.on[i]=(i+1==n);
    if(n==1 && f.alias) f.on[4]=1;
}
static void mode(Ref v,int n){
    CHECK(f.modeOK && model(v)==modelId && n>0 && n<=PATTERNS);
    ++f.modes; externalMode(n);
}
static const Bus bus={alive,model,has,on,held,bar,sound,canForce,canMode,force,release,mode};
static void init(void){
    memset(&f,0,sizeof f);
    f.model=modelId; f.alive=f.forceOK=f.modeOK=true;
    for(int i=0;i<N;++i) f.has[i]=1;
}
static void scan(int pos){
    beginCar(&s,&bus,car,modelId,BUILD_TARGET,0x002700,"SIMULACIÓN · sin juego");
    CHECK(s.scanned);
    stationary(&s,0,now-STILL_MS); s.cursor=pos;
}
static int writes(void){ return f.forces+f.releases+f.modes; }
static void finish(void){
    testTick(&s,&bus,now+100,true);
    testTick(&s,&bus,now+HOLD_MS-1,true);
    CHECK(s.trial.kind!=IDLE);
    testTick(&s,&bus,now+HOLD_MS,true);
    CHECK(s.trial.kind==IDLE);
}

static void isolated(void){
    for(int before=0;before<=1;++before){
        init(); f.on[LEFT]=before; f.on[RIGHT]=f.held[RIGHT]=1; scan(LEFT);
        markSeen(&s,VISIBLE); CHECK(s.rows[LEFT].seen==PENDING);
        CHECK(!startTest(&s,&bus,now-1));
        CHECK(startTest(&s,&bus,now) && s.trial.kind==SINGLE);
        CHECK(f.held[LEFT]==1 && f.on[LEFT]==!before && f.forces==1);
        CHECK(!startTest(&s,&bus,now) && report(&s,stamp,json,sizeof json)<0);
        markSeen(&s,VISIBLE); CHECK(s.rows[LEFT].seen==PENDING);
        sample(&s,&bus,false); finish();
        CHECK(f.forces==2 && f.releases==1 && f.modes==0);
        CHECK(f.on[LEFT]==before && !f.held[LEFT] && f.on[RIGHT] && f.held[RIGHT]);
        CHECK(s.rows[LEFT].test==READBACK && s.rows[LEFT].reset==RESTORED);
        CHECK(s.rows[LEFT].seen==PENDING && s.rows[LEFT].changes==2);
        stopTest(&s,&bus,true); CHECK(writes()==3);
        markSeen(&s,VISIBLE); CHECK(s.rows[LEFT].seen==VISIBLE);
        markSeen(&s,VISIBLE); CHECK(s.rows[LEFT].seen==PENDING);
        markSeen(&s,NO_CHANGE); CHECK(s.rows[LEFT].seen==NO_CHANGE);
    }
    init(); f.ignoreForce=true; scan(BEAM);
    CHECK(startTest(&s,&bus,now)); finish();
    CHECK(s.rows[BEAM].test==UNCONFIRMED && s.rows[BEAM].seen==PENDING);
    init(); scan(BEAM); CHECK(startTest(&s,&bus,now));
    testTick(&s,&bus,now+HOLD_MS,true);
    CHECK(s.rows[BEAM].test==UNCONFIRMED); /* Una sola lectura. */
    init(); f.jam=true; scan(BEAM); CHECK(startTest(&s,&bus,now)); finish();
    CHECK(s.rows[BEAM].reset==REVIEW && s.lock && !startTest(&s,&bus,now+HOLD_MS));
}

static void patterns(void){
    for(int prev=1;prev<=4;++prev){
        init(); f.alias=true; externalMode(prev); scan(prev%4);
        CHECK(activeMode(car,&bus)==prev && startTest(&s,&bus,now));
        CHECK(s.trial.kind==MODE && activeMode(car,&bus)==s.cursor+1);
        finish();
        CHECK(activeMode(car,&bus)==prev && f.modes==2 && writes()==2);
        CHECK(s.rows[s.cursor].test==READBACK && s.rows[s.cursor].reset==RESTORED);
        CHECK(s.rows[s.cursor].seen==PENDING);
    }
    init(); f.alias=true; externalMode(1); scan(4);
    CHECK(!startTest(&s,&bus,now));
    s.cursor=0; CHECK(!startTest(&s,&bus,now)); /* Ya activo */
    s.cursor=2; externalMode(5); CHECK(!startTest(&s,&bus,now));
    externalMode(1); f.on[1]=1; CHECK(!startTest(&s,&bus,now)); /* Ambiguo */
    f.on[1]=0; f.held[0]=1; CHECK(!startTest(&s,&bus,now));
    f.held[0]=0; f.modeOK=false; CHECK(!startTest(&s,&bus,now) && writes()==0);
    externalMode(0); s.cursor=4;
    CHECK(startTest(&s,&bus,now) && s.trial.kind==SINGLE);
    finish(); CHECK(!f.on[4] && !f.bar && !f.modes && !f.held[4]);
    for(int external=0;external<=2;++external){
        init(); externalMode(1); scan(2); CHECK(startTest(&s,&bus,now));
        if(external==1) f.sound=1;
        else externalMode(external);
        testTick(&s,&bus,now+100,true);
        CHECK(s.rows[2].test==CANCELLED && f.modes==1);
        CHECK(activeMode(car,&bus)==(external==1 ? 3 : external));
    }
}

static void cancellation(void){
    enum { FOCUS, SWAP, MOVE, DESTROY, REUSE, EXTERNAL_RELEASE };
    for(int reason=FOCUS;reason<=EXTERNAL_RELEASE;++reason){
        init(); scan(CABIN); CHECK(startTest(&s,&bus,now));
        Ref driven=car;
        if(reason==SWAP) driven=other;
        if(reason==MOVE) stationary(&s,0.2f,now+1);
        if(reason==DESTROY) f.alive=false;
        if(reason==REUSE) f.model++;
        if(reason==EXTERNAL_RELEASE){ f.held[CABIN]=0; f.on[CABIN]=0; }
        testTick(&s,&bus,now+1,reason!=FOCUS && reason!=EXTERNAL_RELEASE && equalRef(driven,s.vehicle));
        CHECK(!s.trial.kind && s.rows[CABIN].test==CANCELLED && s.rows[CABIN].seen==PENDING);
        markSeen(&s,VISIBLE); CHECK(s.rows[CABIN].seen==PENDING);
        if(reason==DESTROY || reason==REUSE)
            CHECK(writes()==1 && s.rows[CABIN].reset==UNCHECKED);
        else {
            CHECK(writes()==(reason==EXTERNAL_RELEASE?1:3));
            CHECK(!f.on[CABIN] && !f.held[CABIN]);
        }
    }
    init(); scan(CABIN); CHECK(startTest(&s,&bus,now));
    testTick(&s,&bus,now+151,true);
    f.on[CABIN]=0; f.held[CABIN]=1;
    testTick(&s,&bus,now+300,true);
    CHECK(s.rows[CABIN].test==CANCELLED && s.lock && f.held[CABIN] && writes()==1);
}

static void guards(void){
    init();
    beginCar(&s,&bus,car,modelId,BUILD_TARGET+1,0,"");
    CHECK(!s.scanned && !startTest(&s,&bus,now) && report(&s,stamp,json,sizeof json)<0);
    beginCar(&s,&bus,(Ref){0,0},modelId,BUILD_TARGET,0,"");
    CHECK(!s.scanned && !f.probes && writes()==0);
    for(int i=0;i<N;i++) f.has[i]=-1;
    scan(BRAKE); CHECK(!detected(&s) && !startTest(&s,&bus,now));
    init(); scan(OFF_STATE); CHECK(!startTest(&s,&bus,now));
    s.cursor=-1; CHECK(!startTest(&s,&bus,now));
    s.cursor=N; CHECK(!startTest(&s,&bus,now));
    s.cursor=LEFT;
    int *inputs[]={&f.has[LEFT],&f.on[LEFT],&f.held[LEFT],&f.bar,&f.sound};
    for(size_t i=0;i<COUNT(inputs);++i){
        int saved=*inputs[i]; *inputs[i]=-1;
        CHECK(!startTest(&s,&bus,now)); *inputs[i]=saved;
    }
    f.sound=1; CHECK(!startTest(&s,&bus,now)); f.sound=0;
    f.held[LEFT]=1; CHECK(!startTest(&s,&bus,now)); f.held[LEFT]=0;
    f.forceOK=false; CHECK(!startTest(&s,&bus,now)); f.forceOK=true;
    float bad[]={NAN,INFINITY,-1.0f,0.151f};
    for(size_t i=0;i<COUNT(bad);++i){
        stationary(&s,0,now-STILL_MS); stationary(&s,bad[i],now);
        CHECK(!startTest(&s,&bus,now));
    }
    CHECK(writes()==0);
}

static void reporting(const char *path){
    init(); f.has[CABIN]=-1; f.on[BRAKE]=-1; f.has[RIGHT]=0;
    for(int i=AUXILIARY;i<N;++i) f.has[i]=0;
    scan(LEFT);
    CHECK(!f.reads[CABIN] && !f.reads[RIGHT] && s.rows[BRAKE].on==-1);
    CHECK(startTest(&s,&bus,now)); sample(&s,&bus,false); finish();
    CHECK(report(&s,stamp,json,20)<0);
    int len=report(&s,stamp,json,sizeof json);
    CHECK(len>0 && (size_t)len==strlen(json));
    CHECK(strstr(json,"\"formato\":\"ELSVI/1\"") && strstr(json,"\"version\":\"1.3.1\""));
    CHECK(strstr(json,"\"disponible\":null,\"encendido\":null"));
    CHECK(strstr(json,"\"disponible\":false,\"encendido\":null"));
    CHECK(strstr(json,"\"disponible\":true,\"encendido\":null"));
    CHECK(strstr(json,"\"prueba\":\"Lectura confirmada\",\"visual\":\"Pendiente\",\"restauracion\":\"Estado previo\""));
    CHECK(strstr(json,"Direccional izquierda") && strstr(json,"0xFA11000098765432"));
    CHECK(!strstr(json,"Visible") && !strstr(json,"Sin cambio"));
    for(int i=0;i<N;++i){
        CHECK(s.rows[i].seen==PENDING && strstr(json,map[i].name));
        for(int j=0;j<i;++j) CHECK(map[i].id!=map[j].id);
    }
    if(path){
        FILE *out=fopen(path,"wb"); CHECK(out!=NULL);
        CHECK(fwrite(json,1,(size_t)len,out)==(size_t)len);
        CHECK(fclose(out)==0);
    }
}
int main(int argc,char **argv){
    CHECK(argc<=2);
    isolated(); patterns(); cancellation(); guards(); reporting(argc==2 ? argv[1] : NULL);
    puts("OK. Motor C11, vehículo simulado, sin verificación visual.");
    return 0;
}
