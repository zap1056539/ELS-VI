// Compilar con cc -std=c11 -Wall -Wextra -o pruebas_instalador pruebas_instalador.c
// Ejecutar ./pruebas_instalador [modulo.asi] [puente_de_prueba.dll]
// Las operaciones de Windows se simulan. No se escribe un archivo del juego.
#define PRUEBAS_LOCALES
#include "instalar.c"
#include <stdio.h>
#include <assert.h>

static struct Prueba {
    int rutaMala, puenteMalo, ocupadoEn, destino, fallaCopia, paqueteMalo, fallaRetiro;
    int procesos, publicado, eliminado, finalizado;
    int respaldo[TOTAL_VERSIONES], espera, preparado, copias, restituciones, origen;
    int historico[TOTAL_VERSIONES], consultasHistoricas, ambos, invertido;
    const wchar_t *publicadoEn,*restituidoEn;
    int fallaBak, fallaApartar, fallaColocar, fallaVerificar, fallaDescartar, fallaRestaurar, fallaLimpieza, colision;
} p;
static const wchar_t *validarDestino(void) {return p.rutaMala ? L"ruta" : NULL;}
static const wchar_t *validarPuente(void) {return p.puenteMalo ? L"puente" : NULL;}
static const wchar_t *juegoCerrado(void) {return ++p.procesos==p.ocupadoEn ? L"ocupado" : NULL;}
static int estadoInstalado(int accion) {
    (void)accion;
    if(p.ambos) return combinarInstalados(p.destino,p.ambos);
    int actual=p.destino==IDENTICO || p.destino==AJENO;
    if (p.invertido) actual=!actual;
    return combinarInstalados(actual?p.destino:AUSENTE,actual?AUSENTE:p.destino);
}
static int desinstalarConHandle(void) {
    assert(p.destino==IDENTICO);
    if (p.fallaRetiro) return 0;
    p.destino=AUSENTE; p.eliminado++;
    return 1;
}
static int leerPaquete(void) { p.origen=IDENTICO; return !p.paqueteMalo; }
static int cargarCopia(int solicitada,int previa) {
    assert(solicitada==V13 || solicitada==V12 || solicitada==V11 || solicitada==V10);
    p.origen=solicitada;
    if (previa) p.consultasHistoricas++;
    return previa ? p.historico[solicitada] : p.respaldo[solicitada];
}
static int prepararModulo(int solicitada) {
    assert(p.destino!=AJENO && p.destino!=solicitada && solicitada==p.origen);
    if (p.fallaCopia) return 0;
    p.preparado=solicitada;
    return 1;
}
static int respaldarAnterior(int anterior) {
    assert(p.destino==anterior && anterior>=IDENTICO && p.preparado);
    if (p.fallaBak) return 0;
    if (p.respaldo[anterior]!=AUSENTE) return p.respaldo[anterior]==anterior;
    p.respaldo[anterior]=anterior; p.copias++;
    return 1;
}
static int apartarAnterior(int anterior) {
    assert(p.preparado && p.destino==anterior && p.respaldo[anterior]==anterior && !p.espera);
    if (p.fallaApartar) return 0;
    p.espera=anterior; p.destino=AUSENTE;
    return 1;
}
static int colocarNuevo(int solicitada) {
    assert(p.preparado==solicitada);
    assert(p.preparado && p.destino==AUSENTE);
    if (p.colision) p.destino=AJENO;
    if (p.fallaColocar || p.destino!=AUSENTE) return 0;
    p.publicadoEn=rutaModulo(solicitada);
    p.destino=p.preparado; p.preparado=0; p.publicado++;
    return 1;
}
static int verificarNuevo(int solicitada) {
    assert(p.destino==solicitada && p.publicado);
    return !p.fallaVerificar;
}
static int descartarNuevo(void) {
    assert(p.destino==p.origen && p.fallaVerificar);
    if (p.fallaDescartar) return 0;
    p.destino=AUSENTE;
    return 1;
}
static int restaurarAnterior(int anterior) {
    assert(p.espera==anterior && p.respaldo[anterior]==anterior);
    if (p.fallaRestaurar || p.destino!=AUSENTE) return 0;
    p.restituidoEn=rutaModulo(anterior);
    p.destino=anterior; p.espera=AUSENTE; p.restituciones++;
    return 1;
}
static int retirarTemporalAnterior(int anterior) {
    assert(p.destino==p.origen && p.espera==anterior && p.respaldo[anterior]==anterior && !p.fallaVerificar);
    if (p.fallaLimpieza) return 0;
    p.espera=AUSENTE;
    return 1;
}
static int total;
static void cerrar(void) {p.preparado=0; p.finalizado++; total++;}
static void caso(int modo,struct Prueba inicial,int resultado,int copias,int retiros) {
    p=inicial;
    Aviso r=ejecutar(modo);
    assert(r.estado==resultado);
    if (resultado==LISTO && modo!=RETIRAR)
        assert((wcsstr(r.texto,TECLAS)!=NULL)==(p.destino==IDENTICO));
    assert(p.publicado==copias && p.eliminado==retiros && p.finalizado==1);
    if(!copias && !retiros) assert(p.destino==inicial.destino);
    if(copias && resultado==LISTO) assert(!wcscmp(p.publicadoEn,p.destino==IDENTICO ? DEST : DEST_PREVIO));
    assert(!memcmp(p.historico,inicial.historico,sizeof p.historico));
    if(inicial.ambos || inicial.invertido) {
        assert(!p.copias && !p.eliminado && !p.publicado && !p.restituciones && !p.preparado);
        assert(!memcmp(p.respaldo,inicial.respaldo,sizeof p.respaldo));
    }
}
static void cambio(int de,int a,struct Prueba inicial,int resultado,int final,int respaldo,int espera,int recuperaciones) {
    int modo=a==V10 ? VOLVER_10 : a==V11 ? VOLVER_11 : a==V12 ? VOLVER_12 : a==V13 ? VOLVER_13 : INSTALAR;
    inicial.destino=de;
    if (a!=IDENTICO) inicial.respaldo[a]=a;
    p=inicial;
    Aviso r=ejecutar(modo);
    assert(r.estado==resultado && p.finalizado==1 && !p.preparado);
    assert(p.destino==final && p.respaldo[de]==respaldo && p.espera==espera);
    assert(p.restituciones==recuperaciones && !p.eliminado);
    assert(p.copias==(inicial.respaldo[de]==AUSENTE && respaldo==de));
    if (p.publicado) assert(!wcscmp(p.publicadoEn,a==IDENTICO ? DEST : DEST_PREVIO));
    if (recuperaciones) assert(!wcscmp(p.restituidoEn,de==IDENTICO ? DEST : DEST_PREVIO));
    if (resultado==LISTO) assert((wcsstr(r.texto,TECLAS)!=NULL)==(a==IDENTICO));
    if (resultado==LISTO || espera==de) assert(wcsstr(r.texto,ediciones[de].ruta));
    for (int i=IDENTICO;i<TOTAL_VERSIONES;i++) if (i!=de) assert(p.respaldo[i]==inicial.respaldo[i]);
}
static void probarCambio(int de,int a) {
    cambio(de,a,(struct Prueba){0},LISTO,a,de,AUSENTE,0);
    struct Prueba conCopia={0};
    conCopia.respaldo[de]=de;
    cambio(de,a,conCopia,LISTO,a,de,AUSENTE,0);
    conCopia.respaldo[de]=AJENO;
    cambio(de,a,conCopia,FALLO,de,AJENO,AUSENTE,0);
    conCopia.respaldo[de]=a;
    cambio(de,a,conCopia,FALLO,de,a,AUSENTE,0);
    cambio(de,a,(struct Prueba){.fallaBak=1},FALLO,de,AUSENTE,AUSENTE,0);
    cambio(de,a,(struct Prueba){.rutaMala=1},FALLO,de,AUSENTE,AUSENTE,0);
    if (a==IDENTICO) cambio(de,a,(struct Prueba){.paqueteMalo=1},FALLO,de,AUSENTE,AUSENTE,0);
    cambio(de,a,(struct Prueba){.puenteMalo=1},FALLO,de,AUSENTE,AUSENTE,0);
    cambio(de,a,(struct Prueba){.fallaCopia=1},FALLO,de,AUSENTE,AUSENTE,0);
    cambio(de,a,(struct Prueba){.ocupadoEn=1},FALLO,de,AUSENTE,AUSENTE,0);
    cambio(de,a,(struct Prueba){.ocupadoEn=2},FALLO,de,AUSENTE,AUSENTE,0);
    cambio(de,a,(struct Prueba){.ocupadoEn=3},FALLO,de,de,AUSENTE,0);
    cambio(de,a,(struct Prueba){.fallaApartar=1},FALLO,de,de,AUSENTE,0);
    cambio(de,a,(struct Prueba){.fallaColocar=1},FALLO,de,de,AUSENTE,1);
    cambio(de,a,(struct Prueba){.fallaVerificar=1},FALLO,de,de,AUSENTE,1);
    cambio(de,a,(struct Prueba){.fallaVerificar=1,.fallaDescartar=1},FALLO,a,de,de,0);
    cambio(de,a,(struct Prueba){.fallaColocar=1,.fallaRestaurar=1},FALLO,AUSENTE,de,de,0);
    cambio(de,a,(struct Prueba){.fallaLimpieza=1},LISTO,a,de,de,0);
    cambio(de,a,(struct Prueba){.colision=1},FALLO,AJENO,de,de,0);
}
static void probarActualizaciones(void) {
    assert(!wcscmp(ediciones[V10].ruta,L"D:\\Tequila\\ELSVI\\Respaldo\\LeonidaLuces-1.0.0.bak"));
    assert(!wcscmp(ediciones[V11].ruta,L"D:\\Tequila\\ELSVI\\Respaldo\\LeonidaLuces-1.1.0.bak"));
    assert(!wcscmp(ediciones[V12].ruta,L"D:\\Tequila\\ELSVI\\Respaldo\\LeonidaLuces-1.2.0.bak"));
    assert(!wcscmp(ediciones[V13].ruta,L"D:\\Tequila\\ELSVI\\Respaldo\\LeonidaLuces-1.3.0.bak"));
    assert(!wcscmp(ediciones[IDENTICO].ruta,L"D:\\Tequila\\ELSVI\\Respaldo\\ELSVI-1.3.1.bak"));
    assert(!wcscmp(rutaModulo(IDENTICO),L"D:\\Tequila\\plugins\\ELSVI.asi"));
    assert(!wcscmp(LAB,L"ELSVI.asi"));
    assert(!rutaModulo(AUSENTE) && !rutaModulo(DUPLICADO) && !rutaModulo(AJENO));
    assert(!leerCopia(IDENTICO) && !leerCopia(AJENO));
    for (int v=IDENTICO;v<TOTAL_VERSIONES;v++) {
        assert(clasePorHuella(ediciones[v].huella)==v);
        assert(strlen(ediciones[v].huella)==64);
        char otra[65];
        strcpy(otra,ediciones[v].huella); otra[0]^=1;
        assert(clasePorHuella(otra)==AJENO);
        for (int w=IDENTICO;w<TOTAL_VERSIONES;w++) if (v!=w) probarCambio(v,w);
    }
    for (int v=V13;v<=V10;v++) {
        int modo=v==V10 ? VOLVER_10 : v==V11 ? VOLVER_11 : v==V12 ? VOLVER_12 : VOLVER_13;
        assert(edicionAnterior(modo)==v);
        assert(!wcscmp(rutaModulo(v),L"D:\\Tequila\\plugins\\LeonidaLuces.asi"));
        wchar_t rutaAnterior[192];
        int n=swprintf(rutaAnterior,LENGTH(rutaAnterior),L"D:\\Tequila\\LeonidaLuces\\Respaldo\\LeonidaLuces-%ls.bak",ediciones[v].nombre);
        assert(n>0 && !wcscmp(ediciones[v].rutaPrevia,rutaAnterior));
        struct Prueba legado={.destino=IDENTICO};
        legado.historico[v]=v;
        caso(modo,legado,LISTO,1,0);
        assert(p.destino==v && p.consultasHistoricas==1 && p.copias==1 && p.respaldo[IDENTICO]==IDENTICO);
        legado.respaldo[v]=AJENO;
        caso(modo,legado,FALLO,0,0);
        assert(!p.consultasHistoricas && !p.copias);
        legado.respaldo[v]=v;
        caso(modo,legado,LISTO,1,0);
        assert(p.destino==v && !p.consultasHistoricas);
        legado.respaldo[v]=AUSENTE; legado.historico[v]=AJENO;
        caso(modo,legado,FALLO,0,0);
        assert(p.consultasHistoricas==1 && !p.copias);
        for(int cmd=INSTALAR;cmd<=VOLVER_10;cmd++) {
            caso(cmd,(struct Prueba){.destino=IDENTICO,.ambos=v},FALLO,0,0);
            caso(cmd,(struct Prueba){.destino=AJENO,.ambos=v},FALLO,0,0);
            caso(cmd,(struct Prueba){.destino=v,.invertido=1},FALLO,0,0);
        }
        caso(VERIFICAR,(struct Prueba){.destino=v},NEUTRO,0,0);
        assert(!p.copias && !p.procesos);
        caso(RETIRAR,(struct Prueba){.destino=v},NEUTRO,0,0);
        assert(!p.copias);
        caso(modo,(struct Prueba){.destino=v},LISTO,0,0);
        caso(modo,(struct Prueba){.destino=IDENTICO},FALLO,0,0);
        struct Prueba r={.destino=IDENTICO};
        r.respaldo[v]=AJENO;
        caso(modo,r,FALLO,0,0);
        r.respaldo[v]=v==V11 ? V10 : V11;
        caso(modo,r,FALLO,0,0);
        r.respaldo[v]=v;
        r.destino=AUSENTE;
        caso(modo,r,LISTO,1,0);
        assert(p.destino==v && !p.copias && p.respaldo[v]==v);
        caso(INSTALAR,(struct Prueba){.destino=v},LISTO,1,0);
        assert(ejecutar(INSTALAR).estado==LISTO && p.publicado==1 && p.copias==1);
        assert(ejecutar(VERIFICAR).estado==LISTO && p.respaldo[v]==v);
        assert(ejecutar(RETIRAR).estado==LISTO && p.respaldo[v]==v && p.destino==AUSENTE);
    }
    // Historial que ya contiene tres respaldos y actualizaciones repetidas.
    caso(INSTALAR,(struct Prueba){.destino=V13,.respaldo={[V10]=V10,[V11]=V11,[V12]=V12}},LISTO,1,0);
    assert(ejecutar(VOLVER_10).estado==LISTO && p.destino==V10);
    assert(ejecutar(VOLVER_11).estado==LISTO && p.destino==V11);
    assert(ejecutar(VOLVER_12).estado==LISTO && p.destino==V12);
    assert(ejecutar(VOLVER_13).estado==LISTO && p.destino==V13);
    assert(ejecutar(INSTALAR).estado==LISTO && p.destino==IDENTICO && p.copias==2);
    for(int i=IDENTICO;i<TOTAL_VERSIONES;i++) assert(p.respaldo[i]==i);
    caso(INSTALAR,(struct Prueba){.fallaVerificar=1},FALLO,1,0);
    assert(p.destino==AUSENTE && !p.copias);
    caso(INSTALAR,(struct Prueba){.fallaColocar=1},FALLO,0,0);
    assert(p.destino==AUSENTE && !p.copias);
}
static void w16(Byte *dst,uint16_t v){ dst[0]=v&255;dst[1]=v>>8; }
static void w32(Byte *dst,uint32_t v){ w16(dst,v&65535);w16(dst+2,v>>16); }
static void formato(void) {
    Byte b[4096]={0};
    Datos datos={b,sizeof b};
    const char *falta=NULL;
    assert(!pe64(datos));
    w16(b,0x5a4d); w32(b+60,128);
    Byte *h=b+128;
    w32(h,0x4550); w16(h+4,0x8664);w16(h+6,1);
    w16(h+20,240);w16(h+22,0x2000);w16(h+24,0x20b);
    w32(h+132,16);w32(h+136,0x1000);
    Byte *sec=h+264;w32(sec+12,0x1000);w32(sec+16,3584);w32(sec+20,512);
    Byte *e=b+512;
    w32(e+20,LENGTH(necesario));w32(e+24,LENGTH(necesario));
    w32(e+28,0x1100); w32(e+32,0x1200); w32(e+36,0x1300);
    for(size_t i=0;i<LENGTH(necesario);i++){
        w32(e+0x100+4*i,0x1500);
        w32(e+0x200+4*i,0x1400+i*64);
        w16(e+0x300+2*i,(uint16_t)i);
        strcpy((char *)e+0x400+i*64,necesario[i]);
    }
    assert(puenteCompatible(datos,&falta));
    for(size_t i=0;i<LENGTH(necesario);i++){
        Byte *nombre=e+0x400+i*64;
        *nombre^=1;
        assert(!puenteCompatible(datos,&falta) && falta==necesario[i]);
        *nombre^=1;
    }
    for(size_t limite=0;limite<sizeof b;limite++) {
        Datos truncado={b,limite};
        if(limite<512+0x400+64*(LENGTH(necesario)-1)) assert(!puenteCompatible(truncado,&falta));
        else (void)puenteCompatible(truncado,&falta);
    }
    w16(h+4,0x14c);assert(!pe64(datos));w16(h+4,0x8664);
    w16(h+22,0x02);assert(!pe64(datos));w16(h+22,0x2000);
    w32(e+24,0xffffffff);assert(!puenteCompatible(datos,&falta));
    w32(e+24,LENGTH(necesario));w32(e+32,0xffffffff);assert(!puenteCompatible(datos,&falta));
    w32(e+32,0x1200);w32(sec+20,0xfffffff0);assert(!puenteCompatible(datos,&falta));
    w32(b+60,0xffffffff);assert(!pe64(datos));
}
static void archivoPrueba(const char *ruta,int puente) {
    FILE *f=fopen(ruta,"rb"); assert(f);
    assert(!fseek(f,0,SEEK_END));long tam=ftell(f);assert(tam>0);
    rewind(f);
    Datos a={malloc((size_t)tam),(size_t)tam};
    assert(a.p && fread(a.p,1,a.n,f)==a.n); fclose(f);
    assert(pe64(a));
    const char *falta=NULL;
    if (puente) assert(puenteCompatible(a,&falta));
    free(a.p);
    printf("PE x64 validado: %s\n",ruta);
}
int main(int argc,char **argv) {
    caso(INSTALAR,(struct Prueba){0},LISTO,1,0);
    assert(ejecutar(INSTALAR).estado==LISTO && p.publicado==1);
    assert(ejecutar(VERIFICAR).estado==LISTO && p.publicado==1 && !p.eliminado);
    assert(ejecutar(RETIRAR).estado==LISTO && p.eliminado==1);
    assert(ejecutar(RETIRAR).estado==NEUTRO && p.eliminado==1);
    caso(VERIFICAR,(struct Prueba){0},NEUTRO,0,0);
    caso(INSTALAR,(struct Prueba){.ocupadoEn=1},FALLO,0,0);
    caso(INSTALAR,(struct Prueba){.ocupadoEn=2},FALLO,0,0);
    caso(RETIRAR,(struct Prueba){.destino=IDENTICO,.ocupadoEn=1},FALLO,0,0);
    caso(INSTALAR,(struct Prueba){.fallaCopia=1},FALLO,0,0);
    caso(INSTALAR,(struct Prueba){.puenteMalo=1},FALLO,0,0);
    caso(INSTALAR,(struct Prueba){.paqueteMalo=1},FALLO,0,0);
    caso(RETIRAR,(struct Prueba){.destino=IDENTICO,.puenteMalo=1,.paqueteMalo=1},LISTO,0,1);
    caso(RETIRAR,(struct Prueba){.destino=IDENTICO,.fallaRetiro=1},FALLO,0,0);
    for(int m=INSTALAR;m<=VOLVER_10;m++) {
        caso(m,(struct Prueba){.destino=AJENO},FALLO,0,0);
        caso(m,(struct Prueba){.destino=IDENTICO,.invertido=1},FALLO,0,0);
        caso(m,(struct Prueba){.destino=IDENTICO,.ambos=AJENO},FALLO,0,0);
        caso(m,(struct Prueba){.destino=AJENO,.ambos=AJENO},FALLO,0,0);
        caso(m,(struct Prueba){.rutaMala=1,.destino=IDENTICO},FALLO,0,0);
    }
    caso(INSTALAR,(struct Prueba){.destino=IDENTICO},LISTO,0,0);
    caso(VERIFICAR,(struct Prueba){.destino=IDENTICO},LISTO,0,0);
    caso(VOLVER_10+1,(struct Prueba){.destino=IDENTICO},FALLO,0,0);
    probarActualizaciones();
    formato();
    for(int i=1;i<argc;i++) archivoPrueba(argv[i],i==2);
    printf("OK: %d operaciones simuladas, migración, respaldos, restauración, duplicados, lector PE y exportaciones.\n",total);
    return 0;
}
