#include "../HashLFUCache.hpp"

using namespace myCache;
using namespace std;

HashLFUCache<int,int> hashLfu(1000,10,50);

void threadFunc()
{
    for(int i = 0; i < 20; i++)
    {
        hashLfu.put(i, i);
        hashLfu.get(i);
    }
}

void test(int n)
{
    for(int i = 1; i <= 5; i++)
    {
        hashLfu.put(1,1);
        hashLfu.put(2,2);
        hashLfu.put(3,3);
    }
    hashLfu.put(4,4);
    for(int i = 1; i <= 10; i++)
    {
        int val;
        if(hashLfu.get(i, val))
        {
            cout << "tread: " << n << "缓存命中 key：" << i << " value：" << val << endl;
        }
        else
        {
            cout << "tread: " << n << "缓存未命中 key：" << i << endl;
        }
    }
}

int main()  
{

    return 0;
}