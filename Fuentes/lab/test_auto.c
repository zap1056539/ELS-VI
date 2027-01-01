/* Pruebas de teclado de ELS VI 1.3.1 con el puente simulado.
   Compilar esta unidad por separado, sin enlazar test_bridge.c otra vez.
   gcc -std=c11 -Wall -Wextra -Werror test_auto.c -lm -o test_auto
   ./test_auto
   ./test_auto --cancelar
   El reloj avanza sin pausas reales. Los únicos comandos llegan por teclado. */
#ifdef NDEBUG
#error Estas pruebas requieren assert activo
#endif
#define main original_main
#include "test_bridge.c"
#undef main

static uint64_t clockMs=1000;
enum { ABSENT_GROUP=3, CABIN_GROUP=10 };

static void frames(unsigned ms){
    while(ms){
        unsigned delta=ms>50 ? 50 : ms;
        clockMs+=delta;
        loop(clockMs);
        ms-=delta;
    }
}
static void tap(int key,bool control){
    press[VK_CONTROL]=control;
    keyframe(key,clockMs+10);
    clockMs+=20;
    press[VK_CONTROL]=0;
    frames(30);
}
static void allReleased(void){
    for(int i=0;i<N;++i)assert(!forced[i] && !lights[i]);
}
/* Durante el recorrido solo se permite una prueba a la vez. */
static int activeGroup(void){
    int found=-1;
    for(int i=0;i<N;++i){
        if(!forced[i])continue;
        assert(found<0 && i!=ABSENT_GROUP && i!=OFF_STATE);
        assert(lights[i]);
        found=i;
    }
    return found;
}
static void waitForGroup(unsigned ms){
    uint64_t deadline=clockMs+ms;
    while(activeGroup()<0 && clockMs<deadline)frames(50);
    assert(activeGroup()>=0);
}
/* Buscar la etiqueta en el objeto del canal, sin confundir filas vecinas. */
static void checkRow(int i,bool tried){
    char id[16];
    snprintf(id,sizeof id,"\"0x%08X\"",(unsigned)map[i].id);
    const char *p=strstr(json,id);
    assert(p);
    while(p>json && *p!='{')--p;
    const char *end=strchr(p,'}');
    assert(*p=='{' && end);
    const char *a=strstr(p,"\"automatico\":\"");
    assert(a && a<end);
    a+=strlen("\"automatico\":\"");
    const char *q=strchr(a,'"');
    assert(q && q>a && q<end);
    const char *expected=tried?"Probado":i==ABSENT_GROUP?"No detectado":"Solo lectura";
    assert((size_t)(q-a)==strlen(expected) && !strncmp(a,expected,strlen(expected)));
    const char *visual=strstr(p,"\"visual\":\"Pendiente\"");
    assert(visual && visual<end);
    if(tried){
        const char *readback=strstr(p,"\"prueba\":\"Lectura confirmada\"");
        assert(readback && readback<end);
    }
}
static void beginWorkflow(void){
    loop(clockMs);
    assert(!visible && !writeCount && !saves);
    tap(VK_F8,true);
    frames(2500);
    assert(visible && lab.scanned && detected(&lab)==N-1);
    assert(lab.rows[ABSENT_GROUP].has==0 && lab.rows[OFF_STATE].has==1);
    allReleased();
    assert(!writeCount);
    tap(VK_HOME,true);
}
static void fullRun(void){
    bool exercised[N]={false};
    uint64_t deadline=clockMs+110000;
    for(;;){
        int i=activeGroup();
        if(i>=0)exercised[i]=true;
        if(saves && strstr(json,"\"recorrido\":\"Automático completo\""))break;
        assert(clockMs<deadline);
        frames(50);
    }
    assert(visible && lab.scanned && writeCount>0);
    char countLabel[48];
    snprintf(countLabel,sizeof countLabel,"\"pruebasAutomaticas\":%d,",N-2);
    assert(strstr(json,countLabel));
    allReleased();
    for(int i=0;i<N;++i){
        bool eligible=i!=ABSENT_GROUP && i!=OFF_STATE;
        assert(exercised[i]==eligible);
        checkRow(i,eligible);
    }
    int count=writeCount;
    frames(4000);
    assert(writeCount==count); /* No volver a empezar en la misma unidad. */
}
static void anotherPatrol(void){
    int count=writeCount;
    inCar=0;
    frames(500);
    assert(visible && !lab.scanned && writeCount==count);
    /* Mismo modelo y primera celda. Cambia la segunda celda de la referencia. */
    ++car[1];
    inCar=1;
    frames(1950);
    assert(visible && lab.scanned && lab.vehicle.b==car[1]);
    assert(writeCount==count);
    waitForGroup(4500);
    assert(writeCount>count);
    int prior=saves;
    km=5.0f;
    frames(400);
    allReleased();
    assert(saves>prior && strstr(json,"\"recorrido\":\"Automático parcial\""));
    count=writeCount;
    frames(5000);
    assert(writeCount==count); /* Solo se admitió la restauración al arrancar. */
    km=0.0f;
}
static void holdCabin(void){
    assert(visible && lab.scanned);
    for(int i=0;i<N && lab.cursor!=CABIN_GROUP;++i)tap(VK_DOWN,false);
    assert(lab.cursor==CABIN_GROUP && lab.rows[CABIN_GROUP].has==1);
    allReleased();
    tap(VK_RETURN,true);
    assert(activeGroup()==CABIN_GROUP);
    frames(2*HOLD_MS+500);
    assert(activeGroup()==CABIN_GROUP);
}
static void steadyControl(void){
    tap(VK_END,true);
    frames(2500);
    holdCabin();
    tap(VK_DOWN,false);
    tap(VK_RETURN,true);
    frames(HOLD_MS+500);
    assert(forced[CABIN_GROUP] && forced[CABIN_GROUP+1]);
    tap(VK_RETURN,true);
    assert(forced[CABIN_GROUP] && !forced[CABIN_GROUP+1]);
    tap(VK_END,true);
    allReleased();
    holdCabin();
    tap(VK_F8,true);
    assert(!visible);
    frames(HOLD_MS+500);
    assert(activeGroup()==CABIN_GROUP);
    tap(VK_END,true);
    assert(!visible);
    allReleased();

    tap(VK_F8,true);
    frames(2500);
    holdCabin();
    inCar=0;
    frames(500);
    allReleased();
    assert(!lab.scanned);
    inCar=1;
    frames(2500);
    if(!visible){tap(VK_F8,true);frames(2500);}
    holdCabin();
    focus=0;
    frames(500);
    allReleased();
}
static void missingControl(void){
    missing=RELEASE;
    beginWorkflow();
    frames(2000);
    assert(saves==1 && !writeCount && !fleet && !lab.sweeping);
    assert(strstr(json,"Automático parcial") && strstr(json,"Control no disponible"));
}
static void occupied(void){
    beginWorkflow();
    forced[6]=lights[6]=1;
    frames(98000);
    assert(!lab.sweeping && saves==1 && forced[6] && lights[6]);
    assert(strstr(json,"Canal reservado") && strstr(json,"Automático completo"));
    forced[6]=lights[6]=0;
}
static void cancelWithKeyboard(void){
    waitForGroup(5000);
    int prior=saves;
    tap(VK_BACK,false);
    frames(400);
    allReleased();
    assert(saves>prior && strstr(json,"\"recorrido\":\"Automático parcial\""));
    int count=writeCount;
    frames(5000);
    assert(count==writeCount);
}
int main(int argc,char **argv){
    if(argc==2 && !strcmp(argv[1],"--sin-control")){
        missingControl();puts("OK. Puente sin activación reversible.");return 0;
    }
    if(argc==2 && !strcmp(argv[1],"--reservado")){
        occupied();puts("OK. Canal reservado por otro módulo.");return 0;
    }
    assert(argc==1 || (argc==2 && strcmp(argv[1],"--cancelar")==0));
    beginWorkflow();
    if(argc==2)cancelWithKeyboard();
    else {
        fullRun();
        anotherPatrol();
        steadyControl();
    }
    beforeUnload();
    allReleased();
    puts(argc==2 ? "OK. Cancelación por teclado e informe parcial simulados."
                 : "OK. Recorrido, cambio de unidad, movimiento y control fijo simulados.");
    return 0;
}
