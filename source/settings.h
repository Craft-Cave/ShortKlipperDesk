typedef struct {Profile found;volatile I refs,done;int http;W address[384],key[256];} Scan;
static Scan*scan;
static void releaseScan(Scan*s){if(!InterlockedDecrement(&s->refs)){clearProfile(&s->found);free(s);}}
static void forgetScan(void){if(scan){releaseScan(scan);scan=0;}}
static D scanNetwork(void*arg){
 Scan*s=arg;Url u;urlParts(s->address,&u);int ports[]={u.port,7125,10088};
 for(int i=0;i<3;i++){if(i&&ports[i]==ports[0])continue;W root[384];origin(&u,ports[i],root,N(root));
 s->http=inventory(root,s->key,&s->found,0);
 if(s->http==200){
    int n=0,code=0;char*b=api(root,L"/printer/objects/query?configfile=settings",s->key,0,&n,&code);
    Json j={0};if(b&&code==200&&parse(&j,b,n)){
        int cfg=key(&j,key(&j,key(&j,1,"result"),"status"),"configfile");cfg=key(&j,cfg,"settings");
        int qidi=(key(&j,cfg,"gcode_macro M141")||key(&j,cfg,"gcode_macro m141"))!=0;
        for(int k=0;k<s->found.count;k++)loadDeviceConfig(&j,cfg,&s->found.devices[k],qidi);
    }free(j.t);free(b);
    for(int k=0;k<s->found.count;k++)s->found.devices[k].enabled=1;
    char*query=0;inventory(root,s->key,&s->found,&query);
    if(query){int count=0;char*status=api(root,L"/printer/objects/query",s->key,query,&count,&code);
        Json j={0};if(status&&code==200&&parse(&j,status,count))readDevices(&j,key(&j,key(&j,1,"result"),"status"),s->found.devices,s->found.count);
        free(j.t);free(status);free(query);}
 }
 if(s->http==200||s->http==401||s->http==403)break;}
 __atomic_store_n(&s->done,1,__ATOMIC_RELEASE);releaseScan(s);return 0;
}
static void startWidgets(void);
static void showSettings(void);
static void updateTrayMode(void);
enum { SETTINGS_MARGIN=16, SETTINGS_SIDE=184, SETTINGS_DIVIDER_GAP=20,
       SETTINGS_MAIN_X=SETTINGS_MARGIN+SETTINGS_SIDE+SETTINGS_DIVIDER_GAP, CONTROL_GAP=8 };
static void redraw(H w,int id){InvalidateRect(item(w,id),0,0);}
static void printerList(H w){H l=item(w,100);SendMessageW(l,0xb,0,0);SendMessageW(l,0x184,0,0);
 for(int i=0;i<work.count;i++){W t[110];fmt(t,L"%ls  %ls",work.items[i].enabled?L"●":L"○",work.items[i].name);SendMessageW(l,0x180,0,(LP)t);}
 SendMessageW(l,0x186,selected,0);SendMessageW(l,0xb,1,0);InvalidateRect(l,0,0);}
