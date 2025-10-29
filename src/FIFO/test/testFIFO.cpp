#include <iostream>
#include "../FIFOCache.hpp"

int main()
{
    // 创建容量为3的FIFO缓存
    FIFOCache cache(3);

    // 测试页面访问序列
    std::vector<int> pageAccesses = {1, 2, 3, 4, 1, 2, 5, 1, 2, 3, 4, 5};
    int pageFaults = 0;

    std::cout << "FIFO缓存置换算法演示（缓存容量：3）" << std::endl;
    std::cout << "页面访问序列: ";
    for (int page : pageAccesses)
    {
        std::cout << page << " ";
    }
    std::cout << std::endl << std::endl;

    // 模拟页面访问
    for (int i = 0; i < pageAccesses.size(); ++i)
    {
        int page = pageAccesses[i];
        bool isPageFault = cache.accessPage(page);

        if (isPageFault)
        {
            pageFaults++;
            std::cout << "访问页面 " << page << " -> 缺页! ";
        }
        else
        {
            std::cout << "访问页面 " << page << " -> 命中! ";
        }

        cache.displayCache();
    }

    std::cout << std::endl
         << "总缺页次数: " << pageFaults << std::endl;
    std::cout << "缺页率: " << (double)pageFaults / pageAccesses.size() * 100 << "%" << std::endl;

    return 0;
}