#include <graphics.h>
#include <time.h>
#include <windows.h>
#include "GraphicsEngine.h"
#include "ClockManager.h"
#include "CyberClock.h"
#include "GeometricClock.h"
#include "BlackholeClock.h"

const int WIDTH = 1000;
const int HEIGHT = 1000;

// 不用孔明棋里那么复杂的按钮了
struct Button
{
    int x, y, w, h;
    const TCHAR* text;
    bool IsInside(int mx, int my)
    {
        return mx >= x && mx <= x + w && my >= y && my <= y + h;
    }
};

int main()
{
    initgraph(WIDTH, HEIGHT);
    BeginBatchDraw();

    GraphicsEngine gfx(WIDTH, HEIGHT);
    ClockManager manager;

    // 先在 ClockManager 里加入表盘, 表盘很大, 用 new 开辟堆区存放
    manager.AddClock(new GeometricClock(WIDTH / 2, HEIGHT / 2 + 30, 360, &gfx));
    manager.AddClock(new CyberClock(WIDTH / 2, HEIGHT / 2 + 30, 360, &gfx));
    manager.AddClock(new BlackholeClock(WIDTH / 2, HEIGHT / 2 + 30, 360, &gfx));

    bool leftPressed = false;
    bool rightPressed = false;

    // 顶部按钮
    std::vector<Button> buttons =
    {
        { WIDTH / 2 - 240,  20, 140, 40, _T("抽象") },
        { WIDTH / 2 - 70, 20, 140, 40, _T("赛博") },
        { WIDTH / 2 + 100, 20, 140, 40, _T("黑洞") }
    };

    HWND hwnd = GetHWnd();
    SetWindowText(hwnd, _T("时·见 - SJ Project 02"));

    manager.InitClock(0);
    bool isRunning = true;
    while (isRunning)
    {
        SYSTEMTIME st;
        GetLocalTime(&st);

        ExMessage msg;
        while (peekmessage(&msg, EM_MOUSE | EM_WINDOW))
        {
            if (msg.message == WM_LBUTTONDOWN)
            {
                for (int i = 0; i < buttons.size(); i++)
                {
                    if (buttons[i].IsInside(msg.x, msg.y))
                    {
                        manager.SetClock(i);
                    }
                }
            }
            else if (msg.message == WM_CLOSE || msg.message == WM_DESTROY)
            {
                isRunning = false;
                exit(0);
            }
        }

        // 先设置背景颜色, 再清屏, 最后更新缓冲区, 这样最流畅
        setbkcolor(manager.GetCurrentBgColor());
        cleardevice();

        gfx.UpdateBuffer();

        // 渲染主表盘
        manager.UpdateAndRender(st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);

        // 渲染按钮
        for (int i = 0; i < buttons.size(); i++)
        {
            auto& b = buttons[i];
            bool isActive = (manager.GetCurrentIndex() == i);

            // 按钮发光框与颜色
            COLORREF btnColor = isActive ? RGB(0, 255, 150) : RGB(100, 100, 120);
            gfx.DrawLineAA(b.x, b.y, b.x + b.w, b.y, btnColor, isActive ? 2.0f : 1.0f);
            gfx.DrawLineAA(b.x, b.y + b.h, b.x + b.w, b.y + b.h, btnColor, isActive ? 2.0f : 1.0f);
            gfx.DrawLineAA(b.x, b.y, b.x, b.y + b.h, btnColor, isActive ? 2.0f : 1.0f);
            gfx.DrawLineAA(b.x + b.w, b.y, b.x + b.w, b.y + b.h, btnColor, isActive ? 2.0f : 1.0f);

            if (isActive)
            {
                gfx.DrawGlowPoint(b.x + b.w / 2, b.y + b.h / 2, 30, btnColor, 0.2f);
            }
        }

        setbkmode(TRANSPARENT);
        LOGFONT lf = { 0 };
        lf.lfHeight = 20;
        lf.lfWeight = FW_NORMAL;
        lf.lfQuality = ANTIALIASED_QUALITY;
        _tcscpy_s(lf.lfFaceName, _T("等线"));
        settextstyle(&lf);

        for (int i = 0; i < buttons.size(); i++)
        {
            auto& b = buttons[i];
            bool isActive = (manager.GetCurrentIndex() == i);
            settextcolor(RGB(180, 180, 180));
            int tw = textwidth(b.text);
            int th = textheight(b.text);
            outtextxy(b.x + (b.w - tw) / 2, b.y + (b.h - th) / 2, b.text);
        }
        FlushBatchDraw();
    }

    EndBatchDraw();
    closegraph();
    return 0;
}