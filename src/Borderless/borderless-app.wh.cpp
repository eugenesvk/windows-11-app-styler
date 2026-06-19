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
// HWND g_hHostWnd = NULL;
BOOL g_is_init = FALSE;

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

  // auto borderlessStyle = WS_SYSMENU | WS_MAXIMIZEBOX | WS_MINIMIZEBOX | WS_VISIBLE | WS_SIZEBOX | WS_TILEDWINDOW;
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
  // NP_def_mod  = Notepad_def & ~WS_THICKFRAME & ~WS_CAPTION & ~WS_VISIBLE ; //
  NP_def_mod  = Notepad_def & ~WS_VISIBLE ; // TODO test
  // 40b0000 ≝mod
  if ( (((ULONG_PTR)lpClassName & ~(ULONG_PTR)0xffff) != 0)
    &&     (!wcscmp(lpClassName, L"Notepad"        )
    ||      !wcscmp(lpClassName, L"PX_WINDOW_CLASS")) //sublime text
    // TODO: issue: caption not removed
    ) {
    GetClassNameW(hWndParent, wszClassName, 256);
    // Wh_Log(L"pre: ws=%x wsEx=%x cls=%s cls_par=%s win_n=%s ", dwStyle, dwExStyle, lpClassName, wszClassName, lpWindowName);
    //dwStyle   &= ~WS_CAPTION & ~WS_SIZEBOX 	;//13565952 →      720896  0x   b0000
    //dwStyle   &= ~(WS_CAPTION | WS_SIZEBOX)	;//13565952 →      720896  0x   b0000
    dwStyle = NP_def_mod;
    // Wh_Log(L"pre: ws=%x wsEx=%x cls=%s cls_par=%s win_n=%s ", dwStyle, dwExStyle);
    // DWORD dwStyleP = GetWindowLongPtr(hWndParent, GWL_STYLE);
    // Wh_Log(L"pos: parent dwStyleP=%x hWndParent=%d", dwStyleP, hWndParent);
  }
  // +: new = old |  wsΔ
  // -: new = old & ~wsΔ
  // ^: new = old ^  wsΔ

  HWND hWnd = CreateWindowExW_Orig(dwExStyle, lpClassName, lpWindowName,
    dwStyle, X,Y, nWidth,nHeight,
    hWndParent, hMenu, hInstance, lpParam);
  if ((((ULONG_PTR)lpClassName & ~(ULONG_PTR)0xffff) != 0)
    && !wcscmp(lpClassName,L"Notepad")) {
    //  SetWindowLongPtrW(hWnd,GWL_STYLE,GetWindowLongPtrW(hWnd,GWL_STYLE) & ~WS_CAPTION & ~WS_SIZEBOX);
    // Wh_Log(L"pos win creation: dwStyle=%x dwExStyle=%x", dwStyle, dwExStyle);
  }

  return hWnd;
}


