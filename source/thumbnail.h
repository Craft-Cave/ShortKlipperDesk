/* Moonraker metadata paths are relative to the G-code file's directory. */
static int encodePath(const W*path,W*out,int cap){
 char utf[2300];int n=WideCharToMultiByte(65001,0,path,-1,utf,N(utf),0,0);if(!n)return 0;int p=0;
 for(int i=0;i<n-1;i++){unsigned char c=utf[i];int safe=(c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='.'||c=='_'||c=='-'||c=='/'||c=='~';if(p+(safe?1:3)>=cap)return 0;
 if(safe)out[p++]=c;else{const char*h="0123456789ABCDEF";out[p++]='%';out[p++]=h[c>>4];out[p++]=h[c&15];}}out[p]=0;return 1;
}
static int thumbnail(Session*s,const W*root,const W*file){
 W enc[1450],path[1560],relative[700]={0};int code=0,n=0;
 if(!encodePath(file,enc,N(enc)))return 0;fmt(path,L"/server/files/metadata?filename=%ls",enc);
 char*b=api(root,path,s->p.apiKey,0,&n,&code);if(!b)return 0;
 if(code==200){Json j;if(parse(&j,b,n)){int a=key(&j,key(&j,1,"result"),"thumbnails"),best=999999;
 if(a&&*j.t[a].p=='[')for(int i=a+1;i<j.t[a].end;i=j.t[i].end){int k=key(&j,i,"relative_path");int width=(int)num(&j,key(&j,i,"width"),256);
 if(k&&width>0&&((width>=400?width-400:2*(400-width))<best)){stringw(&j,k,relative,N(relative));best=width>=400?width-400:2*(400-width);}}}free(j.t);}free(b);
 if(!*relative||relative[0]=='/'||wcschr(relative,'\\'))return 0;
 W joined[1250];copyw(joined,N(joined),file);W*slash=wcsrchr(joined,'/');int start=slash?(int)(slash-joined+1):0;copyw(joined+start,N(joined)-start,relative);
 if(wcsstr(joined,L"../")||!encodePath(joined,enc,N(enc)))return 0;fmt(path,L"/server/files/gcodes/%ls",enc);
 b=api(root,path,s->p.apiKey,0,&n,&code);
 int loaded=b&&code==200&&n>8;if(loaded){EnterCriticalSection(&s->lock);free(s->thumb);s->thumb=(unsigned char*)b;s->thumbLen=n;LeaveCriticalSection(&s->lock);b=0;}free(b);return loaded;
}

