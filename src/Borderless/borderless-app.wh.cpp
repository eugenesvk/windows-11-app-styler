// ==WindhawkMod==
// @id              window-borderless-app
// @name            Window Borderless
// @description     Adds 3D border (WS_EX_CLIENTEDGE style) to some windows to look better in Classic theme.
// @version         1.5.0
// @author          Anixx
// @github          https://github.com/Anixx
// @include         *
// @compilerOptions -luser32 -ldwmapi
// ==/WindhawkMod==

// ==WindhawkModReadme==
/*...*/
// ==/WindhawkModReadme==
#include <dwmapi.h>

// WS_Borderless := WS_CAPTION | WS_SIZEBOX ; BitwiseOR (logical inclusive OR)
  // WS_SIZEBOX 0x00040000L
  // WS_CAPTION 0x00C00000L
  // https://learn.microsoft.com/en-us/windows/win32/winmsg/window-styles

// Global state
BOOL g_is_init = FALSE;
static thread_local bool g_inHook = false;

// Show/setWinpos hooks still don't catch when Notepad size/pos is restored

BOOL is_valid_class(LPCWSTR lpClassName) {
  return
    (  wcscmp(lpClassName,L"Notepad"        )==0
    || wcscmp(lpClassName,L"PX_WINDOW_CLASS")==0 //Sublime Text
    );
}
BOOL is_valid_hWnd(HWND hWnd) { // work only with top-level windows of an app
  return (
    (  GetParent(hWnd          )==NULL
    || GetWindow(hWnd,GW_OWNER )==NULL // retrieved handle IDs specified window's owner window, if any
    )
  );
}
void print_win_rect_size(HWND hWnd) {
  RECT rc; int w; int h;
  if (!GetClientRect(hWnd,&rc)) {Wh_Log(L"✗ window rect Client");return;}
  w = rc.right - rc.left; h = rc.bottom - rc.top;
  if (w <= 0 || h <= 0        ) {Wh_Log(L"✗ window size ↔%d ↕%d",w,h);return;}
  Wh_Log(L"Client ←%d ↑%d →%d ↓%d ¦ ↔%d ↕%d (logic px)" ,rc.left,rc.top,rc.right,rc.bottom, w,h);

  if (!GetWindowRect(hWnd,&rc)) {Wh_Log(L"✗ window rect Win"  );return;}
  w = rc.right - rc.left; h = rc.bottom - rc.top;
  if (w <= 0 || h <= 0        ) {Wh_Log(L"✗ window size ↔%d ↕%d",w,h);return;}
  Wh_Log(L"Win    ←%d ↑%d →%d ↓%d ¦ ↔%d ↕%d (logic px)" ,rc.left,rc.top,rc.right,rc.bottom, w,h);

  // `DWMWA_EXTENDED_FRAME_BOUNDS` → physical pixels
  // `GetWindowRect`               → virtual  pixels for DPI-unaware processes
  // → compare to detect whether the OS is virtualising coordinates for this window without `GetDpiForWindow`, which returns the DPI as seen by the calling process (96 when injected into a DPI-unaware app)
  // credit: center-new-windows mod
  bool  dwmAvailable = false;
  RECT  rcV          = {0,0,0,0};
  float dwmScaleX    = 1.0f;
  // if (IsWindowVisible(hWnd) && SUCCEEDED(DwmGetWindowAttribute(hWnd,DWMWA_EXTENDED_FRAME_BOUNDS,&rcV,sizeof(rcV)))) {
  if (SUCCEEDED(DwmGetWindowAttribute(hWnd,DWMWA_EXTENDED_FRAME_BOUNDS,&rcV,sizeof(rcV)))) {
    dwmAvailable = true;
    const int wV = rcV.right - rcV.left; const int hV = rcV.bottom - rcV.top;
    if (wV<= 0 || hV<= 0        ) {Wh_Log(L"✗ frame size ↔%d ↕%d",wV,hV);return;}
    if (wV > 0 && w > 0) dwmScaleX = static_cast<float>(wV) / static_cast<float>(w);
  Wh_Log(L"dwmVis ←%d ↑%d →%d ↓%d ¦ ↔%d ↕%d (Phys px, scale %f=%d/%d) vis=%d" ,rcV.left,rcV.top,rcV.right,rcV.bottom, wV,hV, dwmScaleX,wV,w, IsWindowVisible(hWnd));
  Wh_Log(L"   V−W ←%d ↑%d →%d ↓%d ¦ ↔%d ↕%d" ,rcV.left-rc.left,rcV.top-rc.top,rcV.right-rc.right,rcV.bottom-rc.bottom, wV-w,hV-h);
    const bool hasScaling = (dwmScaleX > 1.01f);
      // ✗FAILS, for some reason shows logical pixels just like GetWindowRect
      // hasScaling: true when the OS is applying coordinate virtualisation. The DWM ratio is used only as a detection signal — it is slightly imprecise because the OS rounds virtual→physical per-pixel.
      // For the actual conversion we use GetDpiForSystem(), which returns the system-wide DPI setting (e.g. 120 for 125%, 144 for 150%) regardless of the calling process's DPI awareness. This gives an exact ratio.
  } else {Wh_Log(L"dwmVis visibility %d id=%d", IsWindowVisible(hWnd),hWnd);}

  // Exact scale: GetDpiForSystem() / 96. ✗Only used when hasScaling is true
  float scaleX = 1.0f;
  float scaleY = 1.0f;
  // if (hasScaling) {
  const float sysDpi = static_cast<float>(GetDpiForSystem());
  scaleX = scaleY = sysDpi / 96.f;
  // scaleX = scaleY = (sysDpi > 0.f) ? sysDpi / 96.f : dwmScaleX;
  // current thread with DPI_AWARENESS = DPI_AWARENESS_UNAWARE → 96 (because the current context always assumes a DPI of 96)
  // any other DPI_AWARENESS value → return value will be the actual system DPI
  DPI_AWARENESS_CONTEXT dpi_ctx = GetThreadDpiAwarenessContext();
  if       (AreDpiAwarenessContextsEqual(dpi_ctx,DPI_AWARENESS_CONTEXT_UNAWARE             	)) {Wh_Log(L"sysDpi %f %f (unaware≝96)"        	,sysDpi,scaleX);
  }else if (AreDpiAwarenessContextsEqual(dpi_ctx,DPI_AWARENESS_CONTEXT_SYSTEM_AWARE        	)) {Wh_Log(L"sysDpi %f %f (aware_system)"      	,sysDpi,scaleX);
  }else if (AreDpiAwarenessContextsEqual(dpi_ctx,DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE   	)) {Wh_Log(L"sysDpi %f %f (aware_per_mon)"     	,sysDpi,scaleX);
  }else if (AreDpiAwarenessContextsEqual(dpi_ctx,DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2	)) {Wh_Log(L"sysDpi %f %f (aware_per_mon_v2)"  	,sysDpi,scaleX);
  }else if (AreDpiAwarenessContextsEqual(dpi_ctx,DPI_AWARENESS_CONTEXT_UNAWARE_GDISCALED   	)) {Wh_Log(L"sysDpi %f %f (unaware_GDI_scaled)"	,sysDpi,scaleX);
  }else                                                                                    	   {Wh_Log(L"sysDpi %f %f (✗unknown)"          	,sysDpi,scaleX);
  }
  // }
  // this Win     ←0      ↑0    →230    ↓133 ¦  ↔230 ↕133 this
  // ahk  Screen:	x: 0 	y: 0 	w: 345	h: 200  ahk
  // ahk  Client:	x: 11	y: 75	w: 323	h: 114  ahk
  //      Client ←0 ↑0 →208 ↓ 18 ¦ ↔208 ↕ 18 (logic px)
  //      Win    ←0 ↑0 →230 ↓133 ¦ ↔230 ↕133 (logic px)
  //      dwmVis ←9 ↑0 →221 ↓124 ¦ ↔212 ↕124 (Phys px, scale 0.921739=212/230)
  //      ↑?? why are these also logical if "DWM Extended Frame Bounds are not adjusted for DPI"
  //      (physical from window spy is 345 = 230*1.5)
  // PER_MONITOR_AWARE_V2
}

