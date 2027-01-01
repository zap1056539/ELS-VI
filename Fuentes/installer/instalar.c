// Instalador local de ELS VI para Tequila.
// Compilar como EXE x64. El hash se fija durante la compilación del paquete.
// Para las pruebas sin Windows, ver pruebas_instalador.c.
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <stdarg.h>
#include "idiomas.h"
#ifndef PRUEBAS_LOCALES
#define WIN32_LEAN_AND_MEAN
#define UNICODE
#define _UNICODE
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#include <windows.h>
#include <bcrypt.h>
#include <tlhelp32.h>
#endif

#define ROOT L"D:\\Tequila"
#define PLUGINS ROOT L"\\plugins"
#define LAB L"ELSVI.asi"
#define DEST PLUGINS L"\\" LAB
#define DEST_PREVIO PLUGINS L"\\LeonidaLuces.asi"
#define DATOS ROOT L"\\ELSVI"
#define DATOS_PREVIOS ROOT L"\\LeonidaLuces"
#define ARCHIVO_IDIOMA DATOS L"\\Language.txt"
#define CARPETA_BAK DATOS L"\\Respaldo"
#define CARPETA_PREVIA DATOS_PREVIOS L"\\Respaldo"
#define BAK_NUEVO CARPETA_BAK L"\\ELSVI-1.3.1.bak"
#define RUTAS_LEGADO(ver) CARPETA_BAK L"\\LeonidaLuces-" ver L".bak", CARPETA_PREVIA L"\\LeonidaLuces-" ver L".bak"
#define TECLAS tr(L"Q de 6LS • Num 1 a 4 perfiles • Ctrl + F8 laboratorio")
#define CAPTION L"ELS VI 1.3.1  ·  Tequila"
#define LENGTH(x) (sizeof(x)/sizeof((x)[0]))
#define STR1(x) #x
#define STR(x) STR1(x)
#ifndef PRUEBAS_LOCALES
#ifndef PAYLOAD_SHA256
#error Falta -DPAYLOAD_SHA256=seguido_de_64_digitos_hexadecimales
#endif
static const char esperado[] = STR(PAYLOAD_SHA256);
_Static_assert(sizeof(esperado) == 65, "La huella SHA-256 debe tener exactamente 64 dígitos.");
#else
static const char esperado[] = "0000000000000000000000000000000000000000000000000000000000000000";
#endif

typedef unsigned char Byte;
typedef struct { Byte *p; size_t n; } Datos;
typedef struct { int estado; const wchar_t *titulo; const wchar_t *texto; } Aviso;
enum { NEUTRO, LISTO, FALLO };
enum { INSTALAR=101, VERIFICAR, RESTAURAR, RETIRAR, VOLVER_13, VOLVER_12, VOLVER_11, VOLVER_10, IDIOMA=120 };
enum { AUSENTE, AJENO, DUPLICADO, IDENTICO, V13, V12, V11, V10, TOTAL_VERSIONES };
typedef struct { const wchar_t *nombre, *ruta, *rutaPrevia; const char *huella; } Edicion;
static const Edicion ediciones[TOTAL_VERSIONES]={
    [IDENTICO]={L"1.3.1",BAK_NUEVO,NULL,esperado},
    [V13]={L"1.3.0",RUTAS_LEGADO(L"1.3.0"),"ef774fa962fe99976cfc7ab19c60e302821e85702599cce922532f0a8b46d88e"},
    [V12]={L"1.2.0",RUTAS_LEGADO(L"1.2.0"),"cb1d7117265c68a2cfd397323fc653fc5736d216f0332fdf1915fcca1085cc8c"},
    [V11]={L"1.1.0",RUTAS_LEGADO(L"1.1.0"),"9cc4cabffcb450fa3da18fc5f136028560763cd53ca7c23bdc7ec052f5c01e8e"},
    [V10]={L"1.0.0",RUTAS_LEGADO(L"1.0.0"),"9b0978253720085d61d3129bad20062b917f3bbd5d1883cd6000b5cb57dcbf0c"}
};
static int edicionAnterior(int accion) {
    switch (accion) {
        case VOLVER_13: return V13;
        case VOLVER_12: return V12;
        case VOLVER_11: return V11;
        case VOLVER_10: return V10;
        default: return AUSENTE;
    }
}
// Un ASI antiguo vuelve a su propio nombre y solo el de esta entrega usa ELSVI.asi.
static const wchar_t *rutaModulo(int clase) {
    if (clase==IDENTICO) return DEST;
    if (clase>=V13 && clase<TOTAL_VERSIONES) return DEST_PREVIO;
    return NULL;
}
static int combinarInstalados(int actual,int previo) {
    if (actual!=AUSENTE && previo!=AUSENTE) return DUPLICADO;
    if (actual!=AUSENTE) return actual==IDENTICO ? IDENTICO : AJENO;
    if (previo==AUSENTE) return AUSENTE;
    return previo>=V13 && previo<TOTAL_VERSIONES ? previo : AJENO;
}
static int clasePorHuella(const char *texto) {
    for (int i=IDENTICO;i<TOTAL_VERSIONES;++i)
        if (!strcmp(texto,ediciones[i].huella)) return i;
    return AJENO;
}
// Todas las cadenas de formato y sus argumentos son constantes internas.
static const wchar_t *detalle(const wchar_t *formato,...) {
    static wchar_t texto[640];
    va_list args; va_start(args,formato);
    int n=vswprintf(texto,LENGTH(texto),tr(formato),args);
    va_end(args);
    return n>=0 && (size_t)n<LENGTH(texto) ? texto : L"Revisa el archivo de ELS VI en la carpeta plugins.";
}

static const char *const necesario[] = {
    "scriptRegister", "scriptUnregister", "scriptWait", "unloadHandlerRegister",
    "nativeInit", "nativePush64", "nativeCall", "nativeExists", "getGameVersion",
    "getHookVersion", "logLine", "drawRect", "drawText", "showNotification", "blockGameKey"
};

