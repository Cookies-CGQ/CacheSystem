#include "../LRUK.hpp"

int main()
{
    using namespace myCache;
    
    LRUKCache<int, int> cache(3,3,2);
    cache.put(1, 1);
    cache.put(2, 2);
    cache.put(3, 3);
    cache.put(4, 4);
    cache.put(5, 5);
    cache.put(6, 6);
    cache.put(6, 6);
    cache.put(6, 6);

    std::cout << cache.get(1) << std::endl;
    std::cout << cache.get(2) << std::endl;
    std::cout << cache.get(3) << std::endl;
    std::cout << cache.get(4) << std::endl;
    std::cout << cache.get(5) << std::endl;
    std::cout << cache.get(6) << std::endl;

    for(auto e : cache._historyValueMap)
    {
        std::cout << e.first << " " << e.second << std::endl;
    }

    return 0;
}