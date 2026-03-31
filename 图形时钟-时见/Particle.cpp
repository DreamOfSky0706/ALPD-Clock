#include "Particle.h"
#include <cstdlib>

#ifndef PI
#define PI 3.14159265358979323846
#endif

ParticleSystem::ParticleSystem(GraphicsEngine* g) : gfx(g) {}

void ParticleSystem::Emit(float x, float y, float spread, COLORREF color, float angle, float speed)
{
    Particle p;
    // 先放置粒子
    // 让粒子群有一定的宽度和厚度, 可以在垂直于发射方向的两侧安排粒子，形成粒子束
    float offsetR = ((rand() % 100) / 100.0f - 0.5f) * spread; // 生成 ±spread/2 的随机数, 决定粒子偏离中心线的距离
    // 先把粒子放在初始位置, 再按移动距离正交分解, 同时沿着法向量方向前进
    p.x = x + cos(angle + PI / 2.0f) * offsetR;
    p.y = y + sin(angle + PI / 2.0f) * offsetR;

    // 再规定粒子的发射方向
    // 我真服了, 找了半天问题在哪原来角度是弧度制
    float sprayAngle = angle + ((rand() % 100) / 100.0f - 0.5f) * 1.0f; // 弧度制范围 1rad 就够了
    // 粒子速度需要不一样, 否则太整齐了, 可以在基础速度上再加一个随机数, 两个方向不同还能呈现更大的范围
    p.vx = cos(sprayAngle) * speed + ((rand() % 10) - 5) * 0.1f;
    p.vy = sin(sprayAngle) * speed + ((rand() % 10) - 5) * 0.1f;

    // 让粒子转起来, 设置一个类似引力的参数, 改变它的速度方向
    p.force = ((rand() % 100) / 100.0f - 0.5f) * 0.2f;
    // 管理粒子的生命周期, 一个用来做计时器, 一个用来留档, 计算粒子消逝的比例
    p.maxLife = p.life = 40.0f + rand() % 40;
    p.color = color;
    // 粒子的初始大小随机
    p.size = 4.0f + (rand() % 8);
    particles.push_back(p);
}

void ParticleSystem::UpdateAndDraw(float cx, float cy)
{
    // 绘图时以单个粒子为单位绘制
    for (auto it = particles.begin(); it != particles.end();)
    {
        // 让粒子转起来
        // 先计算粒子指向中心点的方向向量
        float dirX = cx - it->x;
        float dirY = cy - it->y;
        float len = sqrt(dirX * dirX + dirY * dirY);
        if (len > 0.0001f) // 防止除零错误
        {
            // 向量 (x,y) 的法向量是 (y,-x)
            // 再除以长度得到单位法向量, 这样就指向切线方向
            // 再乘以引力的系数就得到偏转的速度, 加到原有速度则一边平移一边旋转
            it->vx += (dirY / len) * it->force;
            it->vy += (-dirX / len) * it->force;
        }

        // 粒子减速也不能是线性的, 否则太死板了, 按指数衰减比较好
        it->vx *= 0.95f;
        it->vy *= 0.95f;

        it->x += it->vx;
        it->y += it->vy;
        it->life -= 1.0f;

        // 生命周期到头, 则移除粒子
        if (it->life <= 0)
        {
            it = particles.erase(it);
        }
        // 根据粒子存在的时间占其总生命周期的比例, 控制其透明度
        else
        {
            float alpha = it->life / it->maxLife;
            // 刚发射出的粒子是白色, 这样动画更流畅符合直觉
            // 变得稍微透明了以后再恢复其本色
            COLORREF renderColor = (alpha > 0.8f) ? RGB(255, 255, 255) : it->color;
            // 粒子要慢慢变小, 因此 size 也要乘以 alpha, 再加一个保底防止完全消失
            gfx->DrawGlowPoint(it->x, it->y, it->size * alpha + 2.0f, renderColor, alpha * 0.8f);
            // 我真服了, 我说怎么半天看不见个啥东西, 忘记移动指针了
            // 指针指向下一个粒子
            ++it;
        }
    }
}