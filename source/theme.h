extern D SetBkColor(H,D);
extern I DwmSetWindowAttribute(H,D,const void*,D);
extern I SetWindowTheme(H,const W*,const W*);
extern int DrawFocusRect(H,const Rect*);
static H darkBrush,tileBrush;
static int settingsCloseHover;

static int tabIndex,selected=-1;
static void fill(H dc,int x,int y,int w,int h,D color){
 if(w<=0||h<=0)return;Rect r={sc(x),sc(y),sc(x+w),sc(y+h)};H brush=CreateSolidBrush(color);FillRect(dc,&r,brush);DeleteObject(brush);
}
static void drawText(H dc,int x,int y,int w,int h,const W*t,int f,D color,U align){
 Rect r={sc(x),sc(y),sc(x+w),sc(y+h)};SelectObject(dc,fonts[f]);SetTextColor(dc,color);SetBkMode(dc,1);
 DrawTextW(dc,translate(t),-1,&r,0x20|4|0x8000|0x800|align);
}
static void styleWindow(H w){int dark=1;D cap=DARK,ink=INK;DwmSetWindowAttribute(w,20,&dark,4);DwmSetWindowAttribute(w,35,&cap,4);DwmSetWindowAttribute(w,36,&ink,4);}
static H control(H w,const W*cls,const W*txt,U style,int x,int y,int cw,int ch,int id){
 H h=CreateWindowExW(0,cls,translate(txt),CHILD|VIS|style,sc(x),sc(y),sc(cw),sc(ch),w,WPTR(id),inst,0);
 SendMessageW(h,0x30,(WP)fonts[1],1);SetWindowTheme(h,L"DarkMode_Explorer",0);return h;
}
static void label(H w,const W*t,int x,int y,int cw,int ch,int id){control(w,L"STATIC",t,0,x,y,cw,ch,id);}
static void button(H w,const W*t,int x,int y,int cw,int ch,int id){control(w,L"BUTTON",t,TAB|11,x,y,cw,ch,id);}
static void field(H w,int id,int x,int y,int cw,int max,int password){H h=control(w,L"EDIT",L"",TAB|128|(password?32:0)|0x00800000,x,y,cw,27,id);SendMessageW(h,0xc5,max,0);SendMessageW(h,0xd3,3,sc(6)|(sc(6)<<16));}
typedef struct{U type,id,index,action,state;H wnd,dc;Rect r;uintptr_t data;} DrawItem;
typedef struct{U type,id,index,width,height;uintptr_t data;} Measure;
static Profile*current(void){return selected>=0&&selected<work.count?&work.items[selected]:0;}
static void drawCatalogRow(H dc,int x,int y,int w,int h,const W*text,int checked,int reorderable,int raised,int key,const Profile*p){
 D bg=raised?RGB(62,84,68):checked?RGB(54,72,59):TILE;
 if(raised){fill(dc,x+2,y+3,w,h,RGB(13,18,15));fill(dc,x,y,w,h,ACC);fill(dc,x+1,y+1,w-2,h-2,bg);}
 else fill(dc,x,y,w,h,bg);
 fill(dc,x+8,y+(h-14)/2,14,14,checked?ACC:RGB(93,110,98));
 if(!checked)fill(dc,x+9,y+(h-14)/2+1,12,12,bg);
 if(checked)drawText(dc,x+7,y,16,h,L"✓",0,DARK,1);
 int control=key>=0&&key<JOBSTATE?metrics[key].gcode?CONTROL_NUMBER:CONTROL_NONE:
             key>=METRICS&&p&&key-METRICS<p->count?deviceControl(&p->devices[key-METRICS]):CONTROL_NONE;
 if(control==CONTROL_NUMBER&&key>=0&&key<JOBSTATE){
    int available=0;
    for(int i=0;i<live.count;i++)if(p&&live.items[i].widget&&!wcscmp(live.items[i].name,p->name)&&!wcscmp(live.items[i].base,p->base)){
        Session*s=(Session*)GetWindowLongPtrW(live.items[i].widget,-21);
        if(s){EnterCriticalSection(&s->lock);available=s->st.online&&!!(s->st.available&bit(key));
            if(key==HOT||key==BED)available=available&&s->limits[key]>0;
            LeaveCriticalSection(&s->lock);}
        break;
    }
    if(!available)control=CONTROL_NONE;
 }
 int shift=control?27:0;
 if(control==CONTROL_NUMBER){
    const Point arc[]={{0,12},{1,8},{4,4},{8,2},{12,2},{16,4},{19,8},{20,12}};
    Point pts[8];for(int i=0;i<8;i++){pts[i].x=sc(x+31+arc[i].x);pts[i].y=sc(y+(h-16)/2+arc[i].y);}
    H pen=CreatePen(0,sc(2),ACC),old=SelectObject(dc,pen);
    Polyline(dc,pts,8);
    Point needle[]={{sc(x+41),sc(y+(h-16)/2+12)},{sc(x+48),sc(y+(h-16)/2+5)}};
    Polyline(dc,needle,2);SelectObject(dc,old);DeleteObject(pen);
    fill(dc,x+39,y+(h-16)/2+10,4,4,ACC);
 }else if(control==CONTROL_SWITCH){
    int bx=x+31,by=y+(h-12)/2;
    fill(dc,bx,by,21,2,ACC);fill(dc,bx,by+10,21,2,ACC);
    fill(dc,bx,by+2,2,8,ACC);fill(dc,bx+19,by+2,2,8,ACC);
    fill(dc,bx+11,by+3,7,6,ACC);
 }else if(control==CONTROL_MACRO)drawText(dc,x+30,y,20,h,L"▶",1,ACC,1);
 drawText(dc,x+30+shift,y,w-65-shift,h,text,1,INK,0);
 if(reorderable){
    for(int dot=0;dot<3;dot++){
        fill(dc,x+w-17,y+7+dot*4,2,2,raised?ACC:DIM);
        fill(dc,x+w-12,y+7+dot*4,2,2,raised?ACC:DIM);
    }
 }
}
static void drawCloseButton(H dc,int x,int y,int w,int h,int active){
 fill(dc,x,y,w,h,RGB(26,35,30));
 const Point down[]={{5,6},{18,19}},up[]={{5,19},{18,6}};
 const Point*paths[]={down,up};
 H pen=CreatePen(0,sc(2),active?ACC:DIM),old=SelectObject(dc,pen);
 for(int i=0;i<2;i++){
     Point pts[2];for(int j=0;j<2;j++){pts[j].x=sc(x+3+paths[i][j].x);pts[j].y=sc(y+3+paths[i][j].y);}
     Polyline(dc,pts,2);
 }
 SelectObject(dc,old);DeleteObject(pen);
}
static LP theme(H w,U msg,WP wp,LP lp){
 if(msg==0x14){Rect r;GetClientRect(w,&r);FillRect((H)wp,&r,darkBrush);return 1;}
 if(msg==0x138||msg==0x133||msg==0x134){H dc=(H)wp;D bg=msg==0x138?DARK:TILE;SetBkColor(dc,bg);SetTextColor(dc,INK);return (LP)(msg==0x138?darkBrush:tileBrush);}
 if(msg==0x2c){Measure*m=(Measure*)lp;m->height=sc(m->id==100?32:26);return 1;}
 if(msg==0x2b){
 DrawItem*d=(DrawItem*)lp;int id=d->id,pressed=d->state&1,disabled=d->state&4;
 int x=logical(d->r.l),y=logical(d->r.t),cw=logical(d->r.r)-x,ch=logical(d->r.b)-y;
 W text[280]={0};Profile*p=current();int on=0,primary=id==130||id==1;
 if(d->type==2){
 if(d->index==(U)-1)return 1;SendMessageW(d->wnd,0x189,d->index,(LP)text);
 if(id==160)drawCatalogRow(d->dc,x,y,cw,ch,text,pressed,catalogReorderable((int)d->data),0,(int)d->data,p);
 else{
    fill(d->dc,x,y,cw,ch,pressed?RGB(54,72,59):TILE);
    if(pressed)fill(d->dc,x,y,3,ch,ACC);
    drawText(d->dc,x+10,y,cw-14,ch,text,1,INK,0);
 }
 }else if(id==132){
    drawCloseButton(d->dc,x,y,cw,ch,pressed||settingsCloseHover);
 }else{
 GetWindowTextW(d->wnd,text,N(text));on=(id==323&&startupDraft)||(id>=140&&id<=142&&tabIndex==id-140)||(id>=150&&id<154&&p&&p->media==id-150)||(id==110&&p&&p->enabled);
 D color=primary?ACC:on?RGB(60,78,65):TILE;
 if(pressed)color=primary?RGB(221,133,58):RGB(69,85,73);fill(d->dc,x,y,cw,ch,color);
 if(on)fill(d->dc,x,y+ch-2,cw,2,ACC);
 drawText(d->dc,x+3,y,cw-6,ch,text,1,disabled?DIM:primary?DARK:on?ACC:INK,1);
 }
 if((d->state&16)&&!(d->state&0x200)){Rect r=d->r;r.l+=2;r.t+=2;r.r-=2;r.b-=2;DrawFocusRect(d->dc,&r);}return 1;
 }
 return -1;
}

