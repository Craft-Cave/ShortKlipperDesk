#include "layout.h"
#include "window_controls.h"
static void render(Session*s,H dc,int w,int h){
 Status st;int live,busy,link,restarting;W notice[200];D at,commandAt;unsigned char*bytes=0;int n=0;
 EnterCriticalSection(&s->lock);st=s->st;link=s->link;restarting=s->restartPending;commandAt=s->commandAt;if(st.online&&GetTickCount()-s->statusAt>12000)link=LINK_DELAYED;s->displayedFault=link==LINK_FAULT;s->displayedJob=st.online?st.job:JOB_IDLE;s->displayedJobRevision=s->jobRevision;live=s->camLive;busy=s->busy||link==LINK_DELAYED||restarting;at=s->noticeAt;copyw(notice,N(notice),s->notice);
 int reset=s->thumbReset;s->thumbReset=0;unsigned char*thumb=s->thumb;int tn=s->thumbLen;s->thumb=0;
 if(s->frame){bytes=s->frame;n=s->frameLen;s->frame=0;s->frameLen=0;}LeaveCriticalSection(&s->lock);
 if(reset&&s->thumbBitmap){DeleteObject(s->thumbBitmap);s->thumbBitmap=0;}
 if(thumb){s->thumbBitmap=decode(thumb,tn,&s->tw,&s->th);free(thumb);}
 if(bytes){H b=decode(bytes,n,&s->iw,&s->ih);free(bytes);if(b){if(s->bitmap)DeleteObject(s->bitmap);s->bitmap=b;}}
 fill(dc,0,0,w,h,DARK);fill(dc,0,0,w,3,ACC);
 drawText(dc,12,7,w-SETTINGS_OFFSET-16,30,s->p.name,3,INK,0);
 drawText(dc,w-SETTINGS_OFFSET,7,SETTINGS_WIDTH,30,L"Настройки",0,DIM,1);
 drawWindowToggle(dc,w-LOCK_OFFSET,HEADER_LOCK,s->p.locked,s->headerHover==HEADER_LOCK);
 drawWindowToggle(dc,w-PIN_OFFSET,HEADER_PIN,s->p.topmost,s->headerHover==HEADER_PIN);
 drawWindowToggle(dc,w-CLOSE_WIDTH,HEADER_CLOSE,0,s->headerHover==HEADER_CLOSE);
 int printing=s->displayedJob!=JOB_IDLE;
 Layout l=layout(&s->p,w,h,s->page,printing,s->displayedFault);
 if(s->renderedSlots&&l.slots&&s->renderedSlots!=l.slots)
    l.page=clamp(s->page*s->renderedSlots/l.slots,0,l.pages-1);
 s->page=l.page;s->renderedSlots=l.slots;
 int pause=s->displayedJob==JOB_PAUSED?CMD_RESUME:CMD_PAUSE;
 int statusX=12;
 if(printing){
    drawPrintControl(dc,PRINT_BUTTON_X,pause,s->headerHover==pause,s->headerPress==pause,busy);
    drawPrintControl(dc,PRINT_BUTTON_X+PRINT_BUTTON_SIZE+PRINT_BUTTON_GAP,CMD_CANCEL,s->headerHover==CMD_CANCEL,s->headerPress==CMD_CANCEL,busy);
    statusX=PRINT_BUTTON_X+2*(PRINT_BUTTON_SIZE+PRINT_BUTTON_GAP)+4;
 }else if(s->p.homeMask){
    int x=PRINT_BUTTON_X;
    for(int i=0;i<5;i++)if(s->p.homeMask&(1<<i)){
        int cmd=CMD_HOME-i;
        drawPrintControl(dc,x,cmd,s->headerHover==cmd,s->headerPress==cmd,busy||!st.online);
        x+=PRINT_BUTTON_SIZE+PRINT_BUTTON_GAP;
    }
    /* Compensate the leading bearing of the idle status glyphs. */
    statusX=x+2;
 }
 if(l.info||link==LINK_FAULT){W line[680]={0};
 if(st.online){int state=!!(s->p.visible&bit(JOBSTATE)),file=!!(s->p.visible&bit(FILENAME));fmt(line,L"%ls%ls%ls",state?st.state:L"",state&&file&&*st.file?L"   ·   ":L"",file?st.file:L"");}
 else copyw(line,N(line),*st.issue?st.issue:L"Подключение…");
 drawText(dc,statusX,STATUS_Y,w-statusX-12,l.statusHeight,line,1,link==LINK_FAULT?RGB(236,159,139):INK,0);}
 int y=STATUS_Y+l.statusHeight;
 if(l.bar){fill(dc,12,y+8,w-70,3,TILE);if(st.online&&st.progress)fill(dc,12,y+8,(w-70)*st.progress/100,3,ACC);
 W pct[18]=L"—";if(st.online)fmt(pct,L"%d %%",st.progress);drawText(dc,w-57,y,45,17,pct,0,ACC,2);}
 if(s->p.media){
    int showModel=s->p.media==MEDIA_MODEL ||
        (s->p.media==MEDIA_BOTH && s->mediaHover && st.online && s->thumbBitmap);
    if(showModel)imagePanel(dc,st.online?s->thumbBitmap:0,s->tw,s->th,12,l.mediaY,w-24,l.mediaH,*st.file?L"Нет миниатюры":L"Нет модели");
    else imagePanel(dc,live?s->bitmap:0,s->iw,s->ih,12,l.mediaY,w-24,l.mediaH,GetTickCount()-s->started>10000?L"Камера недоступна":L"Ожидание камеры…");
    if(!s->p.locked){
        int splitY=l.mediaY+l.mediaH;
        fill(dc,12,splitY+6,w-24,1,TILE);
        fill(dc,w/2-18,splitY+4,36,3,s->mediaDrag?ACC:DIM);
    }
 }
 for(int slot=0;slot<l.slots;slot++){
    int k=tileKey(&s->p,l.page*l.slots+slot);if(k<0)break;
    Rect r=tileRect(&l,w,slot);
    metricTile(s,dc,r.l,r.t,r.r-r.l,k,&st,busy);
 }
 const W*foot=restarting?L"Ожидание запуска Klipper…":
    busy&&GetTickCount()-commandAt<3500&&link!=LINK_DELAYED?L"Отправка команды…":
    busy&&link!=LINK_DELAYED?L"Ожидание выполнения команды…":
    link==LINK_DELAYED?L"Klipper отвечает с задержкой · прежние показания":*notice&&GetTickCount()-at<9000?notice:st.online?L"Moonraker подключён":*st.issue?st.issue:L"Подключение к принтеру…";
 if(s->headerHover==HEADER_LOCK)foot=s->p.locked?L"Разрешить перемещение и размер":L"Зафиксировать положение и размер";
 if(s->headerHover<0){
    if(s->headerHover==pause)foot=pause==CMD_RESUME?L"Продолжить печать":L"Поставить на паузу";
    if(s->headerHover==CMD_CANCEL)foot=L"Остановить печать";
    if(isHome(s->headerHover))foot=homeLabel(s->headerHover);
 }
 if(s->headerHover==HEADER_PIN)foot=s->p.topmost?L"Выключить «Поверх всех окон»":L"Включить «Поверх всех окон»";
 drawText(dc,12,h-28,w-(l.pages>1?130:24),23,foot,0,DIM,0);
 if(l.pages>1){W str[30];fmt(str,L"%d / %d",l.page+1,l.pages);drawText(dc,w-115,h-28,26,23,L"‹",2,ACC,1);drawText(dc,w-90,h-28,51,23,str,0,INK,1);drawText(dc,w-36,h-28,25,23,L"›",2,ACC,1);}
 if(!s->p.locked){
    fill(dc,w-5,h-12,2,2,DIM);fill(dc,w-5,h-8,2,2,DIM);
    fill(dc,w-9,h-8,2,2,DIM);fill(dc,w-5,h-4,2,2,DIM);
    fill(dc,w-9,h-4,2,2,DIM);fill(dc,w-13,h-4,2,2,DIM);
 }
}
static Layout shownLayout(Session*s,int width,int height){
 return layout(&s->p,width,height,s->page,s->displayedJob!=JOB_IDLE,s->displayedFault);
}
static int mediaSplitAt(Session*s,int x,int y,int width,int height){
 if(!s->p.media||s->p.locked||x<12||x>=width-12)return 0;
 Layout l=shownLayout(s,width,height);int split=l.mediaY+l.mediaH;
 return y>=split&&y<split+MEDIA_SPLIT;
}
static void finishMediaDrag(Session*s,int cancel){
 if(!s->mediaDrag)return;
 s->mediaDrag=0;
 if(cancel)s->p.mediaHeight=s->mediaDragOrigin;
 else if(s->p.mediaHeight!=s->mediaDragOrigin){
    Profile*p=widgetProfile(s->w);
    if(p){p->mediaHeight=s->p.mediaHeight;if(!saveConfig())warning(s->w,L"Не удалось сохранить высоту камеры.");}
 }
 InvalidateRect(s->w,0,0);
}
static LP widgetProc(H w,U m,WP wp,LP lp){
 Session*s=(Session*)GetWindowLongPtrW(w,-21);
 if(m==0x81){s=(Session*)((Create*)lp)->param;SetWindowLongPtrW(w,-21,(LP)s);s->w=w;}
 if(!s)return DefWindowProcW(w,m,wp,lp);
 if(m==1){SetTimer(w,1,200,0);return 0;}
 if(m==0x113){
    EnterCriticalSection(&s->lock);int link=s->link,pending=s->restartPending,ready=canRestart(s)&&!s->busy;LeaveCriticalSection(&s->lock);
    if(link==LINK_READY&&!pending)s->faultShown=0;
    if(link==LINK_FAULT&&ready&&!s->faultShown&&IsWindowVisible(w)&&showActionDialog(s,CMD_RESTART,0,NULL))s->faultShown=1;
    if(actionDialog&&actionSession==s)InvalidateRect(actionDialog,0,0);
    InvalidateRect(w,0,0);return 0;
 }
 if(m==5){InvalidateRect(w,0,0);return 0;} /* WM_TIMER / WM_SIZE */
 if(m==0x20){ /* WM_SETCURSOR */
    if(s->mediaDrag){SetCursor(LoadCursorW(NULL,(const W*)32645));return 1;}
    int edges=s->resizeEdge;
    Point mouse;Rect wrect;
    if(!edges&&GetCursorPos(&mouse)&&GetWindowRect(w,&wrect)){
        int x=mouse.x-wrect.l,y=mouse.y-wrect.t;
        edges=resizeEdges(s,x,y,wrect.r-wrect.l,wrect.b-wrect.t);
        if(!edges&&mediaSplitAt(s,logical(x),logical(y),logical(wrect.r-wrect.l),logical(wrect.b-wrect.t))){
            SetCursor(LoadCursorW(NULL,(const W*)32645));return 1;
        }
        if(!edges&&printControlAt(s,logical(x),logical(y))){
            SetCursor(LoadCursorW(NULL,(const W*)32649));return 1; /* IDC_HAND */
        }
    }
    if(edges){SetCursor(LoadCursorW(NULL,(const W*)(intptr_t)resizeCursor(edges)));return 1;}
 }
 if(s->resizeEdge){
    if(m==0x200){updateResize(s);return 0;}
    if(m==0x202||(m==0x100&&wp==27)||m==0x1f){
        int cancel=m!=0x202;
        if(!cancel)updateResize(s);
        finishResize(s,cancel);ReleaseCapture();return 0;
    }
 }
 if(s->mediaDrag){
    if(m==0x200||m==0x202){
        Rect r;GetClientRect(w,&r);Layout l=shownLayout(s,logical(r.r),logical(r.b));
        int y=logical((short)(lp>>16));
        int h=clamp(y-l.mediaY-s->mediaDragHeight,MIN_MEDIA_HEIGHT,l.mediaMax);
        if(m==0x200||h!=l.mediaH)s->p.mediaHeight=h;
        if(m==0x202){finishMediaDrag(s,0);ReleaseCapture();}else InvalidateRect(w,0,0);
        return 0;
    }
    if((m==0x100&&wp==27)||m==0x1f){finishMediaDrag(s,1);ReleaseCapture();return 0;}
 }
 if(m==0x14)return 1;
 if(m==0xf){Paint p;H out=BeginPaint(w,&p);Rect r;GetClientRect(w,&r);if(r.r>0&&r.b>0){H dc=CreateCompatibleDC(out),bm=CreateCompatibleBitmap(out,r.r,r.b),prev=SelectObject(dc,bm);
 render(s,dc,logical(r.r),logical(r.b));BitBlt(out,0,0,r.r,r.b,dc,0,0,0xcc0020);SelectObject(dc,prev);DeleteObject(bm);DeleteDC(dc);}EndPaint(w,&p);return 0;}
 if(m==0x20a){Rect r;GetClientRect(w,&r);Layout l=shownLayout(s,logical(r.r),logical(r.b));s->page=clamp(s->page+((short)(wp>>16)>0?-1:1),0,l.pages-1);InvalidateRect(w,0,0);return 0;}
 if(m==0x112&&s->p.locked&&(wp&0xfff0)==0xf010)return 0; /* SC_MOVE */
 if(m==0xa1&&s->p.locked&&wp==2)return 0; /* HTCAPTION */
 if(m==0x216&&s->p.locked){Rect r;if(GetWindowRect(w,&r)){*(Rect*)lp=r;return 1;}}
 if(m==0x200||m==0x202){
    Rect r;GetClientRect(w,&r);
    int x=logical((short)lp),y=logical((short)(lp>>16)),cw=logical(r.r);
    int hit=widgetHeaderHit(s,cw,x,y);
    Layout media=shownLayout(s,logical(r.r),logical(r.b));
    int hovered=s->p.media==MEDIA_BOTH&&x>=12&&x<cw-12&&y>=media.mediaY&&y<media.mediaY+media.mediaH;
    int mediaChanged=hovered!=s->mediaHover;s->mediaHover=hovered;
    int pressed=0;
    unsigned revision=s->pressedJobRevision;
    if(m==0x202&&s->headerPress){
        if(hit==s->headerPress)pressed=hit;
        s->headerPress=0;ReleaseCapture();InvalidateRect(w,0,0);
    }
    if(s->headerHover!=hit||mediaChanged){
        s->headerHover=hit;
        if(hovered||hit<0||hit==HEADER_PIN||hit==HEADER_LOCK||hit==HEADER_CLOSE){
            struct {D size,flags;H wnd;D time;} track={0};
            track.size=sizeof(track);track.flags=2;track.wnd=w;TrackMouseEvent(&track);
        }
        InvalidateRect(w,0,0);
    }
    if(pressed>0)setWindowMode(s,pressed);
    if(pressed<0)printAction(s,pressed,revision);
    return 0;
 }
 if(m==0x2a3||(m==0x18&&!wp)){s->mediaHover=0;s->headerHover=0;InvalidateRect(w,0,0);return 0;} /* WM_MOUSELEAVE */
 if(m==0x215){s->headerPress=0;finishMediaDrag(s,0);finishResize(s,0);InvalidateRect(w,0,0);return 0;}
 if(m==0x205||(m==0x201&&!s->displayedJob)){
    int y=logical((short)(lp>>16));
    EnterCriticalSection(&s->lock);int link=s->link,ready=canRestart(s)&&!s->busy;LeaveCriticalSection(&s->lock);
    if(ready&&((m==0x205&&y<STATUS_Y+STATUS_HEIGHT)||(link==LINK_FAULT&&y>=STATUS_Y&&y<STATUS_Y+STATUS_HEIGHT))){
        if(showActionDialog(s,CMD_RESTART,0,NULL)&&link==LINK_FAULT)s->faultShown=1;
        return 0;
    }
 }
 if(m==0x201){int x=logical((short)(lp&65535)),y=logical((short)((lp>>16)&65535));Rect r;GetClientRect(w,&r);int cw=logical(r.r),ch=logical(r.b);
 int edges=resizeEdges(s,(short)lp,(short)(lp>>16),r.r,r.b);
 if(edges){
    if(GetWindowRect(w,&s->resizeFrom)&&GetCursorPos(&s->resizeStart)){
        s->resizeEdge=edges;s->mediaHover=0;s->headerHover=0;
        SetFocus(w);SetCapture(w);InvalidateRect(w,0,0);
    }
    return 0;
 }
 if(y<40){int hit=headerAction(cw,x,y);
 if(hit==HEADER_LOCK||hit==HEADER_PIN){s->headerPress=hit;s->headerHover=hit;SetCapture(w);InvalidateRect(w,0,0);}
 else if(hit==HEADER_CLOSE){SendMessageW(w,0x10,0,0);}else if(hit==HEADER_SETTINGS){if(editor)DestroyWindow(editor);for(int i=0;i<live.count;i++)if(live.items[i].widget==w)selected=i;showSettings();}else if(!s->p.locked){ReleaseCapture();SendMessageW(w,0xa1,2,0);}return 0;}
 if(mediaSplitAt(s,x,y,cw,ch)){
    Layout l=shownLayout(s,cw,ch);
    s->mediaDrag=1;s->mediaDragOrigin=s->p.mediaHeight;s->mediaDragHeight=y-l.mediaY-l.mediaH;
    s->mediaHover=0;SetFocus(w);SetCapture(w);InvalidateRect(w,0,0);return 0;
 }
 int printHit=printControlAt(s,x,y);
 if(printHit){
    s->headerPress=printHit;s->headerHover=printHit;s->pressedJobRevision=s->displayedJobRevision;
    SetCapture(w);InvalidateRect(w,0,0);return 0;
 }
 Layout l=shownLayout(s,cw,ch);if(y>=ch-30&&l.pages>1){if(x>=cw-39)s->page=clamp(l.page+1,0,l.pages-1);else if(x>=cw-119&&x<=cw-89)s->page=clamp(l.page-1,0,l.pages-1);InvalidateRect(w,0,0);return 0;}
 int slot=tileSlotAt(&l,cw,x,y);
 if(slot>=0){int k=tileKey(&s->p,l.page*l.slots+slot);if(k>=0)openEditor(s,k);}
 return 0;}
 if(m==0x232){position(w);saveConfig();return 0;}
 if(m==0x10){position(w);saveConfig();DestroyWindow(w);return 0;}
 if(m==2){if(actionDialog&&actionSession==s)DestroyWindow(actionDialog);if(editor&&editing==s)DestroyWindow(editor);SetEvent(s->stop);for(int i=0;i<live.count;i++)if(live.items[i].widget==w)live.items[i].widget=0;if(s->bitmap)DeleteObject(s->bitmap);if(s->thumbBitmap)DeleteObject(s->thumbBitmap);s->bitmap=0;
 SetWindowLongPtrW(w,-21,0);releaseSession(s);if(!trayOwner&&!settings&&!settingsBusy&&!anyWidget())PostQuitMessage(0);return 0;}
 return DefWindowProcW(w,m,wp,lp);
}
typedef struct {D size;Rect mon,work;D flags;} Monitor;
static void startWidgets(void){
 int slot=0;for(int i=0;i<live.count;i++)if(live.items[i].enabled){
 if(live.items[i].widget){ShowWindow(live.items[i].widget,5);continue;}
 Session*s=calloc(1,sizeof(*s));if(!s)continue;if(!cloneProfile(&s->p,&live.items[i])){free(s);continue;}s->started=GetTickCount();s->refs=1;s->stop=CreateEventW(0,1,0,0);InitializeCriticalSection(&s->lock);
 W base[384];if(normalize(s->p.base,base,N(base)))copyw(s->p.base,N(s->p.base),base);
 int defaultHeight=!s->p.media&&tileKey(&s->p,4)<0?MIN_WIDGET_HEIGHT:height;
 int w=sc(s->p.widgetWidth?s->p.widgetWidth:width);
 int h=sc(s->p.widgetHeight?s->p.widgetHeight:defaultHeight);
 int x=s->p.x,y=s->p.y;
 if(x==-30000||y==-30000){x=sc(36+28*(slot%12));y=sc(36+32*(slot%12));}slot++;
 Rect rr={x,y,x+w,y+h};Monitor mon={0};mon.size=sizeof(mon);
 if(GetMonitorInfoW(MonitorFromRect(&rr,2),&mon)){int mw=mon.work.r-mon.work.l,mh=mon.work.b-mon.work.t;
 if(w>mw)w=mw;if(h>mh)h=mh;x=clamp(x,mon.work.l,mon.work.r-w);y=clamp(y,mon.work.t,mon.work.b-h);}
 H wnd=CreateWindowExW(0x80000|(s->p.topmost?8:0)|0x80,L"CCPrinterWidget",s->p.name,0x80000000u,x,y,w,h,0,0,inst,s);
 if(!wnd){releaseSession(s);continue;}live.items[i].widget=wnd;SetLayeredWindowAttributes(wnd,0,(unsigned char)(alpha*255/100),2);ShowWindow(wnd,5);
 thread(s,poller,s);if(mediaCamera(s->p.media))thread(s,cameraWorker,s);
 }if(!anyWidget()){warning(0,L"Не удалось открыть виджет. Проверь параметры окна.");showSettings();}
}
#include "tray.h"
static int reg(const W*name,Proc p,H brush){WClass c={0};c.proc=p;c.inst=inst;c.name=name;c.brush=brush;c.cursor=LoadCursorW(0,(const W*)32512);c.icon=mainIcon;return RegisterClassW(&c)!=0;}
void entry(void){if(existingInstance())ExitProcess(0);SetProcessDPIAware();D common[]={8,4};InitCommonControlsEx(common);H dc=GetDC(0);dpi=GetDeviceCaps(dc,88);ReleaseDC(0,dc);if(dpi<72||dpi>576)dpi=96;int fit=GetSystemMetrics(1)*96/570;if(fit>=72&&dpi>fit)dpi=fit;
 inst=GetModuleHandleW(0);mainIcon=LoadImageW(inst,(const W*)101,1,GetSystemMetrics(49),GetSystemMetrics(50),0x8000);GdiStart g={1,0,0,0};uintptr_t gd=0;GdiplusStartup(&gd,&g,0);
 int sizes[]={12,14,17,19},weights[]={400,400,600,600};
 for(int i=0;i<4;i++)fonts[i]=CreateFontW(-sc(sizes[i]),0,0,0,weights[i],0,0,0,1,0,0,5,0,L"Segoe UI");
 darkBrush=CreateSolidBrush(DARK);tileBrush=CreateSolidBrush(TILE);
 if(!reg(L"SKDNoticeDialog",noticeProc,darkBrush)||!reg(L"CCPrinterSettings",settingsProc,darkBrush)||!reg(L"CCPrinterEdit",editorProc,darkBrush)||!reg(L"CCPrinterWidget",widgetProc,0)||!reg(L"ShortKlipperDesk.Tray",trayProc,0)||!reg(L"SKDActionDialog",actionProc,0)){warning(0,L"Не удалось создать интерфейс.");ExitProcess(1);}
 taskbarCreated=RegisterWindowMessageW(L"TaskbarCreated");
 trayOwner=CreateWindowExW(0x80,L"ShortKlipperDesk.Tray",appName,0x80000000u,0,0,0,0,0,0,inst,0);
 if(!trayOwner){warning(0,L"Не удалось создать окно системного трея.");ExitProcess(1);}
 readConfig();int exists=GetFileAttributesW(config)!=0xffffffff;
 int on=0;for(int i=0;i<live.count;i++)on+=live.items[i].enabled!=0;
 if(exists&&on)startWidgets();else showSettings();
 updateTrayMode();
 Msg msg;while(GetMessageW(&msg,0,0,0)>0){if(catalogDrag.list&&settings&&msg.msg==0x100&&msg.wp==27){SendMessageW(item(settings,160),msg.msg,msg.wp,msg.lp);continue;}if(actionDialog&&IsDialogMessageW(actionDialog,&msg))continue;if(editor&&IsDialogMessageW(editor,&msg))continue;if(settings&&IsDialogMessageW(settings,&msg))continue;TranslateMessage(&msg);DispatchMessageW(&msg);}if(instanceMutex)CloseHandle(instanceMutex);ExitProcess(0);
}

