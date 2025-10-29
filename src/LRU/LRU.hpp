#ifndef __LRU_HPP__
#define __LRU_HPP__

#include <iostream>
#include <memory>
#include <unordered_map>   
#include <mutex>
#include <cstring>
#include "CachePolicy.hpp"

namespace myCache
{
    //前向声明
    template<class Key, class Value>
    class LRUCache;

    template<class Key, class Value>
    class LRUNode
    {
        typedef LRUNode<Key,Value> Node;
        friend class LRUCache<Key, Value>;
    private:
        Key _key;
        Value _value;
        size_t _accessCount; //访问次数
        std::weak_ptr<Node> _prev; //weak_ptr打破了循环引用
        std::shared_ptr<Node> _next;
    public:
        LRUNode(Key key, Value value)
            :_key(key), 
             _value(value),
             _accessCount(1)
        {}
        //获取key
        Key getKey() const
        {
            return _key;
        }
        //获取value
        Value getValue() const
        {
            return _value;
        }
        //设置value
        void setValue(const Value& value)
        {
            _value = value;
        }
        //获取访问次数
        size_t getAccessCount() const
        {
            return _accessCount;
        }
        //增加访问次数
        void incrementAccessCount()
        {
            _accessCount++;
        }
    };

    template<class Key, class Value>
    class LRUCache : public CachePolicy<Key, Value>
    {
        typedef LRUNode<Key, Value> Node;
        typedef std::shared_ptr<Node> NodePtr;
        typedef std::unordered_map<Key, NodePtr> NodeMap;

    private:
        //更新已存在的节点
        void updateExistringNode(NodePtr node, const Value& value)
        {
            node->setValue(value);
            moveToMostRecent(node);
        }

        //添加新节点
        void addNewNode(const Key& key, const Value& value)
        {
            if(_nodeMap.size() >= _capacity)
            {
                //如果缓存已满，则删除head节点再插入
                evictLeastRecent();
            }
            NodePtr newNode = std::make_shared<Node>(key, value);
            _nodeMap[key] = newNode;
            insertNode(newNode);
        }

        //移动节点到tail
        void moveToMostRecent(NodePtr node)
        {
            removeNode(node);
            insertNode(node);
        }

        //断开节点与链表的联系
        void removeNode(NodePtr node)
        {
            if(!node->_prev.expired() && node->_next)
            {
                auto prev = node->_prev.lock();
                prev->_next = node->_next;
                node->_next->_prev = prev;
                node->_next = nullptr;
            }
        }

        // 驱逐最近最少访问
        void evictLeastRecent()
        {
            NodePtr leastRecent = _head->_next;
            removeNode(leastRecent);
            _nodeMap.erase(leastRecent->getKey());
        }
        
        // 插入节点
        void insertNode(NodePtr node)
        {
            node->_next = _tail;
            node->_prev = _tail->_prev;
            _tail->_prev.lock()->_next = node;
            _tail->_prev = node;
        }

    public:
        LRUCache(int capacity)
            :_capacity(capacity),
             _nodeMap(),
             _mutex()
        {
            _head = std::make_shared<Node>(Key(), Value());
            _tail = std::make_shared<Node>(Key(), Value());
            _head->_next = _tail;
            _tail->_prev = _head;
        }

        ~LRUCache() override = default; //默认析构函数
        
        // 添加缓存接口
        void put(Key key, Value value) override
        {
            if(_capacity <= 0)
                return;
            
            std::lock_guard<std::mutex> lock(_mutex);
            auto it = _nodeMap.find(key);
            if(it != _nodeMap.end())
            {
                //如果当前节点存在，则更新数据并移动到tail
                updateExistringNode(it->second, value);//更新并移动
                return;
            }
            //如果当前节点不存在，则插入到tail
            //如果缓存已满，则删除head节点再插入
            //如果缓存未满，则插入到tail
            addNewNode(key, value);
        }
        // key是传入参数  访问到的值以传出参数的形式返回 | 访问成功返回true
        bool get(Key key, Value& value) override
        {
            std::lock_guard<std::mutex> lock(_mutex);
            auto it = _nodeMap.find(key);
            if(it != _nodeMap.end())
            {
                //如果存在则更新访问次数并移动到tail
                moveToMostRecent(it->second);//移动到tail
                value = it->second->getValue();//返回value
                return true;
            }
            //如果不存在则返回false
            return false;
        }
        // 如果缓存中能找到key，则直接返回value
        Value get(Key key) override
        {
            Value value;
            //memset(&value, 0, sizeof(Value));
            get(key, value);
            return value;
        }
        //删除
        void remove(Key key)
        {
            std::lock_guard<std::mutex> lock(_mutex);
            auto it = _nodeMap.find(key);
            if(it != _nodeMap.end())
            {
                removeNode(it->second);
                _nodeMap.erase(it);
            }
        }

    private:
        int _capacity; //缓存容量
        NodeMap _nodeMap; //节点映射表<Key, NodePtr>
        std::mutex _mutex;
        NodePtr _head; //头节点--最近最久未使用
        NodePtr _tail; //尾节点--最近使用
    };
}

#endif