void get_win_rect_size(HWND hWnd, POINT *lpptBdSz) {
  // SM_CXBORDER    	px	Window border
    //5  X          	  	↔ width                     ≝SM_CXEDGE for windows with the 3-D look
    //6  Y          	  	↕ height                    ≝SM_CYEDGE for windows with the 3-D look
  // SM_CXFIXEDFRAME	px	Frame around the perimeter of a window that has a caption but is not sizable
    //7  X          	  	↕ height horizontal border  ≝SM_CXDLGFRAME
    //8  Y          	  	↔ width  vertical   border  ≝SM_CYDLGFRAME
  // SM_CXSIZEFRAME 	px	Sizing border around the perimeter of a window that can be resized
    //32 X          	  	↔ width  horizontal border ≝SM_CXFRAME  (doc mistake, height of -horizontal?)
    //33 Y          	  	↕ height vertical   border ≝SM_CYFRAME
  // SM_CYCAPTION   	px	↕ height caption area
    //4

  UINT dpi = GetDpiForWindow(hWnd);
  const int wszBd_x       	= GetSystemMetricsForDpi(SM_CXBORDER    ,dpi); const int wszBd_y       	= GetSystemMetricsForDpi(SM_CYBORDER    ,dpi);
  const int wszFrame_Fix_x	= GetSystemMetricsForDpi(SM_CXFIXEDFRAME,dpi); const int wszFrame_Fix_y	= GetSystemMetricsForDpi(SM_CYFIXEDFRAME,dpi);
  const int wszFrame_x    	= GetSystemMetricsForDpi(SM_CXSIZEFRAME ,dpi); const int wszFrame_y    	= GetSystemMetricsForDpi(SM_CYSIZEFRAME ,dpi);
  const int wszTitle_y    	= GetSystemMetricsForDpi(SM_CYCAPTION ,dpi);

  // , OffT   	:= {x: winSzFrame_Xpx*2,y:0, w:-winSzFrame_Xpx*4 ,h:-winSzFrame_Ypx*2}	; has Title , move → by 1×, + Width by 2× and Height by 1× BorderOffset
  // , OffB   	:= {x:-winSzFrame_Xpx*2,y:0, w: winSzFrame_Xpx*4 ,h: winSzFrame_Ypx*2}	; Borderless, move ← by 1×, − Width by 2× and Height by 1× BorderOffset
  // , bOffset	:= 10                                                                 	; Border width needed to adjust WinPos
  // todo: remove ↑ and ↓log
  Wh_Log(L"Window sizes: border=↔%d¦↕%d frame_fix=↔%d¦↕%d frame=↔%d¦↕%d title=↕%d dpi=%d"
    ,wszBd_x,wszBd_y, wszFrame_Fix_x,wszFrame_Fix_y, wszFrame_x,wszFrame_y, wszTitle_y, dpi);
  // nondpi border=↔1¦↕1 frame_fix=↔3¦↕3 frame=↔5¦↕5
  //    dpi border=↔1¦↕1 frame_fix=↔3¦↕3 frame=↔5¦↕5 title=↕34 dpi=144
  // todo: why are these the same?
  lpptBdSz->x = wszFrame_x; lpptBdSz->y = wszFrame_y;
}