// Lee el archivo PE como datos. No usa LoadLibrary con el puente ni con el módulo.
static uint16_t u16(const Byte *p) { return p[0] | ((uint16_t)p[1]<<8); }
static uint32_t u32(const Byte *p) { return u16(p) | ((uint32_t)u16(p+2)<<16); }
static int bloque(Datos a, size_t pos, size_t n) { return pos <= a.n && n <= a.n-pos; }
static const Byte *pe64(Datos a) {
    if (!a.p || !bloque(a,0,64) || u16(a.p)!=0x5a4d) return NULL;
    size_t off = u32(a.p+60);
    if (off<64 || !bloque(a,off,136)) return NULL;
    Byte *h = a.p+off;
    size_t tam=u16(h+20), num=u16(h+6);
    if (u32(h)!=0x4550 || u16(h+4)!=0x8664 || !(u16(h+22)&0x2000) || u16(h+24)!=0x20b ||
        tam<112 || !num || num>96 || !bloque(a,off+24,tam+num*40)) return NULL;
    return h;
}
static const Byte *rva(Datos a, const Byte *h, uint32_t id, size_t n) {
    if (!id) return NULL;
    const Byte *p=h+24+u16(h+20);
    for(size_t i=0;i<u16(h+6);i++,p+=40) {
        uint32_t ini=u32(p+12), tam=u32(p+16);
        if (id<ini) continue;
        size_t delta=id-ini;
        if (delta>=tam || n>tam-delta) continue;
        size_t off=(size_t)u32(p+20)+delta;
        return bloque(a,off,n) ? a.p+off : NULL;
    }
    return NULL;
}
static int puenteCompatible(Datos a, const char **falta) {
    const Byte *h=pe64(a);
    if (!h || u16(h+20)<120 || u32(h+132)==0) return 0;
    const Byte *e=rva(a,h,u32(h+136),40);
    if (!e) return 0;
    uint32_t nf=u32(e+20), n=u32(e+24);
    if (!n || !nf || n>65536 || nf>65536) return 0;
    const Byte *funciones=rva(a,h,u32(e+28),4*nf), *nombres=rva(a,h,u32(e+32),4*n);
    const Byte *indices=rva(a,h,u32(e+36),2*n);
    if (!funciones || !nombres || !indices) return 0;
    int hallado[LENGTH(necesario)]={0};
    for (size_t i=0;i<n;i++) {
        size_t index=u16(indices+2*i);
        if (index>=nf || !u32(funciones+4*index)) continue;
        const Byte *txt=rva(a,h,u32(nombres+4*i),1);
        if (!txt) continue;
        for (size_t j=0;j<LENGTH(necesario);j++) {
            size_t bytes=strlen(necesario[j])+1;
            if (!hallado[j] && bloque(a,txt-a.p,bytes) && !memcmp(txt,necesario[j],bytes))
                hallado[j]=1;
        }
    }
    for (size_t i=0;i<LENGTH(necesario);i++) if (!hallado[i]) {
        *falta=necesario[i];
        return 0;
    }
    return 1;
}

static Aviso aviso(int estado, const wchar_t *titulo, const wchar_t *texto) {
    return (Aviso){estado,titulo,texto};
}
static Aviso error(const wchar_t *texto) {
    return aviso(FALLO,L"Operación detenida",texto);
}
static const wchar_t *validarDestino(void);
static const wchar_t *validarPuente(void);
static const wchar_t *juegoCerrado(void);
static int estadoInstalado(int accion);
static int desinstalarConHandle(void);
static int leerPaquete(void);
static int cargarCopia(int solicitada,int previa);
static int leerCopia(int solicitada) {
    if (solicitada<V13 || solicitada>=TOTAL_VERSIONES) return 0;
    // Una copia presente pero inválida bloquea la restauración, incluso si hay otra más antigua.
    int clase=cargarCopia(solicitada,0);
    if (clase==AUSENTE) clase=cargarCopia(solicitada,1);
    return clase==solicitada;
}
static int prepararModulo(int solicitada);
static int respaldarAnterior(int anterior);
static int apartarAnterior(int anterior);
static int colocarNuevo(int solicitada);
static int verificarNuevo(int solicitada);
static int descartarNuevo(void);
static int restaurarAnterior(int anterior);
static int retirarTemporalAnterior(int anterior);
static void cerrar(void);

