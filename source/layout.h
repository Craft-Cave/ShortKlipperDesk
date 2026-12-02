enum {STATUS_Y=40,STATUS_HEIGHT=25,PRINT_STATUS_HEIGHT=34,MEDIA_SPLIT=12,MIN_MEDIA_HEIGHT=20,TILE_SIDE=12,TILE_GAP=6,TILE_HEIGHT=49,TILE_PITCH=54,TILE_COL_TARGET=174};
typedef struct {int info,bar,statusHeight,mediaY,mediaH,mediaMax,grid,columns,rows,slots,total,pages,page;} Layout;
static Layout layout(const Profile*p,int w,int h,int page,int activeJob,int fault){
 Layout l={0};l.info=fault||p->homeMask||!!(p->visible&(bit(JOBSTATE)|bit(FILENAME)));l.bar=!!(p->visible&bit(PROGRESS));
 l.statusHeight=activeJob?PRINT_STATUS_HEIGHT:l.info*STATUS_HEIGHT;
 l.mediaY=STATUS_Y+l.statusHeight+l.bar*19;
 l.total=tileCount(p);
 int minColumns=w>=300?2:1;
 l.columns=clamp((w-2*TILE_SIDE+TILE_GAP)/TILE_COL_TARGET,minColumns,8);
 int room=h-l.mediaY-32,required=(l.total+l.columns-1)/l.columns;
 if(p->media){
    l.mediaMax=clamp(room-MEDIA_SPLIT-(required?54:0),MIN_MEDIA_HEIGHT,MAX_WIDGET_HEIGHT);
    if(p->mediaHeight)l.mediaH=clamp(p->mediaHeight,MIN_MEDIA_HEIGHT,l.mediaMax);
    else{
        int keep=clamp(room/2,45,185),maxRows=clamp((room-keep-MEDIA_SPLIT/2)/54,1,100);
        int autoRows=required<maxRows?required:maxRows;
        l.mediaH=clamp(room-autoRows*54-MEDIA_SPLIT,MIN_MEDIA_HEIGHT,l.mediaMax);
    }
    int rows=clamp((room-l.mediaH-MEDIA_SPLIT)/54,1,100);
    l.rows=required<rows?required:rows;l.grid=l.mediaY+l.mediaH+MEDIA_SPLIT;
 }
 else{int maxRows=clamp(room/54,1,100);l.rows=required<maxRows?required:maxRows;l.grid=l.mediaY+3;}
 l.slots=l.rows*l.columns;l.pages=l.slots?(l.total+l.slots-1)/l.slots:1;l.page=clamp(page,0,l.pages-1);return l;
}
static Rect tileRect(const Layout*l,int w,int slot){
 int column=slot%l->columns,row=slot/l->columns;
 int span=w-2*TILE_SIDE+TILE_GAP;
 int x=TILE_SIDE+column*span/l->columns;
 int y=l->grid+row*TILE_PITCH;
 Rect r={x,y,TILE_SIDE+(column+1)*span/l->columns-TILE_GAP,y+TILE_HEIGHT};
 return r;
}
static int tileSlotAt(const Layout*l,int w,int x,int y){
 int offset=y-l->grid;
 if(offset<0||offset%TILE_PITCH>=TILE_HEIGHT||offset/TILE_PITCH>=l->rows)return -1;
 int first=(offset/TILE_PITCH)*l->columns;
 for(int slot=first;slot<first+l->columns;slot++){
    Rect r=tileRect(l,w,slot);
    if(x>=r.l&&x<r.r)return slot;
 }
 return -1;
}
static void imagePanel(H dc,H image,U iw,U ih,int x,int y,int w,int h,const W*missing){
 D black=RGB(12,17,14);fill(dc,x,y,w,h,black);
 if(image&&iw&&ih&&h>0){int available=h,bw=w,bh=(int)((LL)w*ih/iw);if(bh>available){bh=available;bw=(int)((LL)available*iw/ih);}
 H mem=CreateCompatibleDC(dc),orig=SelectObject(mem,image);SetStretchBltMode(dc,4);StretchBlt(dc,sc(x+(w-bw)/2),sc(y+(available-bh)/2),sc(bw),sc(bh),mem,0,0,iw,ih,0xcc0020);SelectObject(mem,orig);DeleteDC(mem);}
 else drawText(dc,x+3,y,w-6,h,missing,0,DIM,1);
}
static void duration(double seconds,W*t,int cap){int min=(int)(seconds/60);
 if(min>=60)_snwprintf(t,cap-1,L"%d ч %02d мин",min/60,min%60);else _snwprintf(t,cap-1,L"%d мин",min);t[cap-1]=0;}