static void updatePrinterRow(H w){
 Profile*p=current();if(!p)return;
 H list=item(w,100);W name[110],previous[110]={0};
 fmt(name,L"%ls  %ls",p->enabled?L"●":L"○",p->name);
 if(SendMessageW(list,0x189,selected,(LP)previous)<0||!wcscmp(name,previous))return;
 int top=(int)SendMessageW(list,0x18e,0,0);
 SendMessageW(list,0xb,0,0);
 int row=(int)SendMessageW(list,0x181,selected,(LP)name);
 if(row>=0){SendMessageW(list,0x182,row+1,0);SendMessageW(list,0x186,row,0);}
 SendMessageW(list,0x197,top,0);SendMessageW(list,0xb,1,0);InvalidateRect(list,0,0);
}
static int containsText(const W*value,const W*query){
 if(!*query)return 1;
 size_t n=wcslen(query);
 for(;*value;value++)if(!_wcsnicmp(value,query,n))return 1;
 return 0;
}
static void listedName(const Profile*p,int k,W*out,int cap){
 if(isHome(k)){_snwprintf(out,cap-1,language?L"Button · %ls":L"Кнопка · %ls",translate(homeLabel(k)));out[cap-1]=0;return;}
 if(k<METRICS){
    const W*name=k==HOT?L"Температура сопла":k==BED?L"Температура стола":metrics[k].name;
    _snwprintf(out,cap-1,L"%ls",translate(name));
    out[cap-1]=0;return;
 }
 const Device*d=&p->devices[k-METRICS];W name[210];
 deviceName(d,name,N(name));
 _snwprintf(out,cap-1,L"%ls%ls",d->type==T_MACRO?(language?L"Macro · ":L"Макрос · "):L"",name);out[cap-1]=0;
}
static void appendCatalogRow(H list,const Profile*p,int k,const W*query){
 W name[230];listedName(p,k,name,N(name));if(!containsText(name,query))return;
 int row=(int)SendMessageW(list,0x180,0,(LP)name);
 if(row<0)return;
 SendMessageW(list,0x19a,row,k); /* LB_SETITEMDATA */
 int checked=isHome(k)?!!(p->homeMask&(1<<homeIndex(k))):k<METRICS?!!(p->visible&bit(k)):p->devices[k-METRICS].enabled;
 SendMessageW(list,0x185,checked,row);
}
static void presetList(H w);
#include "catalog_drag.h"
static void presetList(H w){
 H list=item(w,160);if(catalogDrag.list)stopCatalogDrag(1);
 Profile*p=current();int visible=!!(GetWindowLongPtrW(list,-16)&VIS);
 if(visible)SendMessageW(list,0xb,0,0);
 SendMessageW(list,0x184,0,0);
 if(p){
    W query[90];get(w,164,query,N(query));
    for(int k=JOBSTATE;k<CATALOG_METRICS;k++)appendCatalogRow(list,p,k,query);
    for(int k=CMD_HOME;k>=CMD_HOME_Z;k--)appendCatalogRow(list,p,k,query);
    int count=0,*order=catalogOrder(p,&count);
    if(order){
        for(int i=0;i<count;i++)appendCatalogRow(list,p,order[i],query);
        free(order);
    }else{
        for(int k=0;k<METRICS+p->count;k++)if(catalogReorderable(k))appendCatalogRow(list,p,k,query);
    }
 }
 if(visible){SendMessageW(list,0xb,1,0);InvalidateRect(list,0,0);}
}
static void updateChecks(H w){
 H list=item(w,160);Profile*p=current();
 if(!p)return;
 int top=catalogTop(list),count=(int)SendMessageW(list,0x18b,0,0);
 SendMessageW(list,0xb,0,0);
 for(int row=0;row<count;row++){
    int key=catalogKeyAt(list,row);
    if(!isHome(key)&&(key<0||key>=METRICS+p->count))continue;
    int checked=isHome(key)?!!(p->homeMask&(1<<homeIndex(key))):key<METRICS?!!(p->visible&bit(key)):p->devices[key-METRICS].enabled;
    if(checked!=(SendMessageW(list,0x187,row,0)>0))SendMessageW(list,0x185,checked,row);
 }
 SendMessageW(list,0x197,top,0);SendMessageW(list,0xb,1,0);InvalidateRect(list,0,0);
}
static void capture(H w){
 Profile*p=current();if(!p)return;get(w,111,p->name,N(p->name));get(w,112,p->base,N(p->base));get(w,114,p->camera,N(p->camera));get(w,115,p->apiKey,N(p->apiKey));
}
static void captureFields(H w){
 Profile*p=current();if(!p)return;H l=item(w,160);
 int count=(int)SendMessageW(l,0x18b,0,0);
 for(int row=0;row<count;row++){
    int k=(int)SendMessageW(l,0x199,row,0); /* LB_GETITEMDATA */
    int on=SendMessageW(l,0x187,row,0)>0;
    if(isHome(k)){if(on)p->homeMask|=1<<homeIndex(k);else p->homeMask&=~(1<<homeIndex(k));continue;}
    if(k<0||k>=METRICS+p->count)continue;
    if(k<METRICS){if(on)p->visible|=bit(k);else p->visible&=~bit(k);}
    else p->devices[k-METRICS].enabled=on;
 }

}
static int shownTab=-1,languageDraft,languageMenu;
static void tabs(H w){
 static const int connect[]={110,111,112,114,115,301,302,303,304};
 static const int content[]={150,151,152,153,160,161,162,163,164,312,313,314};
 static const int appearance[]={120,121,122,320,321,322,323,324,325,326};
 const int*rows[]={connect,content,appearance};int nums[]={N(connect),N(content),N(appearance)};
 struct {H child;U flags;} changes[N(connect)+N(content)+N(appearance)+1];
 int count=0;
 Profile*p=current();
 for(int t=0;t<=N(rows);t++){
    int n=t==N(rows)?1:nums[t],show=t==N(rows)?!p&&tabIndex!=2:tabIndex==t&&(p||t==2);
    for(int j=0;j<n;j++){
        H child=item(w,t==N(rows)?330:rows[t][j]);
        int visible=!!(GetWindowLongPtrW(child,-16)&VIS);
        if(visible!=show){
            changes[count].child=child;
            changes[count++].flags=0x1f|(show?0x40:0x80); /* Move and paint the pane in one batch. */
        }
    }
 }
 if(count){
    H batch=BeginDeferWindowPos(count);
    for(int i=0;batch&&i<count;i++)batch=DeferWindowPos(batch,changes[i].child,NULL,0,0,0,0,changes[i].flags);
    if(!batch||!EndDeferWindowPos(batch))for(int i=0;i<count;i++)
        SetWindowPos(changes[i].child,NULL,0,0,0,0,changes[i].flags);
    Rect pane;GetClientRect(w,&pane);
    pane.l=sc(SETTINGS_MAIN_X);pane.t=sc(SETTINGS_TITLE_HEIGHT+51);
    pane.r-=sc(SETTINGS_MARGIN);pane.b-=sc(59);
    InvalidateRect(w,&pane,0);
    for(int i=0;i<count;i++)if(changes[i].flags&0x40)InvalidateRect(changes[i].child,0,0);
 }
 if(shownTab!=tabIndex){
    if(shownTab>=0)redraw(w,140+shownTab);
    redraw(w,140+tabIndex);shownTab=tabIndex;
 }
 if(tabIndex!=2&&languageMenu){languageMenu=0;ShowWindow(item(w,327),0);}
 H del=item(w,102),reset=item(w,324);
 if(IsWindowEnabled(del)!=(p!=NULL))EnableWindow(del,p!=NULL);
 int canReset=p&&(p->widgetWidth||p->widgetHeight||p->mediaHeight);
 if(IsWindowEnabled(reset)!=canReset)EnableWindow(reset,canReset);
}
static void populate(H w){Profile*p=current();set(w,111,p?p->name:L"");set(w,112,p?p->base:L"");set(w,114,p?p->camera:L"");set(w,115,p?p->apiKey:L"");
 set(w,110,p&&p->enabled?L"✓  Виджет включён":L"Виджет отключён");redraw(w,110);for(int k=150;k<154;k++)redraw(w,k);
 presetList(w);set(w,314,L"");tabs(w);}
