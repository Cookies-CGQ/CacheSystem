#ifndef __ARC_CACHE_HPP__
#define __ARC_CACHE_HPP__

#include <iostream>
#include <memory>
#include "ArcLruPart.hpp"
#include "ArcLfuPart.hpp"
#include "CachePolicy.hpp"

namespace myCache
{
    template<class Key, class Value>
    class ArcCache : public CachePolicy<Key,Value>
    {
    private:
        bool checkGhostCaches(Key key)
        {
            bool inGhost = false;
            if(_lruPart->checkGhost(key))
            {
                if(_lfuPart->decreaseCapacity())
                {
                    _lruPart->increaseCapacity();
                }
                inGhost = true;
            }
            else if(_lfuPart->checkGhost(key))
            {
                if(_lruPart->decreaseCapacity())
                {
                    _lfuPart->increaseCapacity();
                }
                inGhost = true;
            }
            return inGhost;
        }   

    public:
        explicit ArcCache(size_t capacity = 10, size_t transformThreshold = 2)
            :_capacity(capacity),
             _transformThreshold(transformThreshold),
             _lruPart(std::make_unique<ArcLruPart<Key, Value>>(capacity, transformThreshold)),
             _lfuPart(std::make_unique<ArcLfuPart<Key, Value>>(capacity, transformThreshold))
        {}

        ~ArcCache() override = default;

        void put(Key key, Value value) override
        {
            checkGhostCaches(key);

            //插入lru
            _lruPart->put(key, value);
            //判断lfu有没有，有则更新lfu部分
            bool inLfu = _lfuPart->contain(key);
            if(inLfu)
            {
                _lfuPart->put(key, value);
            }
        }

        bool get(Key key, Value& value) override
        {
            checkGhostCaches(key);
            
            bool shouldTransform = false;
            if(_lruPart->get(key, value, shouldTransform))
            {
                if(shouldTransform)
                {
                    _lfuPart->put(key, value);
                }
                return true;
            }
            return _lfuPart->get(key, value);   
        }

        Value get(Key key) override
        {
            Value value{};
            get(key, value);
            return value;
        }

    private:
        size_t _capacity;
        size_t _transformThreshold;
        std::unique_ptr<ArcLruPart<Key, Value>> _lruPart;
        std::unique_ptr<ArcLfuPart<Key, Value>> _lfuPart;
    };
}

#endif