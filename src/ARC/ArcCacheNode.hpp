#ifndef __ARC_CACHE_NODE_HPP__
#define __ARC_CACHE_NODE_HPP__

#include <memory>

namespace myCache
{
    template<class Key, class Value>
    class ArcNode
    {
        template<class K, class V>
        friend class ArcLruPart;
        template<class K, class V>
        friend class ArcLfuPart;

    private:
        Key _key;
        Value _value;
        size_t _accessCount;
        std::weak_ptr<ArcNode> _prev;
        std::shared_ptr<ArcNode> _next;
    public:
        ArcNode()
            :_accessCount(1),
             _next(nullptr)
        {}

        ArcNode(Key key, Value value)
            :_key(key),
             _value(value),
             _accessCount(1),
             _next(nullptr)
        {}

        Key getKey() const
        {
            return _key;
        }
        
        Value getValue() const
        {
            return _value;
        }

        size_t getAccessCount() const
        {
            return _accessCount;
        }

        void setValue(const Value& value)
        {
            _value = value;
        }

        void incrementAccessCount()
        {
            _accessCount++;
        }
    };
}

#endif