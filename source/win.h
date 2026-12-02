/* Small Win64 ABI surface used by this program. */
#include <stddef.h>
#include <stdint.h>
typedef void *H; typedef wchar_t W; typedef unsigned U; typedef uint32_t D; typedef int32_t I; typedef uintptr_t WP; typedef intptr_t LP; typedef long long LL;
typedef struct {I x,y;} Point; typedef struct {I l,t,r,b;} Rect;
typedef struct {H hwnd;U msg; WP wp; LP lp; D time; Point pt;D reserved;} Msg;
typedef struct {H dc;int erase;Rect r;int restore,inc;unsigned char reserved[32];} Paint;
typedef LP (*Proc)(H,U,WP,LP);
typedef struct {U style;Proc proc;int clsExtra,wndExtra;H inst,icon,cursor,brush;const W *menu,*name;} WClass;
typedef struct {H param,inst,menu,parent;int cy,cx,y,x;I style;const W *name,*cls;D ex;} Create;
typedef struct {void *debug;I count,rec;H owner,sem;uintptr_t spin;} Lock;
typedef struct {U version;void *cb;int suppressBG,suppressCodec;} GdiStart;
extern H GetModuleHandleW(const W*),GetProcessHeap(void),CreateThread(void*,size_t,D(*)(void*),void*,D,D*),CreateEventW(void*,int,int,const W*),GetStockObject(int);
extern int CloseHandle(H),SetEvent(H),CreateDirectoryW(const W*,void*),WriteFile(H,const void*,D,D*,void*),SetProcessDPIAware(void),DeleteObject(H),GetDeviceCaps(H,int),SetWindowTextW(H,const W*),ShowWindow(H,int),EnableWindow(H,int),DestroyWindow(H),GetClientRect(H,Rect*),GetWindowRect(H,Rect*),IsWindow(H),GetWindowTextW(H,W*,int),InvalidateRect(H,const Rect*,int),GetMessageW(Msg*,H,U,U),TranslateMessage(const Msg*),IsDialogMessageW(H,Msg*),ReleaseCapture(void),SetForegroundWindow(H),SetWindowPos(H,H,int,int,int,int,U),SetLayeredWindowAttributes(H,D,unsigned char,D),GetMonitorInfoW(H,void*);
extern H MonitorFromRect(const Rect*,D),GetFocus(void),GetParent(H),SetFocus(H),GetActiveWindow(void);
static inline I InterlockedIncrement(volatile I*p){return __atomic_add_fetch(p,1,__ATOMIC_SEQ_CST);}
static inline I InterlockedDecrement(volatile I*p){return __atomic_sub_fetch(p,1,__ATOMIC_SEQ_CST);}
extern D WaitForSingleObject(H,D),GetEnvironmentVariableW(const W*,W*,D),GetFileAttributesW(const W*),GetPrivateProfileStringW(const W*,const W*,const W*,W*,D,const W*),GetTickCount(void);
extern int WritePrivateProfileStringW(const W*,const W*,const W*,const W*),GetPrivateProfileIntW(const W*,const W*,int,const W*);
extern H CreateFileW(const W*,D,D,void*,D,D,H);
extern void InitializeCriticalSection(Lock*),EnterCriticalSection(Lock*),LeaveCriticalSection(Lock*),DeleteCriticalSection(Lock*),ExitProcess(U),PostQuitMessage(int);
extern unsigned short RegisterClassW(const WClass*);
extern H CreateWindowExW(D,const W*,const W*,D,int,int,int,int,H,H,H,void*),LoadCursorW(H,const W*),LoadIconW(H,const W*),BeginPaint(H,Paint*),GetDC(H),CreateSolidBrush(D),CreateCompatibleDC(H),CreateCompatibleBitmap(H,int,int),SelectObject(H,H),CreateFontW(int,int,int,int,int,D,D,D,D,D,D,D,D,const W*);
extern LP DefWindowProcW(H,U,WP,LP),DispatchMessageW(const Msg*),SendMessageW(H,U,WP,LP),GetWindowLongPtrW(H,int),SetWindowLongPtrW(H,int,LP);
extern int EndPaint(H,const Paint*),ReleaseDC(H,H),FillRect(H,const Rect*,H),SetBkMode(H,int),DrawTextW(H,const W*,int,Rect*,U),MessageBoxW(H,const W*,const W*,U),DeleteDC(H),BitBlt(H,int,int,int,int,H,int,int,D),SetStretchBltMode(H,int),StretchBlt(H,int,int,int,int,H,int,int,int,int,D),MulDiv(int,int,int),GetSystemMetrics(int);
extern uintptr_t SetTimer(H,uintptr_t,U,void*);
extern D SetTextColor(H,D);extern int MultiByteToWideChar(U,D,const char*,int,W*,int),WideCharToMultiByte(U,D,const W*,int,char*,int,const char*,int*);
extern H WinHttpOpen(const W*,D,const W*,const W*,D),WinHttpConnect(H,const W*,unsigned short,D),WinHttpOpenRequest(H,const W*,const W*,const W*,const W*,const W**,D);
extern int WinHttpSetTimeouts(H,int,int,int,int),WinHttpSendRequest(H,const W*,D,void*,D,D,uintptr_t),WinHttpReceiveResponse(H,void*),WinHttpQueryHeaders(H,D,const W*,void*,D*,D*),WinHttpReadData(H,void*,D,D*),WinHttpCloseHandle(H),WinHttpSetOption(H,D,void*,D);
extern int GdiplusStartup(uintptr_t*,const GdiStart*,void*),GdipLoadImageFromStream(H,H*),GdipDisposeImage(H),GdipGetImageWidth(H,U*),GdipGetImageHeight(H,U*),GdipCreateHBITMAPFromBitmap(H,H*,D);
extern H SHCreateMemStream(const unsigned char*,U);
extern void *malloc(size_t),*calloc(size_t,size_t),*realloc(void*,size_t),*memcpy(void*,const void*,size_t),*memset(void*,int,size_t);
extern void free(void*);extern size_t wcslen(const W*),strlen(const char*);
extern int wcscmp(const W*,const W*),_wcsicmp(const W*,const W*),_wcsnicmp(const W*,const W*,size_t),strcmp(const char*,const char*),strncmp(const char*,const char*,size_t),_snwprintf(W*,size_t,const W*,...),_snprintf(char*,size_t,const char*,...),_wtoi(const W*);
extern W *wcschr(const W*,W),*wcsrchr(const W*,W),*wcsstr(const W*,const W*);
extern double strtod(const char*,char**);
#define N(x) ((int)(sizeof(x)/sizeof((x)[0])))
#define fmt(a,...) do{_snwprintf(a,N(a)-1,__VA_ARGS__);a[N(a)-1]=0;}while(0)
static void copyw(W*d,int n,const W*s){int i=0;if(s)while(i<n-1&&s[i]){d[i]=s[i];i++;}d[i]=0;}
static int clamp(int n,int lo,int hi){return n<lo?lo:n>hi?hi:n;}
#define RGB(r,g,b) ((D)((r)|((g)<<8)|((b)<<16)))
#define WPTR(i) ((H)(intptr_t)(i))

