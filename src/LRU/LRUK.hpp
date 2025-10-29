#ifndef __LRUK_HPP__
#define __LRUK_HPP__

#include <iostream>
#include <memory>
#include <unordered_map>
#include "LRU.hpp"

namespace myCache
{
    template <class Key, class Value>
    class LRUKCache:public LRUCache<Key, Value>
    {
    public:
        LRUKCache(int capacity, int historyCapacity, int k)
            :LRUCache<Key, Value>(capacity), 
            _k(k),
            _historyList(std::make_unique<LRUCache<Key,size_t>>(historyCapacity))
        {}

        Value get(Key key)
        {
            //尝试从主缓存中获取数据
            Value value{};
            bool inMainCache = LRUCache<Key, Value>::get(key, value);

            //获取并更新访问历史计数
            //如果在_historyList存在，则返回的是历史访问计数
            //如果不存在，则返回0（取决于get函数）
            size_t historyCount = _historyList->get(key);
            historyCount++;
            _historyList->put(key, historyCount);

            //如果主缓存有，直接返回
            if(inMainCache)
            {
                return value;
            }

            //如果主缓存没有，尝试从历史缓存中获取数据
            if(historyCount >= _k)
            {
                auto it = _historyValueMap.find(key);
                if(it != _historyValueMap.end())
                {
                    //有历史值，将其添加到主缓存
                    Value storedValue = it->second;  
                    //从历史记录移除
                    _historyList->remove(key);
                    _historyValueMap.erase(it);

                    //添加到主缓存
                    LRUCache<Key, Value>::put(key, storedValue);

                    return storedValue;
                }
                //没有历史值记录，无法添加到缓存，返回默认值
            }
            //数据不在主缓存且不满足添加条件，返回默认值
            return value;
        }

        void put(Key key, Value value)
        {
            //检查是否已在主缓存
            Value exitingValue{};
            bool inMainCache = LRUCache<Key, Value>::get(key, exitingValue);
            
            if(inMainCache)
            {
                //如果已在主缓存，直接更新值
                LRUCache<Key, Value>::put(key, value);
                return;
            }
            
            //如果不存在于主缓存
            //获取并更新访问历史
            size_t historyCount = _historyList->get(key);
            historyCount++;
            _historyList->put(key, historyCount);

            //保存值到历史记录映射，供后续get操作使用
            _historyValueMap[key] = value;

            //检查是否达到k次访问阈值
            if(historyCount >= _k)
            {
                //如果达到，将历史值添加到主缓存
                _historyList->remove(key);
                _historyValueMap.erase(key);
                LRUCache<Key, Value>::put(key, value);
            }
        }

    private:
        int _k; // 进入缓存队列的评判标准
        std::unique_ptr<LRUCache<Key, size_t>> _historyList; // 用于存储key的历史访问计数
        std::unordered_map<Key, Value> _historyValueMap; // 存储未达到k次访问的数据值
    };
}

#endif