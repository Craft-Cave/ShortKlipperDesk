static int wordIndex(int k){switch(k){case HOMED:return 0;case ACTIVE:return 1;case PROFILE:return 2;case DISPLAY:return 3;case IDLE:return 4;default:return -1;}}
static void readMetrics(Json*j,int stat,Status*st){
 for(int k=0;k<JOBSTATE;k++){
  const Metric*m=&metrics[k];int object=key(j,stat,m->object),t=key(j,object,m->field);
  if(k>=XPOS&&k<=ZOFFSET){int idx=k==ZOFFSET?2:k-XPOS;if(!t||*j->t[t].p!='['||j->t[t].end<=t+1+idx)continue;t+=1+idx;}
  if(k==LAYER||k==LAYERS)t=key(j,t,k==LAYER?"current_layer":"total_layer");
  if(!t)continue;const char*raw=j->t[t].p;int word=wordIndex(k);
  if(word>=0){if(*raw!='"')continue;stringw(j,t,st->words[word],96);st->available|=bit(k);continue;}
  double n;
  if(k==ABSPOS||k==ABSEXT){if(*raw!='t'&&*raw!='f')continue;n=*raw=='t';}
  else {n=num(j,t,-1e90);if(n<=-1e89||n>1e12)continue;}
  if(k==SPEED||k==FLOW||k==HOTPOWER||k==BEDPOWER||k==FAN||k==CRUISE)n*=100;
  if(k==MATERIAL)n/=1000;
  if(k==REMAIN){double pct=num(j,key(j,key(j,stat,"virtual_sdcard"),"progress"),0);
   if(pct<=0||pct>1||(wcscmp(st->state,L"Печать")&&wcscmp(st->state,L"Пауза")))continue;n=n*(1-pct)/pct;if(n>31536000)continue;}
  st->val[k]=n;st->available|=bit(k);
 }
}
static int starts(const char*s,const char*p){return !strncmp(s,p,strlen(p));}
static const char*shortName(const char*s){for(const char*p=s;*p;p++)if(*p==' ')return p+1;return s;}
static int macroName(const char*s){
 if(!*s)return 0;
 for(;*s;s++)if(!((*s>='A'&&*s<='Z')||(*s>='a'&&*s<='z')||(*s>='0'&&*s<='9')||*s=='_'))return 0;
 return 1;
}
static int boolean(Json*j,int t,int fallback){
 if(!t)return fallback;const char*c=j->t[t].p;
 if(*c=='t'||*c=='1'||!strncmp(c,"\"true\"",6))return 1;
 if(*c=='f'||*c=='0'||!strncmp(c,"\"false\"",7))return 0;
 return fallback;
}
static void readDevices(Json*j,int stat,Device*d,int count){
 for(int i=0;i<count;i++){
    Device*a=&d[i];a->valid=0;a->hasEnable=0;
    int obj=key(j,stat,a->object);
    if(a->type==T_MACRO){a->valid=obj!=0;continue;}
    int t=key(j,obj,deviceField(a->type));
    if(!t)continue;
    double value;
    if(a->type==T_FILAMENT){
        value=boolean(j,t,-1);if(value<0)continue;
        int state=boolean(j,key(j,obj,"enabled"),-1);
        if(state>=0){a->hasEnable=1;a->isOn=state;}
    }else if(a->type==T_LED){
        if(*j->t[t].p!='[')continue;
        value=0;
        for(int row=t+1;row<j->t[t].end;row=j->t[row].end)
            for(int ch=row+1;ch<j->t[row].end;ch=j->t[ch].end)
                if(num(j,ch,0)>0)value=1;
    }else{
        value=num(j,t,-1e90);if(value<=-1e89||value>1e12)continue;
    }
    if(a->type==T_FAN||a->type==T_AUTOFAN)value*=100;
    a->value=value;a->target=num(j,key(j,obj,"target"),-1);a->valid=1;
 }
}
static void identify(Profile*p,const char*n){
 if(starts(n,"gcode_macro ")){
    const char*name=shortName(n);
    if(*name!='_'&&macroName(name))addDevice(p,n,T_MACRO,0);
 }
 else if(starts(n,"heater_generic ")||starts(n,"heater_air ")||(starts(n,"extruder")&&n[8]>='0'&&n[8]<='9'))addDevice(p,n,T_HEATER,0);
 else if(starts(n,"temperature_fan ")){addDevice(p,n,T_THERMOFAN,0);addDevice(p,n,T_AUTOFAN,0);addDevice(p,n,T_RPM,0);}
 else if(starts(n,"temperature_sensor ")||starts(n,"temperature_host ")||starts(n,"temperature_mcu "))addDevice(p,n,T_SENSOR,0);
 else if(starts(n,"heater_fan ")||starts(n,"controller_fan ")||starts(n,"fan_generic ")){addDevice(p,n,starts(n,"fan_generic ")?T_FAN:T_AUTOFAN,0);addDevice(p,n,T_RPM,0);}
 else if(starts(n,"filament_switch_sensor ")||starts(n,"filament_motion_sensor "))addDevice(p,n,T_FILAMENT,0);
 else if(starts(n,"output_pin ")||starts(n,"pwm_tool "))addDevice(p,n,T_PIN,0);
 else if(starts(n,"led ")||starts(n,"neopixel ")||starts(n,"dotstar ")||starts(n,"pca9533 ")||starts(n,"pca9632 "))addDevice(p,n,T_LED,0);
 else if(starts(n,"bme280 ")||starts(n,"htu21d ")||starts(n,"aht10 ")||starts(n,"sht3x ")||starts(n,"bmp280 ")){
  addDevice(p,n,T_SENSOR,0);if(!starts(n,"bmp280 "))addDevice(p,n,T_HUMIDITY,0);
  if(starts(n,"bme280 ")||starts(n,"bmp280 "))addDevice(p,n,T_PRESSURE,0);
 }
}
static int objectsAvailable(Json*j,int arr,const char*n){
 if(!arr)return 1;size_t len=strlen(n);for(int i=arr+1;i<j->t[arr].end;i=j->t[i].end)
 if(j->t[i].n==(int)len+2&&!strncmp(j->t[i].p+1,n,len))return 1;return 0;
}
/* Build a read-only object query from the selected metrics and the server's
   actual inventory. Including all attributes avoids requesting absent fields. */
