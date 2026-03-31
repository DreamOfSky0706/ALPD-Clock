#include "BlackholeClock.h"
#include <tchar.h>
#include <stdio.h>

#ifndef PI
#define PI 3.14159265
#endif

BlackholeClock::BlackholeClock(int x, int y, int r, GraphicsEngine* g) : GeneralClock(x, y, r, g), globalTime(0)
{
    // 和赛博表盘一样, 先把背景的光点初始化好
    for (int i = 0; i < 60; i++)
    {
        starlights.push_back({ (float)(cx - radius + rand() % (radius * 2)), // 横坐标可以从最左到最右
                            (float)(cy + radius + rand() % 200), // 纵坐标只能从最下出发
                            0.2f + (rand() % 15) / 10.0f,
                            3.0f + (rand() % 8),
                            (float)(rand() % 100) });
    }
}

void BlackholeClock::Enter()
{
    globalTime = 0;
}

void BlackholeClock::DrawBackground()
{
    for (auto& starlight : starlights)
    {
        // 萤光点缓慢向上飘并带有轻微摇摆
        starlight.y -= starlight.speed;
        starlight.x += sin(starlight.y * 0.02f + starlight.phase) * 0.6f;

        // 飞出上边界后从下边界重置
        if (starlight.y < cy - radius - 50)
        {
            starlight.y = cy + radius + 50;
            // 水平方向重新随机
            starlight.x = cx - radius + rand() % (radius * 2);
        }

        // 判断是否在表盘范围内
        float dx = starlight.x - cx;
        float dy = starlight.y - cy;
        if (dx * dx + dy * dy < radius * radius)
        {
            // 光点的透明度和大小都要变化
            float flash = (sin(globalTime * 0.03f + starlight.phase) + 1.0f) * 0.5f;
            float currentSize = starlight.size + flash * 4.0f;

            // 光晕散开, 画两个透明度不同的叠起来就可以
            gfx->DrawGlowPoint(starlight.x, starlight.y, currentSize, RGB(180, 255, 50), 0.3f * flash);
            gfx->DrawGlowPoint(starlight.x, starlight.y, currentSize * 0.4f, RGB(255, 255, 255), 0.7f * flash);
        }
    }

    // 时钟外环也是逐点画
    for (float a = 0; a < 2 * PI; a += 0.025f)
    {
        gfx->Plot(cx + cos(a) * radius, cy + sin(a) * radius, 0.8f, RGB(255, 100, 0));
        gfx->Plot(cx + cos(a) * (radius - 5), cy + sin(a) * (radius - 5), 0.3f, RGB(200, 50, 0));
    }
}

// 黑洞吸积盘的变化参考了元球算法, 地理等高线以及一些相关的物理概念, 发明这些思路的人真的好天才
void BlackholeClock::DrawBlackholes(int h, int m, int s, int ms)
{
    float second = s + ms / 1000.0f;
    float minute = m + second / 60.0f;
    float hour = (h % 12) + minute / 60.0f;

    float angleSec = second * 6.0f * PI / 180.0f;
    float angleMin = minute * 6.0f * PI / 180.0f;
    float angleHour = hour * 30.0f * PI / 180.0f;

    // 维护一个黑洞列表
    std::vector<Blackhole> blackholes =
    {
        { (float)cx, (float)cy, 60.0f * 60.0f }, // 中心黑洞
        { cx + sin(angleHour) * (radius * 0.4f), cy - cos(angleHour) * (radius * 0.4f), 45.0f * 45.0f }, // 小时黑洞
        { cx + sin(angleMin) * (radius * 0.65f), cy - cos(angleMin) * (radius * 0.65f), 35.0f * 35.0f }, // 分钟黑洞
        { cx + sin(angleSec) * (radius * 0.85f), cy - cos(angleSec) * (radius * 0.85f), 25.0f * 25.0f } // 秒黑洞
    };

    // 同样划定一个扫描框, 对框内的每个像素进行势能计算
    int scanRange = radius - 5;
    for (int y = cy - scanRange; y <= cy + scanRange; y += 1)
    {
        for (int x = cx - scanRange; x <= cx + scanRange; x += 1)
        {
            // 初始规定为 0
            float energy = 0.0f;
            // 计算距离每个黑洞的距离, 然后按照其远近, 综合考虑黑洞的大小, 累加其势能
            for (const auto& b : blackholes)
            {
                float dist_x = x - b.x;
                float dist_y = y - b.y;
                float dist2 = dist_x * dist_x + dist_y * dist_y + 0.0001f;
                energy += b.radius2 / dist2;
            }

            // 势能达到阈值就开始渲染
            if (energy > 0.35f)
            {
                // 对于能量过大的部分, 当作进入了视界, 直接涂黑
                if (energy > 2.0f)
                {
                    float coreAA = (energy > 2.1f) ? 1.0f : (energy - 2.0f) * 10.0f;
                    gfx->Plot(x, y, coreAA, RGB(0, 0, 0));
                }
                // 接下来处理吸积盘的部分
                else
                {
                    // 既然已经达到阈值了, 现在就把它归一化, 这样方便处理
                    float normalizedEnergy = (energy - 0.35f) / 1.65f;

                    // 接下来要让吸积盘动起来, 又不会在交界处出现异常
                    // 为了方便操作, 首先先将当前像素点的坐标转化为相对表盘中心的极角, 这样子之后可以用角度处理像素
                    // 定位以后, 核心目的还是决定每个像素点到底是暗还是亮
                    // 首先, 先把能量在阈值以上的像素点亮
                    // 接着, 由于能量是向外单调递减的, 如果想模拟出亮暗亮暗的波动情况, 可以套一层三角函数, 这样静态吸积盘就有了
                    // 然后, 为了让吸积盘动起来, 可以把时间加进来, 吸积盘方向向内, 因此前面应该加负号
                    // 最后, 为了让吸积盘转起来, 但是又不能在相互作用时产生异常, 需要用统一的参考标准, 而传给标准的值不同
                    // 则用不同位置的角度信息作为近似, 这样做并非最优, 但比较直观, 我也没时间继续优化了
                    float angleToCenter = atan2(y - cy, x - cx);
                    float swirl = sin(energy * 20.0f - globalTime * 0.2f + angleToCenter * 2.0f);
                    // 然后把 [-1,1] 的取值归一化
                    swirl = (swirl + 1.0f) * 0.5f;

                    // 为了弥补吸积盘转动算法的缺陷, 核心手法是让吸积盘不对称即可, 这里想到了多普勒效应
                    // 实际上只需要一侧偏亮，一侧偏暗即可, 那还是用角度信息, 再加上时间, 套一层三角函数, 就能实现整体变化了
                    float doppler = sin(angleToCenter - globalTime * 0.05f);
                    // 依旧归一化
                    doppler = (doppler + 1.0f) * 0.5f;

                    // 将上面得出的结果转化为颜色
                    // 牛魔的, 这里调了好久才找到比较合理的配色
                    int r = 255;
                    int g = (int)(80 + normalizedEnergy * 120 + swirl * 55 * doppler);
                    int b = (int)(normalizedEnergy * 200 * doppler);

                    // 边缘抗锯齿
                    // 把一定小范围内的透明度与势能建立线性关系, 其他的部分涂满
                    float alpha = 1.0f;
                    // 0.35~0.5 范围内的, 映射到透明度 0~1 上, 这样就能淡出
                    if (energy < 0.5f)
                    {
                        alpha = (energy - 0.35f) * (1.0f / 0.15f);
                    }
                    // 1.8~2.0 范围内的, 反向映射到 1~0 上, 同样淡出
                    else if (energy > 1.8f)
                    {
                        alpha = (2.0f - energy) * 5.0f;
                    }

                    // 画图, 为了避免极端情况, 取 0~255 范围内的中间值
                    gfx->Plot(x, y, alpha, RGB(min(255, max(0, r)), min(255, max(0, g)), min(255, max(0, b))));

                    // 黑洞部分不能透出背景, 要再画一遍黑色
                    if (energy > 1.8f)
                    {
                        gfx->Plot(x, y, (energy - 1.8f) * 5.0f, RGB(0, 0, 0));
                    }
                }
            }
        }
    }
}