// La actualización y la restauración siguen la misma secuencia. Se verifica la
// copia de la versión desplazada antes de moverla. Nunca se pisa otro archivo.
static Aviso publicar(int anterior,int solicitada) {
    const int cambio=anterior!=AUSENTE;
    const wchar_t *ruta=ediciones[anterior].ruta, *ver=ediciones[solicitada].nombre;
    if (!prepararModulo(solicitada))
        return error(L"No se pudo preparar o verificar el módulo. Revisa los permisos y el espacio disponible en la carpeta plugins.");
    if (cambio && !respaldarAnterior(anterior))
        return error(detalle(L"No se pudo crear o validar el respaldo. Se conserva la versión instalada. Revisa esta ruta.\n%ls",ruta));
    const wchar_t *motivo=juegoCerrado();
    if (motivo) return error(motivo);
    if (cambio && !apartarAnterior(anterior))
        return error(L"No se pudo mover la versión instalada. El archivo sigue en su lugar. Revisa los permisos e intenta de nuevo.");
    const int colocado=colocarNuevo(solicitada);
    if (!colocado || !verificarNuevo(solicitada)) {
        if (colocado && !descartarNuevo())
            return error(cambio ? detalle(L"Falló la verificación y no se pudo retirar el nuevo archivo. No abras el juego. Revisa plugins y el respaldo.\n%ls",ruta) :
                                  L"No se pudo retirar la nueva copia tras un error. Antes de jugar, revisa el archivo de destino y pulsa Verificar.");
        if (cambio && !restaurarAnterior(anterior))
            return error(detalle(L"No se pudo revertir el cambio. No abras el juego. Revisa si el destino está ocupado. El respaldo está aquí.\n%ls",ruta));
        return error(cambio ? L"No se completó el cambio. Se restauró la versión anterior y se conservó su respaldo." :
                              L"No se pudo colocar el módulo. Revisa si el destino está ocupado y confirma que el juego siga cerrado.");
    }
    const wchar_t *teclas=solicitada==IDENTICO ? TECLAS : tr(L"LeonidaLuces.asi • Ctrl + F8 para abrir el laboratorio");
    if (cambio && !retirarTemporalAnterior(anterior))
        return aviso(LISTO,L"Operación terminada con un aviso",detalle(L"Versión %ls instalada. Quedó un temporal junto al respaldo.\n%ls\n%ls",ver,ruta,teclas));
    if (cambio)
        return aviso(LISTO,solicitada==IDENTICO ? L"Actualización terminada" : L"Restauración terminada",
            detalle(L"Versión %ls instalada. El respaldo anterior se guardó en\n%ls\n%ls",ver,ruta,teclas));
    return aviso(LISTO,solicitada==IDENTICO ? L"Instalación terminada" : L"Restauración terminada",
       detalle(L"Versión %ls instalada. Entra a una patrulla en modo historia.\n%ls",ver,teclas));
}
static Aviso operar(int accion) {
    int restaurar=edicionAnterior(accion);
    if (accion!=INSTALAR && accion!=VERIFICAR && accion!=RETIRAR && !restaurar)
        return error(L"Elige una versión para restaurar.");
    const wchar_t *motivo=validarDestino();
    if (motivo) return error(motivo);
    if (accion!=VERIFICAR && (motivo=juegoCerrado())) return error(motivo);
    int estado=estadoInstalado(accion);
    if (estado==DUPLICADO)
        return error(L"Se detectaron ELSVI.asi y LeonidaLuces.asi en plugins. Evita cargar los dos a la vez. Revisa ambas copias antes de continuar. No se cambió ningún archivo.");
    if (estado==AJENO)
        return error(L"El ASI no coincide con su nombre o versión, está en uso o es un enlace. Revisa ELSVI.asi y LeonidaLuces.asi. Se conserva el archivo actual.");
    if (accion==RETIRAR) {
        if (estado==AUSENTE) return aviso(NEUTRO,L"Sin módulo instalado",L"No hay nada que quitar en esta carpeta.");
        if (estado!=IDENTICO) return aviso(NEUTRO,L"Se conserva la versión anterior",detalle(L"Para quitar la versión %ls, usa su instalador original. Para pasar a ELS VI 1.3.1, selecciona Instalar / Actualizar.",ediciones[estado].nombre));
        if (!desinstalarConHandle()) return error(L"Windows no pudo retirar el módulo. Cierra Tequila y revisa los permisos de la carpeta plugins.");
        return aviso(LISTO,L"Módulo desinstalado",L"Se retiró únicamente ELSVI.asi de la versión 1.3.1. Se conservan informes, perfiles, respaldos y otros complementos.");
    }
    if ((motivo=validarPuente())) return error(motivo);
    int solicitada=restaurar ? restaurar : IDENTICO;
    if (estado==solicitada)
        return aviso(LISTO,accion==VERIFICAR ? L"Archivo y puente verificados" : L"Ya está instalado",
            detalle(L"El archivo coincide con la versión %ls. Entra a una patrulla.\n%ls",ediciones[estado].nombre,
                    estado==IDENTICO ? TECLAS : tr(L"Pulsa Ctrl + F8 para abrir el laboratorio.")));
    if (accion==VERIFICAR) {
        if (estado!=AUSENTE)
            return aviso(NEUTRO,L"Versión anterior detectada",detalle(L"Se encontró LeonidaLuces.asi %ls. Pulsa Instalar / Actualizar para respaldarlo e instalar ELS VI 1.3.1. Se conservan tus informes.",ediciones[estado].nombre));
        return aviso(NEUTRO,L"Listo para instalar",L"Se encontró el puente de ViceHook. Pulsa Instalar / Actualizar para agregar ELS VI a Tequila.");
    }
    if (solicitada==IDENTICO) {
        if (!leerPaquete())
            return error(L"Falta archivos\\ELSVI.asi o su huella SHA-256 es incorrecta. Extrae todo el ZIP en una carpeta local y abre el instalador desde ahí.");
    } else if (!leerCopia(solicitada)) {
        return error(detalle(L"Falta una copia original verificable de la versión %ls. No se hizo ningún cambio. Revisa esta ruta.\n%ls",ediciones[solicitada].nombre,ediciones[solicitada].ruta));
    }
    if ((motivo=juegoCerrado())) return error(motivo);
    return publicar(estado,solicitada);
}
static Aviso ejecutar(int accion) {
    Aviso resultado=operar(accion);
    cerrar();
    return resultado;
}

