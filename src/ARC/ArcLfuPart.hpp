#ifndef __ARC_LFU_PART_HPP__
#define __ARC_LFU_PART_HPP__

#include <iostream>
#include <unordered_map>
#include <map>
#include <memory>
#include <vector>
#include <list>
#include <mutex>
#include "ArcCacheNode.hpp"

namespace myCache
{
    template <class Key, class Value>
    class ArcLfuPart
    {
    public:
        typedef ArcNode<Key, Value> NodeType;
        typedef std::shared_ptr<NodeType> NodePtr;
        typedef std::unordered_map<Key, NodePtr> NodeMap;
        typedef std::map<size_t, std::list<NodePtr>> FreqMap;

    private:
        bool updateExistingNode(NodePtr node, const Value& value)
        {
            node->setValue(value);
            updateNodeFrequency(node);
            return true;
        }

        bool addNewNode(const Key& key, const Value& value)
        {
            if(_mainCache.size() >= _capacity)
            {
                //驱逐最近最少访问
                evictLeastFrequent();
            }
            NodePtr newNode = std::make_shared<NodeType>(key, value);
            _mainCache[key] = newNode;

            if(_freqMap.find(1) == _freqMap.end())
            {
                _freqMap[1] = std::list<NodePtr>();
            }
            _freqMap[1].push_front(newNode);
            _minFreq = 1;

            return true;
        }

        void updateNodeFrequency(NodePtr node)
        {
            size_t oldFreq = node->getAccessCount();
            node->incrementAccessCount();
            size_t newFreq = node->getAccessCount();

            //从原先的链表移除
            auto &oldList = _freqMap[oldFreq];
            oldList.remove(node);
            //移除后判断是否为空
            if(oldList.empty())
            {
                _freqMap.erase(oldFreq);
                if(oldFreq == _minFreq)
                {
                    _minFreq = newFreq;
                }
            }
            //添加到新频率列表
            if(_freqMap.find(newFreq) == _freqMap.end())
            {
                _freqMap[newFreq] = std::list<NodePtr>();
            }
            _freqMap[newFreq].push_back(node);
        }

        //驱逐最少访问频率节点
        void evictLeastFrequent()
        {
            if(_freqMap.empty())
                return;

            auto &minFreqList = _freqMap[_minFreq];
            if(minFreqList.empty())
                return;

            NodePtr leastNode = minFreqList.front();
            minFreqList.pop_front();
            if(minFreqList.empty())
            {
                _freqMap.erase(_minFreq);
                if(!_freqMap.empty())
                {
                    //unordered_map 自动排序，第一个元素就是最小频率
                    _minFreq = _freqMap.begin()->first;
                }
            }
            //节点添加到幽灵缓存
            if(_ghostCache.size() >= _ghostCapacity)
            {
                removeOldestGhost();
            }
            addToGhost(leastNode);

            //从主缓存中移除
            _mainCache.erase(leastNode->getKey());
        }

        void removeFromGhost(NodePtr node)
        {
            if(!node->_prev.expired() && node->_next)
            {
                auto prev = node->_prev.lock();
                prev->_next = node->_next;
                node->_next->_prev = prev;
                node->_next = nullptr;
            }
        }

        void addToGhost(NodePtr node)
        {
            node->_next = _ghostTail;
            node->_prev = _ghostTail->_prev;
            if(!_ghostTail->_prev.expired())
            {
                _ghostTail->_prev.lock()->_next = node;
            }
            _ghostTail->_prev = node;
            _ghostCache[node->getKey()] = node;
        }

        void removeOldestGhost()
        {
            NodePtr oldestGhost = _ghostHead->_next;
            if(oldestGhost != _ghostTail)
            {
                removeFromGhost(oldestGhost);
                _ghostCache.erase(oldestGhost->getKey());
            }
        }

    public:
        explicit ArcLfuPart(size_t capacity, size_t transformThreshold)
            :_capacity(capacity),
             _ghostCapacity(capacity),
             _transformThreshold(transformThreshold),
             _minFreq(0),
             _ghostHead(std::make_shared<NodeType>()),
             _ghostTail(std::make_shared<NodeType>())
        {
            _ghostHead->_next = _ghostTail;
            _ghostTail->_prev = _ghostHead;
        }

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

        bool get(Key key, Value& value)
        {
            std::lock_guard<std::mutex> lock(_mutex);
            auto it = _mainCache.find(key);
            if(it != _mainCache.end())
            {
                updateNodeFrequency(it->second);
                value = it->second->getValue();
                return true;
            }
            return false;
        }

        //判断是否包含key
        bool contain(Key key)
        {
            return _mainCache.find(key) != _mainCache.end();
        }

        //检查是否在幽灵缓存中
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

        //增加容量
        void increaseCapacity()
        {
            _capacity++;
        }

        //减少容量
        bool decreaseCapacity()
        {
            if(_capacity <= 0)
            {
                _capacity = 0;
                return false;
            }
            if(_mainCache.size() == _capacity)
            {
                evictLeastFrequent();   
            }
            --_capacity;
            return true;
        }
        
    private:
        size_t _capacity;
        size_t _ghostCapacity;
        size_t _transformThreshold;
        size_t _minFreq;
        std::mutex _mutex;

        NodeMap _mainCache;
        NodeMap _ghostCache;
        FreqMap _freqMap;
        
        NodePtr _ghostHead;
        NodePtr _ghostTail;
    };
}

#endif