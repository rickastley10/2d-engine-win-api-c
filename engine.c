#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>

/* ============================================================
   CONFIG
   ============================================================ */
#define WINDOW_WIDTH  800
#define WINDOW_HEIGHT 600

/* ============================================================
   GLOBALS
   ============================================================ */
static HBITMAP backbuffer_bitmap;
static HDC backbuffer_dc;
static void* backbuffer_memory;
static BITMAPINFO backbuffer_info;
static int running = 1; /* 1 = running, 0 = exit */

/* ============================================================
   RENDERER
   ============================================================ */
void clear_screen(uint32_t color)
{
    int i;
    uint32_t* pixel = (uint32_t*)backbuffer_memory;
    for (i = 0; i < WINDOW_WIDTH * WINDOW_HEIGHT; i++)
        pixel[i] = color;
}

void draw_rect(int x, int y, int w, int h, uint32_t color)
{
    int px, py, sx, sy;
    for (py = 0; py < h; py++)
    {
        sy = y + py;
        if (sy < 0 || sy >= WINDOW_HEIGHT) continue;

        for (px = 0; px < w; px++)
        {
            sx = x + px;
            if (sx < 0 || sx >= WINDOW_WIDTH) continue;

            ((uint32_t*)backbuffer_memory)[sy * WINDOW_WIDTH + sx] = color;
        }
    }
}

/* ============================================================
   WINDOW
   ============================================================ */
LRESULT CALLBACK window_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (msg == WM_CLOSE || msg == WM_DESTROY)
    {
        running = 0;
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

/* ============================================================
   BACKBUFFER
   ============================================================ */
void init_backbuffer(HWND hwnd)
{
    HDC window_dc;
    window_dc = GetDC(hwnd);
    backbuffer_dc = CreateCompatibleDC(window_dc);

    /* Initialize bitmap info */
    memset(&backbuffer_info, 0, sizeof(backbuffer_info));
    backbuffer_info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    backbuffer_info.bmiHeader.biWidth = WINDOW_WIDTH;
    backbuffer_info.bmiHeader.biHeight = -WINDOW_HEIGHT; /* top-down */
    backbuffer_info.bmiHeader.biPlanes = 1;
    backbuffer_info.bmiHeader.biBitCount = 32;
    backbuffer_info.bmiHeader.biCompression = BI_RGB;

    backbuffer_bitmap = CreateDIBSection(
        window_dc,
        &backbuffer_info,
        DIB_RGB_COLORS,
        &backbuffer_memory,
        NULL,
        0
    );

    SelectObject(backbuffer_dc, backbuffer_bitmap);
    ReleaseDC(hwnd, window_dc);
}

/* ============================================================
   MAIN LOOP
   ============================================================ */
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE prev, LPSTR cmd, int show)
{
    WNDCLASS wc;
    HWND hwnd;
    MSG msg;
    HDC window_dc;

    int rect_x, rect_y;

    /* Register window class */
    memset(&wc, 0, sizeof(wc));
    wc.lpfnWndProc = window_proc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "Minimal2DEngine";
    RegisterClass(&wc);

    /* Create window */
    hwnd = CreateWindowEx(
        0,
        wc.lpszClassName,
        "Minimal 2D Engine",
        WS_OVERLAPPEDWINDOW | WS_VISIBLE,
        CW_USEDEFAULT, CW_USEDEFAULT,
        WINDOW_WIDTH, WINDOW_HEIGHT,
        NULL, NULL, hInstance, NULL
    );

    init_backbuffer(hwnd);

    rect_x = 100;
    rect_y = 100;

    while (running)
    {
        while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }

        /* Example draw */
        clear_screen(0x00202020); /* dark gray */
        draw_rect(rect_x, rect_y, 200, 150, 0x00FF0000); /* red rectangle */

        /* Flip backbuffer */
        window_dc = GetDC(hwnd);
        BitBlt(window_dc, 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, backbuffer_dc, 0, 0, SRCCOPY);
        ReleaseDC(hwnd, window_dc);
    }

    return 0;
}