static char* makeQuery(const Profile*p,Json*j,int arr){
 const char*core[]={"extruder","heater_bed","print_stats","virtual_sdcard","gcode_move","webhooks"};
 int max=6+METRICS+p->count,count=0;const char**names=calloc(max,sizeof(*names));if(!names)return 0;
 for(int i=0;i<N(core);i++)names[count++]=core[i];
 for(int i=0;i<JOBSTATE+p->count;i++){const char*name;
  if(i<JOBSTATE){if(!(p->visible&bit(i)))continue;name=metrics[i].object;}
  else{Device*d=&p->devices[i-JOBSTATE];if(!d->enabled)continue;name=d->object;}
  int duplicate=0;for(int k=0;k<count;k++)if(!strcmp(names[k],name))duplicate=1;
  if(!duplicate&&objectsAvailable(j,arr,name))names[count++]=name;
 }
 size_t cap=32;for(int k=0;k<count;k++)cap+=strlen(names[k])+32;char*b=malloc(cap);if(b){size_t len=0;const char*head="{\"objects\":{";memcpy(b,head,strlen(head));len=strlen(head);
 for(int k=0;k<count;k++){const char*fields=!strcmp(names[k],"bed_mesh")?"[\"profile_name\"]":starts(names[k],"gcode_macro ")?"[]":"null";int ret=_snprintf(b+len,cap-len,"%s\"%s\":%s",k?",":"",names[k],fields);if(ret<0){free(b);b=0;break;}len+=ret;}
 if(b)memcpy(b+len,"}}",3);}free(names);return b;
}
static int inventory(const W*base,const W*ak,Profile*found,char**body){
 int n=0,http=0;char*b=api(base,L"/printer/objects/list",ak,0,&n,&http);Json j={0};int arr=0;
 if(b&&http==200&&parse(&j,b,n)){arr=key(&j,key(&j,1,"result"),"objects");if(arr&&*j.t[arr].p!='[')arr=0;}
 if(arr&&found&&!body)for(int i=arr+1;i<j.t[arr].end;i=j.t[i].end){
  Tok*t=&j.t[i];if(t->n<3||t->n>151||*t->p!='"')continue;char name[160];memcpy(name,t->p+1,t->n-2);name[t->n-2]=0;if(safeName(name))identify(found,name);}
 if(body)*body=makeQuery(found,&j,arr);free(j.t);free(b);return arr?200:http==200?422:http;
}

