enum {MIN_WIDGET_WIDTH=330,MAX_WIDGET_WIDTH=1300,MIN_WIDGET_HEIGHT=242,MAX_WIDGET_HEIGHT=1100};
typedef struct {Profile *items;int count,capacity;} Profiles;
static Profiles live,work;
static int reserve(Profiles*l){
 if(l->count<l->capacity)return 1;if(l->capacity>0x3fffffff)return 0;
 int cap=l->capacity?l->capacity*2:4;Profile*p=realloc(l->items,(size_t)cap*sizeof(*p));if(!p)return 0;l->items=p;l->capacity=cap;return 1;
}
static Profile*appendProfile(Profiles*l){
 if(!reserve(l))return 0;Profile*p=&l->items[l->count++];memset(p,0,sizeof(*p));
 p->enabled=1;p->topmost=1;p->media=MEDIA_BOTH;p->visible=defaults();p->x=p->y=-30000;fmt(p->name,L"Принтер %d",l->count);return p;
}
static void emptyList(Profiles*l){for(int i=0;i<l->count;i++)clearProfile(&l->items[i]);free(l->items);memset(l,0,sizeof(*l));}
static int cloneList(Profiles*to,const Profiles*from){emptyList(to);for(int i=0;i<from->count;i++){
 Profile*p=appendProfile(to);if(!p||!cloneProfile(p,&from->items[i])){emptyList(to);return 0;}}
 return 1;
}
static void removeProfile(Profiles*l,int i){clearProfile(&l->items[i]);for(int k=i;k<l->count-1;k++)l->items[k]=l->items[k+1];l->count--;}
static void sec(int i,W*out){_snwprintf(out,23,L"printer%d",i+1);}
static int iniNum(const W*s,const W*k,int def){return GetPrivateProfileIntW(s,k,def,config);}
static void readConfig(void){
 W dir[880];if(!GetEnvironmentVariableW(L"LOCALAPPDATA",dir,N(dir)))copyw(dir,N(dir),L".");
 W folder[960],oldConfig[1024];fmt(folder,L"%ls\\ShortKlipperDesk",dir);
 CreateDirectoryW(folder,0);fmt(config,L"%ls\\settings.ini",folder);
 fmt(oldConfig,L"%ls\\CraftCavePrinterWidget\\settings.ini",dir);
 if(GetFileAttributesW(config)==0xffffffff&&GetFileAttributesW(oldConfig)!=0xffffffff){
    if(!CopyFileW(oldConfig,config,1)&&GetFileAttributesW(config)==0xffffffff)
        copyw(config,N(config),oldConfig);
 }
 width=clamp(iniNum(L"window",L"width",420),MIN_WIDGET_WIDTH,MAX_WIDGET_WIDTH);height=clamp(iniNum(L"window",L"height",460),MIN_WIDGET_HEIGHT,MAX_WIDGET_HEIGHT);alpha=clamp(iniNum(L"window",L"opacity",96),35,100);
 settingsWidth=clamp(iniNum(L"window",L"settings_width",SETTINGS_WIDTH_MIN),SETTINGS_WIDTH_MIN,2400);
 settingsHeight=clamp(iniNum(L"window",L"settings_height",SETTINGS_HEIGHT_MIN),SETTINGS_HEIGHT_MIN,1600);
 language=clamp(iniNum(L"window",L"language",0),0,1);
 int count=iniNum(L"window",L"count",-1),legacy=count<0,existing=GetFileAttributesW(config)!=0xffffffff;
 if(legacy)count=existing?10:1;
 for(int i=0;i<count;i++){W s[24],name[80];sec(i,s);Profile*p=appendProfile(&live);if(!p)break;
 fmt(name,L"Принтер %d",i+1);const W*def=legacy&&i==0?L"QIDI Q2":legacy&&i==1?L"Flying Bear Ghost 5":name;
 GetPrivateProfileStringW(s,L"name",def,p->name,N(p->name),config);
 GetPrivateProfileStringW(s,L"address",legacy&&i==0?L"http://192.168.0.17":L"",p->base,N(p->base),config);
 GetPrivateProfileStringW(s,L"camera_url",L"",p->camera,N(p->camera),config);
 p->enabled=iniNum(s,L"enabled",!i);p->media=clamp(iniNum(s,L"media",iniNum(s,L"camera",1)?MEDIA_BOTH:MEDIA_MODEL),0,3);
 p->locked=iniNum(s,L"position_locked",0)!=0;
 p->topmost=iniNum(s,L"always_on_top",1)!=0;
 p->homeMask=clamp(iniNum(s,L"home_buttons",0),0,31);
 int w=iniNum(s,L"widget_width",0),h=iniNum(s,L"widget_height",0);
 p->widgetWidth=w>0?clamp(w,MIN_WIDGET_WIDTH,MAX_WIDGET_WIDTH):0;
 p->widgetHeight=h>0?clamp(h,MIN_WIDGET_HEIGHT,MAX_WIDGET_HEIGHT):0;
 p->mediaHeight=clamp(iniNum(s,L"media_height",0),0,MAX_WIDGET_HEIGHT);
 p->x=iniNum(s,L"x",-30000);p->y=iniNum(s,L"y",-30000);
 if(legacy&&!p->enabled&&!*p->base&&!*p->camera&&p->media==MEDIA_BOTH&&p->x==-30000&&p->y==-30000&&!wcscmp(p->name,def)){removeProfile(&live,live.count-1);continue;}
 W flags[METRICS+1];GetPrivateProfileStringW(s,L"visible",L"",flags,N(flags),config);
 for(int k=0;k<CATALOG_METRICS&&flags[k];k++){if(flags[k]=='1')p->visible|=bit(k);else if(flags[k]=='0')p->visible&=~bit(k);}
 int nd=iniNum(s,L"devices",0);for(int j=0;j<nd;j++){W id[32],v[220];fmt(id,L"device%d",j);GetPrivateProfileStringW(s,id,L"",v,N(v),config);W*a=wcschr(v,'|');if(!a)continue;*a++=0;W*b=wcschr(a,'|');if(!b)continue;*b++=0;
 char o[160];if(WideCharToMultiByte(65001,0,b,-1,o,N(o),0,0))addDevice(p,o,_wtoi(v),_wtoi(a));}
 int ordered=clamp(iniNum(s,L"order_count",0),0,METRICS+p->count);
 if(ordered)p->order=malloc((size_t)ordered*sizeof(int));
 if(p->order)for(int j=0;j<ordered;j++){
    W id[32];fmt(id,L"order%d",j);int k=iniNum(s,id,-1);
    if(k<0||k>=METRICS+p->count||(k>=JOBSTATE&&k<METRICS))continue;
    int duplicate=0;for(int b=0;b<p->orderCount;b++)if(p->order[b]==k)duplicate=1;
    if(!duplicate)p->order[p->orderCount++]=k;
 }
 }
}
static int writeN(const W*f,const W*s,const W*k,int n){W v[32];fmt(v,L"%d",n);return WritePrivateProfileStringW(s,k,v,f);}
static int saveList(const Profiles*l,int wid,int ht,int op){
 W tmp[1100];fmt(tmp,L"%ls.tmp",config);H f=CreateFileW(tmp,0x40000000,0,0,2,128,0);if(f==WPTR(-1))return 0;
 unsigned short bom=0xfeff;D n=0;int ok=WriteFile(f,&bom,2,&n,0)&&n==2;CloseHandle(f);
 ok&=writeN(tmp,L"window",L"width",wid);ok&=writeN(tmp,L"window",L"height",ht);ok&=writeN(tmp,L"window",L"opacity",op);ok&=writeN(tmp,L"window",L"count",l->count);
 ok&=writeN(tmp,L"window",L"settings_width",settingsWidth);ok&=writeN(tmp,L"window",L"settings_height",settingsHeight);
 ok&=writeN(tmp,L"window",L"language",language);
 for(int i=0;i<l->count;i++){const Profile*p=&l->items[i];W s[24];sec(i,s);
 ok&=WritePrivateProfileStringW(s,L"name",p->name,tmp);ok&=WritePrivateProfileStringW(s,L"address",p->base,tmp);ok&=WritePrivateProfileStringW(s,L"camera_url",p->camera,tmp);
 ok&=writeN(tmp,s,L"enabled",p->enabled);ok&=writeN(tmp,s,L"media",p->media);ok&=writeN(tmp,s,L"x",p->x);ok&=writeN(tmp,s,L"y",p->y);
 ok&=writeN(tmp,s,L"position_locked",p->locked);ok&=writeN(tmp,s,L"always_on_top",p->topmost);
 ok&=writeN(tmp,s,L"home_buttons",p->homeMask);
 ok&=writeN(tmp,s,L"widget_width",p->widgetWidth);ok&=writeN(tmp,s,L"widget_height",p->widgetHeight);ok&=writeN(tmp,s,L"media_height",p->mediaHeight);
 W v[METRICS+1];for(int k=0;k<METRICS;k++)v[k]=p->visible&bit(k)?'1':'0';v[METRICS]=0;ok&=WritePrivateProfileStringW(s,L"visible",v,tmp);
 ok&=writeN(tmp,s,L"devices",p->count);for(int j=0;j<p->count;j++){Device*d=&p->devices[j];W id[32],line[220],obj[160];
 MultiByteToWideChar(65001,0,d->object,-1,obj,N(obj));fmt(id,L"device%d",j);fmt(line,L"%d|%d|%ls",d->type,d->enabled,obj);ok&=WritePrivateProfileStringW(s,id,line,tmp);}
 ok&=writeN(tmp,s,L"order_count",p->orderCount);
 for(int j=0;j<p->orderCount;j++){W id[32];fmt(id,L"order%d",j);ok&=writeN(tmp,s,id,p->order[j]);}
 }
 WritePrivateProfileStringW(0,0,0,tmp);if(ok&&MoveFileExW(tmp,config,1|8))return 1;DeleteFileW(tmp);return 0;
}
static int saveConfig(void){return saveList(&live,width,height,alpha);}
static int anyWidget(void){for(int i=0;i<live.count;i++)if(live.items[i].widget)return 1;return 0;}
static Profile*widgetProfile(H w){
 for(int i=0;i<live.count;i++)if(live.items[i].widget==w)return &live.items[i];
 return NULL;
}
static void position(H w){
 Profile*p=widgetProfile(w);Rect r;
 if(p&&GetWindowRect(w,&r)&&r.l>-31000&&r.t>-31000){p->x=r.l;p->y=r.t;}
}
