/* JSON token tree. Each token stores the index following its subtree. */
typedef struct {const char *p;int n,end;} Tok;
typedef struct {Tok*t;int used,cap;const char*p,*limit;} Json;
static void space(Json*j){while(j->p<j->limit && (unsigned char)*j->p<=32)j->p++;}
static int token(Json*j,int depth){
 space(j);if(depth>80||j->p>=j->limit||j->used>=j->cap)return -1;
 int i=++j->used; Tok*t=&j->t[i];t->p=j->p;char c=*j->p++;
 if(c=='{'||c=='['){
  space(j);char stop=c=='{'?'}':']';
  if(j->p<j->limit&&*j->p!=stop)for(;;){
   if(c=='{'){if(j->p>=j->limit||*j->p!='"'||token(j,depth+1)<0)return -1;space(j);if(j->p>=j->limit||*j->p++!=':')return -1;}
   if(token(j,depth+1)<0)return -1;
   space(j);if(j->p>=j->limit)return -1;if(*j->p!=',')break;j->p++;space(j);
  }
  if(j->p>=j->limit||*j->p++!=stop)return -1;
 }else if(c=='"'){
  for(;;){if(j->p>=j->limit)return -1;char a=*j->p++;if(a=='"')break;if(a=='\\'){if(j->p>=j->limit)return -1;j->p++;}}
 }else{while(j->p<j->limit&&*j->p!=','&&*j->p!='}'&&*j->p!=']'&&(unsigned char)*j->p>32)j->p++;}
 t->n=(int)(j->p-t->p);t->end=j->used+1;return i;
}
static int parse(Json*j,const char*raw,int size){
 memset(j,0,sizeof(*j));j->cap=clamp(size/2+8,16,150000);j->t=calloc(j->cap+1,sizeof(Tok));if(!j->t)return 0;
 j->p=raw;j->limit=raw+size;return token(j,0)==1;
}
static int key(Json*j,int i,const char*k){
 if(!i||*j->t[i].p!='{')return 0;
 int len=(int)strlen(k);
 for(int t=i+1;t<j->t[i].end;){int v=t+1;if(j->t[t].n==len+2&&!strncmp(j->t[t].p+1,k,len))return v;t=j->t[v].end;}return 0;
}
static double num(Json*j,int i,double d){if(!i)return d;char c=*j->t[i].p;if(c!='"'&&c!='-'&&(c<'0'||c>'9'))return d;return strtod(j->t[i].p+(c=='"'),0);}
static int hexv(char c){return c>='0'&&c<='9'?c-'0':(c|32)>='a'&&(c|32)<='f'?(c|32)-'a'+10:-1;}
static void stringw(Json*j,int i,W*out,int cap){
 out[0]=0;if(!i||*j->t[i].p!='"')return;const char*p=j->t[i].p+1,*end=p+j->t[i].n-2;int n=0;
 while(p<end&&n<cap-1){
  if(*p=='\\'){p++;if(p>=end)break;char c=*p++;
   if(c=='u'&&end-p>=4){int v=0;for(int k=0;k<4;k++){int h=hexv(*p++);if(h<0)return;v=v*16+h;}out[n++]=v?v:0xfffd;}
   else out[n++]=c=='n'||c=='t'||c=='r'?' ':c;
  }else{int bytes=((unsigned char)*p<128)?1:((unsigned char)*p<224)?2:((unsigned char)*p<240)?3:4;
   if(end-p<bytes||cap-1-n<(bytes==4?2:1))break;
   int got=MultiByteToWideChar(65001,8,p,bytes,out+n,cap-1-n);if(!got)break;n+=got;p+=bytes;}
 }out[n]=0;
}
typedef struct {W scheme[8],host[256],path[1536];int port,secure;} Url;
static int urlParts(const W*s,Url*u){
 memset(u,0,sizeof(*u));if(!_wcsnicmp(s,L"http://",7)){s+=7;u->port=80;}
 else if(!_wcsnicmp(s,L"https://",8)){s+=8;u->port=443;u->secure=1;}else return 0;
 const W*p=s;while(*p&&*p!=':'&&*p!='/'&&*p!='?'){if(*p<=32||*p=='@'||*p=='#'||*p=='\\')return 0;p++;}
 if(p==s||p-s>=N(u->host))return 0;memcpy(u->host,s,(p-s)*sizeof(W));
 if(*p==':'){p++;int a=0;if(*p<'0'||*p>'9')return 0;while(*p>='0'&&*p<='9'){a=a*10+(*p++-'0');if(a>65535)return 0;}if(!a)return 0;u->port=a;}
 if(*p&&*p!='/'&&*p!='?')return 0;if(wcslen(p)>N(u->path)-2)return 0;
 for(const W*q=p;*q;q++)if(*q<=32||*q=='#'||*q=='\\')return 0;
 if(*p=='/')copyw(u->path,N(u->path),p);else fmt(u->path,L"/%ls",p);return 1;
}
static void origin(const Url*u,int port,W*out,int cap){_snwprintf(out,cap-1,L"%ls://%ls:%d",u->secure?L"https":L"http",u->host,port?port:u->port);out[cap-1]=0;}
static int normalize(const W*raw,W*out,int cap){W buf[1800];if(wcsstr(raw,L"://"))copyw(buf,N(buf),raw);else fmt(buf,L"http://%ls",raw);Url u;if(!urlParts(buf,&u)||wcscmp(u.path,L"/"))return 0;origin(&u,0,out,cap);return 1;}
#include "metrics.h"
#include "tile_order.h"
typedef struct {int valid;double now,target;} Heat;
enum {LINK_UNKNOWN,LINK_READY,LINK_DELAYED,LINK_STARTING,LINK_FAULT,LINK_LOST};
enum {JOB_IDLE,JOB_PRINTING,JOB_PAUSED};
typedef struct {int online,progress,speed,flow,job;double jobTime;Heat hot,bed;double val[METRICS];uint64_t available;W words[6][96];W state[96],file[512],issue[190],klipperState[80];} Status;
typedef struct {H w,stop;Lock lock;volatile I refs;Profile p;Status st;W base[384],notice[200];D noticeAt,statusAt,started;int busy,camLive,limits[2],page,renderedSlots,link,faultShown,restartPending;D commandAt,restartAt;W fault[320];unsigned jobRevision;unsigned char*frame;int frameLen,serial;H bitmap;U iw,ih,tw,th;unsigned char*thumb;int thumbLen,thumbReset;H thumbBitmap;int headerHover,headerPress,mediaHover,displayedJob,displayedFault,mediaDrag,mediaDragOrigin,mediaDragHeight;unsigned displayedJobRevision,pressedJobRevision;int resizeEdge;Rect resizeFrom;Point resizeStart;} Session;
static void releaseSession(Session*s){if(!InterlockedDecrement(&s->refs)){free(s->frame);free(s->thumb);clearProfile(&s->p);DeleteCriticalSection(&s->lock);CloseHandle(s->stop);free(s);}}
typedef struct {H http,conn,req;int status;} Request;
static void closeReq(Request*r){if(r->req)WinHttpCloseHandle(r->req);if(r->conn)WinHttpCloseHandle(r->conn);if(r->http)WinHttpCloseHandle(r->http);}
static int requestTimed(Request*r,const W*url,const W*apiKey,const char*body,int receiveMs){
 memset(r,0,sizeof(*r));Url u;if(!urlParts(url,&u))return 0;
 r->http=WinHttpOpen(L"ShortKlipperDesk/2.8.1",1,0,0,0);if(!r->http)return 0;
 WinHttpSetTimeouts(r->http,2000,1800,3000,receiveMs);
 r->conn=WinHttpConnect(r->http,u.host,u.port,0);if(!r->conn)return 0;
 r->req=WinHttpOpenRequest(r->conn,body?L"POST":L"GET",u.path,0,0,0,u.secure?0x800000:0);if(!r->req)return 0;
 D policy=0;WinHttpSetOption(r->req,88,&policy,sizeof(policy));
 W headers[400];copyw(headers,N(headers),body?L"Content-Type: application/json\r\n":L"Cache-Control: no-cache\r\n");
 if(apiKey&&*apiKey){size_t n=wcslen(headers);_snwprintf(headers+n,N(headers)-n-1,L"X-Api-Key: %ls\r\n",apiKey);}
 D len=body?(D)strlen(body):0;
 if(!WinHttpSendRequest(r->req,headers,(D)-1,(void*)body,len,len,0)||!WinHttpReceiveResponse(r->req,0))return 0;
 D status=0,n=4;if(!WinHttpQueryHeaders(r->req,19|0x20000000,0,&status,&n,0))return 0;r->status=status;return status>=200&&status<300;
}
static int request(Request*r,const W*url,const W*apiKey,const char*body){return requestTimed(r,url,apiKey,body,3500);}
static char* readBody(Request*r,int limit,int*len){
 int cap=8192,n=0;char*b=malloc(cap+1);if(!b)return 0;
 for(;;){if(n==cap){if(cap>=limit){free(b);return 0;}cap=clamp(cap*2,1,limit);void*t=realloc(b,cap+1);if(!t){free(b);return 0;}b=t;}
 D got=0;if(!WinHttpReadData(r->req,b+n,cap-n,&got)){free(b);return 0;}n+=got;if(!got)break;}b[n]=0;*len=n;return b;
}
static char* apiTimed(const W*base,const W*path,const W*ak,const char*body,int*size,int*code,int receiveMs){
 W url[2200];fmt(url,L"%ls%ls",base,path);Request r;int ok=requestTimed(&r,url,ak,body,receiveMs);char*b=(ok||r.status>=400)?readBody(&r,2*1024*1024,size):0;*code=r.status;closeReq(&r);return b;
}
static char* api(const W*base,const W*path,const W*ak,const char*body,int*size,int*code){
 return apiTimed(base,path,ak,body,size,code,3500);
}
#include "telemetry.h"
static Heat heat(Json*j,int stat,const char*k){int h=key(j,stat,k);Heat a={0};a.now=num(j,key(j,h,"temperature"),-999);a.target=num(j,key(j,h,"target"),-1);a.valid=a.now>-999&&a.target>=0;return a;}
static int statusJson(const char*b,int n,Status*st){
 Json j;int ok=0;if(parse(&j,b,n)){
 int stat=key(&j,key(&j,1,"result"),"status"),ps=key(&j,stat,"print_stats"),mv=key(&j,stat,"gcode_move"),hooks=key(&j,stat,"webhooks");
 W state[80],ready[80];stringw(&j,key(&j,hooks,"state"),ready,N(ready));stringw(&j,key(&j,ps,"state"),state,N(state));
 if(stat&&mv&&(!*ready||!wcscmp(ready,L"ready"))){
 st->online=1;st->hot=heat(&j,stat,"extruder");st->bed=heat(&j,stat,"heater_bed");
 double sp=num(&j,key(&j,mv,"speed_factor"),-1),fl=num(&j,key(&j,mv,"extrude_factor"),-1);
 st->job=!wcscmp(state,L"printing")?JOB_PRINTING:!wcscmp(state,L"paused")?JOB_PAUSED:JOB_IDLE;
 st->jobTime=num(&j,key(&j,ps,"total_duration"),0);
 st->speed=sp<0?-1:(int)(sp*100+.5);st->flow=fl<0?-1:(int)(fl*100+.5);
 stringw(&j,key(&j,ps,"filename"),st->file,N(st->file));
 const W*en[]={L"printing",L"paused",L"complete",L"standby",L"cancelled",L"error"};
 const W*ru[]={L"Печать",L"Пауза",L"Завершено",L"Ожидание",L"Отменено",L"Ошибка"};
 copyw(st->state,N(st->state),*state?state:L"Готов");for(int i=0;i<N(en);i++)if(!wcscmp(en[i],state))copyw(st->state,N(st->state),ru[i]);
 st->progress=clamp((int)(100*num(&j,key(&j,key(&j,stat,"virtual_sdcard"),"progress"),0)+.5),0,100);if(!wcscmp(state,L"complete"))st->progress=100;readMetrics(&j,stat,st);ok=1;
 }else if(*ready){copyw(st->klipperState,N(st->klipperState),ready);fmt(st->issue,L"Klipper · %ls",ready);}
 }free(j.t);return ok;
}
static void issue(Status*st,int code){if(*st->issue)return;if(code==401||code==403)copyw(st->issue,N(st->issue),L"Доступ закрыт · проверь API-ключ");else if(code)fmt(st->issue,L"Moonraker · HTTP %d",code);else copyw(st->issue,N(st->issue),L"Нет связи · проверь адрес принтера");}
enum {PIN_UNKNOWN,PIN_SWITCH,PIN_PWM};
static void loadDeviceConfig(Json*j,int cfg,Device*d,int qidiChamber){
 char normalized[160];int k=0;
 for(;d->object[k];k++){
    char c=d->object[k];normalized[k]=(c>='A'&&c<='Z')?c+('a'-'A'):c;
 }
 normalized[k]=0;
 int section=key(j,cfg,normalized);
 if(!section)section=key(j,cfg,d->object);
 if(d->type==T_PIN&&section){
    int pwm=starts(d->object,"pwm_tool ")||boolean(j,key(j,section,"pwm"),0);
    double scale=pwm?num(j,key(j,section,"scale"),1):1;
    if(scale>0&&scale<=1000000){d->pinMode=pwm?PIN_PWM:PIN_SWITCH;d->pinScale=scale;}
 }
 if(d->type==T_HEATER||d->type==T_THERMOFAN){
    double max=num(j,key(j,section,"max_temp"),0),min=num(j,key(j,section,"min_temp"),0);
    if(max>0&&max<=500)d->limit=(int)max;
    if(d->type==T_THERMOFAN&&min>0&&min<max)d->minimum=(int)(min+.999);
    d->viaM141=qidiChamber&&starts(d->object,"heater_generic ")&&!strcmp(shortName(d->object),"chamber");
    if(d->viaM141&&d->limit>65)d->limit=65;
 }
 if(d->type==T_LED){
    d->white=key(j,section,"white_pin")!=0;
    W color[48];stringw(j,key(j,section,"color_order"),color,N(color));
    if(wcschr(color,'W')||wcschr(color,'w'))d->white=1;
 }
}
static void heaterLimits(Session*s,const W*root){
 int n=0,code=0;char*b=api(root,L"/printer/objects/query?configfile=settings",s->p.apiKey,0,&n,&code);
 Json j={0};int cfg=0;
 if(b&&code==200&&parse(&j,b,n)){
    int st=key(&j,key(&j,1,"result"),"status");cfg=key(&j,key(&j,st,"configfile"),"settings");
 }
 if(cfg){
    int hot=(int)num(&j,key(&j,key(&j,cfg,"extruder"),"max_temp"),0);
    int bed=(int)num(&j,key(&j,key(&j,cfg,"heater_bed"),"max_temp"),0);
    int qidiChamber=(key(&j,cfg,"output_pin polar_cooler")||key(&j,cfg,"output_pin Polar_cooler"))&&
        (key(&j,cfg,"gcode_macro m141")||key(&j,cfg,"gcode_macro M141"));
    EnterCriticalSection(&s->lock);
    s->limits[0]=hot;s->limits[1]=bed;
    for(int i=0;i<s->p.count;i++){
        Device*d=&s->p.devices[i];d->pinMode=PIN_UNKNOWN;d->limit=0;d->minimum=0;loadDeviceConfig(&j,cfg,d,qidiChamber);
    }
    LeaveCriticalSection(&s->lock);
 }
 free(j.t);free(b);
}
#include "thumbnail.h"
static int klipperLink(const W*state){
 if(!wcscmp(state,L"shutdown")||!wcscmp(state,L"error")||!wcscmp(state,L"disconnected"))return LINK_FAULT;
 if(!wcscmp(state,L"startup")||!wcscmp(state,L"initializing"))return LINK_STARTING;
 return LINK_DELAYED;
}
static int serverLink(const W*root,const W*keyText,int*http,W*state,int cap){
 int n=0;char*b=api(root,L"/server/info",keyText,NULL,&n,http);
 Json j={0};int link=LINK_UNKNOWN;
 if(b&&*http==200&&parse(&j,b,n)){
    stringw(&j,key(&j,key(&j,1,"result"),"klippy_state"),state,cap);
    if(*state)link=klipperLink(state);
 }
 free(j.t);free(b);return link;
}
static void printerFault(const W*root,const W*apiKey,W*detail,int cap){
 int n=0,http=0;char*b=api(root,L"/printer/info",apiKey,NULL,&n,&http);
 Json j={0};
 if(b&&http==200&&parse(&j,b,n)){
    W message[320];stringw(&j,key(&j,key(&j,1,"result"),"state_message"),message,N(message));
    if(*message)copyw(detail,cap,message);
 }
 free(j.t);free(b);
}
static D poller(void*v){
 Session*s=v;Url u;if(!urlParts(s->p.base,&u)){releaseSession(s);return 0;}
 W roots[3][384];int ports[]={u.port,7125,10088},count=0;
 for(int i=0;i<N(ports);i++){int dup=0;for(int k=0;k<i;k++)if(ports[k]==ports[i])dup=1;if(!dup)origin(&u,ports[i],roots[count++],384);}
 char*query=NULL;Device*dev=NULL;
 if(s->p.count){dev=malloc((size_t)s->p.count*sizeof(*dev));if(dev)memcpy(dev,s->p.devices,(size_t)s->p.count*sizeof(*dev));}
 W lastFile[512]={0};int thumbTries=0,chosen=-1,gotLimits=0,misses=0,previousLink=LINK_UNKNOWN;D lastThumb=0;
 while(WaitForSingleObject(s->stop,0)!=0){
    Status st={0};W fault[320]={0};int http=0,auth=0,link=LINK_UNKNOWN;
    for(int k=0;k<count&&WaitForSingleObject(s->stop,0)!=0;k++){
        int idx=chosen<0?k:(chosen+k)%count,n=0,code=0;
        const W*basic=L"/printer/objects/query?extruder&heater_bed&print_stats&virtual_sdcard=progress&gcode_move&webhooks=state";
        char*b=api(roots[idx],query?L"/printer/objects/query":basic,s->p.apiKey,query,&n,&code);
        if(query&&(code==400||code==404||code==405)){
            free(b);free(query);query=NULL;b=api(roots[idx],basic,s->p.apiKey,NULL,&n,&code);
        }
        int ok=b&&code==200&&statusJson(b,n,&st);
        if(ok&&dev){Json j;if(parse(&j,b,n))readDevices(&j,key(&j,key(&j,1,"result"),"status"),dev,s->p.count);free(j.t);}
        free(b);if(code)http=code;
        if(ok){chosen=idx;link=LINK_READY;break;}
        if(code==401||code==403){auth=code;break;}
        W state[96]={0};int serverHttp=0;
        if(*st.klipperState){
            copyw(state,N(state),st.klipperState);link=klipperLink(state);
        }else link=serverLink(roots[idx],s->p.apiKey,&serverHttp,state,N(state));
        if(serverHttp==401||serverHttp==403){auth=serverHttp;break;}
        if(link!=LINK_UNKNOWN){
            chosen=idx;
            if(link==LINK_FAULT){
                fmt(fault,L"Состояние Klipper: %ls",state);
                if(previousLink!=LINK_FAULT)printerFault(roots[idx],s->p.apiKey,fault,N(fault));
            }
            break;
        }
        if(chosen>=0&&k==0&&misses<2)break;
    }
    if(link==LINK_UNKNOWN){
        misses++;
        link=!auth&&chosen>=0&&misses<3?LINK_DELAYED:LINK_LOST;
    }else misses=0;
    if(link==LINK_LOST)issue(&st,auth?auth:http);
    if(link==LINK_FAULT)copyw(st.issue,N(st.issue),L"Klipper остановлен · Восстановление ›");
    if(link==LINK_STARTING)copyw(st.issue,N(st.issue),L"Klipper запускается…");
    EnterCriticalSection(&s->lock);
    if(link==LINK_FAULT&&previousLink==LINK_FAULT&&*s->fault)copyw(fault,N(fault),s->fault);
    copyw(s->fault,N(s->fault),fault);s->link=link;
    if(link==LINK_READY||link==LINK_FAULT||link==LINK_STARTING||(link==LINK_DELAYED&&chosen>=0))
        copyw(s->base,N(s->base),roots[chosen]);
    if(link!=LINK_DELAYED){
        if(st.job!=s->st.job||wcscmp(s->st.file,st.file)||st.jobTime+1<s->st.jobTime)s->jobRevision++;
        s->st=st;s->statusAt=GetTickCount();
        if(st.online&&dev)for(int d=0;d<s->p.count;d++){
            Device*out=&s->p.devices[d];out->value=dev[d].value;out->valid=dev[d].valid;
            out->target=dev[d].target;out->hasEnable=dev[d].hasEnable;out->isOn=dev[d].isOn;
        }
    }
    if(s->restartPending&&((link==LINK_READY&&GetTickCount()-s->restartAt>=5000)||GetTickCount()-s->restartAt>=45000))
        s->restartPending=0;
    int newFile=st.online&&wcscmp(lastFile,st.file);
    if(newFile){s->thumbReset=1;free(s->thumb);s->thumb=NULL;copyw(lastFile,N(lastFile),st.file);}
    LeaveCriticalSection(&s->lock);
    if(newFile){thumbTries=0;lastThumb=0;}
    if(link==LINK_READY&&!query)inventory(roots[chosen],s->p.apiKey,&s->p,&query);
    if(link==LINK_READY&&!gotLimits){heaterLimits(s,roots[chosen]);gotLimits=1;}
    if(link==LINK_FAULT||link==LINK_STARTING||link==LINK_LOST){free(query);query=NULL;gotLimits=0;}
    if(st.online&&mediaModel(s->p.media)&&*lastFile&&thumbTries<3&&(!thumbTries||GetTickCount()-lastThumb>=15000)){
        lastThumb=GetTickCount();thumbTries++;if(thumbnail(s,roots[chosen],lastFile))thumbTries=3;
    }
    previousLink=link;
    if(WaitForSingleObject(s->stop,link==LINK_READY?1100:2400)==0)break;
 }
 free(query);free(dev);releaseSession(s);return 0;
}
static int commandText(int kind,int val,char*out,int cap){
 if(kind<0||kind>=JOBSTATE)return 0;
 const Metric*m=&metrics[kind];if(!m->gcode||val<m->lo||val>m->hi)return 0;
 char script[150];if(kind==CRUISE)_snprintf(script,N(script),m->gcode,val/100.0);
 else if(m->scale>1)_snprintf(script,N(script),m->gcode,(double)val/m->scale);
 else _snprintf(script,N(script),m->gcode,kind==FAN?(val*255+50)/100:val);
 return _snprintf(out,cap,"{\"script\":\"%s\"}",script)>0;
}
#include "commands.h"
