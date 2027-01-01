// Ensayo integrado de accesos rápidos sin abrir el panel, perfiles e historial local.
#define main bridge_main
#include "test_bridge.c"
#undef main
static uint64_t timeMs=100;
static void advance(unsigned ms){
    for(unsigned t=0;t<ms;t+=25){timeMs+=25;loop(timeMs);}
}
static void key(int vk){
    press[VK_CONTROL]=1;
    keyframe(vk,timeMs+5);
    press[VK_CONTROL]=0;
    timeMs+=20;
    advance(25);
}
static void start(void){
    key(VK_F10);advance(1550);
}
static void next(void){
    key(VK_F11);advance(900);
}
static void clean(void){
    if(preset.selected || visible || outputs())key(VK_END);
    if(visible)key(VK_ESCAPE);
    assert(!preset.selected && !visible && !outputs());
    for(int i=0;i<N;i++)assert(!forced[i] && !lights[i]);
    simulatedHistory=(Evidence){0};
    assert(!preset.loaded);
    skipGroup=ignoredGroup=missing=-1;
    km=0;focus=seat=inCar=1;
    isCivilian=0;audioValue=0;
    advance(200);
}
static void quick(void){
    loop(timeMs);
    key(VK_F10);advance(850);assert(!writeCount && preset.pending);advance(700);
    assert(!visible && preset.announced && lab.use[0]==ANSWERED && forced[0]);
    assert(writeCount==1);
    int before=writeCount;
    km=4;advance(5000);next();
    assert(preset.selected==RESPONSE && before==writeCount);
    km=0;advance(1500);
    next();
    assert(preset.selected==TRAFFIC && outputs()==3 && lights[1] && forced[5] && forced[6]);
    assert(lab.use[TURN_L]==ANSWERED && lab.use[TURN_R]==ANSWERED && !forced[0]);
    key(VK_F8);assert(visible && preset.selected==TRAFFIC);
    key(VK_END);assert(!preset.selected && visible && !outputs());
    key(VK_ESCAPE);assert(!visible);
    assert(strstr(json,"\"perfil\":\"Tránsito\"") && strstr(json,"\"uso\":\"Respondió\""));
    clean();
    start();next();next();
    assert(preset.selected==SCENE && outputs()==3 && forced[2] && forced[HIGH_BEAM] && forced[FOG_LIGHT]);
    next();
    assert(preset.selected==BOOST && outputs()==1 && !forced[4] && forced[0]);
    next();
    assert(preset.selected==RESPONSE && outputs()==1);
    key(VK_F10);
    assert(!preset.selected && !outputs() && !visible && !valid(lab.vehicle));
    clean();
}
static void historyPriority(void){
    simulatedHistory.count=3;
    simulatedHistory.seen[0]=NO_CHANGE;
    simulatedHistory.result[1]=READBACK;
    simulatedHistory.result[2]=READBACK;
    simulatedHistory.seen[2]=VISIBLE;
    simulatedHistory.seen[AUXILIARY]=VISIBLE;
    simulatedHistory.result[AUXILIARY]=READBACK;
    simulatedHistory.seen[AUXILIARY+1]=VISIBLE;
    simulatedHistory.result[AUXILIARY+2]=READBACK;
    simulatedHistory.seen[AUXILIARY+3]=NO_CHANGE;
    simulatedHistory.result[AUXILIARY+3]=READBACK;
    simulatedHistory.seen[AUXILIARY+4]=VISIBLE;
    simulatedHistory.result[AUXILIARY+4]=UNCONFIRMED;
    start();
    assert(forced[2] && outputs()==1 && lab.previousReports==3);
    next();next();next();
    assert(preset.selected==BOOST && outputs()==2 && forced[AUXILIARY] && forced[2]);
    for(int i=0;i<N;i++)assert(lab.rows[i].seen==PENDING);
    key(VK_F10);
    assert(strstr(json,"\"informesPrevios\":3") && strstr(json,"\"perfil\":\"Refuerzo\""));
    skipGroup=2;
    start();
    assert(forced[1] && outputs()==1);
    clean();
    simulatedHistory.result[0]=UNCONFIRMED;
    simulatedHistory.seen[1]=simulatedHistory.seen[2]=NO_CHANGE;
    int before=writeCount;
    start();
    assert(!preset.selected && writeCount==before);
    clean();
}
static void external(void){
    setMode(1);
    int before=writeCount;
    start();
    assert(preset.selected==RESPONSE && preset.announced && lab.use[0]==ALREADY_ON);
    assert(!outputs() && modeValue==1 && before==writeCount);
    next();assert(modeValue==2 && outputs()==3 && lab.output[1].kind==MODE);
    key(VK_F10);
    assert(!outputs() && modeValue==1 && lights[0]);
    start();next();
    assert(modeValue==2);
    setMode(3);advance(850);
    assert(!preset.selected && !outputs() && modeValue==3);
    setMode(0);
    clean();
    forced[5]=lights[5]=1;
    key(VK_F11);advance(1800);
    assert(preset.selected==TRAFFIC && outputs()==1 && !forced[6]);
    key(VK_F10);assert(forced[5] && lights[5]);
    forced[5]=lights[5]=0;
    clean();
    ignoredGroup=0;
    start();advance(1550);
    assert(preset.selected==RESPONSE && outputs()==1 && forced[1]);
    assert(lab.use[0]==NOT_ANSWERED && lab.use[1]==ANSWERED);
    clean();
    ignoredGroup=0;
    key(VK_F10);advance(1200);
    km=3;advance(1500);assert(!preset.selected && !outputs());
    clean();
    ignoredGroup=TURN_R;
    key(VK_F11);advance(2500);
    assert(preset.selected==TRAFFIC && outputs()==1 && !lights[TURN_L] && !forced[TURN_L]);
    assert(lab.use[TURN_R]==NOT_ANSWERED && lab.use[TURN_L]==INTERRUPTED);
    clean();
    lights[0]=lights[1]=barValue=1;
    before=writeCount;start();assert(before==writeCount && !preset.selected);
    setMode(0);clean();
    forced[1]=1;before=writeCount;
    start();assert(!preset.selected && writeCount==before && forced[1]);
    forced[1]=0;clean();
}
static void limits(void){
    int before=writeCount;
    missing=RELEASE;start();assert(!preset.selected);clean();
    missing=DRIVER;start();assert(!preset.selected);clean();
    missing=SPEED;start();assert(!preset.selected);clean();
    isCivilian=1;start();assert(!preset.selected);clean();
    seat=0;start();assert(!preset.selected);clean();
    km=7;start();assert(!preset.selected);clean();
    audioValue=1;start();assert(!preset.selected);clean();
    key(VK_F10);advance(300);km=3;advance(1500);assert(!preset.selected);clean();
    assert(before==writeCount);
    start();audioValue=1;advance(600);assert(!preset.selected);clean();
    start();inCar=0;advance(600);assert(!preset.selected);clean();
    start();focus=0;advance(500);assert(!preset.selected);clean();
    start();beforeUnload();assert(!preset.selected && !outputs() && !forced[0]);
    switchInput(false);clean();
    key(VK_F8);advance(2200);key(VK_HOME);
    assert(fleet);key(VK_F10);
    assert(fleet && !preset.selected);
    key(VK_END);clean();
    key(VK_F8);advance(2250);key(VK_RETURN);
    assert(outputs()==1);
    key(VK_F10);
    assert(!preset.selected && outputs()==1);
    clean();
    key(VK_F8);advance(2100);start();
    assert(visible && preset.announced);
    key(VK_HOME);assert(!fleet);
    key(VK_ESCAPE);assert(!visible && !preset.selected && !outputs());
    clean();
}
int main(void){
    quick();historyPriority();external();limits();
    puts("OK. Cuatro perfiles, informes, prioridad del modelo, controles reservados, parada y cesión.");
    return 0;
}
