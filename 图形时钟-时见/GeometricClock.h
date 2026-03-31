#pragma once
#include "GeneralClock.h"
#include "MathTools.h"
#include <vector>

// 背景里仿蒙德里安的矩形结构
struct Rect
{
    float x, y, w, h;
    COLORREF c;
};

class GeometricClock : public GeneralClock
{
private:
    float globalTime;
    // 背景中生成的若干矩形, 每一个作为列表的一个元素
    std::vector<Rect> rects;

    // 先考虑背景的问题
    // 背景要完成三件事: 切矩形, 画背景, 画表盘
    void SplitRect(float x, float y, float w, float h, int depth);
    void DrawBackground();
    void DrawDial();

    // 用多边形作为指针
    // 要传的参数: 位置, 边数, 大小, 角度, 颜色, 线宽, 指示角的颜色
    void DrawPolygon(float cx, float cy, int sides, float shapeRadius, float angleOffset, COLORREF coreColor, float coreThick, COLORREF tipColor);

    void DrawDialNumbers();
    // 数字时钟
    void DrawDigitalClock(int h, int m, int s, int ms);

public:
    GeometricClock(int x, int y, int r, GraphicsEngine* g);
    void UpdateAndRender(int h, int m, int s, int ms) override;
    void Enter() override;

    COLORREF GetBgColor() override
    {
        return RGB(250, 250, 240);
    }
};