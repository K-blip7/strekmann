#include <windows.h>
#include <stdlib.h>
// test window: helper x y w h title ; moves when it gets WM_APP
LRESULT CALLBACK p(HWND h,UINT m,WPARAM w,LPARAM l){ if(m==WM_DESTROY){PostQuitMessage(0);return 0;} return DefWindowProcA(h,m,w,l);}
int main(int c,char**v){ WNDCLASSA k{};k.lpfnWndProc=p;k.lpszClassName="T";k.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);RegisterClassA(&k);
 CreateWindowA("T",v[5],WS_OVERLAPPEDWINDOW|WS_VISIBLE,atoi(v[1]),atoi(v[2]),atoi(v[3]),atoi(v[4]),0,0,0,0);
 MSG m;while(GetMessageA(&m,0,0,0)>0)DispatchMessageA(&m);}
