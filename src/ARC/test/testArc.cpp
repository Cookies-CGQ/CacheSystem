#include "../ArcCache.hpp"
using namespace myCache;
using namespace std;

void test()
{
    ArcCache<int,int> cache(5, 2);
    cache.put(1,1);
    cache.put(1,1);
    cache.put(1,1);
    cache.put(1,1);
    cache.put(2,2);
    cache.put(3,3);
    cache.put(4,4);
    cache.put(5,5);
    cache.put(5,5);
    cache.put(6,6);
    cache.put(5,5);

    for(int i = 1; i <= 10; i++)
    {
        int value = 0;
        if(cache.get(i,value))
        {
            cout << "缓冲命中：" << i << " = " << value << endl;
        }
        else
        {
            cout << "缓冲未命中：" << i << endl;
        }
    }
}

int main()
{
    test();
    return 0;
}