typedef struct {
 H list;
 int source,target,itemCount,rowHeight,grabY,grabX,x,y,scrollAt;
 int *offsets;
} CatalogDrag;
static CatalogDrag catalogDrag;
static Proc originalContentList;

static int catalogKeyAt(H list,int row){return (int)SendMessageW(list,0x199,row,0);}
static int catalogTop(H list){return (int)SendMessageW(list,0x18e,0,0);}
static void stopCatalogDrag(int release){
 H list=catalogDrag.list;
 if(!list)return;
 free(catalogDrag.offsets);memset(&catalogDrag,0,sizeof(catalogDrag));
 KillTimer(list,4);if(release)ReleaseCapture();InvalidateRect(list,NULL,0);
}
static int gripRow(H list,int x,int y){
 Rect r;GetClientRect(list,&r);
 int height=(int)SendMessageW(list,0x1a1,0,0);
 if(x<r.r-sc(29)||x>=r.r||y<0||y>=r.b||height<=0)return -1;
 int row=catalogTop(list)+y/height;Rect box;
 if(row>=(int)SendMessageW(list,0x18b,0,0)||
    SendMessageW(list,0x198,row,(LP)&box)==-1||y>=box.b||!catalogReorderable(catalogKeyAt(list,row)))return -1;
 return row;
}
static void updateCatalogFrame(H list,int tick){
 CatalogDrag*d=&catalogDrag;
 Rect r;GetClientRect(list,&r);
 int top=catalogTop(list),height=d->rowHeight;
 int direction=d->y<sc(12)?-1:d->y>=r.b-sc(12)?1:0;
 if(!direction)d->scrollAt=0;
 if(tick&&direction){
    if(++d->scrollAt==7){
        int maxTop=clamp(d->itemCount-r.b/height,0,d->itemCount-1);
        int next=clamp(top+direction,0,maxTop);
        if(next!=top)SendMessageW(list,0x197,next,0);
        top=catalogTop(list);d->scrollAt=0;
    }
 }
 int center=clamp(d->y-d->grabY+height/2,0,r.b-1);
 int target=clamp(top+center/height,0,d->itemCount-1);
 while(target>d->source&&!catalogReorderable(catalogKeyAt(list,target)))target--;
 d->target=target;
 if(tick){
    for(int i=0;i<d->itemCount;i++){
        int goal=i>d->source&&i<=target?-height:i>=target&&i<d->source?height:0;
        int delta=goal-d->offsets[i];
        if(delta)d->offsets[i]+=delta/3+(delta>0?1:-1);
    }
 }
 InvalidateRect(list,NULL,0);
}
static void drawDragRow(H dc,H list,int row,int x,int y,int width,int height,int raised){
 W text[230]={0};SendMessageW(list,0x189,row,(LP)text);
 drawCatalogRow(dc,x,y,width,height,text,SendMessageW(list,0x187,row,0)>0,
                catalogReorderable(catalogKeyAt(list,row)),raised,catalogKeyAt(list,row),current());
}
static void paintCatalogDrag(H list){
 CatalogDrag*d=&catalogDrag;
 Paint p;H out=BeginPaint(list,&p);Rect r;GetClientRect(list,&r);
 H dc=CreateCompatibleDC(out),bmp=CreateCompatibleBitmap(out,r.r,r.b);
 if(!dc||!bmp){
    if(dc)DeleteDC(dc);
    if(bmp)DeleteObject(bmp);
    EndPaint(list,&p);return;
 }
 H old=SelectObject(dc,bmp);FillRect(dc,&r,tileBrush);
 int top=catalogTop(list),h=d->rowHeight,w=logical(r.r);
 int first=clamp(top-1,0,d->itemCount),end=clamp(top+r.b/h+3,0,d->itemCount);
 for(int row=first;row<end;row++){
    if(row==d->source)continue;
    int y=(row-top)*h+d->offsets[row];
    drawDragRow(dc,list,row,0,logical(y),w,logical(h),0);
 }
 int x=clamp(logical(d->x-d->grabX),-6,9)+5;
 int y=logical(clamp(d->y-d->grabY,-h/2,r.b-h/2));
 drawDragRow(dc,list,d->source,x,y,w-13,logical(h),1);
 BitBlt(out,0,0,r.r,r.b,dc,0,0,0xcc0020);
 SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);EndPaint(list,&p);
}
static int moveNativeRow(H list,int from,int to,int top){
 W name[230]={0};SendMessageW(list,0x189,from,(LP)name);
 int key=catalogKeyAt(list,from),checked=SendMessageW(list,0x187,from,0)>0;
 SendMessageW(list,0xb,0,0); /* WM_SETREDRAW */
 /* Insert first so an allocation failure leaves the row and selection intact. */
 int at=to+(to>from);
 if(at==(int)SendMessageW(list,0x18b,0,0))at=-1;
 int inserted=(int)SendMessageW(list,0x181,at,(LP)name);
 if(inserted>=0){
    SendMessageW(list,0x19a,inserted,key);
    SendMessageW(list,0x185,checked,inserted);
    SendMessageW(list,0x182,from+(inserted<=from),0);
    SendMessageW(list,0x19e,to,0); /* LB_SETCARETINDEX */
 }
 SendMessageW(list,0x197,top,0);
 SendMessageW(list,0xb,1,0);InvalidateRect(list,NULL,0);
 return inserted>=0;
}
static void applyCatalogDrag(H list){
 int from=catalogDrag.source,to=catalogDrag.target,top=catalogTop(list);
 Profile*p=current();
 int sourceKey=catalogKeyAt(list,from),targetKey=catalogKeyAt(list,to);
 stopCatalogDrag(1);
 if(p&&moveCatalogItem(p,sourceKey,targetKey)&&!moveNativeRow(list,from,to,top)){
    presetList(GetParent(list));SendMessageW(list,0x197,top,0);
 }
}
static LP contentListProc(H list,U message,WP wp,LP lp){
 int x=(short)lp,y=(short)(lp>>16);
 CatalogDrag*d=&catalogDrag;
 if(d->list==list){
    if(message==0xf){paintCatalogDrag(list);return 0;}
    if(message==0x14)return 1;
    if(message==0x200){d->x=x;d->y=y;updateCatalogFrame(list,0);return 0;}
    if(message==0x113&&wp==4){updateCatalogFrame(list,1);return 0;}
    if(message==0x202){d->x=x;d->y=y;updateCatalogFrame(list,0);applyCatalogDrag(list);return 0;}
    if(message==0x215||message==0x1f||(message==0x100&&wp==27)){
        stopCatalogDrag(message!=0x215);return 0;
    }
    if(message==0x20){SetCursor(LoadCursorW(NULL,(const W*)32645));return 1;}
 }
 if(message==0x201){
    int row=gripRow(list,x,y);
    if(row>=0){
        int count=(int)SendMessageW(list,0x18b,0,0),h=(int)SendMessageW(list,0x1a1,0,0);
        int*offsets=calloc(count,sizeof(int));if(!offsets)return 0;
        *d=(CatalogDrag){list,row,row,count,h,y-(row-catalogTop(list))*h,x,x,y,0,offsets};
        SetFocus(list);SetCapture(list);SetTimer(list,4,16,NULL);
        SetCursor(LoadCursorW(NULL,(const W*)32645));InvalidateRect(list,0,0);return 0;
    }
 }
 if(message==0x20){
    Point mouse;
    if(GetCursorPos(&mouse)&&ScreenToClient(list,&mouse)&&gripRow(list,mouse.x,mouse.y)>=0){
        SetCursor(LoadCursorW(NULL,(const W*)32645));return 1;
    }
 }
 return CallWindowProcW(originalContentList,list,message,wp,lp);
}
