#include "CyberClock.h"
#include <windows.h>
#include <stdio.h>

#ifndef PI
#define PI 3.14159265
#endif

CyberClock::CyberClock(int x, int y, int r, GraphicsEngine* g)
    : GeneralClock(x, y, r, g), globalTime(0)
{
    // 需要进行一些复杂的初始化, 构建背景的星空
    particles = new ParticleSystem(g);
    // 生成 500 个星星
    for (int i = 0; i < 500; i++)
    {
        // 星星的坐标要超过屏幕, 这样才能为投影留下余量, 否则有些部分永远无法到达
        // 随机初始深度, 颜色
        stars.push_back({
            (float)(rand() % 2400 - 1200),
            (float)(rand() % 2400 - 1200),
            (float)(rand() % 1000 + 1),
            GraphicsEngine::HSVtoRGB(rand() % 255, 1.f, 1.f)
            });
    }
}

CyberClock::~CyberClock()
{
    delete particles;
}

void CyberClock::DrawStars()
{
    // 留档投影的点, 用来连线
    std::vector<Point> projectedStars;

    for (auto& star : stars)
    {
        // 向屏幕外飞行的速度
        star.z -= 6.0f;
        // 飞到屏幕外就打回重飞, 这样不用删除再新建, 效率很高
        if (star.z <= 0)
        {
            star.z = 1000.0f;
            star.x = rand() % 2400 - 1200;
            star.y = rand() % 2400 - 1200;
        }

        // 考虑在固定视角的情况下完成投影
        // 对于一点透视, z 越大看起来越靠近中心, 且越小; z 越小看起来越在周围, 且越大
        // 因此可以用坐标除以 z, 建立起反相关的联系
        // 又可以通过加入视场角, 模拟广角的效果
        float fov = 600.0f;
        int px = (int)((star.x / star.z) * fov) + cx;
        int py = (int)((star.y / star.z) * fov) + cy;

        // 绘制星点本身
        if (px >= 0 && px < gfx->GetWidth() && py >= 0 && py < gfx->GetHeight()) // 检查是否越界, 要不然会操作无效地址
        {
            // 近大远小
            float size = (1000.0f - star.z) / 250.0f;
            // 绘图, 亮度用大小控制, 这样大的星点看着更亮
            gfx->DrawGlowPoint(px, py, (int)size + 2, star.color, size / 3.0f);
            // 大的星点才值得连线, 要不然看不出来还浪费性能
            if (size > 1.2f)
            {
                projectedStars.push_back({ px, py, star.color });
            }
        }
    }

    // 连线
    for (size_t i = 0; i < projectedStars.size(); ++i)
    {
        // 不可能找所有的星星, 要不然开销太大了, 只查十个就够了
        for (size_t j = i + 1; j < projectedStars.size() && j < i + 10; ++j)
        {
            int dx = projectedStars[i].x - projectedStars[j].x;
            int dy = projectedStars[i].y - projectedStars[j].y;
            float distSq = dx * dx + dy * dy;
            // 距离够近就连接
            if (distSq < 25000)
            {
                // 按照远近决定透明度
                float alpha = 1.0f - (distSq / 10000.0f);
                gfx->DrawLineAA(projectedStars[i].x, projectedStars[i].y,
                    projectedStars[j].x, projectedStars[j].y,
                    RGB(50, 150, 255), alpha * 0.7f);
            }
        }
    }
}

