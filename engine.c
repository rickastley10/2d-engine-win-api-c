#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdbool.h>

/* ============================================================
   ENGINE CONFIG
   ============================================================ */

#define WINDOW_WIDTH  800
#define WINDOW_HEIGHT 600

#define TARGET_FPS 60
#define FRAME_TIME (1000 / TARGET_FPS)

/* ============================================================
   GLOBALS
   ============================================================ */

static bool running = true;
static bool keys[256];

static HBITMAP backbuffer_bitmap;
static HDC backbuffer_dc;
static void* backbuffer_memory;
static BITMAPINFO backbuffer_info;

/* ============================================================
   INPUT
   ============================================================ */

static void input_process(UINT msg, WPARAM wParam)
{
    if (msg == WM_KEYDOWN)
        keys[wParam & 0xFF] = true;
    else if (msg == WM_KEYUP)
        keys[wParam & 0xFF] = false;
}

/* ============================================================
   RENDERER
   ============================================================ */

static void clear_screen(uint32_t color)
{
    uint32_t* pixel = (uint32_t*)backbuffer_memory;
    for (int i = 0; i < WINDOW_WIDTH * WINDOW_HEIGHT; i++)
        pixel[i] = color;
}

static void draw_rect(int x, int y, int w, int h, uint32_t color)
{
    for (int py = 0; py < h; py++)
    {
        int sy = y + py;
        if (sy < 0 || sy >= WINDOW_HEIGHT) continue;

        for (int px = 0; px < w; px++)
        {
            int sx = x + px;
            if (sx < 0 || sx >= WINDOW_WIDTH) continue;

            ((uint32_t*)backbuffer_memory)[sy * WINDOW_WIDTH + sx] = color;
        }
    }
}

/* ============================================================
   GAME LOGIC (example)
   ============================================================ */

static int player_x = 100;
static int player_y = 100;
static int player_speed = 4;

static void game_update()
{
    if (keys[VK_LEFT])  player_x -= player_speed;
    if (keys[VK_RIGHT]) player_x += player_speed;
    if (keys[VK_UP])    player_y -= player_speed;
    if (keys[VK_DOWN])  player_y += player_speed;
}

static void game_render()
{
    clear_screen(0x00202020); // dark gray
    draw_rect(player_x, player_y, 50, 50, 0x0000FF00); // green player
}

/* ============================================================
   WINDOW
   ============================================================ */

LRESULT CALLBACK window_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
        case WM_CLOSE:
        case WM_DESTROY:
            running = false;
            PostQuitMessage(0);
            return 0;

        case WM_KEYDOWN:
        case WM_KEYUP:
            input_process(msg, wParam);
            return 0;
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}

/* ============================================================
   BACKBUFFER SETUP
   ============================================================ */

static void init_backbuffer(HWND hwnd)
{
    HDC window_dc = GetDC(hwnd);

    backbuffer_dc = CreateCompatibleDC(window_dc);

    ZeroMemory(&backbuffer_info, sizeof(backbuffer_info));
    backbuffer_info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    backbuffer_info.bmiHeader.biWidth = WINDOW_WIDTH;
    backbuffer_info.bmiHeader.biHeight = -WINDOW_HEIGHT; // top-down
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
   MAIN
   ============================================================ */

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE prev, LPSTR cmd, int show)
{
    WNDCLASS wc = {0};
    wc.lpfnWndProc = window_proc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "Simple2DEngine";

    RegisterClass(&wc);

    HWND hwnd = CreateWindowEx(
        0,
        wc.lpszClassName,
        "2D Engine",
        WS_OVERLAPPEDWINDOW | WS_VISIBLE,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        WINDOW_WIDTH,
        WINDOW_HEIGHT,
        NULL,
        NULL,
        hInstance,
        NULL
    );

    init_backbuffer(hwnd);

    DWORD last_time = GetTickCount();

    while (running)
    {
        MSG msg;
        while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }

        DWORD current_time = GetTickCount();
        if (current_time - last_time >= FRAME_TIME)
        {
            last_time = current_time;

            game_update();
            game_render();

            HDC window_dc = GetDC(hwnd);
            BitBlt(
                window_dc,
                0, 0,
                WINDOW_WIDTH,
                WINDOW_HEIGHT,
                backbuffer_dc,
                0, 0,
                SRCCOPY
            );
            ReleaseDC(hwnd, window_dc);
        }
    }

    return 0;
}
