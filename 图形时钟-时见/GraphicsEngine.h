#pragma once
#include <graphics.h>
#include <cmath>

class GraphicsEngine
{
private:
    // 指向缓冲区的指针, 这样可以直接操作每个像素, 提高性能, 我也不知道这是咋做到的, 但能用就行
    DWORD* displayBuffer;
    int width, height;

public:
    GraphicsEngine(int w, int h);
    ~GraphicsEngine();
    // 更新缓冲区
    void UpdateBuffer();
    int GetWidth() const
    {
        return width;
    }
    int GetHeight() const
    {
        return height;
    }

    // 我真服了我靠, 配色配不出来才发现这是按BGR读的, 是人吗是人吗是人吗啊
    inline COLORREF SwapRB(DWORD c)
    {
        return RGB(GetBValue(c), GetGValue(c), GetRValue(c));
    }

    // 按透明度混色
    inline DWORD BlendColor(DWORD bg, DWORD fg, float alpha)
    {
        if (alpha <= 0.01f)
        {
            return bg;
        }
        if (alpha >= 0.99f)
        {
            return fg;
        }
        int r = (int)((GetRValue(fg) * alpha) + (GetRValue(bg) * (1.0f - alpha)));
        int g = (int)((GetGValue(fg) * alpha) + (GetGValue(bg) * (1.0f - alpha)));
        int b = (int)((GetBValue(fg) * alpha) + (GetBValue(bg) * (1.0f - alpha)));
        return RGB(min(255, r), min(255, g), min(255, b));
    }
    // 以像素为单位画图
    inline void Plot(int x, int y, float c, COLORREF color)
    {
        // 我真求你了。
        if (x >= 0 && x < width && y >= 0 && y < height)
        {
            int index = y * width + x;
            // 从显存读取 ARGB 转为正常的 BGR
            COLORREF bg = SwapRB(displayBuffer[index]);
            // 在正常的 BGR 下进行 Alpha 混合
            COLORREF blended = BlendColor(bg, color, c);
            // 写回显存前再次转为 ARGB 格式
            displayBuffer[index] = SwapRB(blended);
        }
    }
    // HSV 在处理动画时更符合直觉, 写一个转成 RGB 的函数, 这样之后就只需要关心怎么设计动画即可
    static COLORREF HSVtoRGB(float h, float s, float v);
    // 进行一个锯齿的抗
    void DrawLineAA(float x0, float y0, float x1, float y1, COLORREF color, float alpha = 1.0f);
    // 进行一个光效的绘制
    void DrawGlowPoint(float cx, float cy, float radius, COLORREF coreColor, float intensity = 1.0f);
};