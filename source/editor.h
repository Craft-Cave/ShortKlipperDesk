static W editName[200],editUnit[24];static int editScale,dragging,macroEditor;
static void writeValue(H w,int val){
 W t[64];if(editScale==1000)fmt(t,L"%.3f",val/1000.0);else if(editScale==100)fmt(t,L"%.2f",val/100.0);else fmt(t,L"%d",val);
 set(w,202,t);InvalidateRect(w,0,0);
}
static int readValue(H w,int*out){
 W t[64];get(w,202,t,N(t));int n=0,frac=0,div=1,point=0,digits=0;
 for(const W*p=t;*p;p++){if((*p==','||*p=='.')&&!point){point=1;continue;}if(*p<'0'||*p>'9')return 0;digits++;
 if(point){if(div>=editScale)return 0;div*=10;frac=frac*10+(*p-'0');}
 else{if(n>1000000)return 0;n=n*10+(*p-'0');}}
 if(!digits)return 0;LL v=(LL)n*editScale+(LL)frac*editScale/div;if(v<editMin||v>editMax)return 0;*out=(int)v;return 1;
}
static void sliderMove(H w,int x){x=clamp(x,22,295);writeValue(w,editMin+(int)(((LL)(x-22)*(editMax-editMin)+136)/273));}
static LP editorProc(H w,U m,WP wp,LP lp){
 if(m==1){styleWindow(w);dragging=0;
 if(macroEditor){
    label(w,editing->p.name,18,49,285,20,250);
    label(w,L"Параметры макроса, если нужны",18,83,285,20,251);
    field(w,202,18,107,280,220,0);
    button(w,L"Отмена",97,169,82,33,2);button(w,L"Запустить",186,169,112,33,1);
    return 0;
 }
 W subtitle[150];fmt(subtitle,L"%ls  ·  %ls",editing->p.name,editUnit);
 label(w,subtitle,18,49,285,20,250);button(w,L"−",18,79,40,33,201);field(w,202,65,81,103,18,0);
 button(w,L"+",175,79,40,33,203);int reset=editKind==SPEED||editKind==FLOW?100:editMin==0?0:editVal;
 button(w,editKind==SPEED||editKind==FLOW?L"100 %":reset==0&&editMin==0?L"Выкл.":L"Исходное",221,79,77,33,204);writeValue(w,editVal);
 button(w,L"Отмена",97,169,82,33,2);button(w,L"Применить",186,169,112,33,1);return 0;}
 if(m==0xf){Paint p;H dc=BeginPaint(w,&p);Rect r;GetClientRect(w,&r);FillRect(dc,&r,darkBrush);
 fill(dc,0,0,logical(r.r),3,ACC);drawText(dc,18,12,282,32,editName,3,INK,0);if(macroEditor){EndPaint(w,&p);return 0;}int val=editVal;readValue(w,&val);
 int x=22+(int)((LL)(clamp(val,editMin,editMax)-editMin)*273/(editMax>editMin?editMax-editMin:1));
 fill(dc,22,134,273,4,TILE);fill(dc,22,134,x-22,4,ACC);fill(dc,x-4,128,8,16,ACC);EndPaint(w,&p);return 0;}
 LP painted=theme(w,m,wp,lp);if(painted!=-1)return painted;
 if(m==0x201){int y=logical((short)(lp>>16));if(!macroEditor&&y>=120&&y<154){dragging=1;SetCapture(w);sliderMove(w,logical((short)lp));}return 0;}
 if(m==0x200&&dragging){sliderMove(w,logical((short)lp));return 0;}
 if(m==0x202&&dragging){dragging=0;ReleaseCapture();return 0;}if(m==0x215){dragging=0;return 0;}
 if(m==0x111){int id=wp&65535;if(id==202&&(wp>>16)==0x300)InvalidateRect(w,0,0);
 if(id==201||id==203){int n=editVal;readValue(w,&n);writeValue(w,clamp(n+(id==203?editStep:-editStep),editMin,editMax));}
 if(id==204)writeValue(w,editKind==SPEED||editKind==FLOW?100:editMin==0?0:editVal);
 if(id==1&&macroEditor){
    W args[222];get(w,202,args,N(args));
    if(sendControl(editing,editKind,0,args,0))DestroyWindow(w);
    return 0;
 }
 if(id==1){int n;if(!readValue(w,&n)){W t[160];fmt(t,L"Допустимый диапазон: %g–%g %ls.",(double)editMin/editScale,(double)editMax/editScale,editUnit);warning(w,t);return 0;}if(sendControl(editing,editKind,n,NULL,0))DestroyWindow(w);}
 if(id==2)DestroyWindow(w);return 0;}
 if(m==2){if(editing){EnableWindow(editing->w,1);SetForegroundWindow(editing->w);}editing=0;editor=0;macroEditor=0;return 0;}
 return DefWindowProcW(w,m,wp,lp);
}
static void printAction(Session*s,int cmd,unsigned revision){
 EnterCriticalSection(&s->lock);
 int ready=!s->busy&&s->link!=LINK_DELAYED&&!s->restartPending&&GetTickCount()-s->statusAt<=12000&&s->jobRevision==revision&&
     (isHome(cmd)?s->st.online&&s->st.job==JOB_IDLE&&(s->p.homeMask&(1<<homeIndex(cmd))):jobActionAllowed(&s->st,cmd));
 W file[512];copyw(file,N(file),s->st.file);
 LeaveCriticalSection(&s->lock);
 if(!ready)return;
 if(cmd==CMD_CANCEL){showActionDialog(s,CMD_CANCEL,revision,file);return;}
 sendControl(s,cmd,0,NULL,revision);
}
static void openEditor(Session*s,int k){
 if(editor){SetForegroundWindow(editor);return;}
 EnterCriticalSection(&s->lock);
 int valid=s->st.online&&!s->busy&&s->link!=LINK_DELAYED&&!s->restartPending&&GetTickCount()-s->statusAt<=12000;double value=0;
 int controlType=CONTROL_NUMBER;macroEditor=0;
 if(k>=0&&k<JOBSTATE){
    const Metric*m=&metrics[k];valid=valid&&m->gcode&&(s->st.available&bit(k));
    editScale=m->scale;editMin=m->lo;editMax=m->hi;editStep=m->step;value=s->st.val[k];
    if(k==HOT||k==BED){
        int limit=s->limits[k];
        valid=valid&&(k==HOT?s->st.hot.valid:s->st.bed.valid)&&limit>0;
        if(limit>0&&limit<editMax)editMax=limit;
    }
    copyw(editName,N(editName),m->name);copyw(editUnit,N(editUnit),m->unit);
 }else if(k>=METRICS&&k-METRICS<s->p.count){
    Device*d=&s->p.devices[k-METRICS];
    controlType=deviceControl(d);valid=valid&&controlType!=CONTROL_NONE;
    int temp=d->type==T_HEATER||d->type==T_THERMOFAN;
    editScale=1;editMin=d->minimum;editMax=temp?d->limit:100;editStep=temp?5:1;
    value=temp?d->target:d->type==T_PIN?d->value*100:d->value;
    deviceName(d,editName,N(editName));copyw(editUnit,N(editUnit),deviceUnit(d->type));
 }else valid=0;
 LeaveCriticalSection(&s->lock);
 if(!valid)return;
 if(controlType==CONTROL_SWITCH){sendControl(s,k,0,NULL,0);return;}
 macroEditor=controlType==CONTROL_MACRO;
 editing=s;editKind=k;editVal=clamp((int)(value*editScale+.5),editMin,editMax);Rect r;GetWindowRect(s->w,&r);
 int cw=sc(329),ch=sc(255),x=r.l+sc(8),y=r.t+sc(28);Rect dest={x,y,x+cw,y+ch};
 struct{D size;Rect mon,work;D flags;} mi={0};mi.size=sizeof(mi);
 if(GetMonitorInfoW(MonitorFromRect(&dest,2),&mi)){x=clamp(x,mi.work.l,mi.work.r-cw);y=clamp(y,mi.work.t,mi.work.b-ch);}
 editor=CreateWindowExW(0x80|(s->p.topmost?8:0),L"CCPrinterEdit",editName,0x02c80000,x,y,cw,ch,s->w,0,inst,0);
 if(editor){EnableWindow(s->w,0);ShowWindow(editor,5);SetFocus(item(editor,202));SendMessageW(item(editor,202),0xb1,0,-1);}
 else{editing=NULL;macroEditor=0;}
}
