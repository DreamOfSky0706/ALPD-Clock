#pragma once
#include "GeneralClock.h"
#include "Particle.h"
#include <vector>
#include <tchar.h>

struct Star
{
    float x, y, z;
    COLORREF color;
};
struct Point
{
    int x, y;
    COLORREF c;
};

class CyberClock : public GeneralClock
{
private:
    ParticleSystem* particles;
    float globalTime;
    std::vector<Star> stars;
    // 让秒针刻度随时间变化, 记录每个刻度的明度
    float tickBrightness[60] = {};
    // 画背景的星空
    void DrawStars();
    // 画波纹
    void DrawGlow(float secAngle);
    // 画外圈的装饰线
    void DrawLines();
    // 表盘数字
    void DrawDialNumbers(int currentHour);
    // 画数字时钟
    void DrawDigitalClock(int h, int m, int s, int ms);
    // 画粒子效果
    void DrawParticles(float h, float m, float s, float ms);

public:
    CyberClock(int x, int y, int r, GraphicsEngine* g);
    ~CyberClock();
    void UpdateAndRender(int h, int m, int s, int ms) override;
};