/* One styled modal for all informational and command warnings. */
enum {NOTICE_WIDTH=430,NOTICE_HEIGHT=174};
static H noticeWindow;
static W noticeText[768];
static LP noticeProc(H w,U m,WP wp,LP lp){
 if(m==1){button(w,L"Понятно",NOTICE_WIDTH-124,NOTICE_HEIGHT-53,104,32,1);return 0;}
 if(m==0x14)return 1;
 if(m==0xf){
    Paint p;H dc=BeginPaint(w,&p);
    fill(dc,0,0,NOTICE_WIDTH,NOTICE_HEIGHT,TILE);
    fill(dc,1,1,NOTICE_WIDTH-2,NOTICE_HEIGHT-2,DARK);
    fill(dc,1,1,NOTICE_WIDTH-2,3,ACC);
    drawText(dc,20,13,NOTICE_WIDTH-40,34,L"ShortKlipperDesk · Предупреждение",1,INK,0);
    Rect textBox={sc(20),sc(53),sc(NOTICE_WIDTH-20),sc(120)};
    SelectObject(dc,fonts[1]);SetTextColor(dc,INK);SetBkMode(dc,1);
    DrawTextW(dc,translate(noticeText),-1,&textBox,0x10|0x800|0x40000);
    EndPaint(w,&p);return 0;
 }
 LP themed=theme(w,m,wp,lp);if(themed!=-1)return themed;
 if(m==0x111&&((wp&65535)==1||(wp&65535)==2)){DestroyWindow(w);return 0;}
 if(m==0x10){DestroyWindow(w);return 0;}
 if(m==2){noticeWindow=0;return 0;}
 return DefWindowProcW(w,m,wp,lp);
}
static void warning(H owner,const W*message){
 if(noticeWindow){SetForegroundWindow(noticeWindow);return;}
 copyw(noticeText,N(noticeText),message);
 Rect rect={0};if(!owner||!GetWindowRect(owner,&rect)){
    rect.l=0;rect.t=0;rect.r=GetSystemMetrics(0);rect.b=GetSystemMetrics(1);
 }
 int cw=sc(NOTICE_WIDTH),ch=sc(NOTICE_HEIGHT);
 H w=CreateWindowExW(0x80,L"SKDNoticeDialog",L"ShortKlipperDesk",0x80000000u,
    rect.l+(rect.r-rect.l-cw)/2,rect.t+(rect.b-rect.t-ch)/2,cw,ch,owner,0,inst,0);
 if(!w){MessageBoxW(owner,message,L"ShortKlipperDesk",0x30);return;}
 noticeWindow=w;
 if(owner)EnableWindow(owner,0);
 ShowWindow(w,5);SetForegroundWindow(w);
 Msg msg;while(noticeWindow){int result=GetMessageW(&msg,0,0,0);
    if(result<=0){if(result==0)PostQuitMessage((int)msg.wp);DestroyWindow(w);break;}
    if(!IsDialogMessageW(w,&msg)){TranslateMessage(&msg);DispatchMessageW(&msg);}
 }
 if(owner){EnableWindow(owner,1);SetForegroundWindow(owner);}
}
