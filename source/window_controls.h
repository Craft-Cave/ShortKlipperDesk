/* Header coordinates are shared by painting and hit testing, in 96-DPI units. */
enum HeaderAction { HEADER_DRAG, HEADER_SETTINGS, HEADER_LOCK, HEADER_PIN, HEADER_CLOSE };
enum { CLOSE_WIDTH=32, TOOL_WIDTH=30, SETTINGS_WIDTH=80,
       PIN_OFFSET=CLOSE_WIDTH+TOOL_WIDTH, LOCK_OFFSET=PIN_OFFSET+TOOL_WIDTH,
       SETTINGS_OFFSET=LOCK_OFFSET+SETTINGS_WIDTH };

static int headerAction(int w,int x,int y){
    if(y<3 || y>=40 || x<0 || x>=w)return HEADER_DRAG;
    if(x>=w-CLOSE_WIDTH)return HEADER_CLOSE;
    if(x>=w-PIN_OFFSET)return HEADER_PIN;
    if(x>=w-LOCK_OFFSET)return HEADER_LOCK;
    if(x>=w-SETTINGS_OFFSET)return HEADER_SETTINGS;
    return HEADER_DRAG;
}

static void drawWindowToggle(H dc,int x,int action,int enabled,int hover){
    const Point shackleClosed[]={{7,12},{7,8},{9,5},{14,5},{16,8},{16,12}};
    const Point shackleOpen[]={{7,12},{7,8},{9,5},{14,5},{16,8}};
    const Point lockBody[]={{5,12},{18,12},{18,21},{5,21},{5,12}};
    const Point pinHead[]={{12,4},{19,11},{17,13},{15,12},{12,15},{12,18},{5,11},{8,11},{12,7},{10,6},{12,4}};
    const Point pinStem[]={{9,14},{4,20}};
    const Point crossDown[]={{5,6},{18,19}};
    const Point crossUp[]={{5,19},{18,6}};
    const Point *paths[2];
    int lengths[2];
    if(action==HEADER_LOCK){
        paths[0]=enabled?shackleClosed:shackleOpen;
        lengths[0]=enabled?N(shackleClosed):N(shackleOpen);
        paths[1]=lockBody;lengths[1]=N(lockBody);
    }else if(action==HEADER_PIN){
        paths[0]=pinHead;lengths[0]=N(pinHead);
        paths[1]=pinStem;lengths[1]=N(pinStem);
    }else{
        paths[0]=crossDown;lengths[0]=N(crossDown);
        paths[1]=crossUp;lengths[1]=N(crossUp);
    }
    if(action!=HEADER_CLOSE&&(enabled||hover))fill(dc,x+1,7,27,27,hover?RGB(64,78,68):TILE);
    D ink=(enabled||(action==HEADER_CLOSE&&hover))?ACC:DIM;
    H pen=CreatePen(0,sc(2),ink),old=SelectObject(dc,pen);
    for(int i=0;i<2;i++){
        Point points[12];
        for(int j=0;j<lengths[i];j++){
            points[j].x=sc(x+3+paths[i][j].x);
            points[j].y=sc(7+paths[i][j].y);
        }
        Polyline(dc,points,lengths[i]);
    }
    SelectObject(dc,old);DeleteObject(pen);
}

static void setWindowMode(Session*s,int action){
    Profile *saved=widgetProfile(s->w);
    if(!saved)return;
    if(action==HEADER_PIN){
        int enabled=!s->p.topmost;
        /* HWND_TOPMOST / HWND_NOTOPMOST. Keep size, coordinates and focus. */
        if(!SetWindowPos(s->w,WPTR(enabled?-1:-2),0,0,0,0,0x13)){
            warning(s->w,L"Windows не удалось переключить режим «Поверх всех окон».");return;
        }
        s->p.topmost=saved->topmost=enabled;
    }else if(action==HEADER_LOCK){
        s->p.locked=saved->locked=!s->p.locked;
    }else return;
    position(s->w);
    if(!saveConfig())warning(s->w,L"Режим изменён до выхода. Не удалось записать настройки.");
    InvalidateRect(s->w,0,0);
}

enum ResizeEdges {
    RESIZE_LEFT=1, RESIZE_RIGHT=2, RESIZE_TOP=4, RESIZE_BOTTOM=8,
    RESIZE_HORIZONTAL=RESIZE_LEFT|RESIZE_RIGHT,
    RESIZE_VERTICAL=RESIZE_TOP|RESIZE_BOTTOM
};
enum { RESIZE_BORDER=6 };

static int resizeEdges(const Session*s,int x,int y,int w,int h){
    if(s->p.locked||x<0||y<0||x>=w||y>=h)return 0;
    int border=sc(RESIZE_BORDER),grip=sc(14);
    int edges=x<border?RESIZE_LEFT:x>=w-border?RESIZE_RIGHT:0;
    if(y<border)edges|=RESIZE_TOP;
    if(y>=h-border)edges|=RESIZE_BOTTOM;
    if(y>=h-grip&&x>=w-grip)edges|=RESIZE_RIGHT|RESIZE_BOTTOM;
    return edges;
}

static int resizeCursor(int edges){
    if(!(edges&RESIZE_VERTICAL))return 32644; /* IDC_SIZEWE */
    if(!(edges&RESIZE_HORIZONTAL))return 32645; /* IDC_SIZENS */
    if(edges==(RESIZE_LEFT|RESIZE_TOP)||edges==(RESIZE_RIGHT|RESIZE_BOTTOM))return 32642;
    return 32643;
}

