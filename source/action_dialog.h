enum {ACTION_WIDTH=458,ACTION_STOP_HEIGHT=182,ACTION_RECOVERY_HEIGHT=258,ACTION_MARGIN=20,ACTION_GAP=10};
static Session *actionSession;
static int selectingRestart,actionMode;
static unsigned actionRevision;
static W actionFile[512];

static void cautionBorder(H dc,int h){
    const D edge=RGB(114,78,70),shadow=RGB(54,43,40);
    fill(dc,0,0,ACTION_WIDTH,h,edge);
    fill(dc,2,2,ACTION_WIDTH-4,h-4,RGB(40,32,30));
    fill(dc,2,2,ACTION_WIDTH-4,6,shadow);
    for(int x=2;x<ACTION_WIDTH-2;x+=14){
        for(int y=0;y<5;y++){
            int left=x+y,span=clamp(ACTION_WIDTH-2-left,0,6);
            if(span)fill(dc,left,2+y,span,1,edge);
        }
    }
}
static void wrapText(H dc,int x,int y,int width,int height,const W*text,D color){
    Rect r={sc(x),sc(y),sc(x+width),sc(y+height)};
    SelectObject(dc,fonts[1]);SetTextColor(dc,color);SetBkMode(dc,1);
    DrawTextW(dc,translate(text),-1,&r,0x10|0x800|0x40000);
}
static void refreshActionButtons(H w){
    if(actionMode==CMD_CANCEL)return;
    set(w,411,selectingRestart?L"Назад":L"Закрыть");
    set(w,412,selectingRestart?L"Перезапустить":L"Рестарт Klipper");
    ShowWindow(item(w,413),selectingRestart?0:5);
    InvalidateRect(w,NULL,0);
}
static LP actionProc(H w,U m,WP wp,LP lp){
    int stop=actionMode==CMD_CANCEL;
    if(m==1){
        if(stop){
            int right=ACTION_WIDTH-ACTION_MARGIN;
            button(w,L"Вернуться",right-2*126-ACTION_GAP,127,126,34,411);
            button(w,L"Остановить",right-126,127,126,34,412);
        }else{
            int span=ACTION_WIDTH-2*ACTION_MARGIN+ACTION_GAP;
            const W*names[]={L"Закрыть",L"Рестарт Klipper",L"Рестарт Firmware"};
            for(int i=0;i<N(names);i++){
                int start=i*span/N(names),end=(i+1)*span/N(names);
                button(w,names[i],ACTION_MARGIN+start,201,end-start-ACTION_GAP,34,411+i);
            }
        }
        return 0;
    }
    if(m==0xf){
        Paint p;H dc=BeginPaint(w,&p);Session*s=actionSession;
        if(stop){
            fill(dc,0,0,ACTION_WIDTH,ACTION_STOP_HEIGHT,TILE);
            fill(dc,1,1,ACTION_WIDTH-2,ACTION_STOP_HEIGHT-2,DARK);
            fill(dc,1,1,ACTION_WIDTH-2,3,ACC);
            drawText(dc,20,14,400,36,L"Остановить печать?",3,INK,0);
            drawText(dc,20,53,400,23,s->p.name,1,DIM,0);
            drawText(dc,20,82,410,24,*actionFile?actionFile:L"Текущее задание",1,INK,0);
        }else{
            W note[320];int link;
            EnterCriticalSection(&s->lock);link=s->link;copyw(note,N(note),s->fault);LeaveCriticalSection(&s->lock);
            cautionBorder(dc,ACTION_RECOVERY_HEIGHT);
            D soft=RGB(224,182,169);
            drawText(dc,20,17,410,35,L"Восстановление Klipper",3,INK,0);
            drawText(dc,20,55,407,25,s->p.name,1,soft,0);
            fill(dc,20,90,418,57,RGB(58,43,39));
            const W*info=*note?note:L"Klipper остановлен. Доступны команды восстановления.";
            if(link==LINK_READY)info=L"Klipper на связи. Можно перезапустить его настройки или сбросить контроллеры.";
            if(link==LINK_STARTING)info=L"Klipper запускается. Дождись завершения запуска.";
            if(selectingRestart==CMD_RESTART)info=L"Будет перезапущен Klipper и заново загружена конфигурация.";
            if(selectingRestart==CMD_FIRMWARE)info=L"Будут перезапущены Klipper и контроллеры принтера.";
            wrapText(dc,31,100,395,42,info,INK);
            drawText(dc,20,157,412,30,selectingRestart?L"Подтверди выбранный перезапуск.":L"Выбери способ перезапуска.",0,soft,0);
        }
        EndPaint(w,&p);return 0;
    }
    if(m==0x2b){
        DrawItem*d=(DrawItem*)lp;
        W text[100];GetWindowTextW(d->wnd,text,N(text));
        int x=logical(d->r.l),y=logical(d->r.t),cw=logical(d->r.r)-x,ch=logical(d->r.b)-y;
        int primary=d->id!=411;
        D bg=stop?(primary?RGB(118,65,52):TILE):(primary?RGB(113,71,60):RGB(67,51,46));
        if(d->state&1)bg=stop?RGB(140,81,64):RGB(137,89,76);
        fill(d->dc,x,y,cw,ch,bg);
        if(primary)fill(d->dc,x,y+ch-2,cw,2,stop?RGB(227,139,112):RGB(198,132,114));
        drawText(d->dc,x+2,y,cw-4,ch,text,1,INK,1);
        if(d->state&16){Rect r=d->r;r.l+=3;r.r-=3;r.t+=3;r.b-=3;DrawFocusRect(d->dc,&r);}
        return 1;
    }
    if(m==0x111){
        int id=wp&65535;
        if(id==2){DestroyWindow(w);return 0;}
        if(id==411){
            if(selectingRestart){selectingRestart=0;refreshActionButtons(w);}else DestroyWindow(w);
        }
        if(id==412||id==413){
            if(stop){if(sendControl(actionSession,CMD_CANCEL,0,NULL,actionRevision))DestroyWindow(w);}
            else if(selectingRestart){if(sendControl(actionSession,selectingRestart,0,NULL,0))DestroyWindow(w);}
            else{
                selectingRestart=id==412?CMD_RESTART:CMD_FIRMWARE;
                refreshActionButtons(w);SetFocus(item(w,411));
            }
        }
        return 0;
    }
    if(m==2){
        Session*s=actionSession;actionDialog=NULL;actionSession=NULL;
        if(s){EnableWindow(s->w,1);SetForegroundWindow(s->w);releaseSession(s);}
        return 0;
    }
    return DefWindowProcW(w,m,wp,lp);
}

