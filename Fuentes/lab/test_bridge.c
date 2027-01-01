/* Simula la interfaz pública de ViceHook y las entradas del panel.
   Se prueba el bucle real, sin cargar el ASI ni llamar al juego. */
#include <assert.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#define LL_TEST
#define VK_F8 119
#define VK_F9 120
#define VK_F10 121
#define VK_F11 122
#define VK_NUMPAD0 96
#define VK_MULTIPLY 106
#define VK_ADD 107
#define VK_SUBTRACT 109
#define VK_DIVIDE 111
#define VK_NUMLOCK 144
#define VK_SHIFT 16
#define VK_MENU 18
static int numlock=1;
static int GetKeyState(int k){assert(k==VK_NUMLOCK);return numlock;}
#define VK_UP 38
#define VK_DOWN 40
#define VK_RIGHT 39
#define VK_LEFT 37
#define VK_BACK 8
#define VK_ESCAPE 27
#define VK_PRIOR 33
#define VK_NEXT 34
#define VK_END 35
#define VK_HOME 36
#define VK_CONTROL 17
#define VK_RETURN 13
typedef int HWND;
typedef unsigned DWORD;
typedef struct {int right,bottom;} RECT;
static int saves,focus=1,press[256],writeCount,controls,missing=-1;
static int pixels,labels,blockedKeys[256],title;
static int GetAsyncKeyState(int k){assert(k>=0&&k<256);return press[k]?0x8000:0;}
static int GetModuleHandleW(const wchar_t *s){return wcscmp(s,L"LPDFR.asi")==0;}
static HWND GetForegroundWindow(void){return focus;}
static void GetWindowThreadProcessId(HWND h,DWORD *p){*p=h;}
static unsigned GetCurrentProcessId(void){return 1;}
static int GetClientRect(HWND h,RECT *r){(void)h;r->right=3840;r->bottom=2160;return 1;}
static uint32_t getGameVersion(void){return 1794606036u;}
static uint32_t getHookVersion(void){return 0x001F00u;}
static void logLine(const char *s){assert(!strncmp(s,"[ELSVI] ",8));}
static void showNotification(const char *s){assert(*s);}
static void drawRect(float x,float y,float w,float h,uint32_t c){
    assert(x>=0&&y>=0&&x+w<=1&&y+h<=1&&c);pixels++;
}
static void drawText(const char *s,float x,float y,float z,uint32_t c,int a){
    if(!strcmp(s,"ELS VI"))title++;
    assert(*s && x>0 && x<=1 && y>0 && y<=1 && z>0 && c && (a==0||a==2));labels++;
}
static void blockGameKey(int k){assert(k>=0&&k<256);blockedKeys[k]++;controls++;}
static void nativeInit(uint64_t key);
static void nativePush64(uint64_t value);
static uint64_t *nativeCall(void);
static int nativeExists(uint64_t key);
#include "plugin.c"
static uint64_t player[2]={11,0x10000000007ull},car[2]={10,0x20000000009ull};
static uint64_t argv64[8],result[2];
static int fn,argc64,lights[N],forced[N],inCar=1,seat=1;
static float km=0;
static int barValue,audioValue,skipGroup=-1,isCivilian,ignoredGroup=-1,modeValue;
static uint64_t modelValue=0xCAFEBABEABCD4321ull;
static void setMode(int k){
    modeValue=k;barValue=k>0;
    for(int i=0;i<PATTERNS;i++)lights[i]=k==i+1;
}
static int nativeExists(uint64_t key){
    for(int i=0;i<TOTAL;i++)if(key==hashes[i])return i!=missing;
    return 0;
}
static void nativeInit(uint64_t key){
    assert(nativeExists(key));fn=0;
    while(key!=hashes[fn])fn++;
    memset(argv64,0,sizeof argv64);argc64=0;
}
static void nativePush64(uint64_t val){assert(argc64<8);argv64[argc64++]=val;}
static uint64_t *nativeCall(void){
    static const int argcExpected[TOTAL]={0,2,2,5,3,3,2,2,3,3,3,6,5,5,2,2,2,2,2};
    assert(argc64==argcExpected[fn]);
    result[0]=result[1]=0;
    int idx=-1;
    if(fn==HAVE||fn==ON||fn==LOCKED||fn==FORCE||fn==RELEASE){
        for(int i=0;i<N;i++)if(map[i].id==argv64[2])idx=i;
        assert(idx>=0 && argv64[0]==car[0]&&argv64[1]==car[1]);
    }
    switch(fn){
        case PLAYER: return player;
        case EXISTS: result[0]=1;break;
        case DEAD: break;
        case INSIDE: assert(argv64[1]==player[1]);result[0]=inCar;break;
        case CAR: assert(!argv64[2]);return car;
        case DRIVER: assert(argv64[2]==UINT32_MAX);return seat?player:result;
        case MODEL: result[0]=modelValue;break;
        case SPEED: memcpy(result,&km,sizeof km);break;
        case HAVE: result[0]=idx!=skipGroup && idx!=3 && (!isCivilian || idx>=PATTERNS);break;
        case ON: result[0]=lights[idx];break;
        case LOCKED: result[0]=forced[idx];break;
        case FORCE:
            if(idx==ignoredGroup)break;
            assert(!argv64[4]&&!argv64[5]);lights[idx]=argv64[3];forced[idx]=1;writeCount++;break;
        case RELEASE:assert(!argv64[3]&&!argv64[4]);forced[idx]=0;writeCount++;break;
        case IS_POLICE:result[0]=!isCivilian;break;
        case BAR: result[0]=barValue;break;
        case SOUND: result[0]=audioValue;break;
        case NV_PATTERN:assert(argv64[2]>0&&argv64[2]<=4);setMode((int)argv64[2]);writeCount++;break;
        default: break;
    }
    return result;
}
static void keyframe(int key,uint64_t t){
    press[key]=1;loop(t);press[key]=0;loop(t+10);
}
int main(void){
    assert(COUNT(hashes)==19 && N==27);
    loop(1000);assert(!visible&&!writeCount&&!pixels&&!labels);
    press[VK_CONTROL]=1;keyframe(VK_F8,1100);press[VK_CONTROL]=0;
    assert(visible&&lab.scanned&&detected(&lab)==26&&lab.model==0xCAFEBABEABCD4321ull);
    assert(pixels && labels && title && controls && !writeCount);
    assert(!wcscmp(DATA,L"D:\\Tequila\\ELSVI"));
    keyframe(VK_RETURN,1200);assert(!writeCount);
    keyframe(VK_NEXT,2300);assert(lab.cursor==9);
    keyframe(VK_PRIOR,2400);assert(lab.cursor==0);
    keyframe(VK_DOWN,2500);keyframe(VK_RETURN,2600);
    assert(lab.trial.kind==SINGLE&&forced[1]&&lights[1]);
    for(int t=2700;t<=5700;t+=100)loop(t);
    assert(!lab.trial.kind&&writeCount==3&&!forced[1]&&!lights[1]&&lab.rows[1].test==READBACK);
    keyframe(VK_RIGHT,5800);keyframe(VK_END,5900);
    assert(saves==1&&strstr(json,"Visible")&&strstr(json,"LPDFR"));
    keyframe(VK_RETURN,6000);km=5;loop(6050);
    assert(lab.rows[1].test==CANCELLED && !forced[1] && !lights[1]);
    km=0;loop(6500);keyframe(VK_RETURN,7600);
    assert(forced[1]);focus=0;loop(7700);assert(!visible&&!forced[1]&&saves==2);
    focus=1;seat=0;press[VK_CONTROL]=1;keyframe(VK_F9,7800);press[VK_CONTROL]=0;
    assert(visible&&!lab.scanned);seat=1;loop(8000);assert(lab.scanned);
    keyframe(VK_RETURN,9200);assert(forced[0]);
    beforeUnload();assert(!forced[0]&&!visible);
    switchInput(false);
    missing=RELEASE;switchInput(true);loop(11000);keyframe(VK_RETURN,12500);assert(!lab.trial.kind);
    missing=DRIVER;switchInput(false);switchInput(true);loop(13500);assert(!usable&&!lab.scanned);
    puts("OK. Integración simulada de 19 llamadas, controles, informes y panel 4K.");
    return 0;
}
