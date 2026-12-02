typedef struct {W items[20][1800];int count;} CameraUrls;
static void candidate(CameraUrls*c,const W*base,const W*src){
 if(!*src||c->count>=N(c->items))return;W tmp[1800];if(wcsstr(src,L"://"))copyw(tmp,N(tmp),src);
 else if(src[0]=='/'&&src[1]=='/')fmt(tmp,L"%ls%ls",!_wcsnicmp(base,L"https:",6)?L"https:":L"http:",src);
 else fmt(tmp,L"%ls%ls%ls",base,src[0]=='/'?L"":L"/",src);
 Url u;if(!urlParts(tmp,&u))return;for(int i=0;i<c->count;i++)if(!wcscmp(c->items[i],tmp))return;copyw(c->items[c->count++],1800,tmp);
}
static void discover(Session*s,CameraUrls*c){
 if(*s->p.camera){candidate(c,s->p.base,s->p.camera);return;}
 W base[384],web[384];Url u;urlParts(s->p.base,&u);origin(&u,u.secure?443:80,web,N(web));
 EnterCriticalSection(&s->lock);copyw(base,N(base),s->base);LeaveCriticalSection(&s->lock);if(!*base)copyw(base,N(base),s->p.base);
 int n=0,code=0;char*b=api(base,L"/server/webcams/list",s->p.apiKey,0,&n,&code);
 if(b){Json j;if(code==200&&parse(&j,b,n)){int a=key(&j,key(&j,1,"result"),"webcams");if(a&&*j.t[a].p=='[')for(int i=a+1;i<j.t[a].end;i=j.t[i].end){
 int en=key(&j,i,"enabled");if(en&&*j.t[en].p=='f')continue;
 const char*k[]={"stream_url","snapshot_url"};for(int z=0;z<2;z++){W path[1400];stringw(&j,key(&j,i,k[z]),path,N(path));candidate(c,s->p.base,path);candidate(c,web,path);candidate(c,base,path);}if(c->count)break;
 }free(j.t);}else if(code==200)free(j.t);free(b);}
 candidate(c,s->p.base,L"/webcam/?action=stream");candidate(c,web,L"/webcam/?action=stream");
 candidate(c,s->p.base,L"/webcam/?action=snapshot");candidate(c,web,L"/webcam/?action=snapshot");
 W qidi[384];origin(&u,10088,qidi,N(qidi));candidate(c,qidi,L"/webcam/?action=stream");
 W direct[384];origin(&u,8080,direct,N(direct));candidate(c,direct,L"/?action=stream");
}
static int putFrame(Session*s,const unsigned char*p,int len){
 unsigned char*b=malloc(len);if(!b)return 0;memcpy(b,p,len);EnterCriticalSection(&s->lock);free(s->frame);s->frame=b;s->frameLen=len;s->serial++;s->camLive=1;LeaveCriticalSection(&s->lock);return 1;
}
/* Accept both JPEG snapshots and multipart MJPEG. Keep only the newest frame. */
typedef struct {unsigned char*b;int len,cap,prev,in;} Jpeg;
static int feed(Jpeg*f,Session*s,const unsigned char*b,int n,D*last){
 int frames=0;for(int i=0;i<n;i++){int x=b[i];if(!f->in){if(f->prev==255&&x==216){f->len=1;f->b[0]=255;f->in=1;}}if(f->in){
 if(f->len>=f->cap){if(f->cap>=8*1024*1024)return -1;int cap=f->cap*2;void*t=realloc(f->b,cap);if(!t)return -1;f->b=t;f->cap=cap;}
 f->b[f->len++]=x;if(f->prev==255&&x==217){D now=GetTickCount();if(!*last||now-*last>=180){putFrame(s,f->b,f->len);*last=now;}frames++;f->in=0;}
 }f->prev=x;}return frames;
}
static int watch(Session*s,const W*url){
 Request r;int seen=0;if(request(&r,url,0,0)){
 Jpeg f={0};f.cap=32768;f.b=malloc(f.cap);D last=0,start=GetTickCount();unsigned char*chunk=malloc(16384);
 if(f.b&&chunk)while(WaitForSingleObject(s->stop,0)!=0){D got=0;if(!WinHttpReadData(r.req,chunk,16384,&got)||!got)break;
 int k=feed(&f,s,chunk,got,&last);if(k<0)break;if(k)seen=1;if(GetTickCount()-(last?last:start)>6000)break;
 }free(chunk);free(f.b);}closeReq(&r);return seen;
}
static D cameraWorker(void*v){
 Session*s=v;CameraUrls*c=calloc(1,sizeof(*c));if(!c){releaseSession(s);return 0;}
 while(WaitForSingleObject(s->stop,0)!=0){
 c->count=0;discover(s,c);for(int i=0;i<c->count&&WaitForSingleObject(s->stop,0)!=0;i++){
 while(WaitForSingleObject(s->stop,0)!=0&&watch(s,c->items[i])){if(WaitForSingleObject(s->stop,200)==0)break;}
 EnterCriticalSection(&s->lock);s->camLive=0;LeaveCriticalSection(&s->lock);}
 if(WaitForSingleObject(s->stop,2500)==0)break;}
 free(c);releaseSession(s);return 0;
}
static H decode(const unsigned char*b,int n,U*w,U*h){
 H stream=SHCreateMemStream(b,n),img=0,bitmap=0;if(!stream)return 0;
 if(!GdipLoadImageFromStream(stream,&img)){U x=0,y=0;GdipGetImageWidth(img,&x);GdipGetImageHeight(img,&y);
 if(x&&y&&x<=8192&&y<=8192&&(uint64_t)x*y<=24000000&&!GdipCreateHBITMAPFromBitmap(img,&bitmap,0xff101413)){*w=x;*h=y;}
 GdipDisposeImage(img);}
 void**vt=*(void***)stream;((U(*)(H))vt[2])(stream);return bitmap;
}