// todo
  // compare classes with user configured ones, not hardcoded
  // add a check whether our styles exist before removal
  // and whether they're missing before adding

using CreateWindowExW_t = decltype(&CreateWindowExW);  CreateWindowExW_t CreateWindowExW_Orig;
HWND WINAPI CreateWindowExW_Hook(
  DWORD dwExStyle,
  LPCWSTR lpClassName, LPCWSTR lpWindowName, /*?*/
  DWORD dwStyle  , int X,int Y, int nWidth,int nHeight,
  HWND hWndParent, HMENU hMenu, HINSTANCE hInstance,LPVOID lpParam) { /*?*/

  // ToDO: fails to remove WS_CAPTION 0x00C00000 unless we create a window and apply style after creation
    //??? is it because this is non-client area and requires handling DWM
    //but removing WS_SIZEBOX works without this hack
    //disable debug calculations and logs
  //dbg: if (((ULONG_PTR)lpClassName & ~(ULONG_PTR)0xffff) != 0) {Wh_Log(L"cls=%s", lpClassName);
  if ( ( ((ULONG_PTR)lpClassName & ~(ULONG_PTR)0xffff) != 0)
    && is_valid_class(lpClassName)
    ) {
    WCHAR      wszClassName[256];
    ZeroMemory(wszClassName,256);
    if (!GetClassNameW(hWndParent,wszClassName,256)) {wszClassName[0]=L'\0';};
    DWORD dwStyleP = GetWindowLongPtr(hWndParent, GWL_STYLE);
    DWORD ws_new = dwStyle & ~WS_CAPTION & ~WS_SIZEBOX; //~(WS_CAPTION | WS_SIZEBOX)
      // +: new = old |  wsΔ
      // -: new = old & ~wsΔ
      // ^: new = old ^  wsΔ
    Wh_Log(L"newW: ‘%s’ ws=%x→%x wsEx=%x win_n=%s ¦ parent ‘%s’ ws=%x"
      ,lpClassName, dwStyle,ws_new,dwExStyle, lpWindowName, wszClassName,dwStyleP); //hWndParent
    dwStyle = ws_new;
    HWND hWnd = CreateWindowExW_Orig(dwExStyle, lpClassName, lpWindowName,
      dwStyle, X,Y, nWidth,nHeight,
      hWndParent, hMenu, hInstance, lpParam);
    if (!is_valid_hWnd(hWnd)) {return hWnd;}

    RECT rc_W0 = {}; BOOL is_rc_W0 = GetWindowRect(hWnd,&rc_W0); const int w0  = rc_W0.right - rc_W0.left; const int h0  = rc_W0.bottom - rc_W0.top;
    RECT rc_C0 = {}; BOOL is_rc_C0 = GetClientRect(hWnd,&rc_C0); const int w0C = rc_C0.right - rc_C0.left; const int h0C = rc_C0.bottom - rc_C0.top;
    // TODO:
      // adjust position of window after removing the chrome elements
      // check if need to add/remove styles or they already exist
    DWORD ws_fact   = GetWindowLongPtrW(hWnd,GWL_STYLE  );
    DWORD wsEx_fact = GetWindowLongPtrW(hWnd,GWL_EXSTYLE);
    ws_new = ws_fact & ~WS_CAPTION & ~WS_SIZEBOX; //~(WS_CAPTION | WS_SIZEBOX)

    // Get visible window rect (without the invisible resize borders) before/after to adjust win position
    bool  is_repos = false;
    RECT          rc_V0	= {0,0,0,0};
    const bool is_rc_V0	= SUCCEEDED(DwmGetWindowAttribute(hWnd,DWMWA_EXTENDED_FRAME_BOUNDS,&rc_V0,sizeof(rc_V0)));
    const int wV0  = rc_V0.right - rc_V0.left; const int hV0  = rc_V0.bottom - rc_V0.top;
    // Wh_Log(L"rc_V0  ←%d ↑%d →%d ↓%d ¦ ↔%d ↕%d", rc_V0.left, rc_V0.top, rc_V0.right, rc_V0.bottom, wV0, hV0);

    print_win_rect_size(hWnd); //todo: del dbg
    SetWindowLongPtrW(hWnd,GWL_STYLE,ws_new);
    Wh_Log(L"setW: ws=%x→%x wsEx=%x→n/a", ws_fact, ws_new, wsEx_fact);
    print_win_rect_size(hWnd); //todo: del dbg

    RECT rc_W1={}; BOOL is_rc_W1=GetWindowRect(hWnd,&rc_W1); const int w1 =rc_W1.right - rc_W1.left; const int h1 =rc_W1.bottom - rc_W1.top;
    RECT rc_C1={}; BOOL is_rc_C1=GetClientRect(hWnd,&rc_C1); const int w1C=rc_C1.right - rc_C1.left; const int h1C=rc_C1.bottom - rc_C1.top;

    RECT          rc_V1	= {0,0,0,0};
    const bool is_rc_V1	= SUCCEEDED(DwmGetWindowAttribute(hWnd,DWMWA_EXTENDED_FRAME_BOUNDS,&rc_V1,sizeof(rc_V1)));
    const int wV1  = rc_V1.right - rc_V1.left; const int hV1  = rc_V1.bottom - rc_V1.top;
    // Wh_Log(L"rc_V1  ←%d ↑%d →%d ↓%d ¦ ↔%d ↕%d", rc_V1.left, rc_V1.top, rc_V1.right, rc_V1.bottom, wV1, hV1);
    RECT rc_new = {0,0,0,0};
    int mv_type = 1;
    if        (is_rc_V0 && is_rc_V1) {is_repos=true; rc_new = rc_V0; mv_type = 1; //Wh_Log(L"move using Visible rect");
    } else if (is_rc_W0 && is_rc_W1) {is_repos=true; rc_new = rc_W0; mv_type = 0; //Wh_Log(L"move using Visible+Invis rect (fallback)");
    }
    if (is_repos) {
      POINT ptBdSz;
      POINT *lpptBdSz = &ptBdSz;
      get_win_rect_size(hWnd, lpptBdSz);
      // OffT := {x: winSzFrame_Xpx*2,y:0, w:-winSzFrame_Xpx*4 ,h:-winSzFrame_Ypx*2}	; has Title , move → by 1×, + Width by 2× and Height by 1× BorderOffset
      // border=↔1¦↕1 frame_fix=↔3¦↕3 frame=↔5¦↕5 title=↕34 dpi=144
      //Offsets x y w h
      // RECT off_subl = {4,0,-4,-47}; // guess, there is no universal logic since apps can "restore" their window positions, e.g., "stagger" new windows a bit, thus messing up initial resizing in this hook
      UINT dpi = GetDpiForWindow(hWnd); const int h_title = GetSystemMetricsForDpi(SM_CYCAPTION,dpi);
      RECT off_subl = {(ptBdSz.x-1)-45, 45
        ,-                                (ptBdSz.x-1)
        ,-static_cast<LONG>(1.5*h_title - (ptBdSz.x-1))};
      const int x_new = rc_new.left                 + off_subl.left  ;//+ 1*(ptBdSz.x-1);
      const int y_new = rc_new.top                  + off_subl.top   ;//- 0;
      const int w_new	= rc_new.right  - rc_new.left + off_subl.right ;//- 1*(ptBdSz.x-1);
      const int h_new	= rc_new.bottom - rc_new.top  + off_subl.bottom;//- 1*(ptBdSz.y-1) - 1.5*h_title;
      Wh_Log(L"       ←%d Δ %d = %d", rc_new.left  , off_subl.left  , x_new);
      Wh_Log(L"       ↑%d Δ %d = %d", rc_new.top   , off_subl.top   , y_new);
      Wh_Log(L"       ↔%d Δ %d = %d", rc_new.right , off_subl.right , w_new);
      Wh_Log(L"       ↕%d Δ %d = %d", rc_new.bottom, off_subl.bottom, h_new);
      // Wh_Log(L"       ←%d       + 1*%dx = %d", rc_new.left  ,              ptBdSz.x, x_new);
      // Wh_Log(L"       ↑%d       + 1*%dx = %d", rc_new.left  ,              ptBdSz.x, x_new);
      // Wh_Log(L"      ↔→%d - ←%d - 1*%dx = %d", rc_new.right , rc_new.left, ptBdSz.x, w_new);
      // Wh_Log(L"      ↕↓%d - ↑%d - 1*%dy - ↕1.5*%dT = %d", rc_new.bottom, rc_new.top , ptBdSz.y, h_title, h_new);
      // todo:
        // Notepad ignores x/y
        // Sublime using rc_new gets it's +right+down offset which some apps use for multiple windows to avoid overlap (Notepad is better here)
      // both slightly shift window width due to visible border offset issues???
        // Likely Notepad restores window position to the old coords, but using full borders, including invis
        // Sublime position might only be due to +right+dow
        // w_new- 4 ? is this thin    2✗2 left+right        border size
        // h_new-47 ? is this caption+1✗2            bottom border size  (top part of caption? or ✗2)
          // 47-34=13
      MoveWindow(hWnd, x_new,y_new, w_new,h_new, TRUE); //repaint
      Wh_Log(L"WinΔ   ←%d ↑%d         ¦ ↔%d ↕%d mv_vis_rect?=%d", x_new,y_new, w_new,h_new, mv_type);
    }
    print_win_rect_size(hWnd);

    /*
    if (is_rc_W0 && is_rc_W1 && is_rc_C0 && is_rc_C1) {
      // Wh_Log(L"✓ got window rect preW=%d posW=%d preC=%d posC=%d", is_rc_W0,is_rc_W1, is_rc_C0,is_rc_C1);
      POINT	deltaW0; POINT deltaW1;
      deltaW0.x = rc_W0.right  - rc_W0.left; deltaW1.x = rc_W1.right  - rc_W1.left;
      deltaW0.y = rc_W0.bottom - rc_W0.top ; deltaW1.y = rc_W1.bottom - rc_W1.top ;
      POINT pt_diffC0; POINT pt_diffC1;
      pt_diffC0.x = rc_C0.right  - rc_C0.left; pt_diffC1.x = rc_C1.right  - rc_C1.left;
      pt_diffC0.y = rc_C0.bottom - rc_C0.top ; pt_diffC1.y = rc_C1.bottom - rc_C1.top ;

      Wh_Log(L"moveW ←%d:%d →%d:%d  ↑%d:%d ↓%d:%d"
        ,rc_W0.left  , rc_W1.left  , rc_W0.right , rc_W1.right
        ,rc_W0.top   , rc_W1.top   , rc_W0.bottom, rc_W1.bottom
      );
      Wh_Log(L"Δx%d:%d Δy%d:%d (pre:pos, window)" // for some reason combining with ↑ bugs, prevents window from showing up
        ,deltaW0.x, deltaW1.x
        ,deltaW0.y, deltaW1.y
      );
      Wh_Log(L"moveW ←%d:%d →%d:%d  ↑%d:%d ↓%d:%d"
        ,rc_C0.left  , rc_C1.left  , rc_C0.right , rc_C1.right
        ,rc_C0.top   , rc_C1.top   , rc_C0.bottom, rc_C1.bottom
      );
      Wh_Log(L"Δx%d:%d Δy%d:%d (pre:pos, client)" // for some reason combining with ↑ bugs, prevents window from showing up
        ,pt_diffC0.x, pt_diffC1.x
        ,pt_diffC0.y, pt_diffC1.y
      );
      // MoveWindow(hWnd,
      //   rc_W0.left, //X
      //   rc_W0.top , //Y
      //   deltaW0.x, //nWidth
      //   deltaW0.y, //nHeight
      //   TRUE //repaint
      // );
    } else {Wh_Log(L"✗ failed to get window rect preW=%d posW=%d preC=%d posC=%d", is_rc_W0,is_rc_W1, is_rc_C0,is_rc_C1);}
    */
    // todo: debug for DWM comparisons
    // ShowWindow(hWnd,SW_SHOW);
    // ShowWindow(hWnd,SW_SHOWNOACTIVATE);
    // print_win_rect_size(hWnd);

    return hWnd;
  } else {return CreateWindowExW_Orig(dwExStyle, lpClassName, lpWindowName, dwStyle, X,Y, nWidth,nHeight, hWndParent, hMenu, hInstance, lpParam);}
}


