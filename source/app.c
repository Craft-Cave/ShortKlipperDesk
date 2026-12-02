#include "win.h"
static int language;
#include "localization.h"
#include "core.h"
#include "camera.h"
extern H GetDlgItem(H,int);
static H inst,settings,editor,fonts[4],trayOwner,mainIcon,actionDialog;
enum {SETTINGS_WIDTH_MIN=694,SETTINGS_HEIGHT_MIN=536,SETTINGS_TITLE_HEIGHT=40};
static int settingsWidth=SETTINGS_WIDTH_MIN,settingsHeight=SETTINGS_HEIGHT_MIN;
static int dpi=96,width=420,height=460,alpha=96,editKind,editVal,editMax,editMin,editStep,settingsBusy;
static Session*editing;static W config[1024];
static int sc(int x){return MulDiv(x,dpi,96);}static int logical(int x){return MulDiv(x,96,dpi);}

#define WSTYLE 0x02ca0000u
#define VIS 0x10000000u
#define CHILD 0x40000000u
#define TAB 0x00010000u
#define TEXT 0x0020
#define INK RGB(235,239,234)
#define DIM RGB(164,180,170)
#define DARK RGB(21,28,25)
#define TILE RGB(38,49,43)
#define ACC RGB(255,164,80)
static H item(H w,int id){return GetDlgItem(w,id);}
static void set(H w,int id,const W*t){SetWindowTextW(item(w,id),translate(t));}
static void get(H w,int id,W*t,int cap){GetWindowTextW(item(w,id),t,cap);}
static void setnum(H w,int id,int n){W t[24];fmt(t,L"%d",n);set(w,id,t);}
static int integer(const W*t,int *n){if(!*t)return 0;int v=0;while(*t){if(*t<'0'||*t>'9'||v>100000)return 0;v=v*10+(*t++-'0');}*n=v;return 1;}
static int getnum(H w,int id,int lo,int hi,int*n){W t[32];get(w,id,t,N(t));return integer(t,n)&&*n>=lo&&*n<=hi;}
static void warning(H w,const W*t);
#include "profiles.h"
#include "autostart.h"
#include "theme.h"
#include "notice.h"
#include "settings.h"
static void thread(Session*s,D(*f)(void*),void*arg){InterlockedIncrement(&s->refs);H h=CreateThread(0,0,f,arg,0,0);if(h)CloseHandle(h);else releaseSession(s);}
static int sendControl(Session*s,int kind,int value,const W*args,unsigned revision){
 Command*c=calloc(1,sizeof(*c));if(!c)return 0;
 EnterCriticalSection(&s->lock);
 int ready=!s->busy&&(isRestart(kind)?canRestart(s):s->st.online&&s->link!=LINK_DELAYED&&!s->restartPending&&GetTickCount()-s->statusAt<=12000);
 int valid=ready&&buildCommand(s,kind,value,args,revision,c->body,N(c->body));
 if(!valid){
    LeaveCriticalSection(&s->lock);free(c);
    warning(actionDialog?actionDialog:editor?editor:s->w,isRestart(kind)?L"Перезапуск сейчас недоступен. Дождись завершения задания или восстановления связи.":isHome(kind)?L"Хоминг доступен только когда принтер свободен и подключён.":kind<0?L"Задание изменилось или принтер недоступен.":ready?L"Команда недоступна. Проверь состояние и параметры.":L"Подожди подключения и завершения предыдущей команды.");
    return 0;
 }
 s->busy=1;s->commandAt=GetTickCount();c->s=s;c->kind=kind;copyw(c->base,N(c->base),s->base);
 LeaveCriticalSection(&s->lock);
 InterlockedIncrement(&s->refs);H h=CreateThread(0,0,sender,c,0,0);
 if(h){CloseHandle(h);return 1;}
 releaseSession(s);free(c);EnterCriticalSection(&s->lock);s->busy=0;LeaveCriticalSection(&s->lock);
 warning(editor?editor:s->w,L"Не удалось отправить команду.");return 0;
}
#include "action_dialog.h"
#include "editor.h"
#include "view.h"
