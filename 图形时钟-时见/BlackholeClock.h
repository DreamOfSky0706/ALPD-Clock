#pragma once
#include "GeneralClock.h"
#include <vector>
// 这是一个悲伤的故事嗯对, 其实这对文件原本叫 FluidClock.h/.cpp 的, 结果把水滴搓成黑洞了

// 黑洞几何结构
struct Blackhole
{
    // 这个表盘的运算量过大了, 必须要把开根号规避掉
    float x, y, radius2;
};

// 背景的光点
struct Starlight
{
    float x, y, speed, size;
    // 直接从初相位随机化
    float phase;
};

class BlackholeClock : public GeneralClock
{
private:
    float globalTime;
    std::vector<Starlight> starlights;

    void DrawBackground();
    void DrawBlackholes(int h, int m, int s, int ms);
    void DrawDialNumbers(int currentHour);
    void DrawDigitalClock(int h, int m, int s, int ms);

public:
    BlackholeClock(int x, int y, int r, GraphicsEngine* g);
    void UpdateAndRender(int h, int m, int s, int ms) override;
    void Enter() override;
    COLORREF GetBgColor() override
    {
        return RGB(0, 0, 25);
    }
};