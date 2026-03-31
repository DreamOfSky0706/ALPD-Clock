#include "GraphicsEngine.h"
#include <algorithm>

GraphicsEngine::GraphicsEngine(int w, int h) : width(w), height(h)
{
    UpdateBuffer();
}
GraphicsEngine::~GraphicsEngine() {}
// 更新缓冲区, 为下一帧做准备
void GraphicsEngine::UpdateBuffer()
{
    displayBuffer = GetImageBuffer();
}

COLORREF GraphicsEngine::HSVtoRGB(float h, float s, float v)
{
    // 饱和度 * 明度 = 纯色的强度, 衡量颜色是否纯净
    float c = s * v;
    // 色环上, 每 60° 一个区间, 任何一个区间内, 总有一个通道满, 一个通道空, 一个通道处于两者之间
    // 通过一个中间变量, 计算这个区间内变化的通道的强度, 其余两个通道定死不变
    // 这样之后只需要先切色环, 再移动非主导色, 就可以流畅地变换
    // 非主导色向前走, 变化趋势不一致
    // 先将 h 切成 60° 每份, 然后根据走过的距离决定比例上升还是下降, 最后再压到 0~1 的区间内
    float x = c * (1 - fabs(fmod(h / 60.0f, 2) - 1));
    
    float r = 0, g = 0, b = 0;
    if (h >= 0 && h < 60) // 红变黄, 红主导, 蓝为空, 变绿
    {
        r = c, g = x, b = 0;
    }
    else if (h >= 60 && h < 120) // 黄变绿, 绿主导, 蓝为空, 变红
    {
        r = x, g = c, b = 0;
    }
    else if (h >= 120 && h < 180) // 绿变青, 绿主导, 红为空, 变蓝
    {
        r = 0, g = c, b = x;
    }
    else if (h >= 180 && h < 240) // 青变蓝, 蓝主导, 红为空, 变绿
    {
        r = 0, g = x, b = c;
    }
    else if (h >= 240 && h < 300) // 蓝变紫, 蓝主导, 绿为空, 变红
    {
        r = x, g = 0, b = c;
    }
    else // 紫变红, 红主导, 绿为空, 变蓝
    {
        r = c, g = 0, b = x;
    }

    // RGB 中, 三个通道的值相等则为灰色, 无论值的大小如何
    // HSV 中, 饱和度为零则为灰色, 无论色相的值是多少
    // 如果饱和度为零, 那么 c = 0*v = 0, 此时 RGB 都为零, 那么应该按明度决定这个颜色到底有多灰
    // 要有保底, 否则饱和度为零出来的都是黑色, 可以用明度减去 c 实现
    // 这样饱和度低时, 偏灰的颜色以明度为主导, 饱和度高时, 这个要素会被减掉, 而此时 RGB 信息丰富, 直接使用刚刚好
    float m = v - c;
    return RGB((r + m) * 255, (g + m) * 255, (b + m) * 255);
}

// 抗锯齿
// 其实写完了以后查了些资料, 发现这种把像素抹平的算法叫吴小林算法, 唉唉我还以为自己发明了一种简单直观的新算法了呢
// 遂又站在巨人的肩膀上优化了一下流程, 重写了一遍
void GraphicsEngine::DrawLineAA(float x0, float y0, float x1, float y1, COLORREF color, float alpha)
{
    // 首先先将坐标标准统一, 把线放平, 从左到右画, 最后再调回来
    // 斜率大于 1 的陡线放平
    bool steep = fabs(y1 - y0) > fabs(x1 - x0);
    if (steep)
    {
        std::swap(x0, y0); std::swap(x1, y1);
    }
    // 起点终点方向规定好
    if (x0 > x1)
    {
        std::swap(x0, x1);
        std::swap(y0, y1);
    }

    float dx = x1 - x0, dy = y1 - y0;
    // 斜率不可能为 1, 但如果始末点重合还是要人为规定一下的
    float gradient = (dx == 0.0) ? 1.0 : dy / dx;
    // [&] 可以使用函数外部的内容
    // 给每个像素填色, 确定透明度和抗锯齿系数
    // 顺带自己集成一个斜率判断, 之后就只需要传线就行, 不需要再做判断
    auto plotPixel = [&](int x, int y, float c)
        {
            if (steep)
            {
                Plot(y, x, c * alpha, color);
            }
            else
            {
                Plot(x, y, c * alpha, color);
            }
        };
    // 接下来处理起点所在的像素
    // x 直接索引到最近的整点
    // y 由于 x 的移动也跟着变化了
    int xend = round(x0);
    float yend = y0 + gradient * (xend - x0);
    // 接下来计算小数坐标离像素边界有多远
    float xgap = 1.0 - (x0 + 0.5 - floor(x0 + 0.5));

    int xpxl1 = xend;
    // 直线所在的整数像素行
    int ypxl1 = floor(yend);
    // 判断直线距离像素行底部的距离, 这样便于确定上下的权重关系
    // 可以用 yend - floor(yend) 判断, 接近 0 则靠近上方, 接近 1 则靠近下方
    // 又考虑到直线其实水平方向不完全位于整个像素, 故要把 xgap 考虑进去, 越横越亮
    // 同时绘制两个像素
    plotPixel(xpxl1, ypxl1, (1.0 - (yend - floor(yend))) * xgap);
    plotPixel(xpxl1, ypxl1 + 1, (yend - floor(yend)) * xgap);
    // 绘制完以后, 计算下一列的垂直高度
    float nexty = yend + gradient;

    // 终点好麻烦还得再单独处理一遍
    xend = round(x1);
    yend = y1 + gradient * (xend - x1);
    // 边界要计算向左覆盖的程度
    xgap = x1 + 0.5 - floor(x1 + 0.5);
    int xpxl2 = xend, ypxl2 = floor(yend);
    plotPixel(xpxl2, ypxl2, (1.0 - (yend - floor(yend))) * xgap);
    plotPixel(xpxl2, ypxl2 + 1, (yend - floor(yend)) * xgap);

    // 慢慢向后推进即可
    for (int x = xpxl1 + 1; x < xpxl2; x++)
    {
        plotPixel(x, floor(nexty), 1.0 - (nexty - floor(nexty)));
        plotPixel(x, floor(nexty) + 1, nexty - floor(nexty));
        nexty += gradient;
    }
}

void GraphicsEngine::DrawGlowPoint(float cx, float cy, float radius, COLORREF coreColor, float intensity)
{
    // 计算包围盒时考虑小数点的偏移
    int startX = floor(cx - radius);
    int endX = ceil(cx + radius);
    int startY = floor(cy - radius);
    int endY = ceil(cy + radius);

    for (int y = startY; y <= endY; y++)
    {
        for (int x = startX; x <= endX; x++)
        {
            // 计算物理坐标到像素中心的距离
            // 这里根号开得有点多, 但我没想好怎么把它摘出去, 如果后面我还能想起这茬事就优化优化, 想不起来就算了
            float dist = sqrt((x - cx) * (x - cx) + (y - cy) * (y - cy));
            if (dist <= radius)
            {
                // 按空间向外指数衰减, 这样符合直觉
                float alpha = pow(1.0f - (dist / radius), 2.0f) * intensity;
                Plot(x, y, alpha, coreColor);
            }
        }
    }
}