#ifndef PRUEBAS_LOCALES
static HANDLE raiz=INVALID_HANDLE_VALUE, plugins=INVALID_HANDLE_VALUE, instalado=INVALID_HANDLE_VALUE;
static HANDLE carpetaDatos=INVALID_HANDLE_VALUE, carpetaBak=INVALID_HANDLE_VALUE, respaldo=INVALID_HANDLE_VALUE;
static HANDLE nuevo=INVALID_HANDLE_VALUE, origenBak=INVALID_HANDLE_VALUE;
static HANDLE datosPrevios=INVALID_HANDLE_VALUE, carpetaPrevia=INVALID_HANDLE_VALUE;
static Datos paquete;
static int temporal;
static int borrarAlCerrar(HANDLE h);
static void soltar(HANDLE *p) {
    if (*p!=INVALID_HANDLE_VALUE) CloseHandle(*p);
    *p=INVALID_HANDLE_VALUE;
}
static void cerrar(void) {
    if (temporal && nuevo!=INVALID_HANDLE_VALUE) borrarAlCerrar(nuevo);
    soltar(&nuevo);
    temporal=0;
    soltar(&instalado);
    soltar(&respaldo);
    soltar(&origenBak);
    soltar(&carpetaPrevia);
    soltar(&datosPrevios);
    soltar(&carpetaBak);
    soltar(&carpetaDatos);
    soltar(&plugins);
    soltar(&raiz);
    free(paquete.p);
    paquete=(Datos){0};
}
static int seguro(HANDLE h, int carpeta) {
    BY_HANDLE_FILE_INFORMATION info;
    if (h==INVALID_HANDLE_VALUE || GetFileType(h)!=FILE_TYPE_DISK || !GetFileInformationByHandle(h,&info)) return 0;
    if (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) return 0;
    return carpeta ? !!(info.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) :
        !(info.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) && info.nNumberOfLinks==1;
}
static int fijarCarpeta(const wchar_t *ruta,HANDLE *h) {
    // Los directorios quedan abiertos sin FILE_SHARE_DELETE durante la operación.
    *h=CreateFileW(ruta,FILE_READ_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,
                  FILE_FLAG_BACKUP_SEMANTICS|FILE_FLAG_OPEN_REPARSE_POINT,NULL);
    if (!seguro(*h,1)) return 0;
    wchar_t real[512];
    DWORD n=GetFinalPathNameByHandleW(*h,real,LENGTH(real),FILE_NAME_NORMALIZED|VOLUME_NAME_DOS);
    return n>4 && n<LENGTH(real) && !wcsncmp(real,L"\\\\?\\",4) && !_wcsicmp(real+4,ruta);
}
static HANDLE archivo(const wchar_t *ruta,DWORD extra) {
    return CreateFileW(ruta,GENERIC_READ|extra,FILE_SHARE_READ,NULL,OPEN_EXISTING,
                       FILE_FLAG_OPEN_REPARSE_POINT|FILE_FLAG_SEQUENTIAL_SCAN,NULL);
}
static int existeEjecutable(const wchar_t *ruta) {
    HANDLE h=archivo(ruta,0);
    LARGE_INTEGER tam;
    int ok=seguro(h,0) && GetFileSizeEx(h,&tam) && tam.QuadPart>0;
    soltar(&h);
    return ok;
}
static const wchar_t *validarDestino(void) {
    if (!fijarCarpeta(ROOT,&raiz))
        return L"No se pudo abrir D:\\Tequila como carpeta local directa. Revisa la unidad D. No se admiten rutas redirigidas.";
    const wchar_t *bloqueados[]={ROOT L"\\VODKA.exe", ROOT L"\\VODKA-Launcher.exe", ROOT L"\\VODKA-Native.exe"};
    for (size_t i=0;i<LENGTH(bloqueados);i++) {
        if (GetFileAttributesW(bloqueados[i])!=INVALID_FILE_ATTRIBUTES || GetLastError()!=ERROR_FILE_NOT_FOUND)
            return L"Se detectó VODKA en la misma carpeta o no se pudo descartar esa posibilidad. Usa una carpeta independiente para Tequila.";
    }
    if (!existeEjecutable(ROOT L"\\Tequila.exe") && !existeEjecutable(ROOT L"\\Tequila-Launcher.exe") &&
        !existeEjecutable(ROOT L"\\Tequila-Native.exe"))
        return L"No se encontró el ejecutable de Tequila en D:\\Tequila. Comprueba que esté instalado en esa ubicación.";
    if (!fijarCarpeta(PLUGINS,&plugins))
        return L"Falta D:\\Tequila\\plugins, está redirigida o Windows no permite abrirla. Revisa la instalación de Tequila y VISE.";
    return NULL;
}
static Datos cargar(HANDLE h,size_t max) {
    Datos vacio={0};
    LARGE_INTEGER tam;
    if (!seguro(h,0) || !GetFileSizeEx(h,&tam) || tam.QuadPart<=0 || (uint64_t)tam.QuadPart>max) return vacio;
    Datos a={malloc((size_t)tam.QuadPart),(size_t)tam.QuadPart};
    DWORD n=0;
    LARGE_INTEGER cero={0};
    if (!a.p || !SetFilePointerEx(h,cero,NULL,FILE_BEGIN) || !ReadFile(h,a.p,(DWORD)a.n,&n,NULL) || n!=a.n) {
        free(a.p);
        return vacio;
    }
    return a;
}
static const wchar_t *validarPuente(void) {
    static wchar_t msg[256];
    HANDLE h=archivo(ROOT L"\\ViceHook.dll",0);
    if (h==INVALID_HANDLE_VALUE && GetLastError()==ERROR_FILE_NOT_FOUND) h=archivo(PLUGINS L"\\ViceHook.dll",0);
    if (h==INVALID_HANDLE_VALUE) return L"No se pudo leer ViceHook.dll en D:\\Tequila ni en plugins. Revisa el puente de compatibilidad de VISE.";
    Datos a=cargar(h,128u*1024*1024);
    soltar(&h);
    const char *falta=NULL;
    int ok=puenteCompatible(a,&falta);
    free(a.p);
    if (ok) return NULL;
    if (falta) {
        swprintf(msg,LENGTH(msg),tr(L"El puente de ViceHook no ofrece la función %hs. Revisa la versión de VISE antes de instalar ELS VI."),falta);
        return msg;
    }
    return L"No se pudo validar el puente ViceHook.dll para Windows x64. Revisa si es un archivo local, íntegro y compatible con Tequila.";
}
static const wchar_t *juegoCerrado(void) {
    const wchar_t *procesos[]={L"tequila.exe",L"tequila-launcher.exe",L"tequila-native.exe",L"game_scarlett_master.exe",L"gta6.exe",L"vise.exe"};
    const wchar_t *fallo=L"Windows no permitió comprobar los programas abiertos. Intenta nuevamente con el juego y Tequila cerrados.";
    HANDLE s=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);
    if (s==INVALID_HANDLE_VALUE) return fallo;
    PROCESSENTRY32W p={0};
    p.dwSize=sizeof p;
    int visto=0;
    for (BOOL hay=Process32FirstW(s,&p);hay;hay=Process32NextW(s,&p)) {
        visto=1;
        for (size_t i=0;i<LENGTH(procesos);i++) if (!_wcsicmp(procesos[i],p.szExeFile)) {
            CloseHandle(s);
            return L"Cierra el juego y Tequila, también en la bandeja del sistema. Después vuelve a intentarlo.";
        }
    }
    DWORD e=GetLastError();
    CloseHandle(s);
    return visto && e==ERROR_NO_MORE_FILES ? NULL : fallo;
}
static int identificar(Datos a) {
    if (!pe64(a)) return AJENO;
    BCRYPT_ALG_HANDLE alg=NULL;
    BCRYPT_HASH_HANDLE hash=NULL;
    Byte digest[32];
    int ok=BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,NULL,0)>=0 &&
        BCryptCreateHash(alg,&hash,NULL,0,NULL,0,0)>=0 &&
        BCryptHashData(hash,a.p,(ULONG)a.n,0)>=0 &&
        BCryptFinishHash(hash,digest,sizeof digest,0)>=0;
    if (hash) BCryptDestroyHash(hash);
    if (alg) BCryptCloseAlgorithmProvider(alg,0);
    if (!ok) return AJENO;
    const char *hex="0123456789abcdef";
    char texto[65]={0};
    for (size_t i=0;i<32;i++) { texto[i*2]=hex[digest[i]>>4]; texto[2*i+1]=hex[digest[i]&15]; }
    return clasePorHuella(texto);
}
static int version(HANDLE h) {
    Datos a=cargar(h,32u*1024*1024);
    int clase=identificar(a);
    free(a.p);
    return clase;
}
static int libre(const wchar_t *ruta) {
    return GetFileAttributesW(ruta)==INVALID_FILE_ATTRIBUTES && GetLastError()==ERROR_FILE_NOT_FOUND;
}
static int otroLibre(int clase) {
    return libre(clase==IDENTICO ? DEST_PREVIO : DEST);
}
static int abrirInstalado(const wchar_t *ruta,int accion,HANDLE *registro) {
    *registro=archivo(ruta,accion==VERIFICAR ? 0 : DELETE);
    if (*registro==INVALID_HANDLE_VALUE) return GetLastError()==ERROR_FILE_NOT_FOUND ? AUSENTE : AJENO;
    return version(*registro);
}
static int estadoInstalado(int accion) {
    // Abrir ambos nombres sin compartir escritura ni eliminación. Nunca elegir
    // uno de los dos si hay dos archivos, ni aceptar un ASI renombrado.
    HANDLE hActual,hPrevio;
    int actual=abrirInstalado(DEST,accion,&hActual);
    int previo=abrirInstalado(DEST_PREVIO,accion,&hPrevio);
    int clase=combinarInstalados(actual,previo);
    if (clase==IDENTICO) { instalado=hActual; hActual=INVALID_HANDLE_VALUE; }
    else if (clase>=V13 && clase<TOTAL_VERSIONES) { instalado=hPrevio; hPrevio=INVALID_HANDLE_VALUE; }
    soltar(&hActual); soltar(&hPrevio);
    return clase;
}
static int borrarAlCerrar(HANDLE h) {
    FILE_DISPOSITION_INFO f={TRUE};
    return SetFileInformationByHandle(h,FileDispositionInfo,&f,sizeof f);
}
static int desinstalarConHandle(void) {
    if (version(instalado)!=IDENTICO || !otroLibre(IDENTICO) || !borrarAlCerrar(instalado)) return 0;
    soltar(&instalado);
    return libre(DEST);
}
static int leerPaquete(void) {
    static wchar_t ruta[32768];
    DWORD n=GetModuleFileNameW(NULL,ruta,LENGTH(ruta));
    if (!n || n>=LENGTH(ruta)) return 0;
    wchar_t *base=wcsrchr(ruta,L'\\');
    if (!base || (size_t)(base-ruta)+LENGTH(L"\\archivos\\" LAB)>LENGTH(ruta)) return 0;
    wcscpy(base,L"\\archivos");
    DWORD attr=GetFileAttributesW(ruta);
    if (attr==INVALID_FILE_ATTRIBUTES || !(attr&FILE_ATTRIBUTE_DIRECTORY) || (attr&FILE_ATTRIBUTE_REPARSE_POINT)) return 0;
    wcscat(base,L"\\" LAB);
    HANDLE h=archivo(ruta,0);
    paquete=cargar(h,32u*1024*1024);
    soltar(&h);
    return identificar(paquete)==IDENTICO;
}
// Los cambios de nombre se hacen sobre el mismo archivo abierto y verificado.
// ReplaceIfExists queda en FALSE, incluso al revertir una operación fallida.
static int moverSinReemplazar(HANDLE h, const wchar_t *destino) {
    union { FILE_RENAME_INFO ren; Byte datos[sizeof(FILE_RENAME_INFO)+MAX_PATH*sizeof(wchar_t)]; } info;
    size_t n=wcslen(destino);
    if (n>=MAX_PATH || !seguro(h,0)) return 0;
    memset(&info,0,sizeof info);
    info.ren.ReplaceIfExists=FALSE;
    info.ren.FileNameLength=(DWORD)(n*sizeof(wchar_t));
    memcpy(info.datos+offsetof(FILE_RENAME_INFO,FileName),destino,(n+1)*sizeof(wchar_t));
    return SetFileInformationByHandle(h,FileRenameInfo,&info,sizeof info);
}
static int nombreTemporal(wchar_t ruta[MAX_PATH],const wchar_t *donde,const wchar_t *tipo) {
    int n=swprintf(ruta,MAX_PATH,L"%ls\\.ELSVI-%ls-%lu-%lu.tmp",donde,tipo,
                  (unsigned long)GetCurrentProcessId(),(unsigned long)GetTickCount());
    return n>0 && n<MAX_PATH;
}
static HANDLE escribirTemporal(const wchar_t *donde,const wchar_t *tipo,Datos origen,int clase) {
    wchar_t ruta[MAX_PATH];
    if (!nombreTemporal(ruta,donde,tipo)) return INVALID_HANDLE_VALUE;
    HANDLE h=CreateFileW(ruta,GENERIC_READ|GENERIC_WRITE|DELETE,0,NULL,CREATE_NEW,
                         FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,NULL);
    if (h==INVALID_HANDLE_VALUE) return h;
    DWORD n=0;
    int ok=seguro(h,0) && WriteFile(h,origen.p,(DWORD)origen.n,&n,NULL) && n==origen.n &&
           FlushFileBuffers(h) && version(h)==clase;
    if (!ok) { borrarAlCerrar(h); soltar(&h); }
    return h;
}
static int abrirCarpetaBak(const wchar_t *ruta,HANDLE *h) {
    if (!CreateDirectoryW(ruta,NULL) && GetLastError()!=ERROR_ALREADY_EXISTS) return 0;
    return fijarCarpeta(ruta,h);
}
// Las copias históricas se consultan en modo lectura. Nunca se crean, mueven
// o modifican archivos en las antiguas carpetas de LeonidaLuces.
static int cargarCopia(int solicitada,int previa) {
    const wchar_t *datos=previa ? DATOS_PREVIOS : DATOS;
    const wchar_t *carpeta=previa ? CARPETA_PREVIA : CARPETA_BAK;
    const wchar_t *ruta=previa ? ediciones[solicitada].rutaPrevia : ediciones[solicitada].ruta;
    if (libre(datos)) return AUSENTE;
    if (!fijarCarpeta(datos,previa ? &datosPrevios : &carpetaDatos)) return AJENO;
    if (libre(carpeta)) return AUSENTE;
    if (!fijarCarpeta(carpeta,previa ? &carpetaPrevia : &carpetaBak)) return AJENO;
    origenBak=archivo(ruta,0);
    if (origenBak==INVALID_HANDLE_VALUE) return GetLastError()==ERROR_FILE_NOT_FOUND ? AUSENTE : AJENO;
    paquete=cargar(origenBak,32u*1024*1024);
    return identificar(paquete);
}
static int prepararModulo(int solicitada) {
    nuevo=escribirTemporal(PLUGINS,L"nueva",paquete,solicitada);
    temporal=nuevo!=INVALID_HANDLE_VALUE;
    return temporal;
}
static int respaldarAnterior(int anterior) {
    // Para un respaldo nuevo solo se usa ELSVI, incluso al leer una copia histórica.
    if (version(instalado)!=anterior ||
        (carpetaDatos==INVALID_HANDLE_VALUE && !abrirCarpetaBak(DATOS,&carpetaDatos)) ||
        (carpetaBak==INVALID_HANDLE_VALUE && !abrirCarpetaBak(CARPETA_BAK,&carpetaBak))) return 0;
    const wchar_t *ruta=ediciones[anterior].ruta;
    respaldo=archivo(ruta,0);
    if (respaldo!=INVALID_HANDLE_VALUE) return version(respaldo)==anterior;
    if (GetLastError()!=ERROR_FILE_NOT_FOUND) return 0;
    Datos original=cargar(instalado,32u*1024*1024);
    if (identificar(original)==anterior)
        respaldo=escribirTemporal(CARPETA_BAK,L"copia",original,anterior);
    free(original.p);
    if (respaldo==INVALID_HANDLE_VALUE) return 0;
    if (!moverSinReemplazar(respaldo,ruta)) {
        borrarAlCerrar(respaldo);
        return 0;
    }
    return version(respaldo)==anterior;
}
static int apartarAnterior(int anterior) {
    wchar_t ruta[MAX_PATH];
    return version(instalado)==anterior && version(respaldo)==anterior && otroLibre(anterior) &&
        nombreTemporal(ruta,CARPETA_BAK,L"anterior") && moverSinReemplazar(instalado,ruta);
}
static int colocarNuevo(int solicitada) {
    const wchar_t *destino=rutaModulo(solicitada);
    if (!destino || !otroLibre(solicitada) || !moverSinReemplazar(nuevo,destino)) return 0;
    temporal=0;
    return 1;
}
static int verificarNuevo(int solicitada) { return version(nuevo)==solicitada && otroLibre(solicitada); }
static int descartarNuevo(void) {
    // Este identificador pertenece exclusivamente al archivo creado y
    // bloqueado por esta operación. No se vuelve a abrir por nombre.
    if (!seguro(nuevo,0) || !borrarAlCerrar(nuevo)) return 0;
    soltar(&nuevo);
    return 1;
}
static int restaurarAnterior(int anterior) {
    const wchar_t *destino=rutaModulo(anterior);
    return destino && otroLibre(anterior) && moverSinReemplazar(instalado,destino) && version(instalado)==anterior;
}
static int retirarTemporalAnterior(int anterior) {
    return version(respaldo)==anterior && version(instalado)==anterior && borrarAlCerrar(instalado);
}

