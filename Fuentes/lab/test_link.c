// Simula el estado de la torreta que leeríamos después de una orden de 6LS.
// Se ejercita loop() con el panel cerrado y con el panel abierto.
#define main bridge_main
#include "test_bridge.c"
#undef main
static uint64_t ms=100;
static void waitMs(int delay){
    assert(delay>=0);
    for(int t=0;t<delay;t+=10)loop(ms+=10);
}
static void hit(int k){
    press[k]=1;waitMs(20);press[k]=0;waitMs(20);
}
static void pad(int digit){hit(VK_NUMPAD0+digit);}
static void combo(int key){
    press[VK_CONTROL]=1;hit(key);press[VK_CONTROL]=0;waitMs(20);
}
static void turnOn(void){
    hit('Q');waitMs(65);setMode(1);waitMs(450);
    assert(!blockedKeys['Q']);
}
static void turnOff(void){
    setMode(0);hit('Q');waitMs(350);
    assert(!blockedKeys['Q'] && !ls.active && !ls.pending && !outputs() && !barValue && !modeValue);
}
static void off(void){
    for(int i=0;i<N;i++)assert(!forced[i] && !lights[i]);
}
static void basics(void){
    waitMs(450);
    hit('Q');waitMs(1000);
    assert(!ls.active && !writeCount && !visible && !saves);
    for(int k='0';k<='9';k++){hit(k);assert(!blockedKeys[k]);}
    assert(!writeCount && !ls.active);
    turnOn();
    assert(ls.active && ls.choice==RESPONSE && modeValue==1 && !writeCount && !visible);
    turnOff();off();
    assert(saves && strstr(json,"\"perfil\":\"Respuesta\""));
    pad(2);assert(favoriteRead(modelValue)==TRAFFIC);
    assert(!writeCount && !ls.active && !barValue);
    km=29.0f;audioValue=1;
    turnOn();
    assert(ls.active && ls.choice==TRAFFIC && modeValue==2 && forced[5] && forced[6] && audioValue==1);
    assert(lab.use[1]==ANSWERED && lab.use[5]==ANSWERED && lab.use[6]==ANSWERED);
    int before=writeCount;
    waitMs(5000);
    assert(writeCount==before);
    audioValue=0;waitMs(800);
    assert(ls.active && modeValue==2 && writeCount==before);
    pad(3);waitMs(500);
    assert(ls.choice==SCENE && modeValue==3 && !forced[5] && !forced[6] && forced[7] && forced[13]);
    assert(favoriteRead(modelValue)==SCENE);
    turnOff();off();
    assert(strstr(json,"\"perfil\":\"Escena\""));
    setMode(1);hit('Q');waitMs(550); // La orden de 6LS se atendió primero.
    assert(ls.choice==SCENE && outputs()==3 && modeValue==3);
    pad(0);waitMs(1800);
    assert(!ls.active && !outputs() && modeValue==1 && barValue);
    pad(1);waitMs(400);assert(ls.active && ls.choice==RESPONSE);
    turnOff();off();
}
// Apagar y encender no debe llenar Informes con capturas iguales.
static void snapshots(void){
    int before=saves;
    for(int i=0;i<5;i++){turnOn();turnOff();}
    assert(saves==before);
    pad(4);turnOn();turnOff();assert(saves==before+1);
    turnOn();turnOff();assert(saves==before+1);
    modelValue+=100;waitMs(500);
    turnOn();turnOff();assert(saves==before+2);
    modelValue-=100;waitMs(500);
    pad(1);turnOn();turnOff();assert(saves==before+2);
    off();
}
static void keypad(void){
    // Nueva unidad para leer su historial una vez por referencia.
    ++car[1];waitMs(500);
    simulatedHistory.seen[AUXILIARY]=VISIBLE;
    simulatedHistory.result[AUXILIARY]=READBACK;
    simulatedHistory.result[AUXILIARY+1]=READBACK;
    simulatedHistory.seen[AUXILIARY+2]=VISIBLE;
    turnOn();
    pad(5);assert(ls.pair && forced[5] && forced[6]);
    pad(5);assert(!ls.pair && !forced[5] && !forced[6]);
    hit(VK_SUBTRACT);assert(forced[5] && !forced[6]);
    hit(VK_ADD);assert(!forced[5] && forced[6]);
    hit(VK_ADD);assert(!forced[5] && !forced[6]);
    pad(6);pad(7);pad(8);pad(9);
    waitMs(700);
    assert(outputs()==4 && forced[7] && forced[13] && forced[10] && forced[AUXILIARY]);
    assert(!forced[AUXILIARY+1] && !forced[AUXILIARY+2]);
    pad(6);pad(7);pad(8);pad(9);assert(!outputs());
    int n=writeCount;
    press[VK_NUMPAD0+8]=1;waitMs(1800);press[VK_NUMPAD0+8]=0;waitMs(200);
    assert(forced[10] && writeCount==n+1);
    pad(8);assert(!forced[10]);
    pad(4);waitMs(500);assert(ls.choice==BOOST && forced[AUXILIARY] && modeValue==1);
    hit(VK_DIVIDE);assert(ls.help && pixels && labels);hit(VK_DIVIDE);assert(!ls.help);
    combo(VK_F8);assert(visible && ls.active);
    pad(2);waitMs(600);assert(outputs()==3 && ls.pair);
    combo(VK_F8);assert(!visible && ls.active);
    combo(VK_END);waitMs(400);assert(!ls.active && !outputs() && modeValue==1);
    turnOff();off();
    numlock=0;
    pad(3);assert(favoriteRead(modelValue)==TRAFFIC);
    numlock=1;
    combo(VK_NUMPAD0+4);assert(favoriteRead(modelValue)==TRAFFIC);
    hit(VK_MULTIPLY);assert(!ls.monitor);
    turnOn();assert(!ls.active && modeValue==1);
    hit(VK_MULTIPLY);waitMs(500);assert(ls.monitor && ls.active && ls.choice==TRAFFIC);
    hit(VK_MULTIPLY);assert(!ls.monitor && !ls.active && modeValue==1);
    turnOff();hit(VK_MULTIPLY);assert(ls.monitor);
}
static void models(void){
    uint64_t old=modelValue;
    modelValue++;waitMs(500);
    assert(favoriteRead(modelValue)==RESPONSE);
    pad(3);turnOn();assert(ls.choice==SCENE);
    seat=0;waitMs(400);
    assert(!ls.active && modeValue==1 && !outputs());
    seat=1;waitMs(600);assert(!ls.active); // Unidad ya encendida, el conductor decide.
    turnOff();off();
    modelValue=old;waitMs(500);turnOn();assert(ls.choice==TRAFFIC);
    focus=0;waitMs(500);assert(!ls.active && modeValue==1);
    press[VK_NUMPAD0+3]=1;focus=1;waitMs(500);assert(!ls.active);
    press[VK_NUMPAD0+3]=0;waitMs(150);
    assert(favoriteRead(modelValue)==TRAFFIC);
    turnOff();off();
    inCar=0;waitMs(500);int n=writeCount;
    pad(2);hit('Q');waitMs(200);assert(writeCount==n);
    inCar=1;isCivilian=1;waitMs(500);
    turnOn();pad(3);pad(8);assert(!ls.active && writeCount==n);
    turnOff();isCivilian=0;waitMs(500);
}
static void cooperation(void){
    assert(favoriteRead(modelValue)==TRAFFIC);
    forced[5]=lights[5]=1;
    turnOn();assert(outputs()==1 && !forced[6] && modeValue==2);
    turnOff();assert(forced[5] && lights[5]);forced[5]=lights[5]=0;
    ignoredGroup=6;
    turnOn();waitMs(1300);assert(!forced[5] && !forced[6] && outputs()==1);
    turnOff();ignoredGroup=-1;off();
    turnOn();setMode(3);waitMs(1200); // otro controlador cambia el patrón
    assert(modeValue==3 && !lab.output[1].kind);
    pad(0);assert(modeValue==3 && !outputs());turnOff();off();
    forced[0]=1;
    turnOn();assert(modeValue==1 && !lab.output[1].kind && forced[5] && forced[6]);
    turnOff();assert(forced[0]);forced[0]=0;off();
    turnOn();pad(3);turnOff();waitMs(500);off();
    pad(2);setMode(1);hit('Q');setMode(0);waitMs(1300);assert(!ls.active && !outputs());
    // Otra vía de 6LS (p. ej. un mando) también cambia el estado nativo.
    setMode(1);waitMs(600);assert(ls.active && ls.choice==TRAFFIC);
    setMode(0);waitMs(400);assert(!ls.active && !outputs());off();
    turnOn();beforeUnload();assert(!outputs() && !ls.active && modeValue==1);
    assert(!blockedKeys['Q']);for(int k='0';k<='9';k++)assert(!blockedKeys[k]);
}
int main(void){
    basics();snapshots();keypad();models();cooperation();
    puts("OK. Q, perfil por modelo, teclado numérico, ayuda, sirena, conducción, conflictos y descarga.");
    return 0;
}
