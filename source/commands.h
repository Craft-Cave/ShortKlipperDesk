enum {CMD_PAUSE=-1,CMD_RESUME=-2,CMD_CANCEL=-3,CMD_RESTART=-4,CMD_FIRMWARE=-5,
      CMD_HOME=-10,CMD_HOME_X=-11,CMD_HOME_Y=-12,CMD_HOME_XY=-13,CMD_HOME_Z=-14};
static int isHome(int kind){return kind<=CMD_HOME&&kind>=CMD_HOME_Z;}
static int homeIndex(int kind){return CMD_HOME-kind;}
static const W*homeLabel(int kind){
    switch(kind){case CMD_HOME:return L"Хоминг";case CMD_HOME_X:return L"Хоминг X";
    case CMD_HOME_Y:return L"Хоминг Y";case CMD_HOME_XY:return L"Хоминг XY";
    case CMD_HOME_Z:return L"Хоминг Z";default:return L"";}
}
static const char*homeScript(int kind){
    switch(kind){case CMD_HOME:return "G28";case CMD_HOME_X:return "G28 X";
    case CMD_HOME_Y:return "G28 Y";case CMD_HOME_XY:return "G28 X Y";
    case CMD_HOME_Z:return "G28 Z";default:return NULL;}
}
enum {CONTROL_NONE,CONTROL_NUMBER,CONTROL_SWITCH,CONTROL_MACRO};

