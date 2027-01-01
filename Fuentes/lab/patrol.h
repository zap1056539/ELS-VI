// Ciclo automático y controles de uso. Solo se incluye desde plugin.c.
#ifndef LL_PATROL
#define LL_PATROL
static bool fleet;  // Continúa con la próxima unidad mientras el panel permanezca abierto.
static int outputs(void){
    int n=0;
    for(int i=0;i<N;i++)n+=lab.output[i].kind!=IDLE;
    return n;
}
static bool emergency(void){
    if(!lab.scanned || !sameCar(&lab,&bus))return false;
    for(int i=0;i<PATTERNS;i++)if(lab.rows[i].has==1)return true;
    if(sense(IS_POLICE,lab.vehicle,0,0)==1)return true;
    const uint64_t *p=call(VEH_CLASS,lab.vehicle,0,0,0,0,0);
    return p && (uint32_t)*p==18;
}
static void releaseOne(int i){
    Trial t=lab.output[i];
    if(!t.kind || lab.trial.kind)return;
    // Reutilizar la devolución de control sin sobrescribir el resultado del laboratorio.
    Reading old=lab.rows[i];
    lab.output[i]=(Trial){0};
    lab.trial=t;
    stopTest(&lab,&bus,true);
    Reading after=lab.rows[i];
    lab.rows[i]=old;
    lab.rows[i].on=after.on;
    lab.rows[i].changes=after.changes;
    if(after.reset==REVIEW||after.reset==UNCHECKED){
        showNotification(LOG "Revisa la luz de la patrulla. No se confirmó su estado.");
        note(&lab,"Comprueba la luz. No se confirmó su estado.");
    }else note(&lab,"Control liberado. %d grupos activos.",outputs());
    info("Soltar %08X | %s",map[i].id,resetText[after.reset]);
}
static void releaseAll(void){
    for(int i=0;i<N;i++)if(lab.output[i].kind)releaseOne(i);
}
static void activate(uint64_t now){
    int i=lab.cursor;
    if(!lab.scanned||lab.trial.kind||lab.sweeping||lab.lock)return;
    if(lab.output[i].kind){releaseOne(i);return;}
    if(!stable(&lab,now)){note(&lab,"Detén la patrulla un segundo para activar.");return;}
    if(!sameCar(&lab,&bus) || lab.rows[i].has!=1 || bus.has(lab.vehicle,map[i].id)!=1){
        note(&lab,"Ese grupo no se detectó en esta unidad.");return;
    }
    if(i==OFF_STATE){note(&lab,"El grupo de apagado es de solo lectura.");return;}
    if(i<PATTERNS){
        for(int j=0;j<PATTERNS;j++)if(lab.output[j].kind){
            note(&lab,"Libera la otra torreta antes de cambiar de patrón.");return;
        }
    }
    if(bus.on(lab.vehicle,map[i].id)!=0){
        note(&lab,"Ya está encendida o no se pudo consultar.");return;
    }
    Reading old=lab.rows[i];
    if(!startTest(&lab,&bus,now))return;
    lab.output[i]=lab.trial; lab.trial=(Trial){0};
    lab.rows[i]=old;
    lab.checkOutput=now+125;
    note(&lab,"Solicitando activación. Ctrl + Fin libera todo.");
    info("Control solicitado %08X",map[i].id);
}
// Una sola orden por activación. No competir con 6LS, LPDFR u otros controles.
static void watchOutputs(uint64_t now,bool profile){
    if(!outputs()||now<lab.checkOutput)return;
    lab.checkOutput=now+150;
    if(!sameCar(&lab,&bus)){releaseAll();return;}
    for(int i=0;i<N;i++){
        Trial *t=&lab.output[i];
        if(!t->kind)continue;
        bool ok=bus.on(lab.vehicle,map[i].id)==1;
        if(t->kind==MODE)ok=ok && bus.bar(lab.vehicle)==1 && activeMode(lab.vehicle,&bus)==i+1;
        else ok=ok && bus.forced(lab.vehicle,map[i].id)==1;
        bool conflict=i<PATTERNS && (bus.bar(lab.vehicle)!=t->initialBar || bus.sound(lab.vehicle)!=0);
        if(conflict || (!ok && (t->matches || now-t->start>=650))){
            releaseOne(i);
            note(&lab,"Control interrumpido. Revisa el canal o usa 6LS.");
            if(!visible && !profile)showNotification(LOG "Un control de luz dejó de responder.");
        }else if(ok && !t->matches){
            t->matches=1;
            note(&lab,"Activo por lectura. Ctrl + Fin libera todo.");
        }
    }
}
static void autoInterrupt(void){
    int i=lab.trial.pos;
    if(lab.trial.kind && lab.sweeping){
        lab.rows[i].automatic=HALTED;
        lab.rows[i].seen=lab.savedMark;
    }
    finish(true);
    lab.sweeping=lab.waiting=false;
}
static void autoStop(const char *why){
    bool ran=lab.sweeping;
    fleet=false;
    autoInterrupt();
    if(ran){
        lab.route=ROUTE_PART;
        if(!save())return;
        note(&lab,"Parcial guardado. %s",why);
        showNotification(LOG "Se guardó un recorrido parcial.");
    }else note(&lab,"Automático desactivado.");
}
static void armFleet(uint64_t now){
    if(fleet){autoStop("Cancelado.");return;}
    if(lab.lock||outputs()||lab.trial.kind){
        note(&lab,"Libera los controles con Ctrl + Fin.");return;
    }
    fleet=true;
    lab.waiting=true;
    lab.due=now+250;
    note(&lab,"Para iniciar, detente y apaga torreta y sirena.");
}
// Los siguientes vehículos solo se prueban al volante, detenidos y con las luces de emergencia apagadas.
static void autoRun(uint64_t now){
    if(!fleet || !lab.scanned)return;
    if(lab.waiting){
        if(now<lab.due)return;
        if(!stable(&lab,now)){note(&lab,"Automático en espera. Detén la unidad.");return;}
        if(lab.lock||outputs()){autoStop("Revisa las luces.");return;}
        if(recheck && now<recheck)return;
        if(!sameCar(&lab,&bus))return;
        int bar=bus.bar(lab.vehicle), audio=bus.sound(lab.vehicle);
        if(bar<0 || audio<0 || !avail[HAVE] || !avail[ON] || !canForce()){
            sample(&lab,&bus,true);
            for(int i=0;i<N;i++){
                Reading *r=&lab.rows[i];
                r->automatic=r->has<0?NO_DATA:r->has==0?ABSENT:i==OFF_STATE?READONLY:UNSUPPORTED;
            }
            lab.waiting=false;fleet=false;lab.tested=0;lab.route=ROUTE_PART;
            if(save())note(&lab,"Solo lectura. Faltan funciones. Informe guardado.");
            return;
        }
        if(bar!=0 || audio!=0){
            note(&lab,"En espera. Apaga torreta y sirena.");lab.due=now+500;return;
        }
        sample(&lab,&bus,true);
        if(!emergency()){
            note(&lab,"En espera de una patrulla o vehículo de emergencia.");
            lab.due=now+1500;return;
        }
        lab.waiting=false;lab.sweeping=true;lab.route=ROUTE_PART;
        lab.next=lab.tested=0;lab.due=now;
        for(int i=0;i<N;i++)lab.rows[i].automatic=WAITING;
        info("Inicio automático %016llX",(unsigned long long)lab.model);
    }
    if(!lab.sweeping)return;
    if(!stable(&lab,now)||!sameCar(&lab,&bus)){
        autoStop("La unidad cambió o se movió.");return;
    }
    if(lab.trial.kind){
        int i=lab.trial.pos;
        testTick(&lab,&bus,now,true);
        if(lab.trial.kind)return;
        Reading *r=&lab.rows[i];
        r->seen=lab.savedMark;
        r->automatic=r->test==CANCELLED?HALTED:DONE;
        if(r->automatic==DONE)lab.tested++;
        info("Automático %08X | %s | %s",map[i].id,testText[r->test],resetText[r->reset]);
        if(r->reset==REVIEW || r->reset==UNCHECKED || r->test==CANCELLED || lab.lock){
            autoStop("Revisa el último canal.");return;
        }
        lab.due=now+350;
        note(&lab,"Restaurado. Preparando la siguiente luz.");
        return;
    }
    if(now<lab.due)return;
    if(bus.bar(lab.vehicle)!=0 || bus.sound(lab.vehicle)!=0){
        autoStop("Cambio en torreta o sirena.");return;
    }
    while(lab.next<N){
        int i=lab.next++; Reading *r=&lab.rows[i];
        r->has=bus.has(lab.vehicle,map[i].id);
        if(r->has<0){r->automatic=NO_DATA;continue;}
        if(!r->has){r->automatic=ABSENT;r->on=-1;continue;}
        if(i==OFF_STATE){r->automatic=READONLY;continue;}
        if(bus.on(lab.vehicle,map[i].id)<0 || bus.forced(lab.vehicle,map[i].id)<0){
            r->automatic=NO_DATA;continue;
        }
        if(bus.forced(lab.vehicle,map[i].id)!=0){r->automatic=BUSY;continue;}
        lab.cursor=i;lab.savedMark=r->seen;
        if(startTest(&lab,&bus,now))return;
        r->automatic=UNSUPPORTED;
    }
    lab.sweeping=false;lab.route=ROUTE_OK;
    sample(&lab,&bus,false);
    if(save()){
        if(!lab.tested){
            note(&lab,"Sin grupos para probar. Se guardó el diagnóstico.");
            showNotification(LOG "Ningún grupo disponible para probar. Revisa el informe.");
            return;
        }
        note(&lab,"Guardado. %d probados. Pasa a otra patrulla.",lab.tested);
        showNotification(LOG "Informe automático guardado. Puedes cambiar de patrulla.");
    }else fleet=false;
    info("Fin automático %d probados de %d",lab.tested,N);
}
#endif
