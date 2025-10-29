#ifndef __HASH_LRU_HPP__
#define __HASH_LRU_HPP__

#include <iostream>
#include <vector>
#include <thread>
#include <cmath>
#include "LRU.hpp"

namespace myCache
{
    template<class Key, class Value>
    class HashLRUCache
    {
    private:
        size_t Hash(Key key)
        {
            std::hash<Key> hashFunc;
            return hashFunc(key);
        }
    public:
        HashLRUCache(size_t capacity, int sliceNum)
            :_capacity(capacity),
             _sliceNum(sliceNum > 0 ? sliceNum : std::thread::hardware_concurrency())
        {
            size_t sliceSize = std::ceil(capacity / static_cast<double>(_sliceNum));
            for(int i = 0; i < _sliceNum; i++)
            {
                _LRUSliceCaches.emplace_back(std::make_unique<LRUCache<Key, Value>>(sliceSize));
            }
        }

        void put(Key key, Value value)
        {
            size_t sliceIndex = Hash(key) % _sliceNum;
            _LRUSliceCaches[sliceIndex]->put(key, value);
        }

        bool get(Key key, Value& value)
        {
            size_t sliceIndex = Hash(key) % _sliceNum;
            return _LRUSliceCaches[sliceIndex]->get(key, value);
        }
        
        Value get(Key key)
        {
            Value value;
            //memset(&value, 0, sizeof(Value));
            get(key, value);
            return value;
        }

    private:
        size_t _capacity; //容量
        int _sliceNum; //切片数量
        std::vector<std::unique_ptr<LRUCache<Key, Value>>> _LRUSliceCaches; //切片LRU缓存
    };
}

#endif

