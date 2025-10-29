#include <iostream>
#include <queue>
#include <unordered_set>
#include <vector>

class FIFOCache
{
public:
    // 构造函数，初始化缓存容量
    FIFOCache(int cap) : capacity(cap)
    {}

    // 访问页面，返回缺页次数（true表示缺页）
    bool accessPage(int pageNum)
    {
        // 如果页面已在缓存中，不需要置换，直接返回false（未缺页）
        if (pageSet.find(pageNum) != pageSet.end())
        {
            return false;
        }

        // 缺页情况：页面不在缓存中
        // 如果缓存已满，需要移除最先进入的页面
        if (pageQueue.size() == capacity)
        {
            int oldestPage = pageQueue.front();
            pageQueue.pop();
            pageSet.erase(oldestPage);
        }

        // 将新页面加入缓存
        pageQueue.push(pageNum);
        pageSet.insert(pageNum);

        return true;
    }

    // 显示当前缓存中的页面
    void displayCache()
    {
        std::cout << "当前缓存内容: ";

        // 由于queue不支持直接遍历，我们需要临时复制内容
        std::queue<int> tempQueue = pageQueue;
        while (!tempQueue.empty())
        {
            std::cout << tempQueue.front() << " ";
            tempQueue.pop();
        }
        std::cout << std::endl;
    }

    // 获取缓存当前大小
    int getCurrentSize()
    {
        return pageQueue.size();
    }

    // 获取缓存容量
    int getCapacity()
    {
        return capacity;
    }

private:
    int capacity;               // 缓存容量
    std::queue<int> pageQueue;       // 存放页面顺序的队列
    std::unordered_set<int> pageSet; // 快速判断页面是否存在的集合
};