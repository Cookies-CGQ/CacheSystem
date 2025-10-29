#ifndef __ARCLRU_PART_HPP__
#define __ARCLRU_PART_HPP__

#include <iostream>
#include <memory>
#include <vector>
#include <unordered_map>
#include <mutex>
#include "ArcCacheNode.hpp"

namespace myCache
{
    template<class Key, class Value>
    class ArcLruPart
    {
    public:
        typedef ArcNode<Key, Value> NodeType;
        typedef std::shared_ptr<NodeType> NodePtr;
        typedef std::unordered_map<Key, NodePtr> NodeMap;
    private:
        //用于插入时，更新已经存在的节点
        bool updateExistingNode(NodePtr node, const Value& value) 
        {
            node->setValue(value);
            moveToFront(node);
            return true;
        }

        //添加新节点
        bool addNewNode(const Key& key, const Value& value)
        {
            if(_mainCache.size() >= _capacity)
            {
                //驱逐最近最少访问
                evictLeastRecent();
            }
            NodePtr newNode = std::make_shared<NodeType>(key, value);
            _mainCache[key] = newNode;
            addToFront(newNode);
            return true;
        }

        //用于获取节点时，更新节点
        bool updateNodeAccess(NodePtr node)
        {
            moveToFront(node);
            node->incrementAccessCount();
            return node->getAccessCount() >= _transformThreshold;
        }

        //添加到头部
        void moveToFront(NodePtr node)
        {
            if(!node->_prev.expired() && node->_next)
            {
                auto prev = node->_prev.lock();
                prev->_next = node->_next;
                node->_next->_prev = prev;
                node->_next = nullptr; //清空,防止悬空引用
            }
            //添加到头部
            addToFront(node);
        }
        
        //添加到头部
        void addToFront(NodePtr node)
        {
            node->_next = _mainHead->_next;
            node->_prev = _mainHead;
            _mainHead->_next->_prev = node;
            _mainHead->_next = node;
        }

        //移除最近最少使用节点
        void evictLeastRecent()
        {
            NodePtr leastRecent = _mainTail->_prev.lock();
            if(!leastRecent || leastRecent == _mainHead)
                return;
            //从主链表移除
            removeFromMain(leastRecent);
            //添加到淘汰链表
            if(_ghostCache.size() >= _ghostCapacity)
            {
                //驱逐淘汰链表最近最少访问
                removeOldestGhost();
            }
            addToGhost(leastRecent);
            //从主缓存映射中移除
            _mainCache.erase(leastRecent->getKey());   
        }

        //从主链表移除节点
        void removeFromMain(NodePtr node)
        {
            if(!node->_prev.expired() && node->_next)
            {
                auto prev = node->_prev.lock();
                prev->_next = node->_next;
                node->_next->_prev = prev;
                node->_next = nullptr; //清空,防止悬空引用
            }
        }

        //从淘汰链表移除节点
        void removeFromGhost(NodePtr node)
        {
            if(!node->_prev.expired() && node->_next)
            {
                auto prev = node->_prev.lock();
                prev->_next = node->_next;
                node->_next->_prev = prev;
                node->_next = nullptr; //清空,防止悬空引用
            }
        }

        //添加节点到淘汰链表
        void addToGhost(NodePtr node)
        {
            //重置节点的访问计数
            node->_accessCount = 1;
            //添加到淘汰节点的头部
            node->_next = _ghostHead->_next;
            node->_prev = _ghostHead;
            _ghostHead->_next->_prev = node;
            _ghostHead->_next = node;
            //添加到淘汰缓存映射中
            _ghostCache[node->getKey()] = node;
        }

        //驱逐淘汰链表最近最少访问
        void removeOldestGhost()
        {
            NodePtr leastRecent = _ghostTail->_prev.lock();
            if(!leastRecent || leastRecent == _ghostHead)
                return;
            //从淘汰链表移除
            removeFromGhost(leastRecent);
            //从淘汰缓存映射中移除
            _ghostCache.erase(leastRecent->getKey());
        }

    public:
        explicit ArcLruPart(size_t capacity, size_t transfromThreshold)
            :_capacity(capacity),
             _ghostCapacity(capacity),
             _transformThreshold(transfromThreshold),
             _mainHead(std::make_shared<NodeType>()),
             _mainTail(std::make_shared<NodeType>()),
             _ghostHead(std::make_shared<NodeType>()),
             _ghostTail(std::make_shared<NodeType>())
        {
            _mainHead->_next = _mainTail;
            _mainTail->_prev = _mainHead;
            _ghostHead->_next = _ghostTail;
            _ghostTail->_prev = _ghostHead;
        }
        
        //增加节点，返回值bool表示是否需要转换成lfu
        bool put(Key key, Value value)
        {
            if(_capacity == 0)
                return false;
            std::lock_guard<std::mutex> lock(_mutex);
            auto it = _mainCache.find(key);
            if(it != _mainCache.end())
            {
                return updateExistingNode(it->second, value);
            }
            return addNewNode(key, value);
        }

        //获取节点--返回值bool表示是否成功获取，shouldTransform表示是否需要转换成lfu
        bool get(Key key, Value& value, bool& shouldTransform)
        {
            std::lock_guard<std::mutex> lock(_mutex);
            auto it = _mainCache.find(key);
            if(it != _mainCache.end())
            {
                shouldTransform = updateNodeAccess(it->second);
                value = it->second->getValue();
                return true;
            }
            return false;
        }

        //检查淘汰链表是否存在该节点，存在在淘汰链表移除节点并返回true，否则返回false
        bool checkGhost(Key key)
        {
            auto it = _ghostCache.find(key);
            if(it != _ghostCache.end())
            {
                removeFromGhost(it->second);
                _ghostCache.erase(it);
                return true;
            }
            return false;
        }

        //增大容量
        void increaseCapacity()
        {
            ++_capacity;
        }

        //缩小容量
        bool decreaseCapacity()
        {
            if(_capacity <= 0)
            {
                _capacity = 0;
                return false;
            }
            if(_mainCache.size() == _capacity)
            {
                //驱逐最近最少访问
                evictLeastRecent();
            }
            --_capacity;
            return true;
        }

    private:
        size_t _capacity; //lru容量
        size_t _ghostCapacity; //淘汰容量
        size_t _transformThreshold; //lru转换成lfu门槛
        std::mutex _mutex;
        //支持O(1)查找
        NodeMap _mainCache; //key 与 node*映射，lru
        NodeMap _ghostCache; //key 与 node*映射，淘汰
        //主链表，支持O（1）增删
        NodePtr _mainHead; //lru头
        NodePtr _mainTail; //lru尾
        //淘汰链表，支持O（1）增删
        NodePtr _ghostHead; //淘汰头
        NodePtr _ghostTail; //淘汰尾
    };
}

#endif