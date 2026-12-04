/* bnet-window: hide or show Battle.net's main window from inside its prefix.
 *
 *   bnet-window hide   close only the main window, the way clicking its ✕
 *                      does, so that with HideOnClose on Battle.net hides
 *                      to the tray and keeps running
 *   bnet-window show   bring it back from the tray, as a double-click on
 *                      the tray icon does
 *
 * `taskkill /IM Battle.net.exe` sends WM_CLOSE to every top-level window of
 * the process, hidden helper windows included, and that makes Battle.net
 * quit. Starting Battle.net.exe again does not bring back a window hidden
 * to the tray under Wine. Hence this helper.
 *
 * Exit code: 0 done, 1 nothing to do (no visible window / no tray icon),
 * 2 bad arguments. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wchar.h>
#include <string.h>
#include <stdio.h>

/* Qt 5's QSystemTrayIcon callback message (qwindowssystemtrayicon.cpp). */
#define QT_TRAY_MESSAGE (WM_APP + 101)

static HWND main_window, tray_window;
static LONG main_area;

static BOOL is_battlenet(DWORD pid)
{
    WCHAR path[MAX_PATH];
    DWORD len = MAX_PATH;
    BOOL ok = FALSE;
    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!h)
        return FALSE;
    if (QueryFullProcessImageNameW(h, 0, path, &len)) {
        const WCHAR *name = wcsrchr(path, L'\\');
        ok = _wcsicmp(name ? name + 1 : path, L"Battle.net.exe") == 0;
    }
    CloseHandle(h);
    return ok;
}

static BOOL CALLBACK visit(HWND hwnd, LPARAM unused)
{
    DWORD pid = 0;
    RECT r;
    LONG area;
    WCHAR cls[128];
    (void)unused;
    GetWindowThreadProcessId(hwnd, &pid);
    if (!pid || !is_battlenet(pid))
        return TRUE;
    if (GetClassNameW(hwnd, cls, 128) && wcsstr(cls, L"TrayIconMessageWindow"))
        tray_window = hwnd;
    if (!IsWindowVisible(hwnd) || IsIconic(hwnd) || GetWindow(hwnd, GW_OWNER)
        || !GetWindowRect(hwnd, &r))
        return TRUE;
    area = (r.right - r.left) * (r.bottom - r.top);
    if (area > main_area) {
        main_window = hwnd;
        main_area = area;
    }
    return TRUE;
}

int main(int argc, char **argv)
{
    if (argc != 2 || (strcmp(argv[1], "hide") && strcmp(argv[1], "show"))) {
        fputs("usage: bnet-window hide|show\n", stderr);
        return 2;
    }
    EnumWindows(visit, 0);
    if (!strcmp(argv[1], "hide")) {
        if (!main_window) {
            puts("bnet-window: no visible Battle.net window");
            return 1;
        }
        PostMessageW(main_window, WM_CLOSE, 0, 0);
        puts("bnet-window: hid the main window");
        return 0;
    }
    if (main_window) {
        SetForegroundWindow(main_window);
        puts("bnet-window: already visible");
        return 0;
    }
    if (!tray_window) {
        puts("bnet-window: no Battle.net tray icon");
        return 1;
    }
    PostMessageW(tray_window, QT_TRAY_MESSAGE, 0, MAKELPARAM(WM_LBUTTONDBLCLK, 0));
    puts("bnet-window: showed the main window from the tray");
    return 0;
}
