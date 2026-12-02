/* Preset order is persistent. Append new metrics at the end. Values in the
   editor are integers scaled by 'scale', including decimal Klipper settings. */
typedef struct {
 const W *name,*unit;
 const char *object,*field,*gcode;
 int scale,lo,hi,step;
} Metric;
enum {HOT,BED,SPEED,FLOW,PA,SMOOTH,FAN,MAXV,ACCEL,CORNER,CRUISE,LIVE,EXTRUSION,XPOS,YPOS,ZPOS,ZOFFSET,LAYER,LAYERS,PRINTTIME,TOTALTIME,REMAIN,MATERIAL,HOTPOWER,BEDPOWER,FANRPM,HOMED,ACTIVE,PROFILE,RETRACT,RETSPEED,PRIME,PRIMESPEED,DISPLAY,IDLE,ABSPOS,ABSEXT,JOBSTATE,FILENAME,PROGRESS,CATALOG_METRICS,
 /* Two retired print tile IDs remain reserved for existing device order entries. */
 METRICS=CATALOG_METRICS+2};
static const Metric metrics[CATALOG_METRICS]={
 {L"Температура сопла",L"°C","extruder","target","M104 S%d",1,0,500,5},
 {L"Температура стола",L"°C","heater_bed","target","M140 S%d",1,0,200,5},
 {L"Скорость печати",L"%","gcode_move","speed_factor","M220 S%d",1,1,300,1},
 {L"Поток пластика",L"%","gcode_move","extrude_factor","M221 S%d",1,1,300,1},
 {L"Pressure Advance",L"с","extruder","pressure_advance","SET_PRESSURE_ADVANCE EXTRUDER=extruder ADVANCE=%.3f",1000,0,2000,1},
 {L"Сглаживание PA",L"с","extruder","smooth_time","SET_PRESSURE_ADVANCE EXTRUDER=extruder SMOOTH_TIME=%.3f",1000,1,200,1},
 {L"Обдув модели",L"%","fan","speed","M106 S%d",1,0,100,1},
 {L"Лимит скорости",L"мм/с","toolhead","max_velocity","SET_VELOCITY_LIMIT VELOCITY=%d",1,1,3000,5},
 {L"Лимит ускорения",L"мм/с²","toolhead","max_accel","SET_VELOCITY_LIMIT ACCEL=%d",1,1,100000,100},
 {L"Скорость в углах",L"мм/с","toolhead","square_corner_velocity","SET_VELOCITY_LIMIT SQUARE_CORNER_VELOCITY=%.2f",100,0,10000,10},
 {L"Доля равномерного хода",L"%","toolhead","minimum_cruise_ratio","SET_VELOCITY_LIMIT MINIMUM_CRUISE_RATIO=%.3f",1,0,99,1},
 {L"Скорость головы",L"мм/с","motion_report","live_velocity"},
 {L"Скорость экструдера",L"мм/с","motion_report","live_extruder_velocity"},
 {L"Позиция X",L"мм","gcode_move","gcode_position"},
 {L"Позиция Y",L"мм","gcode_move","gcode_position"},
 {L"Позиция Z",L"мм","gcode_move","gcode_position"},
 {L"Смещение Z",L"мм","gcode_move","homing_origin"},
 {L"Текущий слой",L"","print_stats","info"},
 {L"Всего слоёв",L"","print_stats","info"},
 {L"Время печати",L"","print_stats","print_duration"},
 {L"Общее время",L"","print_stats","total_duration"},
 {L"Осталось примерно",L"","print_stats","print_duration"},
 {L"Расход филамента",L"м","print_stats","filament_used"},
 {L"Мощность сопла",L"%","extruder","power"},
 {L"Мощность стола",L"%","heater_bed","power"},
 {L"Обороты обдува",L"об/мин","fan","rpm"},
 {L"Оси с известным нулём",L"","toolhead","homed_axes"},
 {L"Активный экструдер",L"","toolhead","extruder"},
 {L"Профиль сетки стола",L"","bed_mesh","profile_name"},
 {L"Длина ретракта",L"мм","firmware_retraction","retract_length","SET_RETRACTION RETRACT_LENGTH=%.2f",100,0,5000,10},
 {L"Скорость ретракта",L"мм/с","firmware_retraction","retract_speed","SET_RETRACTION RETRACT_SPEED=%d",1,1,200,1},
 {L"Добавка после ретракта",L"мм","firmware_retraction","unretract_extra_length","SET_RETRACTION UNRETRACT_EXTRA_LENGTH=%.2f",100,0,2000,5},
 {L"Скорость возврата",L"мм/с","firmware_retraction","unretract_speed","SET_RETRACTION UNRETRACT_SPEED=%d",1,1,200,1},
 {L"Сообщение дисплея",L"","display_status","message"},
 {L"Состояние инструмента",L"","idle_timeout","state"},
 {L"Координаты XYZ",L"","gcode_move","absolute_coordinates"},
 {L"Координаты экструдера",L"","gcode_move","absolute_extrude"},
 {L"Статус печати",L""},{L"Имя файла",L""},{L"Полоса прогресса",L""}
};
enum {MEDIA_NONE,MEDIA_CAMERA,MEDIA_MODEL,MEDIA_BOTH};
enum {T_SENSOR,T_HEATER,T_FAN,T_AUTOFAN,T_RPM,T_FILAMENT,T_HUMIDITY,T_PRESSURE,T_SPEED,T_PIN,T_MACRO,T_LED,T_THERMOFAN};
typedef struct {
 char object[160];
 int type,enabled,limit,valid,minimum,pinMode,hasEnable,isOn,white,viaM141;
 double value,target,pinScale;
} Device;
typedef struct {
 int enabled,media,x,y,locked,topmost,homeMask;
 int widgetWidth,widgetHeight,mediaHeight;
 uint64_t visible;
 W name[80],base[384],camera[1400],apiKey[256];
 Device *devices;int count;H widget;
 int *order,orderCount;
} Profile;
static uint64_t bit(int k){return (uint64_t)1<<k;}
static uint64_t defaults(void){return 15|bit(JOBSTATE)|bit(FILENAME)|bit(PROGRESS);}
static void clearProfile(Profile*p){
 free(p->devices);free(p->order);p->devices=NULL;p->order=NULL;p->count=p->orderCount=0;
}
static int cloneProfile(Profile*dst,const Profile*src){
 Device*devices=NULL;int*order=NULL;
 if(src->count){
    devices=malloc((size_t)src->count*sizeof(*devices));if(!devices)return 0;
    memcpy(devices,src->devices,(size_t)src->count*sizeof(*devices));
 }
 if(src->orderCount){
    order=malloc((size_t)src->orderCount*sizeof(*order));
    if(!order){free(devices);return 0;}
    memcpy(order,src->order,(size_t)src->orderCount*sizeof(*order));
 }
 *dst=*src;dst->widget=NULL;dst->devices=devices;dst->order=order;return 1;
}
static int safeName(const char*s){if(!*s||strlen(s)>=150)return 0;for(;*s;s++){char c=*s;if(!((c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='.'||c==' '))return 0;}return 1;}
static int addDevice(Profile*p,const char*object,int type,int enabled){
 if(!safeName(object)||type<0||type>T_THERMOFAN)return 1;
 for(int i=0;i<p->count;i++)if(type==p->devices[i].type&&!strcmp(object,p->devices[i].object))return 1;
 Device*d=realloc(p->devices,((size_t)p->count+1)*sizeof(*d));if(!d)return 0;p->devices=d;Device*n=&d[p->count++];memset(n,0,sizeof(*n));
 memcpy(n->object,object,strlen(object)+1);n->type=type;n->enabled=enabled;return 1;
}
static const char*deviceField(int t){
 static const char*fields[]={"temperature","temperature","speed","speed","rpm","filament_detected","humidity","pressure","velocity","value",NULL,"color_data","temperature"};return fields[t];
}
static const W*deviceUnit(int t){
 static const W*units[]={L"°C",L"°C",L"%",L"%",L"об/мин",L"",L"%",L"гПа",L"мм/с",L"%",L"",L"",L"°C"};return units[t];
}
static void deviceName(const Device*d,W*out,int cap){
 static const W*types[]={L"Температура",L"Нагрев",L"Обдув",L"Вентилятор",L"Обороты",L"Филамент",L"Влажность",L"Давление",L"Скорость",L"Выход",L"Макрос",L"Свет",L"Термовентилятор"};
 const char*n=d->object;for(const char*p=n;*p;p++)if(*p==' '){n=p+1;break;}
 W v[160];int z=MultiByteToWideChar(65001,0,n,-1,v,N(v));if(!z){for(z=0;n[z]&&z<N(v)-1;z++)v[z]=(unsigned char)n[z];v[z]=0;}
 if(d->type==T_PIN){
    if(!_wcsicmp(v,L"caselight")){copyw(out,cap,translate(L"Свет в камере"));return;}
    if(!_wcsicmp(v,L"polar_cooler")){copyw(out,cap,L"Polar Cooler");return;}
    if(!_wcsicmp(v,L"beeper")){copyw(out,cap,translate(L"Зуммер"));return;}
 }
 if(d->type==T_HEATER&&!_wcsicmp(v,L"chamber")){copyw(out,cap,translate(L"Температура камеры"));return;}
 if(d->type==T_MACRO){copyw(out,cap,v);return;}
 _snwprintf(out,cap-1,L"%ls · %ls",translate(types[d->type]),v);out[cap-1]=0;
}
static int mediaCamera(int m){return (m&MEDIA_CAMERA)!=0;}
static int mediaModel(int m){return (m&MEDIA_MODEL)!=0;}