using MoveWindow_t = decltype(&MoveWindow);
MoveWindow_t MoveWindow_Orig;
BOOL WINAPI MoveWindow_Hook(HWND hWnd,
  int X     , int Y      ,
  int nWidth, int nHeight,
  BOOL bRepaint) {
  if (!g_is_init) {return MoveWindow_Orig(hWnd, X,Y, nWidth,nHeight, bRepaint);}
  WCHAR szCls   [256];
  if (GetClassNameW(hWnd,szCls,256)
    && (wcscmp(szCls,L"Notepad"        )==0
     || wcscmp(szCls,L"PX_WINDOW_CLASS")==0
     // || wcscmp(szCls,L"Edit"   )==0
     )
    && GetParent    (hWnd          )==NULL
    && GetWindow    (hWnd,GW_OWNER )==NULL) { // retrieved handle IDs specified window's owner window, if any
    HWND hWndParent = GetParent(hWnd);
    HWND hWndOwner  = GetWindow(hWnd,GW_OWNER);
    DWORD WStyle    = GetWindowLongPtrW(hWnd,GWL_STYLE  );
    Wh_Log(L"pre: ‘%sʼ ws=%x →%d ↑%d ↔%d ↕%d ID=%x parID=%x ownerID=%x", szCls,WStyle, X,Y, nWidth,nHeight, hWnd, hWndParent, hWndOwner);
  }
  return MoveWindow_Orig(hWnd, X,Y, nWidth,nHeight, bRepaint);
}

