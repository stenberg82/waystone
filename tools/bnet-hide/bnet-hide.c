/* bnet-hide: close only Battle.net's main window, the way clicking its ✕
 * does, so that with HideOnClose on Battle.net hides and keeps running.
 *
 * `taskkill /IM Battle.net.exe` sends WM_CLOSE to every top-level window of
 * the process, hidden helper windows included, and that makes Battle.net
 * quit. Here only the largest visible, unowned window gets it.
 *
 * Exit code: 0 a window was closed, 1 none was visible. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wchar.h>
#include <stdio.h>

static HWND best;
static LONG best_area;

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
    (void)unused;
    if (!IsWindowVisible(hwnd) || IsIconic(hwnd) || GetWindow(hwnd, GW_OWNER))
        return TRUE;
    GetWindowThreadProcessId(hwnd, &pid);
    if (!pid || !is_battlenet(pid) || !GetWindowRect(hwnd, &r))
        return TRUE;
    area = (r.right - r.left) * (r.bottom - r.top);
    if (area > best_area) {
        best = hwnd;
        best_area = area;
    }
    return TRUE;
}

int main(void)
{
    EnumWindows(visit, 0);
    if (!best) {
        puts("bnet-hide: no visible Battle.net window");
        return 1;
    }
    PostMessageW(best, WM_CLOSE, 0, 0);
    printf("bnet-hide: closed window %p (%ld px)\n", (void *)best, best_area);
    return 0;
}