void BlackholeClock::DrawDialNumbers(int currentHour)
{
    setbkmode(TRANSPARENT);
    LOGFONT lf = { 0 };
    lf.lfHeight = 30;
    lf.lfWeight = FW_BOLD;
    lf.lfQuality = ANTIALIASED_QUALITY;
    _tcscpy_s(lf.lfFaceName, _T("Century Gothic"));
    settextstyle(&lf);

    int numR = radius - 35;

    for (int i = 1; i <= 12; i++)
    {
        float rad = i * 30 * PI / 180.0f;
        int x = cx + sin(rad) * numR;
        int y = cy - cos(rad) * numR;

        TCHAR str[5];
        _stprintf_s(str, _T("%d"), i);
        int tw = textwidth(str) / 2;
        int th = textheight(str) / 2;

        // 依旧主体旁边再画俩数字模拟发光
        settextcolor(RGB(255, 100, 0));
        outtextxy(x - tw - 1, y - th - 1, str);
        outtextxy(x - tw + 1, y - th + 1, str);

        settextcolor(RGB(255, 230, 200));
        outtextxy(x - tw, y - th, str);
    }
}

void BlackholeClock::DrawDigitalClock(int h, int m, int s, int ms)
{
    int dx = cx;
    int dy = cy + radius * 0.45f;
    int boxW = 150, boxH = 35;

    // 依旧画框
    for (int i = 0; i < 4; i++)
    {
        float alpha = 0.5f - i * 0.1f;
        COLORREF edgeCol = RGB(255, 100, 0);
        gfx->DrawLineAA(dx - boxW - i, dy - boxH - i, dx + boxW + i, dy - boxH - i, edgeCol, alpha);
        gfx->DrawLineAA(dx - boxW - i, dy + boxH + i, dx + boxW + i, dy + boxH + i, edgeCol, alpha);
        gfx->DrawLineAA(dx - boxW - i, dy - boxH - i, dx - boxW - i, dy + boxH + i, edgeCol, alpha);
        gfx->DrawLineAA(dx + boxW + i, dy - boxH - i, dx + boxW + i, dy + boxH + i, edgeCol, alpha);
    }

    TCHAR timeStr[32];
    _stprintf_s(timeStr, _T("%02d : %02d : %02d . %03d"), h, m, s, ms);

    setbkmode(TRANSPARENT);
    LOGFONT lf = { 0 };
    lf.lfHeight = 32;
    lf.lfWeight = FW_NORMAL;
    lf.lfQuality = ANTIALIASED_QUALITY;
    _tcscpy_s(lf.lfFaceName, _T("Agency FB"));
    settextstyle(&lf);

    int tw = textwidth(timeStr) / 2;
    int th = textheight(timeStr) / 2;

    settextcolor(RGB(150, 0, 0));
    outtextxy(dx - tw + 2, dy - th + 2, timeStr);

    settextcolor(RGB(255, 255, 255));
    outtextxy(dx - tw, dy - th, timeStr);
}

void BlackholeClock::UpdateAndRender(int h, int m, int s, int ms)
{
    globalTime += 1.0f;
    DrawBackground();
    DrawBlackholes(h, m, s, ms);
    DrawDialNumbers(h);
    DrawDigitalClock(h, m, s, ms);
}