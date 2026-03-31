#pragma once
#include <cmath>

#ifndef PI
#define PI 3.14159265
#endif

// 模拟弹簧的动效, 可以用在具体的变量上
struct Spring
{
    // 当前值与目标值
    float value;
    float target;
    // 速度
    float velocity;
    // 劲度系数和阻尼
    float tension;
    float damping;

    // 先设一点初始参数防止出问题
    Spring(float init = 0.0f, float tension = 0.15f, float damping = 0.75f)
        : value(init), target(init), velocity(0.0f), tension(tension), damping(damping) {}

    void Update()
    {
        // F = k*x
        float force = (target - value) * tension;
        // a = F/m, m=1 且单位时间过后 v = F
        velocity = (velocity + force) * damping;
        value += velocity;
    }
};