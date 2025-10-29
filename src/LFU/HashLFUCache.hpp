#ifndef __HASHLFUCACHE_HPP__
#define __HASHLFUCACHE_HPP__
#include <iostream>
#include <memory>
#include <unordered_map>
#include <mutex>
#include <climits>
#include <vector>
#include <thread>
#include <cmath>
#include "LFUCache.hpp"

namespace myCache
{
    template <class Key, class Value>
    class HashLFUCache
    {
    private:
        size_t Hash(Key key)
        {
            std::hash<Key> hashFunc;
            return hashFunc(key);
        }

    public:
        HashLFUCache(size_t capacity, int sliceNum, int maxAverageNum = 10)
            //std::thread::hardware_concurrency()返回当前系统支持的并发线程数（即硬件线程数）的估计值。
            :_sliceNum(sliceNum > 0 ? sliceNum : std::thread::hardware_concurrency()),
             _capacity(capacity)    
        {
            size_t sliceSize = std::ceil(_capacity / static_cast<double>(_sliceNum));
            for(int i = 0; i < _sliceNum; i++)
            {
                _LFUSliceCaches.emplace_back(std::make_unique<LFUCache<Key, Value>>(sliceSize, maxAverageNum));
            }
        }

        void put(Key key, Value value)
        {
            size_t sliceIndex = Hash(key) % _sliceNum;
            _LFUSliceCaches[sliceIndex]->put(key, value);
        }

        bool get(Key key, Value& value)
        {
            size_t sliceIndex = Hash(key) % _sliceNum;
            return _LFUSliceCaches[sliceIndex]->get(key, value);
        }

        Value get(Key key)
        {
            Value value;
            get(key, value);
            return value;
        }

        void purge()
        {
            for(auto& cache : _LFUSliceCaches)
            {
                cache->purge();
            }
        }
        
    private:
        size_t _capacity; //缓存容量
        int _sliceNum; //切片鼠粮
        std::vector<std::unique_ptr<LFUCache<Key, Value>>> _LFUSliceCaches; //切片LFU缓存
    };
}

#endif