// Language.txt is shared with the module. Without it, both follow Windows.
static int idiomaElegido;
static void leerIdioma(void) {
    language=langFromWindows(GetUserDefaultUILanguage());
    HANDLE h=archivo(ARCHIVO_IDIOMA,0);
    char codigo[2]; DWORD n=0;
    if (seguro(h,0) && ReadFile(h,codigo,sizeof codigo,&n,NULL) && n==sizeof codigo) {
        int i=langFromCode(codigo);
        if (i>=0) language=i;
    }
    soltar(&h);
}
// Only called after a successful install, when the destination has been checked.
static int guardarIdioma(void) {
    HANDLE carpeta=INVALID_HANDLE_VALUE, h=INVALID_HANDLE_VALUE;
    DWORD n=0;
    int ok=0;
    if (abrirCarpetaBak(DATOS,&carpeta)) {
        h=CreateFileW(ARCHIVO_IDIOMA,GENERIC_READ|GENERIC_WRITE,0,NULL,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,NULL);
        ok=seguro(h,0) && WriteFile(h,langCodes[language],2,&n,NULL) && n==2 && SetEndOfFile(h);
    }
    soltar(&h);
    soltar(&carpeta);
    return ok;
}

// Interfaz Win32. Las acciones se ejecutan únicamente al pulsar un botón.
static const wchar_t *const nombresIdioma[LANG_COUNT]={L"Español",L"English",L"Deutsch",L"Français",L"Português"};
static const wchar_t *const nombres[]={L"Instalar / Actualizar",L"Verificar",L"Restaurar",L"Desinstalar"};
#define AVISO_INICIAL {NEUTRO,L"Perfiles de iluminación para patrullas",L"Extrae todo el ZIP y cierra el juego y Tequila. Si tienes el laboratorio 1.0.0 a 1.3.0, se respaldará antes de instalar ELS VI. Tus informes se conservan."}
static Aviso estado=AVISO_INICIAL;
static int dpi=96;
static HFONT tipografia[6];
static HWND botones[4], botonIdioma;
static int px(int valor){ return MulDiv(valor,dpi,96); }
static COLORREF color(int hex){return RGB((hex>>16)&255,(hex>>8)&255,hex&255);}
static void fondo(HDC dc,int x,int y,int w,int h,int tono){
    RECT r={px(x),px(y),px(x+w),px(y+h)};
    HBRUSH b=CreateSolidBrush(color(tono));
    FillRect(dc,&r,b);
    DeleteObject(b);
}
static void texto(HDC dc,int x,int y,int w,int h,int fuente,int tono,const wchar_t *s) {
    RECT r={px(x),px(y),px(x+w),px(y+h)};
    HFONT anterior=SelectObject(dc,tipografia[fuente]);
    SetTextColor(dc,color(tono));
    SetBkMode(dc,TRANSPARENT);
    DrawTextW(dc,tr(s),-1,&r,DT_WORDBREAK|DT_NOPREFIX);
    SelectObject(dc,anterior);
}
static void dibujar(HDC dc) {
    fondo(dc,0,0,654,431,0xf3f6fa);
    fondo(dc,0,0,654,107,0x0c2037);
    fondo(dc,29,26,19,6,0xff676b);
    fondo(dc,51,26,19,6,0x68baff);
    texto(dc,82,19,500,25,0,0xbbd4ed,L"TEQUILA     /     WINDOWS x64     ·     v1.3.1");
    texto(dc,28,45,604,57,1,0xffffff,L"ELS VI   ·   Iluminación de patrullas");
    texto(dc,29,129,590,25,0,0x49617a,L"DESTINO DE ELS VI");
    texto(dc,28,151,610,30,2,0x102943,DEST);
    int tono=estado.estado==LISTO ? 0x08745c : estado.estado==FALLO ? 0xab2935 : 0x145cac;
    fondo(dc,29,191,596,119,0xffffff);
    fondo(dc,29,191,4,119,tono);
    texto(dc,49,203,560,28,3,tono,estado.titulo);
    texto(dc,49,231,556,76,4,0x2e455e,estado.texto);
    texto(dc,29,392,608,30,5,0x445f79,TECLAS);
}
static void boton(DRAWITEMSTRUCT *i) {
    HDC dc=i->hDC;
    RECT r=i->rcItem;
    int presionado=i->itemState&ODS_SELECTED, principal=i->CtlID==INSTALAR;
    int fondoBoton=principal ? (presionado ? 0x103f8c : 0x135dc4) : (presionado ? 0xcddaea : 0xe1e9f3);
    HBRUSH b=CreateSolidBrush(color(fondoBoton));
    FillRect(dc,&r,b);
    DeleteObject(b);
    wchar_t label[64]={0};
    GetWindowTextW(i->hwndItem,label,LENGTH(label));
    HFONT antes=SelectObject(dc,tipografia[3]);
    SetBkMode(dc,TRANSPARENT);
    SetTextColor(dc,color(principal ? 0xffffff : i->CtlID==RETIRAR ? 0x8d3144 : 0x153858));
    DrawTextW(dc,label,-1,&r,DT_SINGLELINE|DT_CENTER|DT_VCENTER);
    if(i->itemState&ODS_FOCUS) { InflateRect(&r,-px(4),-px(4)); DrawFocusRect(dc,&r); }
    SelectObject(dc,antes);
}
static LRESULT CALLBACK manejar(HWND w,UINT evento,WPARAM a,LPARAM b){
    switch(evento) {
        case WM_CREATE: {
            const int tamanos[]={13,31,17,18,16,14};
            for (size_t i=0;i<LENGTH(tamanos);i++)
                tipografia[i]=CreateFontW(-px(tamanos[i]),0,0,0,i==2 || i>=4 ? FW_NORMAL : FW_SEMIBOLD,
                    FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,
                    DEFAULT_PITCH,i==2 ? L"Consolas" : L"Segoe UI");
            const int inicio[]={29,231,346,485},ancho[]={192,105,129,140};
            for(int j=0;j<4;j++){
                botones[j]=CreateWindowExW(0,L"BUTTON",tr(nombres[j]),WS_TABSTOP|WS_VISIBLE|WS_CHILD|BS_OWNERDRAW,
                    px(inicio[j]),px(332),px(ancho[j]),px(44),w,(HMENU)(INT_PTR)(INSTALAR+j),GetModuleHandleW(NULL),NULL);
                if (!botones[j]) return -1;
            }
            botonIdioma=CreateWindowExW(0,L"BUTTON",nombresIdioma[language],WS_TABSTOP|WS_VISIBLE|WS_CHILD|BS_OWNERDRAW,
                px(520),px(16),px(105),px(28),w,(HMENU)(INT_PTR)IDIOMA,GetModuleHandleW(NULL),NULL);
            return botonIdioma ? 0 : -1;
        }
        case WM_ERASEBKGND: return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC dc=BeginPaint(w,&ps);
            dibujar(dc);
            EndPaint(w,&ps);
            return 0;
        }
        case WM_DRAWITEM:
            boton((DRAWITEMSTRUCT*)b);
            return TRUE;
        case WM_SETFOCUS: SetFocus(botones[0]); return 0;
        case WM_COMMAND: {
            int id=LOWORD(a);
            if (id==IDCANCEL) { DestroyWindow(w); return 0; }
            if (id==IDOK) {
                HWND f=GetFocus();
                if(f==NULL || GetParent(f)!=w) return 0;
                id=GetDlgCtrlID(f);
            }
            if (id==IDIOMA && HIWORD(a)==BN_CLICKED) {
                HMENU menu=CreatePopupMenu();
                RECT r;
                if (!menu) return 0;
                for (int i=0;i<LANG_COUNT;i++)
                    AppendMenuW(menu,MF_STRING|(i==language ? MF_CHECKED : 0),(UINT_PTR)(i+1),nombresIdioma[i]);
                GetWindowRect(botonIdioma,&r);
                int i=TrackPopupMenuEx(menu,TPM_RETURNCMD|TPM_NONOTIFY|TPM_LEFTALIGN,r.left,r.bottom,w,NULL);
                DestroyMenu(menu);
                if (!i) return 0;
                language=i-1;
                idiomaElegido=1;
                estado=(Aviso)AVISO_INICIAL;
                SetWindowTextW(botonIdioma,nombresIdioma[language]);
                for (int j=0;j<4;j++) SetWindowTextW(botones[j],tr(nombres[j]));
                InvalidateRect(w,NULL,FALSE);
                return 0;
            }
            if (id<INSTALAR || id>RETIRAR || HIWORD(a)!=BN_CLICKED) return 0;
            if (id==RESTAURAR) {
                HMENU menu=CreatePopupMenu();
                if (!menu) return 0;
                RECT r;
                if (!GetWindowRect(botones[RESTAURAR-INSTALAR],&r) ||
                    !AppendMenuW(menu,MF_STRING,VOLVER_13,tr(L"Volver al laboratorio 1.3.0")) ||
                    !AppendMenuW(menu,MF_STRING,VOLVER_12,tr(L"Volver al laboratorio 1.2.0")) ||
                    !AppendMenuW(menu,MF_STRING,VOLVER_11,tr(L"Volver al laboratorio 1.1.0")) ||
                    !AppendMenuW(menu,MF_STRING,VOLVER_10,tr(L"Volver al laboratorio 1.0.0"))) {
                    DestroyMenu(menu); return 0;
                }
                id=TrackPopupMenuEx(menu,TPM_RETURNCMD|TPM_NONOTIFY|TPM_LEFTALIGN,r.left,r.bottom,w,NULL);
                DestroyMenu(menu);
                if (!edicionAnterior(id)) return 0;
                wchar_t pregunta[256];
                int n=swprintf(pregunta,LENGTH(pregunta),tr(L"¿Quieres restaurar LeonidaLuces.asi %ls desde su respaldo? Se respaldará el módulo instalado y se conservarán los informes y perfiles."),
                        ediciones[edicionAnterior(id)].nombre);
                if (n<=0 || (size_t)n>=LENGTH(pregunta) ||
                    MessageBoxW(w,pregunta,CAPTION,MB_YESNO|MB_DEFBUTTON2|MB_ICONQUESTION)!=IDYES) return 0;
            }
            if (id==RETIRAR && MessageBoxW(w,tr(L"¿Quieres quitar ELS VI 1.3.1 de Tequila? Se conservarán los informes, perfiles, respaldos y demás complementos."),
                    CAPTION,MB_YESNO|MB_DEFBUTTON2|MB_ICONQUESTION)!=IDYES) return 0;
            HCURSOR previo=SetCursor(LoadCursorW(NULL,IDC_WAIT));
            estado=ejecutar(id);
            if (id==INSTALAR && estado.estado==LISTO && idiomaElegido) {
                if (guardarIdioma()) idiomaElegido=0;
                else estado=aviso(LISTO,L"Operación terminada con un aviso",
                    detalle(L"El módulo está instalado, pero no se pudo guardar el idioma en\n%ls\nSe usará el idioma de Windows.",ARCHIVO_IDIOMA));
            }
            SetCursor(previo);
            InvalidateRect(w,NULL,FALSE);
            return 0;
        }
        case WM_DESTROY:
            for (size_t i=0;i<LENGTH(tipografia);i++) DeleteObject(tipografia[i]);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(w,evento,a,b);
}
int WINAPI WinMain(HINSTANCE instancia,HINSTANCE previa,LPSTR argumentos,int modo) {
    (void)previa; (void)argumentos;
    SetProcessDPIAware();
    leerIdioma();
    HDC pantalla=GetDC(NULL);
    if (pantalla) { dpi=GetDeviceCaps(pantalla,LOGPIXELSX); ReleaseDC(NULL,pantalla); }
    RECT espacio={0};
    SystemParametersInfoW(SPI_GETWORKAREA,0,&espacio,0);
    if (espacio.bottom>espacio.top) {
        while(dpi>72 && (px(654)+20>espacio.right-espacio.left || px(431)+80>espacio.bottom-espacio.top)) dpi-=4;
    }
    WNDCLASSW clase={0};
    clase.lpfnWndProc=manejar;
    clase.hInstance=instancia;
    clase.hCursor=LoadCursorW(NULL,IDC_ARROW);
    clase.hIcon=LoadIconW(NULL,IDI_APPLICATION);
    clase.lpszClassName=L"ELSVI.Panel.Instalacion";
    if (!RegisterClassW(&clase)) return 1;
    DWORD estilo=WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX|WS_CLIPCHILDREN;
    RECT r={0,0,px(654),px(431)};
    AdjustWindowRect(&r,estilo,FALSE);
    int w=r.right-r.left,h=r.bottom-r.top;
    HWND ventana=CreateWindowExW(0,clase.lpszClassName,CAPTION,estilo,
        (espacio.left+espacio.right-w)/2,(espacio.top+espacio.bottom-h)/2,w,h,NULL,NULL,instancia,NULL);
    if (!ventana) {
        MessageBoxW(NULL,tr(L"No se pudo abrir el instalador de ELS VI."),CAPTION,MB_ICONERROR);
        return 2;
    }
    ShowWindow(ventana,modo);
    UpdateWindow(ventana);
    MSG msg;
    while (GetMessageW(&msg,NULL,0,0)>0) {
        if(msg.message==WM_KEYDOWN && msg.wParam==VK_ESCAPE) { DestroyWindow(ventana); continue; }
        if(msg.message==WM_KEYDOWN && msg.wParam==VK_RETURN && GetParent(msg.hwnd)==ventana) {
            if (!(msg.lParam&(1u<<30))) SendMessageW(msg.hwnd,BM_CLICK,0,0);
            continue;
        }
        if (msg.message==WM_KEYDOWN && msg.wParam==VK_TAB && IsDialogMessageW(ventana,&msg)) continue;
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return 0;
}
#endif
