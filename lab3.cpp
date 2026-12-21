#define WIN32_LEAN_AND_MEAN
#include <cmath>
#include <string>
#include <stdexcept>
#include <algorithm>
#include <sstream>
#include <iomanip>
using namespace std;

double number(wstring s) {
    replace(s.begin(), s.end(), L',', L'.');
    wistringstream in(s);
    double v;
    if (!(in >> v) || !isfinite(v) || !(in >> ws).eof())
        throw domain_error("input");
    return v;
}
double checked(double v) {
    if (!isfinite(v)) throw overflow_error("overflow");
    return v;
}
double linear(double x, double y, double z) {
    double d = 3 - checked(z*z)/5;
    if (abs(d) < 1e-12) throw domain_error("denominator");
    double s = sin(y);
    double k = 2*cos(x-acos(-1.0)/6)/(0.5+s*s);
    return checked(k*(1+z*z/d));
}
double branch(double x, double y, int mode) {
    if (y == 0) throw domain_error("y");
    double f = checked(mode==0 ? cos(x) : mode==1 ? x*x : exp(x));
    if (x == 0) return checked(f*y*y*y);
    if ((x>0) == (y>0)) {
        if (y <= -2) throw domain_error("log");
        return checked(log(y+2)+f);
    }
    if (abs(cos(f)) < 1e-12) throw domain_error("tan");
    return checked(log(abs(y))-tan(f));
}
#if defined(_WIN32) && !defined(LAB_TEST)
#include <windows.h>
#include <commctrl.h>
#include "formulas.h"
HWND tabs, fields[2][3], labels[2][3], output;
HFONT font;
int page;
HWND add(HWND w, LPCWSTR cls, LPCWSTR text, DWORD style,
         int x,int y,int width,int height,int id=0) {
    HWND h=CreateWindowW(cls,text,WS_CHILD|WS_VISIBLE|style,
        x,y,width,height,w,(HMENU)(INT_PTR)id,GetModuleHandleW(nullptr),nullptr);
    SendMessageW(h,WM_SETFONT,(WPARAM)font,TRUE);
    return h;
}
void changePage() {
    page=TabCtrl_GetCurSel(tabs);
    RECT area{14,52,526,206}; InvalidateRect(GetParent(tabs),&area,FALSE);
    for(int i=0;i<2;++i) for(int j=0;j<3;++j) {
        ShowWindow(fields[i][j],i==page?SW_SHOW:SW_HIDE);
        ShowWindow(labels[i][j],i==page?SW_SHOW:SW_HIDE);
    }
    SetWindowTextW(output,L"");
    SetFocus(fields[page][0]);
}
void calculate() {
    auto read=[](int j) {
        wchar_t buf[128]={};
        GetWindowTextW(fields[page][j],buf,128);
        return number(buf);
    };
    try {
        double x=read(0), y=read(1);
        int mode=(int)SendMessageW(fields[1][2],CB_GETCURSEL,0,0);
        double value=page?branch(x,y,mode):linear(x,y,read(2));
        wostringstream result;
        result<<(page?L"a = ":L"t = ")<<setprecision(12)<<value;
        SetWindowTextW(output,result.str().c_str());
    } catch (const exception& e) {
        string err=e.what();
        SetWindowTextW(output,
          err=="input"?L"Введите число в каждое поле.":
          err=="y"?L"Деление на ноль. Измените y.":
          err=="log"?L"Для логарифма нужно y > −2.":
          err=="tan"?L"Тангенс не определён или близок к разрыву.":
          err=="denominator"?L"Знаменатель равен нулю или близок к нему.":
          L"Число выходит за допустимый диапазон.");
    }
}
LRESULT CALLBACK proc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    switch(msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps{};
        HDC dc=BeginPaint(w,&ps);
        BITMAPINFO info{};
        auto& h=info.bmiHeader;
        h.biSize=sizeof(h);
        h.biWidth=page?282:283;
        h.biHeight=page?-97:-75;
        h.biPlanes=1;
        h.biBitCount=32;
        SetStretchBltMode(dc,HALFTONE);
        SetBrushOrgEx(dc,0,0,nullptr);
        int height=page?146:113;
        RECT box{14,52,526,206};
        FillRect(dc,&box,(HBRUSH)GetStockObject(WHITE_BRUSH));
        StretchDIBits(dc,58,129-height/2,424,height,0,0,h.biWidth,-h.biHeight,
            page?a_raw:t_raw,&info,DIB_RGB_COLORS,SRCCOPY);
        EndPaint(w,&ps);
        return 0;
    }
    case WM_CREATE: {
        font=CreateFontW(-17,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,
             0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
        tabs=add(w,WC_TABCONTROLW,L"",WS_TABSTOP,14,12,510,36);
        for(int i=0;i<2;++i) {
            TCITEMW item={};
            item.mask=TCIF_TEXT;
            item.pszText=const_cast<LPWSTR>(i?L"Разветвляющийся алгоритм (a)":L"Линейный алгоритм (t)");
            TabCtrl_InsertItem(tabs,i,&item);
            for(int j=0;j<3;++j) {
                bool combo=i && j==2;
                int top=250+j*46;
                labels[i][j]=add(w,L"STATIC",j==0?L"x":j==1?L"y":combo?L"f(x)":L"z",0,32,top+3,62,26);
                HWND h=fields[i][j]=add(w,combo?L"COMBOBOX":L"EDIT",L"",
                  WS_TABSTOP|(combo?CBS_DROPDOWNLIST:WS_BORDER|ES_AUTOHSCROLL),
                  100,top,400,combo?150:30);
                if(combo) {
                    for(auto str:{L"cos(x)",L"x²",L"exp(x)"})
                        SendMessageW(h,CB_ADDSTRING,0,(LPARAM)str);
                    SendMessageW(h,CB_SETCURSEL,0,0);
                } else SendMessageW(h,EM_SETLIMITTEXT,120,0);
            }
        }
        add(w,L"STATIC",L"Углы в радианах. Дробная часть через точку или запятую.",0,26,217,492,26);
        add(w,L"BUTTON",L"Вычислить",WS_TABSTOP|BS_DEFPUSHBUTTON,100,390,190,36,101);
        add(w,L"BUTTON",L"Очистить",WS_TABSTOP,310,390,190,36,102);
        add(w,L"STATIC",L"Результат",0,30,445,200,25);
        output=add(w,L"EDIT",L"",WS_BORDER|ES_READONLY|ES_AUTOHSCROLL,30,473,470,32);
        changePage(); return 0;
    }
    case WM_NOTIFY:
        if(((NMHDR*)lp)->hwndFrom==tabs && ((NMHDR*)lp)->code==TCN_SELCHANGE) changePage();
        return 0;
    case WM_COMMAND:
        if(LOWORD(wp)==101) calculate();
        else if(LOWORD(wp)==102) {
            for(int j=0;j<3-page;++j) SetWindowTextW(fields[page][j],L"");
            if(page) SendMessageW(fields[1][2],CB_SETCURSEL,0,0);
            changePage();
        } else if(output && (HIWORD(wp)==EN_CHANGE || HIWORD(wp)==CBN_SELCHANGE)
                  && (HWND)lp!=output) SetWindowTextW(output,L"");
        return 0;
    case WM_DESTROY: DeleteObject(font); PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(w,msg,wp,lp);
}
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE,LPWSTR,int show) {
    SetProcessDPIAware();
    INITCOMMONCONTROLSEX init={sizeof(init),ICC_TAB_CLASSES};
    InitCommonControlsEx(&init);
    WNDCLASSW c={};
    c.hInstance=inst; c.lpfnWndProc=proc; c.lpszClassName=L"Lab3";
    c.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    c.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1);
    RegisterClassW(&c);
    DWORD style=WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;
    RECT r={0,0,540,528}; AdjustWindowRect(&r,style,FALSE);
    HWND w=CreateWindowW(c.lpszClassName,L"Лабораторная работа № 3",style,
       CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,nullptr,nullptr,inst,nullptr);
    if(!w) return 1;
    ShowWindow(w,show);
    MSG m;
    while(GetMessageW(&m,nullptr,0,0)>0) {
        if(!IsDialogMessageW(w,&m)) {TranslateMessage(&m);DispatchMessageW(&m);}
    }
    return 0;
}
#endif
