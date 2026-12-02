/* A hidden top-level window receives notification-area callbacks and Explorer's
   TaskbarCreated broadcast. Unlike a message-only window it sees shell restarts. */
enum { TRAY_EVENT=0x8001, OPEN_APP=0x8002, MENU_OPEN=401, MENU_HIDE, MENU_SETTINGS, MENU_EXIT };
typedef struct {
    D size;H window;U id,flags,callback;H icon;
    W tip[128];D state,mask;W info[256];U version;W title[64];D infoFlags;
    unsigned char guid[16];H balloonIcon;
} TrayData;
static TrayData trayData;
static U taskbarCreated;
static int trayAdded;
static H instanceMutex;

static void restoreFront(H w){ShowWindow(w,IsIconic(w)?9:5);SetForegroundWindow(w);}
static void openFromTray(void){
    if(actionDialog){restoreFront(actionDialog);return;}
    if(editor){restoreFront(editor);return;}
    if(settings){restoreFront(settings);return;}
    for(int i=0;i<live.count;i++){
        if(live.items[i].enabled){
            startWidgets();
            if(live.items[i].widget)restoreFront(live.items[i].widget);
            return;
        }
    }
    showSettings();
}
static void trayCommand(U cmd){
    switch(cmd){
    case MENU_OPEN:openFromTray();break;
    case MENU_HIDE:
        if(settings)break;
        if(actionDialog)DestroyWindow(actionDialog);
        if(editor)DestroyWindow(editor);
        for(int i=0;i<live.count;i++)if(live.items[i].widget){
            position(live.items[i].widget);DestroyWindow(live.items[i].widget);
        }
        saveConfig();break;
    case MENU_SETTINGS:
        if(actionDialog)DestroyWindow(actionDialog);
        if(editor)DestroyWindow(editor);
        if(settings)restoreFront(settings);else showSettings();
        break;
    case MENU_EXIT:
        settingsBusy=1;
        for(int i=0;i<live.count;i++)if(live.items[i].widget)position(live.items[i].widget);
        if(anyWidget())saveConfig();
        if(actionDialog)DestroyWindow(actionDialog);
        if(editor)DestroyWindow(editor);
        if(settings)DestroyWindow(settings);
        for(int i=0;i<live.count;i++)if(live.items[i].widget)DestroyWindow(live.items[i].widget);
        DestroyWindow(trayOwner);break;
    }
}
static void trayMenu(H w){
    H menu=CreatePopupMenu();if(!menu)return;
    AppendMenuW(menu,0,MENU_OPEN,translate(L"Открыть ShortKlipperDesk"));
    AppendMenuW(menu,!anyWidget()||settings?1:0,MENU_HIDE,translate(L"Скрыть виджеты"));
    AppendMenuW(menu,0,MENU_SETTINGS,translate(L"Настройки"));
    AppendMenuW(menu,0x800,0,0);
    AppendMenuW(menu,0,MENU_EXIT,translate(L"Выход"));
    Point pt={0};GetCursorPos(&pt);SetForegroundWindow(w);
    U cmd=TrackPopupMenu(menu,0x100|0x80|2,pt.x,pt.y,0,w,0);
    DestroyMenu(menu);PostMessageW(w,0,0,0);if(cmd)trayCommand(cmd);
}
static void addTrayIcon(H w){
    if(trayAdded)return;
    trayData.size=sizeof(trayData);trayData.window=w;trayData.id=1;
    trayData.flags=7;trayData.callback=TRAY_EVENT;trayData.icon=mainIcon;
    copyw(trayData.tip,N(trayData.tip),appName);
    trayAdded=Shell_NotifyIconW(0,&trayData)!=0;
    if(trayAdded)KillTimer(w,3);else SetTimer(w,3,1500,0);
}
static void updateTrayMode(void){
    if(!trayOwner)return;
    if(settings){
        KillTimer(trayOwner,3);
        if(trayAdded){Shell_NotifyIconW(2,&trayData);trayAdded=0;}
    }else if(!settingsBusy)addTrayIcon(trayOwner);
}
static LP trayProc(H w,U m,WP wp,LP lp){
    if(m==1)return 0;
    if(taskbarCreated&&m==taskbarCreated){trayAdded=0;updateTrayMode();return 0;}
    if(m==0x113&&wp==3){updateTrayMode();return 0;}
    if(m==OPEN_APP){openFromTray();return 0;}
    if(m==TRAY_EVENT&&wp==1){
        if(lp==0x205||lp==0x7b)trayMenu(w);
        else if(lp==0x202||lp==0x400||lp==0x401)openFromTray();
        return 0;
    }
    if(m==0x10){trayCommand(MENU_EXIT);return 0;}
    if(m==2||(m==0x16&&wp)){
        KillTimer(w,3);if(trayAdded)Shell_NotifyIconW(2,&trayData);trayAdded=0;
        if(m==2){trayOwner=0;PostQuitMessage(0);}return 0;
    }
    return DefWindowProcW(w,m,wp,lp);
}
static int existingInstance(void){
    instanceMutex=CreateMutexW(0,0,L"Local\\ShortKlipperDesk.Instance");
    if(!instanceMutex||GetLastError()!=183)return 0;
    for(int i=0;i<60;i++){
        H other=FindWindowW(L"ShortKlipperDesk.Tray",0);
        if(other){PostMessageW(other,OPEN_APP,0,0);break;}
        Sleep(50);
    }
    CloseHandle(instanceMutex);return 1;
}