extern int InitCommonControlsEx(const void*);
extern int MoveFileExW(const W*,const W*,D),DeleteFileW(const W*);
extern H CreatePen(int,int,D);
extern int Polyline(H,const Point*,int),TrackMouseEvent(void*);
extern I RegOpenKeyExW(H,const W*,D,D,H*),RegCreateKeyExW(H,const W*,D,W*,D,D,void*,H*,D*);
extern I RegQueryValueExW(H,const W*,D*,D*,unsigned char*,D*),RegSetValueExW(H,const W*,D,D,const unsigned char*,D),RegDeleteValueW(H,const W*),RegCloseKey(H);
extern D GetModuleFileNameW(H,W*,D),GetLastError(void);
extern int Shell_NotifyIconW(D,void*),PostMessageW(H,U,WP,LP),GetCursorPos(Point*),AppendMenuW(H,U,uintptr_t,const W*),DestroyMenu(H),KillTimer(H,uintptr_t);
extern U TrackPopupMenu(H,U,int,int,int,H,const Rect*),RegisterWindowMessageW(const W*);
extern H CreatePopupMenu(void),FindWindowW(const W*,const W*),CreateMutexW(void*,int,const W*),LoadImageW(H,const W*,U,int,int,U);
extern void Sleep(D);
extern int IsIconic(H);
extern int CopyFileW(const W*,const W*,int);
extern H SetCursor(H);

extern int IsWindowVisible(H);

extern int ScreenToClient(H,Point*);
extern LP CallWindowProcW(Proc,H,U,WP,LP);
extern H SetCapture(H);

extern H BeginDeferWindowPos(int);
extern H DeferWindowPos(H,H,H,int,int,int,int,U);
extern int EndDeferWindowPos(H);

extern int IsWindowEnabled(H);