static int showActionDialog(Session*s,int mode,unsigned revision,const W*file){
    if(actionDialog){SetForegroundWindow(actionDialog);return 0;}
    if(editor||settings)return 0;
    Rect r;GetWindowRect(s->w,&r);
    int w=sc(ACTION_WIDTH),h=sc(mode==CMD_CANCEL?ACTION_STOP_HEIGHT:ACTION_RECOVERY_HEIGHT);
    int x=r.l+(r.r-r.l-w)/2,y=r.t+(r.b-r.t-h)/2;
    struct{D size;Rect mon,work;D flags;} mo={0};mo.size=sizeof(mo);
    if(GetMonitorInfoW(MonitorFromRect(&r,2),&mo)){
        x=clamp(x,mo.work.l,mo.work.r-w);y=clamp(y,mo.work.t,mo.work.b-h);
    }
    actionSession=s;InterlockedIncrement(&s->refs);actionMode=mode;
    actionRevision=revision;selectingRestart=0;copyw(actionFile,N(actionFile),file);
    actionDialog=CreateWindowExW(0x80|(s->p.topmost?8:0),L"SKDActionDialog",
        translate(mode==CMD_CANCEL?L"Остановить печать":L"Восстановление Klipper"),0x82000000u,x,y,w,h,s->w,0,inst,0);
    if(!actionDialog){actionSession=NULL;releaseSession(s);return 0;}
    EnableWindow(s->w,0);ShowWindow(actionDialog,5);SetFocus(item(actionDialog,411));return 1;
}