using SetWindowLongPtrW_t = decltype(&SetWindowLongPtrW);
SetWindowLongPtrW_t SetWindowLongPtrW_Orig;
LONG_PTR WINAPI SetWindowLongPtrW_Hook(HWND hWnd, int nIndex, LONG_PTR dwNewLong) {
  if (!g_is_init) {return SetWindowLongPtrW_Orig(hWnd, nIndex, dwNewLong);}
  // Debug
  // WCHAR szCls   [256];
  // // if (nIndex == GWL_STYLE) {
  // if ( GetClassNameW(hWnd,szCls,256)
  //   // && GetParent    (hWnd          )==NULL
  //   // && GetWindow    (hWnd,GW_OWNER )==NULL
  //   ) { // retrieved handle IDs specified window's owner window, if any
  //   HWND hWndParent = GetParent(hWnd);
  //   HWND hWndOwner  = GetWindow(hWnd,GW_OWNER);
  //   DWORD WStyle    = GetWindowLongPtrW(hWnd,GWL_STYLE  );
  //   Wh_Log(L"nInd=%d Cls=%s ws=%x replace=%x ID=%x parID=%x ownerID=%x", nIndex, szCls, WStyle, dwNewLong,hWnd, hWndParent, hWndOwner);
  // // }
  // }

  if (!(nIndex == GWL_STYLE)) {return SetWindowLongPtrW_Orig(hWnd, nIndex, dwNewLong);}
  // if (nIndex == GWL_STYLE) {
    // GWLP_WNDPROC   	- 4	new address for           window procedure
    // GWL_STYLE      	-16	new                       window style
    //                	   	!only 'Edit' of Notepad is captured this way, not the original Notepad main window
    // ???            	- 2	has 'Notepad', but unclear what it is, and also no effect, sometimes even fails to launch
    // GWL_EXSTYLE    	-20	new extended              window style
    // GWLP_HINSTANCE 	- 6	new application instance handle
    // GWLP_HWNDPARENT	- 8	new owner for a top-level window
    // GWLP_ID        	-12	new identifier of child   window. Window cannot be a top-level window.
    // GWLP_USERDATA  	-21	user data associated with window. This data is intended for use by the application that created window. Its value is initially zero.
    // DWLP_MSGRESULT 	0  	return value of a message processed in the dialog box procedure
    // DWLP_DLGPROC   	DWLP_MSGRESULT + sizeof(LRESULT) new pointer to the dialog box procedure
    // DWLP_USER      	DWLP_DLGPROC   + sizeof(DLGPROC) new extra information that is private to the application, such as handles or pointers
    WCHAR szCls   [256];
    // WCHAR szClsPar[256];

    // TODO: limit this to WIndow creation and adjustment, not subsequent calls so that you can overide the wtyl
    // style after it's created
    // if (GetClassNameW(hWnd,szCls,256) && wcscmp(szCls,L"PX_WINDOW_CLASS")==0) {
    if (GetClassNameW(hWnd,szCls,256)
      && (wcscmp(szCls,L"Notepad"        )==0
       || wcscmp(szCls,L"PX_WINDOW_CLASS")==0
       // || wcscmp(szCls,L"Edit"   )==0
       )
      && GetParent    (hWnd          )==NULL
      && GetWindow    (hWnd,GW_OWNER )==NULL) { // retrieved handle IDs specified window's owner window, if any
      HWND hWndParent = GetParent(hWnd);
      HWND hWndOwner  = GetWindow(hWnd,GW_OWNER);
      DWORD WStyle    = GetWindowLongPtrW(hWnd,GWL_STYLE  );
      Wh_Log(L"pre: i=%d ‘%sʼ ws=%x replace=%x ID=%x parID=%x ownerID=%x", nIndex, szCls, WStyle, dwNewLong,hWnd, hWndParent, hWndOwner);
      // DWORD WStyle_mod = WStyle & ~WS_CAPTION & ~WS_SIZEBOX;
      // dwNewLong &= ~WS_CAPTION & ~WS_SIZEBOX;
      // if ((WStyle & WS_CAPTION)
      //   ||(WStyle & WS_SIZEBOX)) {
        // ↓↓↓ ∞ loop!!!
        // SetWindowLongW(hWnd, GWL_STYLE, WStyle & ~WS_CAPTION & ~WS_SIZEBOX);
        // SetWindowPos  (hWnd, NULL, 0, 0, 0, 0,
        //   SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
        // Wh_Log(L"pos: ws=%x replace=%x", WStyle_mod, dwNewLong);
      // }
    }
    // if (GetClassNameW(hWnd,szCls,256)
    //   && (wcscmp(szCls,L"Notepad"        )==0
    //    || wcscmp(szCls,L"PX_WINDOW_CLASS")==0
    //    // || wcscmp(szCls,L"Edit"   )==0
    //    )
    //   && GetWindow(hWnd,GW_OWNER) == NULL // retrieved handle IDs specified window's owner window, if any
    //   ) {
    //   HWND hWndParent = GetParent(hWnd);
    //   // if (hWndParent && GetClassNameW(hWndParent,szClsPar,256) && wcscmp(szClsPar,L"#32770")==0) {
    //     DWORD WStyle    = GetWindowLongPtrW(hWnd, GWL_STYLE  );
    //     DWORD WStyle_Ex = GetWindowLongPtrW(hWnd, GWL_EXSTYLE);
    //     Wh_Log(L"pre: cls=%s ws=%x wsEx=%x wID=%d", szCls, WStyle, WStyle_Ex, hWnd);
    //     if ((WStyle & WS_CAPTION)
    //       ||(WStyle & WS_SIZEBOX)) {
    //       SetWindowLongW(hWnd, GWL_STYLE, WStyle & ~WS_CAPTION & ~WS_SIZEBOX);
    //       SetWindowPos  (hWnd, NULL, 0, 0, 0, 0,
    //         SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
    //       Wh_Log(L"pos: ws=%x winID=%d", WStyle, hWnd);
    //     }
    //     // if (!(WStyle_Ex & WS_EX_CLIENTEDGE)) {
    //     //   SetWindowLongW(hWnd, GWL_EXSTYLE, WStyle_Ex | WS_EX_CLIENTEDGE);
    //     //   SetWindowPos  (hWnd, NULL, 0, 0, 0, 0,
    //     //     SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
    //     // }
    //   // }
    //   dwNewLong &= ~WS_CAPTION & ~WS_SIZEBOX;
    // }
  // }
  return SetWindowLongPtrW_Orig(hWnd, nIndex, dwNewLong);
}

