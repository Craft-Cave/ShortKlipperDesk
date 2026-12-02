/* Per-user startup. Keep quotes around the executable when its directory contains spaces. */
static const W runKey[]=L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
static const W appName[]=L"ShortKlipperDesk";
static H const currentUser=(H)(intptr_t)(int32_t)0x80000001u;
static int startupSaved,startupDraft;

static int startupEnabled(void){
    H key=0;D type=0,size=0;
    if(RegOpenKeyExW(currentUser,runKey,0,1,&key)!=0)return 0;
    int found=RegQueryValueExW(key,appName,0,&type,0,&size)==0&&type==1&&size>sizeof(W);
    RegCloseKey(key);
    return found;
}
static int changeStartup(int enabled){
    H key=0;
    if(!enabled){
        I err=RegOpenKeyExW(currentUser,runKey,0,2,&key);
        if(err==2)return 1;
        if(err)return 0;
        err=RegDeleteValueW(key,appName);
        RegCloseKey(key);
        return err==0||err==2;
    }
    W command[264];D len=GetModuleFileNameW(0,command+1,N(command)-3);
    if(!len||len+2>260)return 0;
    command[0]='"';command[len+1]='"';command[len+2]=0;
    I err=RegCreateKeyExW(currentUser,runKey,0,0,0,2,0,&key,0);
    if(err)return 0;
    err=RegSetValueExW(key,appName,0,1,(const unsigned char*)command,(len+3)*sizeof(W));
    RegCloseKey(key);
    return err==0;
}
