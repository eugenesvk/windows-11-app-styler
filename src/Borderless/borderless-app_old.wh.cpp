// TODO: for some reason changing a style here doesn't help, Notepad doesn't even call GWL_STYLE for the main window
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

  // if (nIndex == GWL_STYLE) {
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

using SetWindowLongW_t = decltype(&SetWindowLongW);
SetWindowLongW_t SetWindowLongW_Orig;
LONG_PTR WINAPI SetWindowLongW_Hook(HWND hWnd, int nIndex, LONG_PTR dwNewLong) {
  if (nIndex == GWLP_WNDPROC) {
    WCHAR szCls   [256];
    WCHAR szClsPar[256];
    if (GetClassNameW(hWnd,szCls,256)) {
      HWND hWndParent = GetParent(hWnd);
      DWORD WStyle    = GetWindowLongPtrW(hWnd, GWL_STYLE  );
      Wh_Log(L"pre: szCls=%s ws=%x winID=%d parID=%d", szCls, WStyle, hWnd, hWndParent);
      DWORD WStyle_mod = WStyle & ~WS_CAPTION & ~WS_SIZEBOX;
      // if ((WStyle & WS_CAPTION)
      //   ||(WStyle & WS_SIZEBOX)) {
        SetWindowLongW(hWnd, GWL_STYLE, WStyle & ~WS_CAPTION & ~WS_SIZEBOX);
        SetWindowPos  (hWnd, NULL, 0, 0, 0, 0,
          SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
        Wh_Log(L"pos: ws=%x winID=%d", WStyle_mod, hWnd);
      // }
    }
    if (GetClassNameW(hWnd,szCls,256)
      && (wcscmp(szCls,L"Notepad")==0
       || wcscmp(szCls,L"Edit"   )==0)
      ) {
      HWND hWndParent = GetParent(hWnd);
      Wh_Log(L"pre: szCls=%s winID=%d", szCls, hWnd);
      // if (hWndParent && GetClassNameW(hWndParent,szClsPar,256) && wcscmp(szClsPar,L"#32770")==0) {
        DWORD WStyle    = GetWindowLongPtrW(hWnd, GWL_STYLE  );
        DWORD WStyle_Ex = GetWindowLongPtrW(hWnd, GWL_EXSTYLE);
        if ((WStyle & WS_CAPTION)
          ||(WStyle & WS_SIZEBOX)) {
          SetWindowLongW(hWnd, GWL_STYLE, WStyle & ~WS_CAPTION & ~WS_SIZEBOX);
          SetWindowPos  (hWnd, NULL, 0, 0, 0, 0,
            SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
          Wh_Log(L"pos: ws=%x winID=%d", WStyle, hWnd);
        }
    }
  }
  return SetWindowLongW_Orig(hWnd, nIndex, dwNewLong);
}