// 画波纹
void CyberClock::DrawGlow(float secAngle)
{
    // 间隔遍历省一点性能
    for (int y = -radius; y <= radius; y += 2)
    {
        for (int x = -radius; x <= radius; x += 2)
        {
            // 计算离正方形中心有多远
            float dist = sqrt(x * x + y * y);
            // 半径内要有一圈留空给数字
            if (dist > radius - 45)
            {
                continue;
            }

            // 接下来把直角坐标系转成极坐标系, 先按正常极坐标获取角度, 也就是 0° 指向三点钟
            float pixelAngle = atan2(-y, x);
            // 把角度范围统一到 [0,2pi)
            if (pixelAngle < 0)
            {
                pixelAngle += 2 * PI;
            }
            // 坐标系要旋转 90°, 因此用现有角度减去 90°, 再加 2pi 保证取正值
            // 又由于角度增加是你是真的, 所以要加符号旋转
            // 再给浮点数取模, 让角度落回 [0,2pi), 就得到了标准的时钟坐标系
            float normalizedAngle = fmod(PI / 2.0f - pixelAngle + 2 * PI, 2 * PI);

            // 接下来, 计算当前像素点落后秒针多少度
            float angleDiff = secAngle - normalizedAngle;
            // 如果减出来是负数, 则把它变正, 这样的好处是数值越小就离秒针越近, 可以转一圈做渐变
            if (angleDiff < 0)
            {
                angleDiff += 2 * PI;
            }
            // 按远近绕一圈渐隐
            float secAlpha = (0.75f - angleDiff / (PI));
            // 同时, 从中心向外扩散出水波一样的波纹
            // 可以类比波动的知识, 把它按 y=Asin(ω(x-t/u)+φ) 的样子写出
            float wave = (sin(dist * 0.15f - globalTime * 0.2f) + 1.0f) * 0.65f;
            // 只要颜色差不多能看见了, 就把它画出来, 不管是来自谁的颜色
            if (secAlpha > 0.1f || wave > 0.5f)
            {
                // 色彩也要叠加, 按距离和时间信息叠加后对 360 取模就可以, 因为色环是循环的
                COLORREF color = GraphicsEngine::HSVtoRGB(fmod(wave * 0.5f + dist, 360.0f), 0.9f, 1.0f);
                // 决定光影厚度, 亮度取二者的最大值, 并且如果波纹亮度很大时给它增益, 这样不至于波纹被扫出的光晕完全盖死, 该出来的部分还是要出来一点的
                // 最后再按空间衰减
                float finalAlpha = max(secAlpha * 0.7f, (wave > 0.95f ? 0.4f : 0.0f)) * (1.0f - dist / radius);
                gfx->Plot(cx + x, cy + y, finalAlpha, color);
            }
        }
    }
}

void CyberClock::DrawLines()
{
    // 先划定两组线的初始位置
    float rOuter = radius + 30;
    float rInner = radius - 15;

    for (int i = 0; i < 180; i++)
    {
        float rad = i * 2 * PI / 180.0f;

        // 又要有周期, 又要看起来不完全规律, 就叠加两个波
        // 按 i 决定初相位, 还能整出连贯感
        float eqHeight = (sin(i * 0.5f + globalTime * 0.2f) * cos(i * 0.8f - globalTime * 0.1f) + 1.0f) * 15.0f; // 将乘积移到正数并且放大
        // 依旧正交分解
        float x1 = cx + sin(rad) * rOuter;
        float y1 = cy - cos(rad) * rOuter;
        float x2 = cx + sin(rad) * (rOuter + eqHeight);
        float y2 = cy - cos(rad) * (rOuter + eqHeight);
        // 得定一个主色系, 要不然颜色太杂了不好看
        COLORREF eqColor = GraphicsEngine::HSVtoRGB(180 + eqHeight * 5, 1.0f, 0.8f);
        gfx->DrawLineAA(x1, y1, x2, y2, eqColor, 0.6f);
    }

    // 然后是秒针刻度
    for (int i = 0; i < 60; ++i)
    {
        float rad = i * 6 * PI / 180.0f;

        // 依旧得到起点终点
        float x1 = cx + sin(rad) * rInner;
        float y1 = cy - cos(rad) * rInner;
        float x2 = cx + sin(rad) * radius;
        float y2 = cy - cos(rad) * radius;

        // 做余晖渐隐效果, 每个指针都会在每一帧变暗, 然后有一个亮度保底
        // 走到谁, 把谁的亮度调高, 然后放任不管又继续变暗
        tickBrightness[i] = max(0.5f, tickBrightness[i] - 0.01f);
        // 颜色也要跟着变, 高亮时是蓝色, 暗淡时是紫色
        COLORREF c = GraphicsEngine::HSVtoRGB(300 - tickBrightness[i] * 120, 1.f, tickBrightness[i]);
        // 每 5 个是整点的指针, 亮一点, 再加一个亮点
        if (i % 5 == 0)
        {
            gfx->DrawGlowPoint(x1, y1, 5, c, tickBrightness[i]);
            gfx->DrawLineAA(x1, y1, x2, y2, c, 1.0f);
        }
        else
        {
            gfx->DrawLineAA(x1, y1, x2, y2, c, tickBrightness[i] * 0.8f);
        }
    }
}

