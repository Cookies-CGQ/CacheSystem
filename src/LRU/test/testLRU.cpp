#include "../LRU.hpp"
using namespace std;

int main()
{
    using namespace myCache;
    LRUCache<int, int> lruCache(5);
    for(int i = 0; i < 5; i++)
    {
        lruCache.put(i, i);
    }
    for(int i = 0; i < 10; i++)
    {
        if(lruCache.get(i,i))
        {
            cout << "get " << i << " success" << endl;
        }
        else
        {
            cout << "get " << i << " failed" << endl;
        }
        lruCache.put(i, i);
    }
    
    return 0;
}