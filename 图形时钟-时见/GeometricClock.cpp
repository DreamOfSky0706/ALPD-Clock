#include "GeometricClock.h"
#include <tchar.h>
#include <stdio.h>
#include <random>

// 先指定作用域, 然后调用父类构造函数, 最后初始化子类成员
// 没看懂, 但反正每个表盘都要写这么一句, 括号内放的是可能需要复杂初始化的其他子类成员
GeometricClock::GeometricClock(int x, int y, int r, GraphicsEngine* g) : GeneralClock(x, y, r, g), globalTime(0) {}

// 使用递归方法切矩形
void GeometricClock::SplitRect(float x, float y, float w, float h, int level)
{
    // 对于这个矩形, 如果它已经被切过足够次, 或者已经被切得足够小了, 则停止切割并开始填色
    if (level == 0 || w < 60 || h < 60)
    {
        // 随机填色, 模拟骰子决定颜色
        int dice = rand() % 6;
        COLORREF c;
        if (dice == 0)
        {
            c = RGB(250, 40, 40);
        }
        else if (dice == 1)
        {
            c = RGB(40, 40, 250);
        }
        else if (dice == 2)
        {
            c = RGB(250, 250, 40);
        }
        else
        {
            c = RGB(255, 255, 255);
        }
        rects.push_back({ x, y, w, h, c });
        return;
    }

    // 如果切得不够小, 就从更长的那一边切分
    if (w > h)
    {
        // 给一个 0.3 的初始比例防止切得太进, 然后走多少随机分
        float split = w * (0.3f + 0.4f * ((rand() % 100) / 100.0f));
        // 切出来的矩形层级要降 1, 要不然切不完了
        // 左边的矩形
        SplitRect(x, y, split, h, level - 1);
        // 右边的矩形
        SplitRect(x + split, y, w - split, h, level - 1);
    }
    else
    {
        float split = h * (0.3f + 0.4f * ((rand() % 100) / 100.0f));
        SplitRect(x, y, w, split, level - 1);
        SplitRect(x, y + split, w, h - split, level - 1);
    }
}

void GeometricClock::Enter()
{
    // 初始化时间
    globalTime = 0;
    rects.clear();
    // 确定需要分割的范围, 作出表盘的外界正方形
    SplitRect(cx - radius, cy - radius, radius * 2, radius * 2, 5);
}

void GeometricClock::DrawBackground()
{
    for (const auto& r : rects)
    {
        // 先铺底色
        // 逐个操作像素, 直接更改其颜色
        for (int iy = r.y; iy < r.y + r.h; ++iy)
        {
            for (int ix = r.x; ix < r.x + r.w; ++ix)
            {
                gfx->Plot(ix, iy, 1.0f, r.c);
            }
        }
        // 再盖边框
        // 不能用抗锯齿, 否则会糊掉很难看
        // 每条线画若干次, 这个次数就是线宽
        for (int w = 0; w < 4; w++)
        {
            // 上下横线
            for (int ix = r.x; ix < r.x + r.w; ++ix)
            {
                // r.y+w 即为第 w 行的线
                gfx->Plot(ix, r.y + w, 1.0f, RGB(10, 10, 10));
                // 这里 -w 方向向内
                gfx->Plot(ix, r.y + r.h - 1 - w, 1.0f, RGB(10, 10, 10));
            }
            // 左右竖线
            for (int iy = r.y; iy < r.y + r.h; ++iy)
            {
                gfx->Plot(r.x + w, iy, 1.0f, RGB(10, 10, 10));
                gfx->Plot(r.x + r.w - 1 - w, iy, 1.0f, RGB(10, 10, 10));
            }
        }
    }
}

// 搓一个径向抗锯齿的方案
void GeometricClock::DrawDial()
{
    COLORREF bgColor = GetBgColor();
    COLORREF ringColor = RGB(10, 10, 10);

    // 总体思路是, 对于圆环附近的像素, 按照其与圆环的距离赋予不同的透明度
    // 首先划定检测框, 逐个检测像素是否在圈附近
    for (int y = cy - radius - 50; y <= cy + radius + 50; y++)
    {
        for (int x = cx - radius - 50; x <= cx + radius + 50; x++)
        {
            float dist = sqrt((x - cx) * (x - cx) + (y - cy) * (y - cy));

            // 对于环外的像素全部涂成背景, 这样就没有线头了
            if (dist >= radius + 1.0f)
            {
                gfx->Plot(x, y, 1.0f, bgColor);
            }
            // 接下来处理环内及环上像素
            else if (dist >= radius - 4.0f)
            {
                // 先考虑半径外侧 1 像素内的部分
                if (dist > radius)
                {
                    // 根据距离远近叠加不透明度
                    float alphaRing = 1.0f - (dist - radius);
                    // 先画上背景色, 然后再叠圆环, 这样更自然
                    gfx->Plot(x, y, 1.0f, bgColor);
                    gfx->Plot(x, y, alphaRing, ringColor);
                }
                // 再考虑内侧部分
                else if (dist < radius - 3.0f)
                {
                    // 计算远近可以用抗锯齿范围的边界作为基准
                    float alphaRing = dist - (radius - 4.0f);
                    gfx->Plot(x, y, alphaRing, ringColor);
                }
                // 剩下的就是圆环本身了, 直接填成黑的就可以
                else
                {
                    gfx->Plot(x, y, 1.0f, ringColor);
                }
            }
        }
    }
}