// TODO: for some reason changning a style here doesn't help, it's n
// Seems like creating a window without a style isn't enough, a style is re-set after creation?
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

  // if (nIndex == -2) {
    // GWLP_WNDPROC   	- 4	new address for           window procedure
    // GWL_STYLE      	-16	new                       window style
    //                	   	!only 'Edit' of Notepad is captured this way, not the original Notepad main window
    // ???            	- 2	has 'Notepad', but unclear what it is, and also no effect, sometimes even fails to launch
    // GWL_EXSTYLE    	-20	new extended              window style
    // GWLP_HINSTANCE 	- 6	new application instance handle
    // GWLP_HWNDPARENT	- 8	new owner for a top-level window
    // GWLP_ID        	-12	new identifier of child   window. Window cannot be a top-level window.
    // GWLP_USERDATA  	-21	user data associated with window. This data is intended for use by the application that created the window. Its value is initially zero.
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
       || wcscmp(szCls,L"Edit"   )==0
       )
      && GetParent    (hWnd          )==NULL
      && GetWindow    (hWnd,GW_OWNER )==NULL) { // retrieved handle IDs specified window's owner window, if any
      HWND hWndParent = GetParent(hWnd);
      HWND hWndOwner  = GetWindow(hWnd,GW_OWNER);
      DWORD WStyle    = GetWindowLongPtrW(hWnd,GWL_STYLE  );
      Wh_Log(L"pre: i=%d ‘%sʼ ws=%x replace=%x ID=%x parID=%x ownerID=%x", nIndex, szCls, WStyle, dwNewLong,hWnd, hWndParent, hWndOwner);
      DWORD WStyle_mod = WStyle & ~WS_CAPTION & ~WS_SIZEBOX;
      dwNewLong &= ~WS_CAPTION & ~WS_SIZEBOX;
      // if ((WStyle & WS_CAPTION)
      //   ||(WStyle & WS_SIZEBOX)) {
        // ↓↓↓ ∞ loop!!!
        // SetWindowLongW(hWnd, GWL_STYLE, WStyle & ~WS_CAPTION & ~WS_SIZEBOX);
        // SetWindowPos  (hWnd, NULL, 0, 0, 0, 0,
        //   SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
        Wh_Log(L"pos: ws=%x replace=%x", WStyle_mod, dwNewLong);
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

// using SetWindowLongW_t = decltype(&SetWindowLongW);
// SetWindowLongW_t SetWindowLongW_Orig;
// LONG_PTR WINAPI SetWindowLongW_Hook(HWND hWnd, int nIndex, LONG_PTR dwNewLong) {
//   if (nIndex == GWLP_WNDPROC) {
//     WCHAR szCls   [256];
//     WCHAR szClsPar[256];
//     if (GetClassNameW(hWnd,szCls,256)) {
//       HWND hWndParent = GetParent(hWnd);
//       DWORD WStyle    = GetWindowLongPtrW(hWnd, GWL_STYLE  );
//       Wh_Log(L"pre: szCls=%s ws=%x winID=%d parID=%d", szCls, WStyle, hWnd, hWndParent);
//       DWORD WStyle_mod = WStyle & ~WS_CAPTION & ~WS_SIZEBOX;
//       // if ((WStyle & WS_CAPTION)
//       //   ||(WStyle & WS_SIZEBOX)) {
//         SetWindowLongW(hWnd, GWL_STYLE, WStyle & ~WS_CAPTION & ~WS_SIZEBOX);
//         SetWindowPos  (hWnd, NULL, 0, 0, 0, 0,
//           SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
//         Wh_Log(L"pos: ws=%x winID=%d", WStyle_mod, hWnd);
//       // }
//     }
//     if (GetClassNameW(hWnd,szCls,256)
//       && (wcscmp(szCls,L"Notepad")==0
//        || wcscmp(szCls,L"Edit"   )==0)
//       ) {
//       HWND hWndParent = GetParent(hWnd);
//       Wh_Log(L"pre: szCls=%s winID=%d", szCls, hWnd);
//       // if (hWndParent && GetClassNameW(hWndParent,szClsPar,256) && wcscmp(szClsPar,L"#32770")==0) {
//         DWORD WStyle    = GetWindowLongPtrW(hWnd, GWL_STYLE  );
//         DWORD WStyle_Ex = GetWindowLongPtrW(hWnd, GWL_EXSTYLE);
//         if ((WStyle & WS_CAPTION)
//           ||(WStyle & WS_SIZEBOX)) {
//           SetWindowLongW(hWnd, GWL_STYLE, WStyle & ~WS_CAPTION & ~WS_SIZEBOX);
//           SetWindowPos  (hWnd, NULL, 0, 0, 0, 0,
//             SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
//           Wh_Log(L"pos: ws=%x winID=%d", WStyle, hWnd);
//         }
//     }
//   }
//   return SetWindowLongW_Orig(hWnd, nIndex, dwNewLong);
// }

BOOL Wh_ModInit(void) {
  Wh_SetFunctionHook((void*)CreateWindowExW  , (void*)CreateWindowExW_Hook  , (void**)&CreateWindowExW_Orig  );
  Wh_SetFunctionHook((void*)SetWindowLongPtrW, (void*)SetWindowLongPtrW_Hook, (void**)&SetWindowLongPtrW_Orig);
  // Wh_SetFunctionHook((void*)SetWindowLongW   , (void*)SetWindowLongW_Hook   , (void**)&SetWindowLongW_Orig);
  g_is_init = TRUE;
  return TRUE;
}
