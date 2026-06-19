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

using CreateWindowExW_t = decltype(&CreateWindowExW);
CreateWindowExW_t CreateWindowExW_Orig;
HWND WINAPI CreateWindowExW_Hook(DWORD dwExStyle, LPCWSTR lpClassName, LPCWSTR lpWindowName,
  DWORD dwStyle, int X,int Y, int nWidth,int nHeight, HWND hWndParent, HMENU hMenu, HINSTANCE hInstance,LPVOID lpParam) {
  WCHAR      wszClassName[256];
  ZeroMemory(wszClassName,256);

  // fails to remove WS_CAPTION 0x00C00000
  // is it because this is non-client area and requires handling DWM???
  // Classic Notepad
  if ( (((ULONG_PTR)lpClassName & ~(ULONG_PTR)0xffff) != 0)
    &&      !wcscmp(lpClassName, L"Edit")
    ) {
    // GetClassNameW(hWndParent, wszClassName, 256);
    // // if (!wcscmp(wszClassName, L"Notepad")) {dwStyle |= ~WS_SIZEBOX;dwStyle |= ~WS_CAPTION;}
    // Wh_Log(L"CreateWindowExW: class=%s cls=%s win=%s", lpClassName, wszClassName, lpWindowName);
    // // class=Edit cls=Notepad
    // Wh_Log(L"pre: dwStyle=%d dwExStyle=%d", dwStyle, dwExStyle);
    // if (!wcscmp(wszClassName, L"Notepad")) {dwStyle   &= ~WS_CAPTION;}
    // if (!wcscmp(wszClassName, L"Notepad")) {dwExStyle |= WS_EX_CLIENTEDGE;}
    // Wh_Log(L"pos: dwStyle=%d dwExStyle=%d", dwStyle, dwExStyle);
    // DWORD dwStyleP = GetWindowLongPtr(hWndParent, GWL_STYLE);
    // Wh_Log(L"pos: parent dwStyleP=%d", dwStyleP);
  }
    // 0x8+0x4+0x2+0x1 =f
    // 0x___8____L WS_SYSMENU
    // 0x___4____L WS_SIZEBOX ≝ WS_THICKFRAME
    // 0x___2____L WS_MINIMIZEBOX  also WS_GROUP
    // 0x___1____L WS_MAXIMIZEBOX
    //∑0x___f____L WS_TILEDWINDOW
    // WS_TILEDWINDOW (WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX) The window is an overlapped window. Same as the WS_OVERLAPPEDWINDOW
    // 0x00000000L WS_OVERLAPPED ≝ WS_TILED The window is an overlapped window. An overlapped window has a title bar and a border. Same as the WS_TILED style.

    // 0x_4cf____ parent
    // 0x__C_____L WS_CAPTION
    // 0x_4______L WS_CLIPSIBLINGS
    // 0x4_______L WS_CHILD
    // 0x  cb0000
    //     cf0000 →
    //    40b0000
    //    4cf0000 Notepad_test, but why caption if it doesn't have it???
  // auto borderlessStyle = WS_SYSMENU | WS_MAXIMIZEBOX | WS_MINIMIZEBOX | WS_VISIBLE | WS_SIZEBOX | WS_TILEDWINDOW;
  // 282001408 0x10cf0000
  DWORD Notepad_def = WS_OVERLAPPED //+ 0✓
    | WS_TABSTOP    	//
    | WS_MAXIMIZEBOX	//+ 1
    | WS_MINIMIZEBOX	//+ 2
    | WS_GROUP      	//
    | WS_THICKFRAME 	//+ 4
    | WS_SYSMENU    	//+ 8
    | WS_DLGFRAME   	//
    | WS_BORDER     	//
    | WS_CAPTION    	//✓
    | WS_OVERLAPPEDWINDOW
    | WS_CLIPSIBLINGS
    | WS_VISIBLE // results in the initial pre-positioned window becoming visible
    ; // 0x14cf0000
  DWORD NP_def_mod;
  NP_def_mod  = Notepad_def  & ~WS_THICKFRAME & ~WS_CAPTION ;// & ~WS_VISIBLE ; //
  // 40b0000 ≝mod
  if ( (((ULONG_PTR)lpClassName & ~(ULONG_PTR)0xffff) != 0)
    &&     (!wcscmp(lpClassName, L"Notepad"        )
    ||      !wcscmp(lpClassName, L"PX_WINDOW_CLASS")) //sublime text
    // TODO: issue: caption not removed
    ) {
    GetClassNameW(hWndParent, wszClassName, 256);
    Wh_Log(L"CreateWindowExW: cls=%s cls_par=%s win_n=%s", lpClassName, wszClassName, lpWindowName);
    Wh_Log(L"pre: dwStyle=%x dwExStyle=%x", dwStyle, dwExStyle);
    //dwStyle   &= ~WS_CAPTION & ~WS_SIZEBOX 	;//13565952 →      720896  0x   b0000
    //dwStyle   &= ~(WS_CAPTION | WS_SIZEBOX)	;//13565952 →      720896  0x   b0000
    dwStyle = NP_def_mod;
    Wh_Log(L"NP: ≝%x ≝mod=%x", Notepad_def, NP_def_mod);

    Wh_Log(L"pos: dwStyle=%x dwExStyle=%x", dwStyle, dwExStyle);
    DWORD dwStyleP = GetWindowLongPtr(hWndParent, GWL_STYLE);
    Wh_Log(L"pos: parent dwStyleP=%x hWndParent=%d", dwStyleP, hWndParent);
  }
  // AHK
  // case '+': new_style = orig_style |  style_change; break;
  // case '-': new_style = orig_style & ~style_change; break;
  // case '^': new_style = orig_style ^  style_change; break;

  return CreateWindowExW_Orig(dwExStyle, lpClassName, lpWindowName,
    dwStyle, X, Y, nWidth, nHeight,
    hWndParent, hMenu, hInstance, lpParam);
}

BOOL Wh_ModInit(void) {
  Wh_SetFunctionHook((void*)CreateWindowExW  , (void*)CreateWindowExW_Hook  , (void**)&CreateWindowExW_Orig  );
  return TRUE;
}