void CyberClock::DrawDialNumbers(int currentHour)
{
    setbkmode(TRANSPARENT);

    LOGFONT lf = { 0 };
    lf.lfHeight = 48;
    lf.lfWeight = FW_HEAVY;
    lf.lfQuality = ANTIALIASED_QUALITY;
    _tcscpy_s(lf.lfFaceName, _T("Niagara Solid"));
    settextstyle(&lf);

    // 前面预留出来的数字半径
    int numR = radius - 45;

    for (int i = 1; i <= 12; i++)
    {
        float rad = i * 30 * PI / 180.0f;
        int x = cx + sin(rad) * numR;
        int y = cy - cos(rad) * numR;

        TCHAR str[5];
        _stprintf_s(str, _T("%d"), i);

        int tw = textwidth(str) / 2;
        int th = textheight(str) / 2;

        // 当前小时高亮
        if (i == (currentHour % 12 == 0 ? 12 : currentHour % 12))
        {
            settextcolor(RGB(255, 255, 255));
            outtextxy(x - tw, y - th, str);
            // 上下左右都再画一遍就高亮了
            settextcolor(RGB(0, 255, 255));
            outtextxy(x - tw - 1, y - th, str);
            outtextxy(x - tw + 1, y - th, str);
            outtextxy(x - tw, y - th - 1, str);
            outtextxy(x - tw, y - th + 1, str);
            gfx->DrawGlowPoint(x, y, 25, RGB(0, 200, 255), 0.4f);
        }
        else
        {
            settextcolor(RGB(50, 120, 150));
            outtextxy(x - tw, y - th, str);
        }
    }
}

void CyberClock::DrawDigitalClock(int h, int m, int s, int ms)
{
    int dx = cx;
    int dy = cy + radius * 0.45f;
    int boxW = 160, boxH = 35;
    COLORREF boxColor = RGB(0, 220, 255);
    COLORREF accentColor = RGB(255, 0, 100);

    // 画框, 画三条线, 整点科技感
    for (int i = 0; i < 3; i++)
    {
        float off = i * 1.5f;
        // 上边及两侧斜切
        gfx->DrawLineAA(dx - boxW + 15, dy - boxH - off, dx + boxW - 15, dy - boxH - off, boxColor, 0.8f);
        gfx->DrawLineAA(dx - boxW - off, dy - boxH + 15, dx - boxW + 15 - off, dy - boxH - off, boxColor, 0.8f);
        gfx->DrawLineAA(dx + boxW + off, dy - boxH + 15, dx + boxW - 15 + off, dy - boxH - off, boxColor, 0.8f);

        // 下边及两侧斜切
        gfx->DrawLineAA(dx - boxW + 15, dy + boxH + off, dx + boxW - 15, dy + boxH + off, boxColor, 0.8f);
        gfx->DrawLineAA(dx - boxW - off, dy + boxH - 15, dx - boxW + 15 - off, dy + boxH + off, boxColor, 0.8f);
        gfx->DrawLineAA(dx + boxW + off, dy + boxH - 15, dx + boxW - 15 + off, dy + boxH + off, boxColor, 0.8f);

        // 垂直挡板
        gfx->DrawLineAA(dx - boxW - off, dy - boxH + 15, dx - boxW - off, dy + boxH - 15, boxColor, 0.8f);
        gfx->DrawLineAA(dx + boxW + off, dy - boxH + 15, dx + boxW + off, dy + boxH - 15, boxColor, 0.8f);
    }

    // 扫描线
    // 要重复扫描, 可以取模运算达到循环的目的
    float scanLineY = dy - boxH + fmod(globalTime * 1.5f, boxH * 2.0f);
    gfx->DrawLineAA(dx - boxW + 5, scanLineY, dx + boxW - 5, scanLineY, accentColor, 0.5f);

    // 对角的发光框
    gfx->DrawLineAA(dx - boxW - 10, dy - boxH - 5, dx - boxW + 10, dy - boxH - 5, accentColor, 1.0f);
    gfx->DrawLineAA(dx - boxW - 10, dy - boxH - 5, dx - boxW - 10, dy - boxH + 10, accentColor, 1.0f);

    gfx->DrawLineAA(dx + boxW + 10, dy + boxH + 5, dx + boxW - 10, dy + boxH + 5, accentColor, 1.0f);
    gfx->DrawLineAA(dx + boxW + 10, dy + boxH + 5, dx + boxW + 10, dy + boxH - 10, accentColor, 1.0f);

    TCHAR timeStr[32];
    _stprintf_s(timeStr, _T("%02d : %02d : %02d : %03d"), h, m, s, ms);

    LOGFONT lf = { 0 };
    lf.lfHeight = 28;
    lf.lfWeight = FW_BOLD;
    lf.lfQuality = ANTIALIASED_QUALITY;
    _tcscpy_s(lf.lfFaceName, _T("Consolas"));
    settextstyle(&lf);

    int tw = textwidth(timeStr) / 2;
    int th = textheight(timeStr) / 2;

    // 孩子们抖音来了
    settextcolor(RGB(255, 0, 100)); // 左红
    outtextxy(dx - tw - 2, dy - th, timeStr);

    settextcolor(RGB(0, 255, 255)); // 右蓝
    outtextxy(dx - tw + 2, dy - th, timeStr);

    settextcolor(RGB(255, 255, 255)); // 白主体
    outtextxy(dx - tw, dy - th, timeStr);
}