using ShowWindow_t = decltype(&ShowWindow);
static ShowWindow_t ShowWindow_Orig = nullptr;
BOOL WINAPI ShowWindow_Hook(HWND hWnd, int nCmdShow) { // from center-new-windows
  if (!g_is_init) {return ShowWindow_Orig(hWnd, nCmdShow);}
  if (g_inHook  ) {return ShowWindow_Orig(hWnd, nCmdShow);}

  WCHAR szCls   [256];
  if (GetClassNameW(hWnd,szCls,256)
    && (wcscmp(szCls,L"Notepad"        )==0
     || wcscmp(szCls,L"PX_WINDOW_CLASS")==0
     // || wcscmp(szCls,L"Edit"   )==0
     )
    && GetParent    (hWnd          )==NULL
    && GetWindow    (hWnd,GW_OWNER )==NULL) { // retrieved handle IDs specified window's owner window, if any
    HWND hWndParent = GetParent(hWnd);
    HWND hWndOwner  = GetWindow(hWnd,GW_OWNER);
    DWORD WStyle    = GetWindowLongPtrW(hWnd,GWL_STYLE  );
    Wh_Log(L"⭚ShowW: ‘%sʼ ws=%x Cmd=%d ID=%x parID=%x ownerID=%x", szCls,WStyle, nCmdShow, hWnd, hWndParent, hWndOwner);
    print_win_rect_size(hWnd); //todo: del dbg
  }

  /*
  // ── UWP frame path ───────────────────────────────────────────────
  if (!IsWindowVisible(hWnd) && IsAppFrame(hWnd) &&
    (nCmdShow == SW_SHOW           || nCmdShow == SW_SHOWNORMAL ||
     nCmdShow == SW_SHOWNOACTIVATE || nCmdShow == SW_SHOWDEFAULT))
  {
    bool uwpEnabled;
    {AcquireSRWLockShared(&g_srw); uwpEnabled = g_settings.centerUWP; ReleaseSRWLockShared(&g_srw);}

    if (uwpEnabled && !UwpFindFrame(hWnd)) { g_inHook = true;
      BOOL ret = ShowWindow_Orig(hWnd, nCmdShow);

      if (!UwpFindFrame(hWnd)) {
        RECT rc = {};
        GetWindowRect(hWnd, &rc);
        int w = rc.right  - rc.left;
        int h = rc.bottom - rc.top;

        if ( w >= 200
          && h >= 200) {
          if (!IsFrameMaximized(hWnd)) {
            UwpTrackedFrame* tf = UwpAllocFrame(hWnd);
            if (tf) CenterFrameUWP(hWnd, tf);
          }
        } else {
          SetTimer(hWnd, 0xCF01,  50, UwpCenterTimerProc);
          SetTimer(hWnd, 0xCF02, 150, UwpCenterTimerProc);
          SetTimer(hWnd, 0xCF03, 300, UwpCenterTimerProc);
          SetTimer(hWnd, 0xCF04, 500, UwpCenterTimerProc);
        }
      }
      g_inHook = false;
      return ret;
    }
  }
  */

  // ── Regular path: nCmdShow filter ─────────────────────────────────
  switch (nCmdShow) {
    case SW_SHOW  : case SW_SHOWNORMAL: case SW_SHOWDEFAULT:
    case SW_SHOWNA: case SW_RESTORE:
      break;
    default:
      goto call_original;
  }

  if (IsWindowVisible(hWnd)) goto call_original;
  { // ── Slow path ─────────────────────────────────────────────────────
    /*
    Settings s = GetSettingsSnapshot();
    wchar_t dlgClass[256] = {};
    GetClassNameW(hWnd, dlgClass, 256);

    // ── Dialog path ───────────────────────────────────────────────
    if (s.centerDialogs &&
      IsTopLevelDialogWindow(hWnd,    dlgClass) &&
      !IsBlocklisted(        hWnd, s, dlgClass))
    {HWND dlgOwner = GetWindow(hWnd, GW_OWNER);
      if (dlgOwner) {
        wchar_t ownerClass[16] = {};
        GetClassNameW(dlgOwner, ownerClass, 16);
        if (wcscmp(ownerClass, L"#32770") == 0) goto call_original;
      }
      g_inHook = true;
      BOOL result = ShowWindow_Orig(hWnd, nCmdShow);
      CenterWindowWithGrace(hWnd);
      g_inHook = false;
      return result;
    }
    */

    /*
    // ── Regular window path ───────────────────────────────────────
    if (ShouldHandleWindow(hWnd, s, dlgClass)) {
      const bool alreadyCentered = GetProp(hWnd, reinterpret_cast<LPCWSTR>(g_centeredAtom)) != nullptr;
      if       (!alreadyCentered)  SetProp(hWnd, reinterpret_cast<LPCWSTR>(g_centeredAtom), reinterpret_cast<HANDLE>(1));

      g_inHook = true;

      if (s.fadeTrickEnabled) {
        DWORD origExStyle = static_cast<DWORD>(GetWindowLong(hWnd, GWL_EXSTYLE));
        bool wasLayered = (origExStyle & WS_EX_LAYERED) != 0;
        BYTE origAlpha  = 255;
        bool fadeApplied = false;

        if (!wasLayered) {
          SetWindowLong(             hWnd, GWL_EXSTYLE, origExStyle | WS_EX_LAYERED);
          SetLayeredWindowAttributes(hWnd, 0, 0, LWA_ALPHA);
          fadeApplied = true;
        } else {
          COLORREF key = 0; DWORD flags = 0;
          if (GetLayeredWindowAttributes(hWnd, &key, &origAlpha, &flags)) {
            SetLayeredWindowAttributes(  hWnd, 0, 0, LWA_ALPHA);
            fadeApplied = true;
          }
        }

        BOOL result = ShowWindow_Orig(hWnd, nCmdShow);
        if (!alreadyCentered) {ResizeWindow(         hWnd, s);}
        if (!alreadyCentered)	{CenterWindowWithGrace(hWnd   );
        } else               	{CenterWindow(         hWnd   );}

        if (fadeApplied) {
          auto* d = new (std::nothrow) FadeRestoreData{
            hWnd, origExStyle, origAlpha,
            static_cast<DWORD>(s.fadeDelayMs)
          };
          if (d) {
            HANDLE thread = CreateThread(nullptr, 0,
              FadeRestoreThread, d, 0, nullptr);
            if (thread) CloseHandle(thread);
            else {
              if (wasLayered) SetLayeredWindowAttributes(hWnd, 0, origAlpha, LWA_ALPHA);
              else SetWindowLong(hWnd, GWL_EXSTYLE, origExStyle);
              delete d;
            }
          } else {
            if (wasLayered) SetLayeredWindowAttributes(hWnd, 0, origAlpha, LWA_ALPHA);
            else SetWindowLong(hWnd, GWL_EXSTYLE, origExStyle);
          }
        }
        g_inHook = false;
        return result;
      } else {
        if (!alreadyCentered)  ResizeWindow(         hWnd, s);
        if (!alreadyCentered)	{CenterWindowWithGrace(hWnd   );
        } else               	{CenterWindow(         hWnd   );}
        g_inHook = false;
      }
    }
    */
  }
call_original:
  return ShowWindow_Orig(hWnd, nCmdShow);
}

