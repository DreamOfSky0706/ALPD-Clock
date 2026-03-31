#pragma once
#include <vector>
#include "GeneralClock.h"

class ClockManager
{
private:
    // 存指针而非表盘本身
    std::vector<GeneralClock*> clocks;
    // 标识每个表盘的编号
    int currentIndex;

public:
    ClockManager() : currentIndex(0) {}
    // 虚构函数要逐个删除
    ~ClockManager()
    {
        for (auto clock : clocks)
        {
            delete clock;
        }
    }

    void AddClock(GeneralClock* clock)
    {
        clocks.push_back(clock);
    }

    // 抽象表盘的进入得从 Enter 开始要不然没背景, 打个补丁凑合一下
    void InitClock(int index)
    {
        if (clocks.empty() || index < 0 || index >= clocks.size())
        {
            return;
        }
        currentIndex = index;
        clocks[currentIndex]->Enter();
    }

    void SetClock(int index)
    {
        // 无表盘, 当前表盘, 索引超范围都拦截
        if (clocks.empty() || index < 0 || index >= clocks.size() || index == currentIndex)
        {
            return;
        }
        clocks[currentIndex]->Exit();
        currentIndex = index;
        clocks[currentIndex]->Enter();
    }

    void UpdateAndRender(int h, int m, int s, int ms)
    {
        if (!clocks.empty())
        {
            clocks[currentIndex]->UpdateAndRender(h, m, s, ms);
        }
    }

    // 获取当前表盘的背景色
    COLORREF GetCurrentBgColor()
    {
        if (clocks.empty())
        {
            return RGB(0, 0, 0);
        }
        return clocks[currentIndex]->GetBgColor(); // 其实没必要每个都写, 忘了就用默认值
    }

    int GetCurrentIndex() const
    {
        return currentIndex;
    }
};