static void sizeWindow(H w,const Rect*r){
    /* Preserve activation and the stacking order, including topmost. */
    SetWindowPos(w,NULL,r->l,r->t,r->r-r->l,r->b-r->t,0x14);
}

static void updateResize(Session*s){
    Point cursor;
    if(!GetCursorPos(&cursor))return;
    Rect r=s->resizeFrom;
    int dx=cursor.x-s->resizeStart.x,dy=cursor.y-s->resizeStart.y;
    int edges=s->resizeEdge;
    int oldWidth=r.r-r.l,oldHeight=r.b-r.t;
    int minWidth=sc(MIN_WIDGET_WIDTH),minHeight=sc(MIN_WIDGET_HEIGHT);
    /* A small display can temporarily force an already open window below the normal minimum. */
    if(oldWidth<minWidth)minWidth=oldWidth;
    if(oldHeight<minHeight)minHeight=oldHeight;
    if(edges&RESIZE_LEFT)r.l=r.r-clamp(oldWidth-dx,minWidth,sc(MAX_WIDGET_WIDTH));
    if(edges&RESIZE_RIGHT)r.r=r.l+clamp(oldWidth+dx,minWidth,sc(MAX_WIDGET_WIDTH));
    if(edges&RESIZE_TOP)r.t=r.b-clamp(oldHeight-dy,minHeight,sc(MAX_WIDGET_HEIGHT));
    if(edges&RESIZE_BOTTOM)r.b=r.t+clamp(oldHeight+dy,minHeight,sc(MAX_WIDGET_HEIGHT));
    sizeWindow(s->w,&r);
}

static void finishResize(Session*s,int cancel){
    int edges=s->resizeEdge;
    if(!edges)return;
    s->resizeEdge=0;
    if(cancel){sizeWindow(s->w,&s->resizeFrom);return;}
    Rect r;
    if(!GetWindowRect(s->w,&r))return;
    int newWidth=r.r-r.l,newHeight=r.b-r.t;
    int widthChanged=newWidth!=s->resizeFrom.r-s->resizeFrom.l;
    int heightChanged=newHeight!=s->resizeFrom.b-s->resizeFrom.t;
    if(!widthChanged&&!heightChanged)return;
    Profile*p=widgetProfile(s->w);
    if(!p)return;
    if(widthChanged)p->widgetWidth=clamp(logical(newWidth),MIN_WIDGET_WIDTH,MAX_WIDGET_WIDTH);
    if(heightChanged)p->widgetHeight=clamp(logical(newHeight),MIN_WIDGET_HEIGHT,MAX_WIDGET_HEIGHT);
    position(s->w);
    if(!saveConfig())warning(s->w,L"Не удалось сохранить размер виджета.");
}

enum {PRINT_BUTTON_X=12,PRINT_BUTTON_Y=42,PRINT_BUTTON_SIZE=28,PRINT_BUTTON_GAP=4};

static int printControlAt(const Session*s,int x,int y){
    int job=s->displayedJob;
    if(y<PRINT_BUTTON_Y||y>=PRINT_BUTTON_Y+PRINT_BUTTON_SIZE)return 0;
    int offset=x-PRINT_BUTTON_X;
    if(job==JOB_IDLE){
        for(int i=0;i<5;i++)if(s->p.homeMask&(1<<i)){
            if(offset>=0&&offset<PRINT_BUTTON_SIZE)return CMD_HOME-i;
            offset-=PRINT_BUTTON_SIZE+PRINT_BUTTON_GAP;
        }
        return 0;
    }
    if(offset>=0&&offset<PRINT_BUTTON_SIZE)return job==JOB_PAUSED?CMD_RESUME:CMD_PAUSE;
    offset-=PRINT_BUTTON_SIZE+PRINT_BUTTON_GAP;
    return offset>=0&&offset<PRINT_BUTTON_SIZE?CMD_CANCEL:0;
}

static void drawPrintControl(H dc,int x,int action,int hover,int pressed,int busy){
    int y=PRINT_BUTTON_Y;
    D bg=pressed?RGB(82,94,80):hover?RGB(60,76,64):TILE;
    if(action==CMD_CANCEL&&!busy)bg=pressed?RGB(126,65,57):hover?RGB(103,56,48):RGB(76,49,43);
    D ink=busy?DIM:action==CMD_CANCEL?RGB(248,169,145):ACC;
    fill(dc,x,y,PRINT_BUTTON_SIZE,PRINT_BUTTON_SIZE,bg);
    if(action==CMD_PAUSE){
        fill(dc,x+9,y+8,3,12,ink);
        fill(dc,x+16,y+8,3,12,ink);
    }else if(action==CMD_CANCEL){
        fill(dc,x+9,y+9,10,10,ink);
    }else if(isHome(action)){
        const W*glyph=action==CMD_HOME?L"⌂":action==CMD_HOME_X?L"X":action==CMD_HOME_Y?L"Y":action==CMD_HOME_XY?L"XY":L"Z";
        drawText(dc,x+1,y+1,PRINT_BUTTON_SIZE-2,PRINT_BUTTON_SIZE-2,glyph,1,ink,1);
    }else{
        /* Solid triangle in whole logical pixels for readability at 100% DPI. */
        for(int i=0;i<6;i++)fill(dc,x+10+i*2,y+8+i,2,12-i*2,ink);
    }
}

static int widgetHeaderHit(const Session*s,int w,int x,int y){
    return y<STATUS_Y?headerAction(w,x,y):printControlAt(s,x,y);
}