// 秒针末端整点粒子效果
void CyberClock::DrawParticles(float h, float m, float s, float ms)
{
    float secAngle = (s + ms / 1000.0f) * 6.0f * PI / 180.0f;
    float minAngle = (m + s / 60.0f) * 6.0f * PI / 180.0f;
    float hourAngle = ((int)h % 12 + m / 60.0f) * 30.0f * PI / 180.0f;

    // 把秒针的位置调到最亮
    tickBrightness[(int)s] = 1.0f;
    // 然后画秒针的余晖, 中心的波纹, 还有刻度与装饰线
    DrawGlow(secAngle);
    DrawLines();
    // 把指针做成箭头形
    auto DrawPointer = [&](float angle, float length, float width, COLORREF c)
        {
            float endX = cx + sin(angle) * length;
            float endY = cy - cos(angle) * length;
            // 把指针的宽度正交分解
            float nx = cos(angle) * width;
            float ny = sin(angle) * width;
            // 三点连线
            gfx->DrawLineAA(cx + nx, cy + ny, endX, endY, c, 0.9f);
            gfx->DrawLineAA(cx - nx, cy - ny, endX, endY, c, 0.9f);
            gfx->DrawLineAA(cx + nx, cy + ny, cx - nx, cy - ny, c, 0.9f);
            // 指针末尾再加个发光点
            gfx->DrawGlowPoint(endX, endY, 8, c, 1.2f);
        };

    COLORREF cHour = RGB(255, 80, 0);
    COLORREF cMin = RGB(0, 255, 150);
    COLORREF cSec = RGB(255, 0, 150);

    DrawPointer(hourAngle, radius * 0.4f, 7.0f, cHour);
    DrawPointer(minAngle, radius * 0.7f, 4.0f, cMin);

    // 秒针主体, 特殊关照一下
    // 依旧定位终点坐标
    float sx = cx + sin(secAngle) * (radius * 0.85f);
    float sy = cy - cos(secAngle) * (radius * 0.85f);
    // 依旧计算法向量
    // 一并给出重影偏移量
    float width = 2.0f;
    float nx = cos(secAngle) * width;
    float ny = sin(secAngle) * width;
    // 先画中线
    gfx->DrawLineAA(cx, cy, sx, sy, RGB(255, 255, 255), 1.0f);
    // 然后在法向量方向各自行进
    gfx->DrawLineAA(cx - nx, cy - ny, sx - nx, sy - ny, cSec, 0.6f);
    gfx->DrawLineAA(cx + nx, cy + ny, sx + nx, sy + ny, cSec, 0.6f);

    // 画粒子, 装逼来了
    // 粒子的弥散方向应该切向而非径向, 否则太傻了
    float tangentAngle = secAngle + PI / 2.0f;
    // 一帧弥散六组粒子
    for (int i = 0; i < 6; i++)
    {
        // 初始速度给随机, 这样粒子束能进一步扩散
        particles->Emit(sx, sy, 15.0f, cSec, tangentAngle, 2.5f + (rand() % 20) / 10.0f);
    }
    particles->UpdateAndDraw(cx, cy);

    gfx->DrawGlowPoint(cx, cy, 18, RGB(200, 255, 255), 1.5f);
}

void CyberClock::UpdateAndRender(int h, int m, int s, int ms)
{
    globalTime += 1.0f;

    DrawStars();
    DrawParticles(h, m, s, ms);
    DrawDialNumbers(h);
    DrawDigitalClock(h, m, s, ms);
}