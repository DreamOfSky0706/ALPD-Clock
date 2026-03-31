#pragma once
#include "GraphicsEngine.h"
#include <vector>

// 把单个粒子设置为结构体, 这样方便操作
struct Particle
{
    float x, y;
    float vx, vy;
    // 粒子模拟出引力的效果
    float force;
    // 粒子的生命周期
    float life, maxLife;
    COLORREF color;
    float size;
};

// 再设置粒子群
class ParticleSystem
{
private:
    // 该粒子群里所有的粒子列表
    std::vector<Particle> particles;
    // 接入绘图
    GraphicsEngine* gfx;

public:
    ParticleSystem(GraphicsEngine* g);
    // 往外弥散, 需要有位置, 速度, 颜色, 发射角, 发射宽度等信息
    void Emit(float x, float y, float spread, COLORREF color, float angle, float speed);
    // 实际绘制
    void UpdateAndDraw(float cx, float cy);
};