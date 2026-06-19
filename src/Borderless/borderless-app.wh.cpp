// ==WindhawkMod==
// @id              window-borderless-app
// @name            Window Borderless
// @description     Adds 3D border (WS_EX_CLIENTEDGE style) to some windows to look better in Classic theme.
// @version         1.5.0
// @author          Anixx
// @github          https://github.com/Anixx
// @include         *
// ==/WindhawkMod==

// ==WindhawkModReadme==
/*...*/
// ==/WindhawkModReadme==

// WS_Borderless := WS_CAPTION | WS_SIZEBOX ; BitwiseOR (logical inclusive OR)
  // WS_SIZEBOX 0x00040000L
  // WS_CAPTION 0x00C00000L
  // https://learn.microsoft.com/en-us/windows/win32/winmsg/window-styles

// Global state
BOOL g_is_init = FALSE;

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

    RECT rcW_pre = {}; RECT rcC_pre = {};
    BOOL got_rcW_pre = GetWindowRect(hWnd, &rcW_pre);
    BOOL got_rcC_pre = GetClientRect(hWnd, &rcC_pre);

    // TODO:
      // adjust position of the window after removing the chrome elements
      // check if need to add/remove styles or they already exist
    DWORD ws_fact   = GetWindowLongPtrW(hWnd,GWL_STYLE  );
    DWORD wsEx_fact = GetWindowLongPtrW(hWnd,GWL_EXSTYLE);
    ws_new = ws_fact & ~WS_CAPTION & ~WS_SIZEBOX; //~(WS_CAPTION | WS_SIZEBOX)
    SetWindowLongPtrW(hWnd,GWL_STYLE,ws_new);
    Wh_Log(L"setW: ws=%x→%x wsEx=%x→n/a", ws_fact, ws_new, wsEx_fact);

    RECT rcW_pos = {}; RECT rcC_pos = {};
    BOOL got_rcW_pos = GetWindowRect(hWnd, &rcW_pos);
    BOOL got_rcC_pos = GetClientRect(hWnd, &rcC_pos);

    if (got_rcW_pre && got_rcW_pos && got_rcC_pre && got_rcC_pos) {
      // Wh_Log(L"✓ got window rect preW=%d posW=%d preC=%d posC=%d", got_rcW_pre,got_rcW_pos, got_rcC_pre,got_rcC_pos);
      POINT pt_diffW_pre; POINT pt_diffW_pos;
      pt_diffW_pre.x = rcW_pre.right  - rcW_pre.left;
      pt_diffW_pos.x = rcW_pos.right  - rcW_pos.left;
      pt_diffW_pre.y = rcW_pre.bottom - rcW_pre.top ;
      pt_diffW_pos.y = rcW_pos.bottom - rcW_pos.top ;
      POINT pt_diffC_pre; POINT pt_diffC_pos;
      pt_diffC_pre.x = rcC_pre.right  - rcC_pre.left;
      pt_diffC_pos.x = rcC_pos.right  - rcC_pos.left;
      pt_diffC_pre.y = rcC_pre.bottom - rcC_pre.top ;
      pt_diffC_pos.y = rcC_pos.bottom - rcC_pos.top ;

      Wh_Log(L"moveW ←%d:%d →%d:%d  ↑%d:%d ↓%d:%d"
        ,rcW_pre.left  , rcW_pos.left  , rcW_pre.right , rcW_pos.right
        ,rcW_pre.top   , rcW_pos.top   , rcW_pre.bottom, rcW_pos.bottom
      );
      Wh_Log(L"Δx%d:%d Δy%d:%d (pre:pos, window)" // for some reason combining with ↑ bugs, prevents window from showing up
        ,pt_diffW_pre.x, pt_diffW_pos.x
        ,pt_diffW_pre.y, pt_diffW_pos.y
      );
      Wh_Log(L"moveW ←%d:%d →%d:%d  ↑%d:%d ↓%d:%d"
        ,rcC_pre.left  , rcC_pos.left  , rcC_pre.right , rcC_pos.right
        ,rcC_pre.top   , rcC_pos.top   , rcC_pre.bottom, rcC_pos.bottom
      );
      Wh_Log(L"Δx%d:%d Δy%d:%d (pre:pos, client)" // for some reason combining with ↑ bugs, prevents window from showing up
        ,pt_diffC_pre.x, pt_diffC_pos.x
        ,pt_diffC_pre.y, pt_diffC_pos.y
      );
      MoveWindow(hWnd,
        rcW_pre.left, //X
        rcW_pre.top , //Y
        pt_diffW_pre.x, //nWidth
        pt_diffW_pre.y, //nHeight
        TRUE //repaint
      );
    } else {Wh_Log(L"✗ failed to get window rect preW=%d posW=%d preC=%d posC=%d", got_rcW_pre,got_rcW_pos, got_rcC_pre,got_rcC_pos);}

    return hWnd;
  } else {return CreateWindowExW_Orig(dwExStyle, lpClassName, lpWindowName, dwStyle, X,Y, nWidth,nHeight, hWndParent, hMenu, hInstance, lpParam);}
}

BOOL Wh_ModInit(void) {
  Wh_SetFunctionHook((void*)CreateWindowExW  , (void*)CreateWindowExW_Hook  , (void**)&CreateWindowExW_Orig  );
  // Wh_SetFunctionHook((void*)SetWindowLongPtrW, (void*)SetWindowLongPtrW_Hook, (void**)&SetWindowLongPtrW_Orig);
  // Wh_SetFunctionHook((void*)SetWindowLongW   , (void*)SetWindowLongW_Hook   , (void**)&SetWindowLongW_Orig);
  g_is_init = TRUE;
  return TRUE;
}