static int deviceControl(const Device*d){
    if(!d->valid)return CONTROL_NONE;
    switch(d->type){
    case T_FAN:return CONTROL_NUMBER;
    case T_HEATER:case T_THERMOFAN:return d->valid&&d->limit>0&&d->target>=0?CONTROL_NUMBER:CONTROL_NONE;
    case T_FILAMENT:return d->hasEnable?CONTROL_SWITCH:CONTROL_NONE;
    case T_LED:return CONTROL_SWITCH;
    case T_PIN:
        if(d->pinMode==PIN_PWM)return CONTROL_NUMBER;
        return d->pinMode==PIN_SWITCH?CONTROL_SWITCH:CONTROL_NONE;
    case T_MACRO:return CONTROL_MACRO;
    default:return CONTROL_NONE;
    }
}
static int switchState(const Device*d){return d->type==T_FILAMENT?d->isOn:d->value>0;}
static int deviceCommand(const Device*d,int val,char*out,int cap){
    const char*name=shortName(d->object);
    if(!safeName(name))return 0;
    for(const char*p=name;*p;p++)if(*p==' ')return 0;
    switch(d->type){
    case T_HEATER:
        if(val<0||d->limit<=0||val>d->limit)return 0;
        if(d->viaM141)return _snprintf(out,cap,"{\"script\":\"M141 S%d\"}",val)>0;
        return _snprintf(out,cap,"{\"script\":\"SET_HEATER_TEMPERATURE HEATER=%s TARGET=%d\"}",name,val)>0;
    case T_THERMOFAN:
        if(val<d->minimum||d->limit<=0||val>d->limit)return 0;
        return _snprintf(out,cap,"{\"script\":\"SET_TEMPERATURE_FAN_TARGET TEMPERATURE_FAN=%s TARGET=%d\"}",name,val)>0;
    case T_FAN:
        if(val<0||val>100)return 0;
        return _snprintf(out,cap,"{\"script\":\"SET_FAN_SPEED FAN=%s SPEED=%.3f\"}",name,val/100.0)>0;
    case T_PIN:
        if(d->pinMode==PIN_SWITCH&&(val==0||val==1))return _snprintf(out,cap,"{\"script\":\"SET_PIN PIN=%s VALUE=%d\"}",name,val)>0;
        if(d->pinMode==PIN_PWM&&val>=0&&val<=100)return _snprintf(out,cap,"{\"script\":\"SET_PIN PIN=%s VALUE=%.6f\"}",name,d->pinScale*val/100.0)>0;
        return 0;
    case T_FILAMENT:
        if(!d->hasEnable||(val!=0&&val!=1))return 0;
        return _snprintf(out,cap,"{\"script\":\"SET_FILAMENT_SENSOR SENSOR=%s ENABLE=%d\"}",name,val)>0;
    case T_LED:
        if(val!=0&&val!=1)return 0;
        return _snprintf(out,cap,"{\"script\":\"SET_LED LED=%s RED=%d GREEN=%d BLUE=%d WHITE=%d\"}",name,d->white?0:val,d->white?0:val,d->white?0:val,d->white?val:0)>0;
    default:return 0;
    }
}
static int macroCommand(const Device*d,const W*args,char*out,int cap){
    const char *name=shortName(d->object);
    if(d->type!=T_MACRO||!starts(d->object,"gcode_macro ")||!macroName(name))return 0;
    char utf[900];
    int length=WideCharToMultiByte(65001,0,args,-1,utf,N(utf),NULL,NULL);
    if(!length)return 0;
    int n=_snprintf(out,cap,"{\"script\":\"%s%s",name,*args?" ":"");
    if(n<0)return 0;
    for(int i=0;i<length-1;i++){
        unsigned char c=utf[i];
        if(c<32||c==127||n+5>=cap)return 0;
        if(c=='"'||c=='\\')out[n++]='\\';
        out[n++]=(char)c;
    }
    if(n+3>cap)return 0;
    out[n++]='"';out[n++]='}';out[n]=0;return 1;
}
static int jobActionAllowed(const Status*status,int action){
    if(!status->online)return 0;
    if(action==CMD_PAUSE)return status->job==JOB_PRINTING;
    if(action==CMD_RESUME)return status->job==JOB_PAUSED;
    return action==CMD_CANCEL&&status->job!=JOB_IDLE;
}
static int isRestart(int kind){return kind==CMD_RESTART||kind==CMD_FIRMWARE;}
static int canRestart(const Session*s){
    return (s->link==LINK_FAULT||(s->link==LINK_READY&&s->st.job==JOB_IDLE&&GetTickCount()-s->statusAt<=12000))&&*s->base&&!s->restartPending;
}
typedef struct {
    Session*s;int kind;
    W base[384];char body[1024];
} Command;
static int buildCommand(Session*s,int kind,int value,const W*args,unsigned jobRevision,char*out,int cap){
    if(isRestart(kind)){if(!canRestart(s))return 0;memcpy(out,"{}",3);return 1;}
    if(isHome(kind)){
        if(!s->st.online||s->st.job!=JOB_IDLE||!(s->p.homeMask&(1<<homeIndex(kind))))return 0;
        return _snprintf(out,cap,"{\"script\":\"%s\"}",homeScript(kind))>0;
    }
    if(kind<0){
        if(!jobActionAllowed(&s->st,kind)||s->jobRevision!=jobRevision)return 0;
        memcpy(out,"{}",3);return 1;
    }
    if(kind<METRICS){
        if((kind==HOT||kind==BED)&&value>0&&(!s->limits[kind]||value>s->limits[kind]))return 0;
        return commandText(kind,value,out,cap);
    }
    if(kind-METRICS>=s->p.count)return 0;
    Device*d=&s->p.devices[kind-METRICS];
    if(!d->enabled||!deviceControl(d))return 0;
    if(d->type==T_MACRO)return args&&macroCommand(d,args,out,cap);
    if(deviceControl(d)==CONTROL_SWITCH)value=!switchState(d);
    return deviceCommand(d,value,out,cap);
}
static D sender(void*v){
    Command*c=v;Session*s=c->s;
    const W *path=L"/printer/gcode/script";
    if(c->kind==CMD_PAUSE)path=L"/printer/print/pause";
    if(c->kind==CMD_RESUME)path=L"/printer/print/resume";
    if(c->kind==CMD_CANCEL)path=L"/printer/print/cancel";
    if(c->kind==CMD_RESTART)path=L"/printer/restart";
    if(c->kind==CMD_FIRMWARE)path=L"/printer/firmware_restart";
    int n=0,code=0;W msg[200]=L"Ответ на команду не получен. Проверь состояние принтера.";
    char*b=apiTimed(c->base,path,s->p.apiKey,c->body,&n,&code,120000);
    int accepted=0;
    if(b){
        Json j;
        if(parse(&j,b,n)){
            int r=key(&j,1,"result"),e=key(&j,key(&j,1,"error"),"message");
            if(code>=200&&code<300&&r){accepted=1;copyw(msg,N(msg),L"Принтер принял команду");}
            else if(e)stringw(&j,e,msg,N(msg));
            else if(code)fmt(msg,L"Команда отклонена · HTTP %d",code);
        }
        free(j.t);free(b);
    }
    if(code==502||code==504)copyw(msg,N(msg),L"Moonraker не дождался ответа. Проверь результат команды.");
    EnterCriticalSection(&s->lock);s->busy=0;
    if(isRestart(c->kind)&&(accepted||!code||code==502||code==504)){s->restartPending=1;s->restartAt=GetTickCount();}
    copyw(s->notice,N(s->notice),msg);s->noticeAt=GetTickCount();LeaveCriticalSection(&s->lock);
    free(c);releaseSession(s);return 0;
}