void GeometricClock::DrawPolygon(float px, float py, int sides, float shapeRadius, float angleOffset, COLORREF coreColor, float coreThick, COLORREF tipColor)
{
    // 通过增加顶点的半径让多边形变粗时, 多边形的边并非平行扩张, 转角衔接不上, 因此应该从边出发, 反推顶点应该变化到哪
    // 对于正多边形的一个三角形切片, 它的角度是 2pi / n
    // 从多边形中心朝一条边作垂线, 会将这个三角新分为两个直角三角形, 顶角是 pi / n
    // 则这条垂线的长度为 R*cos(pi/n)
    // 如果希望边向外平移一个单位距离, 就需要算出顶点的半径应该增加多少, 也即 1/cos(pi/n) 去乘垂直厚度
    // 把这一部分正割拿出来作为因子即可
    float secFactor = 1.0f / cos(PI / sides);
    // 指示角的长度
    float tipLength = 35.0f;

    // 其实本质上是画三个多边形, 因此构造一个匿名函数比较好, 同时标注一下它是否是边框
    // 传参是向内向外扩张的像素数, 因为总的大小已经传进来了
    // 另外用步长把线条堆起来, 变成实心的
    auto drawPolygonWithThickness = [&](float w_start, float w_end, float w_step, bool isBlackOutline)
        {
        for (float w = w_start; w <= w_end; w += w_step)
        {
            // 对扩张的边进行补偿, 保证平行
            float r_current = shapeRadius + w * secFactor;
            // 存储这一层多边形的坐标, 之后两两连线
            std::vector<std::pair<float, float>> pts;
            for (int i = 0; i < sides; i++)
            {
                // 极坐标转直角坐标
                float a = angleOffset + (i * 2 * PI / sides);
                // sin(a) 对应 x, -cos(a) 对应 y, 这样才能让 0° 对应十二点, 相当于坐标系转了 90°
                pts.push_back({ px + r_current * sin(a), py - r_current * cos(a) });
            }

            for (int i = 0; i < sides; i++)
            {
                // 取模让最后一条边的下一条边为第一条
                int next = (i + 1) % sides;
                // 把相邻两个点的坐标拿出来
                float x1 = pts[i].first, y1 = pts[i].second;
                float x2 = pts[next].first, y2 = pts[next].second;
                // 如果是轮廓, 就直接画黑线
                if (isBlackOutline)
                {
                    gfx->DrawLineAA(x1, y1, x2, y2, RGB(10, 10, 10), 0.9f);
                }
                // 如果不是, 就要考虑指示角的问题了
                // 指示角是第 0 个点对应的顶点, 也即最后一条边的出口和第一条边的入口
                // 遍历边时, sides-1 和 0 需要特殊处理
                else
                {
                    // 最后一条边的出口
                    if (i == sides - 1)
                    {
                        float dx = x2 - x1, dy = y2 - y1;
                        float len = sqrt(dx * dx + dy * dy);
                        // 计算本色长度比例
                        float ratio = (len - tipLength) / len;
                        float mx = x1 + dx * ratio;
                        float my = y1 + dy * ratio;
                        // 入口方向填本色
                        gfx->DrawLineAA(x1, y1, mx, my, coreColor, 1.f);
                        // 出口方向填指示色
                        gfx->DrawLineAA(mx, my, x2, y2, tipColor, 1.f);
                    }
                    // 第一条边的入口
                    else if (i == 0)
                    {
                        float dx = x2 - x1, dy = y2 - y1;
                        float len = sqrt(dx * dx + dy * dy);
                        float ratio = tipLength / len;
                        float mx = x1 + dx * ratio;
                        float my = y1 + dy * ratio;
                        gfx->DrawLineAA(x1, y1, mx, my, tipColor, 1.f);
                        gfx->DrawLineAA(mx, my, x2, y2, coreColor, 1.f);
                    }
                    else
                    {
                        gfx->DrawLineAA(x1, y1, x2, y2, coreColor, 1.f);
                    }
                }
            }
        }
        };
    // 填色填密一点
    float step = 0.4f;
    drawPolygonWithThickness(-coreThick / 2.0f - 2.0f, -coreThick / 2.0f, step, true);
    drawPolygonWithThickness(-coreThick / 2.0f + step, coreThick / 2.0f - step, step, false);
    drawPolygonWithThickness(coreThick / 2.0f, coreThick / 2.0f + 2.0f, step, true);
}

