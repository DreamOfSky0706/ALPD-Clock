#pragma once
#include "GraphicsEngine.h"

// 还是决定用继承了, 要不然三个盘面得搓到猴年马月
// 一个表盘得有这些信息:
// 坐标与尺寸: cx, cy, radius
// 绘图引擎: gfx
// 背景颜色 (还没想好, 应该用方法而非属性吧)
class GeneralClock
{
protected:
    int cx, cy, radius;
    GraphicsEngine* gfx;

public:
    GeneralClock(int x, int y, int r, GraphicsEngine* g)
        : cx(x), cy(y), radius(r), gfx(g) {}

    // 虚析构函数, 没太搞懂啥意思但不写会报错
    virtual ~GeneralClock() {}
    // 通用渲染
    virtual void UpdateAndRender(int h, int m, int s, int ms) = 0;
    // 背景色
    // 可以给个默认的暗色值, 防止犯唐忘写
    virtual COLORREF GetBgColor()
    {
        return RGB(15, 15, 20);
    }
    // 被选中或切走时可以加点小动画
    virtual void Enter() {}
    virtual void Exit() {}
};