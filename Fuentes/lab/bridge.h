// Se usa únicamente la interfaz pública de ViceHook para llamadas de juego.
// 1.0.2.1, Windows x64. Una referencia de entidad ocupa DOS celdas de 64 bits.
#ifndef ELSVI_BRIDGE
#define ELSVI_BRIDGE
#include "engine.h"
enum Native { PLAYER, EXISTS, DEAD, INSIDE, CAR, DRIVER, MODEL, SPEED, HAVE, ON,
              LOCKED, FORCE, RELEASE, NV_PATTERN, BAR, SOUND, REVERSE, IS_POLICE, VEH_CLASS, TOTAL };
static const uint64_t hashes[TOTAL]={
    0x6471F11FF69D8A77ull,0xD1F0E9882BD42914ull,0x18AFB44582A4E077ull,
    0xE2DA35F466854298ull,0xE5D157829F6B52FEull,0x8F49AC9944BF22DDull,
    0x6DEF2C9A2589560Cull,0x5ACC207E04945AEFull,0xFC9D0AD97D30A03Cull,
    0x67AB7A0838693A63ull,0x4D649D5A69C1BD17ull,0x322DBCF7D628E999ull,
    0x7DA10FE89C13A666ull,0x23E82748BCEE97B8ull,0x2BD8340A7E0612F6ull,
    0xC32047AEEAF9E21Bull,0x065EEE33E7F82B83ull,
    0x1A222320871FDED3ull,0xB9A1D69F41F0839Eull
};
static bool avail[TOTAL];
static bool discover(void){
    bool ok=true;
    for(int i=0;i<TOTAL;i++){
        avail[i]=nativeExists(hashes[i])!=0;
        if(i<=MODEL && !avail[i])ok=false;
    }
    return ok;
}
static const uint64_t *call(enum Native fn, Ref obj, int count, uint32_t a, uint32_t b, uint32_t c, uint32_t d){
    if(!avail[fn])return NULL;
    nativeInit(hashes[fn]);
    if(fn!=PLAYER){nativePush64(obj.a);nativePush64(obj.b);}
    if(count>0)nativePush64(a);
    if(count>1)nativePush64(b);
    if(count>2)nativePush64(c);
    if(count>3)nativePush64(d);
    return nativeCall();
}
static Ref entity(enum Native fn,Ref obj,int count,uint32_t arg){
    const uint64_t *p=call(fn,obj,count,arg,0,0,0);
    return p?(Ref){p[0],p[1]}:(Ref){0,0};
}
static int sense(enum Native fn,Ref obj,int count,uint32_t arg){
    const uint64_t *p=call(fn,obj,count,arg,0,0,0);
    return !p?-1:((p[0]&255u)!=0);
}
static bool live(Ref v){return valid(v) && sense(EXISTS,v,0,0)==1 && sense(DEAD,v,0,0)==0;}
static uint64_t modelID(Ref v){const uint64_t *p=call(MODEL,v,0,0,0,0,0);return p?p[0]:0;}
static Ref myCar(void){
    Ref z={0,0}, ped=entity(PLAYER,z,0,0);
    if(!live(ped) || sense(INSIDE,ped,3,0)!=1)return z;
    Ref v=entity(CAR,ped,1,0);
    if(!live(v)||!equalRef(ped,entity(DRIVER,v,1,UINT32_MAX)))return z;
    return v;
}
static float speedMS(Ref v){
    float m=-1;
    const uint64_t *p=call(SPEED,v,0,0,0,0,0);
    if(p)memcpy(&m,p,sizeof m);
    return m;
}
static int present(Ref v,uint32_t id){return sense(HAVE,v,1,id);}
static int state(Ref v,uint32_t id){return sense(ON,v,1,id);}
static int held(Ref v,uint32_t id){return sense(LOCKED,v,1,id);}
static int barOn(Ref v){return sense(BAR,v,0,0);}
static int sirenOn(Ref v){return sense(SOUND,v,0,0);}
static bool canForce(void){return avail[FORCE] && avail[RELEASE] && avail[LOCKED] && avail[ON];}
static bool canMode(void){return avail[NV_PATTERN] && avail[ON] && avail[LOCKED];}
static void forceGroup(Ref v,uint32_t id,int flag){call(FORCE,v,4,id,(uint32_t)flag,0,0);}
static void giveBack(Ref v,uint32_t id){call(RELEASE,v,3,id,0,0,0);}
static void selectPattern(Ref v,int mode){call(NV_PATTERN,v,3,(uint32_t)mode,0,0,0);}
static const Bus bus={live,modelID,present,state,held,barOn,sirenOn,canForce,canMode,forceGroup,giveBack,selectPattern};
#endif