// 这些都是比较机械化的代码了, 有些文本操作我不清楚原理, 但封装起来都差不多, 没有深究的必要
void GeometricClock::DrawDialNumbers()
{
    setbkmode(TRANSPARENT);
    LOGFONT lf = { 0 };
    lf.lfHeight = 40;
    lf.lfWeight = FW_HEAVY;
    lf.lfQuality = ANTIALIASED_QUALITY;
    _tcscpy_s(lf.lfFaceName, _T("Century Gothic"));
    settextstyle(&lf);

    int numR = radius - 45;
    // 绕一圈, 极坐标转直角坐标, 再一上一下填两个数字即可
    for (int i = 1; i <= 12; i++)
    {
        float rad = i * 30 * PI / 180.0f;
        int x = cx + sin(rad) * numR;
        int y = cy - cos(rad) * numR;
        TCHAR str[5];
        _stprintf_s(str, _T("%d"), i);
        int tw = textwidth(str) / 2;
        int th = textheight(str) / 2;

        settextcolor(RGB(255, 255, 255));
        outtextxy(x - tw - 1, y - th + 1, str);

        settextcolor(RGB(10, 10, 10));
        outtextxy(x - tw, y - th, str);
    }
}

// 这里基本把当初孔明棋做按钮的代码拿过来了
void GeometricClock::DrawDigitalClock(int h, int m, int s, int ms)
{
    int dx = cx;
    int dy = cy;
    int boxW = 150, boxH = 30;

    COLORREF shadowColor = RGB(0, 200, 255);
    COLORREF boxColor = RGB(255, 255, 255);
    COLORREF borderColor = RGB(10, 10, 10);

    for (int y = -boxH; y <= boxH; y++)
    {
        gfx->DrawLineAA(dx - boxW + 5, dy + y + 5, dx + boxW + 5, dy + y + 5, shadowColor, 1.0f);
        gfx->DrawLineAA(dx - boxW, dy + y, dx + boxW, dy + y, boxColor, 1.0f);
    }

    gfx->DrawLineAA(dx - boxW, dy - boxH, dx + boxW, dy - boxH, borderColor, 4.0f);
    gfx->DrawLineAA(dx - boxW, dy + boxH, dx + boxW, dy + boxH, borderColor, 4.0f);
    gfx->DrawLineAA(dx - boxW, dy - boxH, dx - boxW, dy + boxH, borderColor, 4.0f);
    gfx->DrawLineAA(dx + boxW, dy - boxH, dx + boxW, dy + boxH, borderColor, 4.0f);

    TCHAR timeStr[32];
    _stprintf_s(timeStr, _T("%02d : %02d : %02d"), h, m, s);

    setbkmode(TRANSPARENT);
    LOGFONT lf = { 0 };
    lf.lfHeight = 36;
    lf.lfWeight = FW_HEAVY;
    lf.lfQuality = ANTIALIASED_QUALITY;
    _tcscpy_s(lf.lfFaceName, _T("Arial Black"));
    settextstyle(&lf);

    int tw = textwidth(timeStr) / 2;
    int th = textheight(timeStr) / 2;

    settextcolor(RGB(255, 50, 150));
    outtextxy(dx - tw - 2, dy - th + 2, timeStr);

    settextcolor(borderColor);
    outtextxy(dx - tw, dy - th, timeStr);
}

void GeometricClock::UpdateAndRender(int h, int m, int s, int ms)
{
    globalTime += 1.0f;

    float sec = s + ms / 1000.0f;
    float min = m + sec / 60.0f;
    float hour = (h % 12) + min / 60.0f;

    float angleSec = sec * 6.0f * PI / 180.0f;
    float angleMin = min * 6.0f * PI / 180.0f;
    float angleHour = hour * 30.0f * PI / 180.0f;

    DrawBackground();
    DrawDialNumbers();
    DrawDial();
    DrawDigitalClock(h, m, s, ms);

    float hLen = radius * 0.4f;
    DrawPolygon(cx, cy, 4, hLen, angleHour, RGB(255, 200, 0), 14.0f, RGB(255, 50, 50));
    float mLen = radius * 0.65f;
    DrawPolygon(cx, cy, 6, mLen, angleMin, RGB(0, 200, 255), 10.0f, RGB(255, 200, 0));
    float sLen = radius * 0.85f;
    DrawPolygon(cx, cy, 8, sLen, angleSec, RGB(255, 50, 255), 6.0f, RGB(50, 200, 50));
}