static void changeProfile(H w,int i){capture(w);forgetScan();selected=i;printerList(w);populate(w);}
static void startScan(H w){Profile*p=current();if(!p||scan)return;capture(w);W root[384];if(!normalize(p->base,root,N(root))){set(w,314,L"Укажи адрес во вкладке «Подключение».");return;}
 Scan*s=calloc(1,sizeof(*s));if(!s)return;s->refs=2;copyw(s->address,N(s->address),root);copyw(s->key,N(s->key),p->apiKey);
 H h=CreateThread(0,0,scanNetwork,s,0,0);if(!h){free(s);return;}CloseHandle(h);scan=s;set(w,161,L"◌");set(w,314,L"Обновление списка…");}
static void endScan(H w){
 if(!scan||!__atomic_load_n(&scan->done,__ATOMIC_ACQUIRE))return;Profile*p=current();W root[384];capture(w);
 if(p&&normalize(p->base,root,N(root))&&!wcscmp(root,scan->address)&&!wcscmp(p->apiKey,scan->key)){
 if(scan->http==200){for(int i=0;i<scan->found.count;i++){Device*d=&scan->found.devices[i];addDevice(p,d->object,d->type,0);for(int j=0;j<p->count;j++)if(p->devices[j].type==d->type&&!strcmp(p->devices[j].object,d->object)){int enabled=p->devices[j].enabled;p->devices[j]=*d;p->devices[j].enabled=enabled;break;}}presetList(w);W t[100];fmt(t,language?L"Updated: %d devices and macros":L"Обновлено: %d устройств и макросов",scan->found.count);set(w,314,t);set(w,161,L"✓");}
 else set(w,314,scan->http==401||scan->http==403?L"Проверь API-ключ принтера.":L"Проверь адрес и подключение.");
 }else set(w,314,L"Адрес изменился. Повтори поиск.");forgetScan();
}
/* Place controls below the shared dark caption. */
static void settingsLabel(H w,const W*t,int x,int y,int cw,int ch,int id){
 label(w,t,x,y+SETTINGS_TITLE_HEIGHT,cw,ch,id);
}
static void settingsButton(H w,const W*t,int x,int y,int cw,int ch,int id){
 button(w,t,x,y+SETTINGS_TITLE_HEIGHT,cw,ch,id);
}
static void settingsField(H w,int id,int x,int y,int cw,int max,int password){
 field(w,id,x,y+SETTINGS_TITLE_HEIGHT,cw,max,password);
}
static void relayoutSettings(H w){
 Rect r;if(!GetClientRect(w,&r))return;
 int width=logical(r.r),height=logical(r.b);
 if(width<=0||height<=0)return;
 int title=SETTINGS_TITLE_HEIGHT,left=SETTINGS_MARGIN,right=width-SETTINGS_MARGIN;
 int main=SETTINGS_MAIN_X,mainWidth=right-main;
 int footer=height-SETTINGS_MARGIN-34,toolY=footer-54;
 int labelWidth=59,filterX=main+labelWidth,resetX=right-79,allX=resetX-CONTROL_GAP-58;
 const struct { int id,x,y,w,h; } items[]={
    {132,right-32,(title-32)/2,32,32},
    {300,left,title+16,SETTINGS_SIDE,22},{100,left,46+title,SETTINGS_SIDE,toolY-CONTROL_GAP-46-title},
    {101,left,toolY,100,32},{102,left+100+CONTROL_GAP,toolY,SETTINGS_SIDE-100-CONTROL_GAP,32},
    {301,main,68+title,mainWidth,22},{111,main,92+title,mainWidth,27},
    {302,main,135+title,mainWidth,22},{112,main,159+title,mainWidth,27},
    {303,main,203+title,mainWidth,22},{115,main,227+title,mainWidth,27},
    {304,main,271+title,mainWidth,22},{114,main,295+title,mainWidth,27},
    {110,main,353+title,190,34},{312,main,61+title,mainWidth,21},
    {313,main,134+title,labelWidth,20},{164,filterX,127+title,allX-CONTROL_GAP-filterX,27},
    {162,allX,128+title,58,25},{163,resetX,128+title,79,25},
    {160,main,159+title,mainWidth,toolY-CONTROL_GAP-159-title},
 {161,main,toolY,18,18},{314,main+25,toolY+2,mainWidth-25,24},
    {325,main,292+title,310,22},{326,main,315+title,310,28},
    {327,main,343+title,310,56},
    {323,main,170+title,310,35},{324,main,217+title,310,35},
    {330,main,90+title,mainWidth,34},
    {131,right-174-CONTROL_GAP-90,footer,90,34},{130,right-174,footer,174,34}
 };
 static const struct {int first,count,y,height;} groups[]={
    {140,3,14,33},{150,4,85,32},{320,3,77,22},{120,3,103,27}
 };

 H layout=BeginDeferWindowPos(N(items)+13);
 for(int i=0;i<N(items);i++){
    H child=item(w,items[i].id);if(!child)continue;
    int x=sc(items[i].x),y=sc(items[i].y),cw=sc(items[i].w),ch=sc(items[i].h);
    if(layout)layout=DeferWindowPos(layout,child,NULL,x,y,cw,ch,0x14);
    else SetWindowPos(child,NULL,x,y,cw,ch,0x14);
 }
 for(int g=0;g<N(groups);g++){
    int span=mainWidth+CONTROL_GAP;
    for(int j=0;j<groups[g].count;j++){
        H child=item(w,groups[g].first+j);if(!child)continue;
        int x=main+j*span/groups[g].count;
        int cw=(j+1)*span/groups[g].count-j*span/groups[g].count-CONTROL_GAP;
        int y=groups[g].y+title,ch=groups[g].height;
        if(layout)layout=DeferWindowPos(layout,child,NULL,sc(x),sc(y),sc(cw),sc(ch),0x14);
        else SetWindowPos(child,NULL,sc(x),sc(y),sc(cw),sc(ch),0x14);
    }
 }
 if(layout)EndDeferWindowPos(layout);
 InvalidateRect(w,NULL,0);
}
static int settingsHit(H w,LP lp){
 Rect box;if(!GetWindowRect(w,&box))return 1;
 int x=logical((short)lp-box.l),y=logical((short)(lp>>16)-box.t);
 int width=logical(box.r-box.l),height=logical(box.b-box.t);
 int left=x<6,right=x>=width-6,top=y<6,bottom=y>=height-6;
 if(top)return left?13:right?14:12;
 if(bottom)return left?16:right?17:15;
 if(left||right)return left?10:11;
 if(y<SETTINGS_TITLE_HEIGHT&&x<width-SETTINGS_MARGIN-32)return 2; /* HTCAPTION */
 return 1;
}
static Proc originalSettingsClose;
static LP settingsCloseProc(H w,U m,WP wp,LP lp){
 if(m==0x200&&!settingsCloseHover){
    settingsCloseHover=1;struct {D size,flags;H wnd;D time;} track={0};
    track.size=sizeof(track);track.flags=2;track.wnd=w;TrackMouseEvent(&track);
    InvalidateRect(w,0,0);
 }
 if(m==0x2a3||m==2){settingsCloseHover=0;InvalidateRect(w,0,0);}
 return CallWindowProcW(originalSettingsClose,w,m,wp,lp);
}
static void makeSettings(H w){
 button(w,L"",655,4,32,32,132);
 originalSettingsClose=(Proc)SetWindowLongPtrW(item(w,132),-4,(LP)settingsCloseProc);
 settingsLabel(w,L"Принтеры",16,16,176,22,300);
 control(w,L"LISTBOX",L"",TAB|1|0x10|0x40|0x200000|0x100,16,46+SETTINGS_TITLE_HEIGHT,183,340,100);
 settingsButton(w,L"+  Добавить",16,397,98,30,101);settingsButton(w,L"Удалить",121,397,78,30,102);
 settingsButton(w,L"Подключение",218,14,111,33,140);settingsButton(w,L"Содержимое",335,14,111,33,141);
 settingsButton(w,L"Вид и запуск",452,14,129,33,142);
 settingsLabel(w,L"Название принтера",220,68,420,22,301);settingsField(w,111,218,92,444,78,0);
 settingsLabel(w,L"Адрес Fluidd / Moonraker",220,135,425,22,302);settingsField(w,112,218,159,444,375,0);
 settingsLabel(w,L"API-ключ · при необходимости, на этот запуск",220,203,442,22,303);settingsField(w,115,218,227,444,250,1);
 settingsLabel(w,L"URL камеры · оставь пустым для автоопределения",220,271,452,22,304);settingsField(w,114,218,295,444,1380,0);
 settingsButton(w,L"Виджет включён",218,353,190,34,110);
 settingsLabel(w,L"Изображение в виджете",220,61,420,21,312);
 const W*modes[]={L"Без медиа",L"Камера",L"Модель",L"Камера + модель"};int starts[]={218,321,417,509},sizes[]={98,91,87,154};
 for(int i=0;i<4;i++)settingsButton(w,modes[i],starts[i],85,sizes[i],32,150+i);
 settingsLabel(w,L"Фильтр",220,134,57,20,313);settingsField(w,164,279,127,230,86,0);
 settingsButton(w,L"Все",518,127,58,25,162);settingsButton(w,L"Сбросить",583,127,79,25,163);
 H contents=control(w,L"LISTBOX",L"",TAB|1|8|0x10|0x40|0x200000|0x100,218,159+SETTINGS_TITLE_HEIGHT,444,214,160);
 originalContentList=(Proc)SetWindowLongPtrW(contents,-4,(LP)contentListProc);
 settingsLabel(w,L"",218,385,18,18,161);settingsLabel(w,L"",243,387,420,24,314);
 settingsLabel(w,L"Ширина, px",220,77,215,22,320);settingsField(w,120,218,101,180,4,0);
 settingsLabel(w,L"Высота, px",220,153,215,22,321);settingsField(w,121,218,177,180,4,0);
 settingsLabel(w,L"Прозрачность, %",220,229,215,22,322);settingsField(w,122,218,253,180,3,0);
 startupSaved=startupDraft=startupEnabled();
 settingsButton(w,startupDraft?L"✓  Запускать при входе в Windows":L"Запускать при входе в Windows",218,320,310,35,323);
 settingsButton(w,L"Сбросить размер выбранного виджета",218,370,310,35,324);
 settingsLabel(w,L"Язык интерфейса",218,292,310,22,325);
 languageDraft=language;languageMenu=0;
 settingsButton(w,languageDraft?L"English  ▾":L"Русский  ▾",218,315,310,28,326);
 H languages=control(w,L"LISTBOX",L"",1|0x10|0x40|0x100,218,343+SETTINGS_TITLE_HEIGHT,310,56,327);
 SendMessageW(languages,0x180,0,(LP)L"Русский");SendMessageW(languages,0x180,0,(LP)L"English");
 ShowWindow(languages,0);
 setnum(w,120,width);setnum(w,121,height);setnum(w,122,alpha);
 settingsLabel(w,L"Добавь принтер, чтобы настроить его виджет.",218,90,445,34,330);
 settingsButton(w,L"Отмена",390,451,90,34,131);settingsButton(w,L"Сохранить и применить",488,451,174,34,130);
}
static void applySettings(H w){
 capture(w);int a,b,c;if(!getnum(w,120,MIN_WIDGET_WIDTH,MAX_WIDGET_WIDTH,&a)||!getnum(w,121,MIN_WIDGET_HEIGHT,MAX_WIDGET_HEIGHT,&b)||!getnum(w,122,35,100,&c)){tabIndex=2;tabs(w);warning(w,L"Ширина 330–1300, высота 242–1100, прозрачность 35–100 %.");return;}
 int on=0;for(int i=0;i<work.count;i++){Profile*p=&work.items[i];if(!p->enabled)continue;on++;W base[384];Url u;
 if(!*p->name||!normalize(p->base,base,N(base))||(mediaCamera(p->media)&&*p->camera&&!urlParts(p->camera,&u))){selected=i;tabIndex=0;printerList(w);populate(w);warning(w,L"Проверь название, адрес принтера и полный HTTP(S) URL камеры.");return;}copyw(p->base,N(p->base),base);}
 int startupChanged=startupDraft!=startupSaved;
 if(startupChanged&&!changeStartup(startupDraft)){warning(w,L"Не удалось изменить автозапуск для текущего пользователя.");return;}
 int oldLanguage=language;language=languageDraft;
 if(!saveList(&work,a,b,c)){language=oldLanguage;if(startupChanged&&!changeStartup(startupSaved)){startupSaved=startupDraft;warning(w,L"Автозапуск изменён. Настройки виджетов записать не удалось.");return;}warning(w,L"Не удалось записать настройки.");return;}
 settingsBusy=1;for(int i=0;i<live.count;i++)if(live.items[i].widget)DestroyWindow(live.items[i].widget);emptyList(&live);live=work;memset(&work,0,sizeof(work));
 width=a;height=b;alpha=c;DestroyWindow(w);if(on)startWidgets();else showSettings();settingsBusy=0;updateTrayMode();
}
static LP settingsProc(H w,U m,WP wp,LP lp){
 if(m==0x83)return 0; /* Full client area with native sizing behavior. */
 if(m==0x84)return settingsHit(w,lp);
 if(m==0x86)return 1;
 if(m==0x24){Point*limits=(Point*)lp;limits[3].x=sc(SETTINGS_WIDTH_MIN);limits[3].y=sc(SETTINGS_HEIGHT_MIN);return 0;}
 if(m==5){relayoutSettings(w);return 0;}
 if(m==0x232){
    Rect r;if(GetClientRect(w,&r)){
        settingsWidth=clamp(logical(r.r),SETTINGS_WIDTH_MIN,2400);
        settingsHeight=clamp(logical(r.b),SETTINGS_HEIGHT_MIN,1600);
    }
    return 0;
 }
 if(m==1){styleWindow(w);D emptyBorder=0xfffffffeu;DwmSetWindowAttribute(w,34,&emptyBorder,4);if(!cloneList(&work,&live)){warning(w,L"Недостаточно памяти.");return -1;}
 selected=work.count?clamp(selected,0,work.count-1):-1;tabIndex=0;shownTab=-1;makeSettings(w);relayoutSettings(w);printerList(w);populate(w);SetTimer(w,2,200,0);return 0;}
 if(m==0x113){if(scan&&!__atomic_load_n(&scan->done,__ATOMIC_ACQUIRE)){const W*frames[]={L"◴",L"◷",L"◶",L"◵"};set(w,161,frames[(GetTickCount()/200)%4]);}endScan(w);return 0;}
 if(m==0xf){
    Paint p;H dc=BeginPaint(w,&p);Rect r;GetClientRect(w,&r);
    int width=logical(r.r),height=logical(r.b);
    FillRect(dc,&r,darkBrush);fill(dc,0,0,width,SETTINGS_TITLE_HEIGHT,RGB(26,35,30));
    fill(dc,0,0,width,3,ACC);fill(dc,0,SETTINGS_TITLE_HEIGHT-1,width,1,TILE);
    drawText(dc,SETTINGS_MARGIN,6,width-2*SETTINGS_MARGIN-38,28,L"ShortKlipperDesk · Настройки",1,INK,0);
    int divider=SETTINGS_MAIN_X-SETTINGS_DIVIDER_GAP/2;
    fill(dc,divider,SETTINGS_TITLE_HEIGHT+14,1,height-124,TILE);
    fill(dc,SETTINGS_MARGIN,height-SETTINGS_MARGIN-46,width-2*SETTINGS_MARGIN,1,TILE);
    fill(dc,0,3,1,height-3,TILE);fill(dc,width-1,3,1,height-3,TILE);fill(dc,0,height-1,width,1,TILE);
    EndPaint(w,&p);return 0;
 }
 LP painted=theme(w,m,wp,lp);if(painted!=-1)return painted;
 if(m==0x111){int id=wp&65535,code=(wp>>16)&65535;Profile*p=current();
 if(id==100&&code==1){int i=SendMessageW(item(w,100),0x188,0,0);if(i>=0&&i<work.count)changeProfile(w,i);}
 else if(id==101){capture(w);forgetScan();if(!appendProfile(&work)){warning(w,L"Недостаточно памяти.");return 0;}selected=work.count-1;tabIndex=0;printerList(w);populate(w);SetFocus(item(w,111));SendMessageW(item(w,111),0xb1,0,-1);}
 else if(id==102&&p){forgetScan();removeProfile(&work,selected);if(selected>=work.count)selected=work.count-1;printerList(w);populate(w);}
 else if(id>=140&&id<=142){if(tabIndex!=id-140){if(tabIndex==0){capture(w);updatePrinterRow(w);}tabIndex=id-140;tabs(w);if(tabIndex==1)startScan(w);}}
 else if(id==164&&code==0x300)presetList(w);
 else if(id>=150&&id<154&&p&&p->media!=id-150){int before=p->media;p->media=id-150;redraw(w,150+before);redraw(w,id);}
 else if(id==110&&p){p->enabled=!p->enabled;capture(w);updatePrinterRow(w);set(w,110,p->enabled?L"✓  Виджет включён":L"Виджет отключён");redraw(w,110);}
 else if(id==160&&code==1)captureFields(w);
 else if(id==161)startScan(w);
 else if(id==324&&p){p->widgetWidth=0;p->widgetHeight=0;p->mediaHeight=0;tabs(w);}
 else if(id==326){languageMenu=!languageMenu;ShowWindow(item(w,327),languageMenu?5:0);if(languageMenu)SetFocus(item(w,327));}
 else if(id==327&&code==1){int choice=(int)SendMessageW(item(w,327),0x188,0,0);if(choice>=0&&choice<=1){languageDraft=choice;set(w,326,choice?L"English  ▾":L"Русский  ▾");languageMenu=0;ShowWindow(item(w,327),0);SetFocus(item(w,326));}}
 else if(id==323){startupDraft=!startupDraft;set(w,323,startupDraft?L"✓  Запускать при входе в Windows":L"Запускать при входе в Windows");redraw(w,323);}
 else if((id==162||id==163)&&p){p->visible=id==162?(bit(CATALOG_METRICS)-1):defaults();for(int i=0;i<p->count;i++){if(id==163||p->devices[i].type!=T_MACRO)p->devices[i].enabled=id==162;}updateChecks(w);}
 else if(id==131||id==132||id==2)DestroyWindow(w);else if(id==130||id==1)applySettings(w);
 return 0;}
 if(m==0x10){DestroyWindow(w);return 0;}
 if(m==2){settingsCloseHover=0;stopCatalogDrag(0);forgetScan();emptyList(&work);settings=0;if(!settingsBusy){updateTrayMode();for(int i=0;i<live.count;i++)if(live.items[i].widget)ShowWindow(live.items[i].widget,5);if(!trayOwner&&!anyWidget())PostQuitMessage(0);}return 0;}
 return DefWindowProcW(w,m,wp,lp);
}
static void showSettings(void){
 if(settings){if(IsIconic(settings))ShowWindow(settings,9);SetForegroundWindow(settings);return;}
 for(int i=0;i<live.count;i++)if(live.items[i].widget){position(live.items[i].widget);ShowWindow(live.items[i].widget,0);}
 int screenW=GetSystemMetrics(0),screenH=GetSystemMetrics(1);
 int cw=clamp(sc(settingsWidth),1,screenW),ch=clamp(sc(settingsHeight),1,screenH);
 settings=CreateWindowExW(0x02040000u,L"CCPrinterSettings",translate(L"ShortKlipperDesk · Настройки"),0x82060000u,
                        (screenW-cw)/2,(screenH-ch)/2,cw,ch,0,0,inst,0);
 if(settings){updateTrayMode();ShowWindow(settings,5);SetForegroundWindow(settings);}else for(int i=0;i<live.count;i++)if(live.items[i].widget)ShowWindow(live.items[i].widget,5);
}

