static WindowClassification ClassifyWindow(const RECT& borderRect) {
  WindowMatchContext ctx = {};
  ctx.borderRect	= borderRect;
  ctx.bestHwnd  	= nullptr;
  ctx.bestScore 	= 0;

  EnumWindows(EnumWindowsProc, reinterpret_cast<LPARAM>(&ctx));

  if (!ctx.bestHwnd) return {WindowKind::Normal, nullptr};
  wchar_t clsNm[256]; clsNm[0]=L'\0'; clsNm[255]=L'\0'; GetClassNameW(ctx.bestHwnd, clsNm, 255);

  if        (clsNm[0]==L'#') {if (!wcscmp(clsNm,L"#32768"          )) return {WindowKind::ContextMenu, ctx.bestHwnd};
  } else if (clsNm[0]==L't') {if (!wcscmp(clsNm,L"tooltips_class32")) return {WindowKind::Tooltip    , ctx.bestHwnd};}

  return {WindowKind::Normal, ctx.bestHwnd};
}

  LONG_PTR style  	= GetWindowLongPtrW(hwnd, GWL_STYLE  );
  LONG_PTR styleEx	= GetWindowLongPtrW(hwnd, GWL_EXSTYLE);


BOOL IsWindowFullscreen(HWND hWnd)
{
    WINDOWPLACEMENT wp{.length = sizeof(WINDOWPLACEMENT)};

    if (GetWindowPlacement(hWnd, &wp) && wp.showCmd == SW_SHOWMAXIMIZED)
        return TRUE;

    HMONITOR hMon = MonitorFromWindow(hWnd, MONITOR_DEFAULTTONEAREST);
    if (!hMon)
        return FALSE;

    MONITORINFO mi = { sizeof(mi) };
    GetMonitorInfoW(hMon, &mi);

    RECT windowRect{};
    DwmGetWindowAttribute(hWnd, DWMWA_EXTENDED_FRAME_BOUNDS, &windowRect,
                          sizeof(windowRect));

    if (EqualRect(&windowRect, &mi.rcMonitor))
        return TRUE;

    return FALSE;
}