using SetWindowPos_t = decltype(&SetWindowPos);
static SetWindowPos_t SetWindowPos_Orig = nullptr;
BOOL WINAPI SetWindowPos_Hook(HWND hWnd, HWND hWndInsertAfter,
  int X,int Y, int cx,int cy, UINT uFlags) {
  if (!g_is_init) {return SetWindowPos_Orig(hWnd, hWndInsertAfter, X, Y, cx, cy, uFlags);}
  // if (g_inHook  ) {return SetWindowPos_Orig(hWnd, hWndInsertAfter, X, Y, cx, cy, uFlags);}

  WCHAR szCls   [256];
  if (GetClassNameW(hWnd,szCls,256)
    && (wcscmp(szCls,L"Notepad"        )==0
     || wcscmp(szCls,L"PX_WINDOW_CLASS")==0
     // || wcscmp(szCls,L"Edit"   )==0
     )
    && GetParent    (hWnd          )==NULL
    && GetWindow    (hWnd,GW_OWNER )==NULL) { // retrieved handle IDs specified window's owner window, if any
    HWND hWndParent = GetParent(hWnd);
    HWND hWndOwner  = GetWindow(hWnd,GW_OWNER);
    DWORD WStyle    = GetWindowLongPtrW(hWnd,GWL_STYLE  );
    Wh_Log(L"⭚SetWinPos: ‘%sʼ ws=%x →%d ↑%d ↔%d ↕%d ⚐%x ¦ ID=%x parID=%x ownerID=%x", szCls,WStyle, X,Y, cx,cy, uFlags, hWnd, hWndParent, hWndOwner);
    print_win_rect_size(hWnd); //todo: del dbg
  }
  return SetWindowPos_Orig(hWnd, hWndInsertAfter, X, Y, cx, cy, uFlags);
}
/*todo: print flags
Name              	Val 	Meaning
.                 	0xHx	.
SWP_NOSIZE        	   1	Retains current size     (ignore cx cy           parameters)
SWP_NOMOVE        	   2	Retains current position (ignore  X  Y           parameters)
SWP_NOZORDER      	   4	Retains current Z order  (ignore hWndInsertAfter parameter )
SWP_NOREDRAW      	   8	Does not redraw changes . If     set, no repainting of any kind occurs. This applies to the client area, the nonclient area (including the title bar and scroll bars), and any part of the parent window uncovered as a result of window being moved. When set, the application must explicitly invalidate or redraw any parts of window and parent window that need redrawing.
SWP_NOACTIVATE    	  1 	Does not activate window. If not set, window is activated and moved to the top of either the topmost or non-topmost group (depending on the setting of the hWndInsertAfter parameter)
SWP_DRAWFRAME     	  2 	Draws a frame (defined in window's class description) around window.
SWP_FRAMECHANGED  	  2 	Applies new frame styles set using the SetWindowLong function. Sends a WM_NCCALCSIZE message to window, even if window's size is not being changed. If this flag is not specified, WM_NCCALCSIZE is sent only when window's size is being changed.
SWP_SHOWWINDOW    	  4 	Display window
SWP_HIDEWINDOW    	  8 	Hides   window
SWP_NOCOPYBITS    	 1  	Discards the entire contents of the client area. If not specified, the valid contents of the client area are saved and copied back into the client area after window is sized or repositioned.
SWP_NOOWNERZORDER 	 2  	Doesn't change the owner window's position in Z order. ≝SWP_NOREPOSITION
SWP_NOSENDCHANGING	 4  	Prevent window from receiving the WM_WINDOWPOSCHANGING message.
SWP_DEFERERASE    	2   	Prevent generation of the WM_SYNCPAINT message
SWP_ASYNCWINDOWPOS	4   	If the calling thread and the thread that owns window are attached to different input queues, the system posts the request to the thread that owns window. This prevents the calling thread from blocking its execution while other threads process the request.
*/

BOOL Wh_ModInit(void) {
  Wh_SetFunctionHook((void*)CreateWindowExW, (void*)CreateWindowExW_Hook, (void**)&CreateWindowExW_Orig);
  Wh_SetFunctionHook((void*)MoveWindow     , (void*)MoveWindow_Hook     , (void**)&MoveWindow_Orig     );
  Wh_SetFunctionHook((void*)ShowWindow     , (void*)ShowWindow_Hook     , (void**)&ShowWindow_Orig     );
  Wh_SetFunctionHook((void*)SetWindowPos   , (void*)SetWindowPos_Hook   , (void**)&SetWindowPos_Orig   );
  // Wh_SetFunctionHook((void*)SetWindowLongPtrW, (void*)SetWindowLongPtrW_Hook, (void**)&SetWindowLongPtrW_Orig);
  // Wh_SetFunctionHook((void*)SetWindowLongW   , (void*)SetWindowLongW_Hook   , (void**)&SetWindowLongW_Orig);
  g_is_init = TRUE;
  return TRUE;
}