static void metricTile(Session*s,H dc,int x,int y,int w,int k,const Status*st,int busy){
 W name[210],v[140]=L"—";int can=0,switchOn=-1;if(k<0)return;
 if(k<JOBSTATE){const Metric*m=&metrics[k];copyw(name,N(name),m->name);
 if(st->online&&(st->available&bit(k))){double n=st->val[k];can=m->gcode!=0;int word=wordIndex(k);
 if(k==HOT||k==BED){Heat ht=k==HOT?st->hot:st->bed;if(ht.valid)fmt(v,L"%.1f / %.0f °C",ht.now,ht.target);else can=0;
 EnterCriticalSection(&s->lock);can=can&&s->limits[k]>0;LeaveCriticalSection(&s->lock);}
 else if(word>=0)copyw(v,N(v),*st->words[word]?st->words[word]:L"—");
 else if(k==ABSPOS||k==ABSEXT)copyw(v,N(v),n?L"Абсолютные":L"Относительные");
 else if(k>=PRINTTIME&&k<=REMAIN)duration(n,v,N(v));
 else if(k==PA||k==SMOOTH||k==ZOFFSET||k==MATERIAL)fmt(v,L"%.3f %ls",n,m->unit);
 else if(k==CORNER||(k>=XPOS&&k<=ZPOS)||k==RETRACT||k==PRIME)fmt(v,L"%.2f %ls",n,m->unit);
 else if(k==LIVE||k==EXTRUSION)fmt(v,L"%.1f %ls",n,m->unit);
 else fmt(v,L"%.0f %ls",n,m->unit);}}
 else{EnterCriticalSection(&s->lock);Device d=s->p.devices[k-METRICS];LeaveCriticalSection(&s->lock);deviceName(&d,name,N(name));
 if(d.type==T_MACRO){
    fill(dc,x,y,w,49,TILE);
    if(st->online&&d.valid&&!busy)fill(dc,x,y,3,49,ACC);
    drawText(dc,x+9,y+2,w-18,18,L"Макрос",0,DIM,0);
    drawText(dc,x+9,y+20,w-18,26,name,1,st->online&&d.valid&&!busy?INK:DIM,0);
    return;
 }
 if(st->online&&d.valid){
    int control=deviceControl(&d);can=control==CONTROL_NUMBER&&!busy;
    if(control==CONTROL_SWITCH)switchOn=switchState(&d);
    if((d.type==T_HEATER||d.type==T_THERMOFAN)&&d.target>=0)fmt(v,L"%.1f / %.0f °C",d.value,d.target);
    else if(d.type==T_FILAMENT)copyw(v,N(v),d.value?L"Есть пруток":L"Нет прутка");
    else if(switchOn>=0)copyw(v,N(v),switchOn?L"Вкл.":L"Выкл.");
    else if(d.type==T_PIN)fmt(v,L"%.0f %%",d.value*100);
    else fmt(v,L"%.1f %ls",d.value,deviceUnit(d.type));
 }}
 fill(dc,x,y,w,49,TILE);
 drawText(dc,x+9,y+2,w-16,18,name,0,DIM,0);
 drawText(dc,x+9,y+20,w-(switchOn>=0?47:can?31:16),26,v,2,INK,0);
 if(can&&!busy)drawText(dc,x+w-22,y+19,14,26,L"›",2,ACC,1);
 if(switchOn>=0){
    fill(dc,x+w-41,y+27,31,14,switchOn?RGB(120,76,42):RGB(69,83,73));
    fill(dc,x+w-(switchOn?23:39),y+29,11,10,switchOn?ACC:DIM);
 }
}
