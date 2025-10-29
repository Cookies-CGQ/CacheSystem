#ifndef __LFUCACHE_HPP__
#define __LFUCACHE_HPP__

#include <iostream>
#include <memory>
#include <unordered_map>
#include <mutex>
#include <climits>
#include "CachePolicy.hpp"

namespace myCache
{
    template <class Key, class Value>
    class LFUCache;

    // 某一访问频率的节点链表
    template <class Key, class Value>
    class FreqList
    {
        friend class LFUCache<Key, Value>;

    public:
        struct Node
        {
            int freq; // 访问频率
            Key key;
            Value value;
            std::weak_ptr<Node> pre;
            std::shared_ptr<Node> next;

            Node()
                : freq(1), next(nullptr)
            {}
            Node(Key key, Value value)
                : freq(1), key(key), value(value), next(nullptr)
            {}
        };

        typedef std::shared_ptr<Node> NodePtr;
        int _freq;     // 访问频率
        NodePtr _head; // 哨兵头节点
        NodePtr _tail; // 哨兵尾节点

    public:
        explicit FreqList(int freq) // explicit 防止隐式转换
            : _freq(freq),
              _head(std::make_shared<Node>()),
              _tail(std::make_shared<Node>())
        {
            _head->next = _tail;
            _tail->pre = _head;
        }

        bool isEmpty() const
        {
            return _head->next == _tail;
        }

        void addNode(NodePtr node)
        {
            if (!node || !_head || !_tail)
                return;
            node->pre = _tail->pre;
            node->next = _tail;
            _tail->pre.lock()->next = node;
            _tail->pre = node;
        }

        void removeNode(NodePtr node)
        {
            if (!node || !_head || !_tail)
                return;

            if (node->pre.expired() || node->next == nullptr)
                return;
            auto pre = node->pre.lock();
            pre->next = node->next;
            node->next->pre = pre;
            node->next = nullptr; // 需要确保置空，断开连接，因为智能指针会自动管理内存
        }

        NodePtr getFirstNode() const
        {
            return _head->next;
        }
    };

    template <class Key, class Value>
    class LFUCache : public CachePolicy<Key, Value>
    {
    public:
        typedef typename FreqList<Key, Value>::Node Node;
        typedef std::shared_ptr<Node> NodePtr;
        typedef std::unordered_map<Key, NodePtr> NodeMap;

    private:
        //添加缓存
        void putInternal(Key key, Value value)
        {
            if(_nodeMap.size() == _capacity)
            {
                //如果缓存已经满了，删除最不常访问的节点，更新当前平均访问频次和总访问频次
                kickOut();
            }
            NodePtr node = std::make_shared<Node>(key, value);
            _nodeMap[key] = node;
            addToFreqList(node);
            addFreqNum();
            _minFreq = std::min(_minFreq, 1); //初始node的freq都是1
        }
        //获取缓存
        void getInternal(NodePtr node, Value &value)
        {
            //找到之后需要将其从低访问频次链表中移除，并将其加入到+1之后的访问频次链表中
            value = node->value;
            removeFromFreqList(node);
            node->freq++;
            addToFreqList(node);
            //如果node在上面+1更新frea之前是最少访问频率的节点，且更新之后之前所在的链表变为空了
            //那么需要将_minFreq更新为node的访问频率
            if(_minFreq == node->freq - 1 && _freqToFreqList[node->freq - 1]->isEmpty())
                _minFreq++;
            //总访问频次和当前平均访问频次都增加
            addFreqNum();
        }
        //移除缓存中的过期数据
        void kickOut()
        {
            NodePtr node = _freqToFreqList[_minFreq]->getFirstNode();
            int decreaseNum = node->freq;
            _nodeMap.erase(node->key);
            removeFromFreqList(node);
            decreaseFreqNum(decreaseNum);
        }
        //从频率链表中移除节点
        void removeFromFreqList(NodePtr node)
        {
            if(!node)
                return;
            auto freq = node->freq;
            _freqToFreqList[freq]->removeNode(node);
        }
        //添加到频率列表
        void addToFreqList(NodePtr node)
        {
            if(!node)
                return;
            auto freq = node->freq;
            //插入之前先判断是否存在该频率的链表
            if(_freqToFreqList.find(freq) == _freqToFreqList.end())
            {
                _freqToFreqList[freq] = std::make_shared<FreqList<Key, Value>>(freq);
            }
            _freqToFreqList[freq]->addNode(node);
        }
        //增加平均访问等频率
        void addFreqNum()
        {
            _curTotalNum++;
            if(_nodeMap.empty())
                _curAverageNum = 0;
            else
                _curAverageNum = _curTotalNum / _nodeMap.size();
            //如果当前平均访问次数超过最大平均访问次数，则需要处理
            if(_curAverageNum > _maxAverageNum)
                handleOverMaxAverageNum();
        }    
        //减少平均访问等频率
        void decreaseFreqNum(int num)
        {
            _curTotalNum -= num;
            if(_nodeMap.empty())
                _curAverageNum = 0;
            else
                _curAverageNum = _curTotalNum / _nodeMap.size();
        }
        //处理超过最大平均访问次数
        void handleOverMaxAverageNum()
        {
            if(_nodeMap.empty())
                return;
            int cnt = 0;
            for(auto it = _nodeMap.begin(); it != _nodeMap.end(); ++it)
            {
                //判断节点是否存在
                if(!it->second)
                {
                    _nodeMap.erase(it);
                    continue;
                }
                
                ++cnt;
                NodePtr node = it->second;
                removeFromFreqList(node);
                node->freq -= _maxAverageNum / 2;
                if(node->freq < 1)
                    node->freq = 1;
                addToFreqList(node);
            }
            _curTotalNum -= (_maxAverageNum / 2) * cnt;
            _curAverageNum = _curTotalNum / cnt;
            updateMinFreq();
        }
        //更新最小访问频率
        void updateMinFreq()
        {
            _minFreq = INT_MAX;
            for(const auto &freqList : _freqToFreqList)
            {
                if(freqList.second && !freqList.second->isEmpty())
                    _minFreq = std::min(_minFreq, freqList.first);
            }
            if(_minFreq == INT_MAX)
                _minFreq = 1;
        }

    public:
        LFUCache(int capacity, int maxAverageNum = 10)
            : _capacity(capacity),
              _minFreq(INT_MAX),
              _maxAverageNum(maxAverageNum),
              _curAverageNum(0),
              _curTotalNum(0)
        {}

        ~LFUCache() override = default;

        void put(Key key, Value value) override
        {
            if(_capacity == 0)
                return;
            std::lock_guard<std::mutex> lock(_mutex);
            auto it = _nodeMap.find(key);
            if(it != _nodeMap.end())
            {
                it->second->value = value;
                getInternal(it->second, value);
                return;
            }
            putInternal(key, value);
        }

        bool get(Key key, Value &value) override
        {
            std::lock_guard<std::mutex> lock(_mutex);
            auto it = _nodeMap.find(key);
            if(it != _nodeMap.end())
            {
                getInternal(it->second, value);
                return true;
            }
            return false;
        }

        Value get(Key key) override
        {
            Value value;
            get(key, value);
            return value;
        }

        // 清空缓存，回收资源
        void purge()
        {
            _nodeMap.clear();
            //资源泄漏问题？-- 改用智能指针
            _freqToFreqList.clear();
        }

    private:
        int _capacity;                                                   // 缓存容量
        int _minFreq;                                                    // 最小访问频率，用于找最少访问频率的节点链表
        int _maxAverageNum;                                              // 最大平均访问次数
        int _curAverageNum;                                              // 当前最大平均访问次数
        int _curTotalNum;                                                // 当前总访问次数
        std::mutex _mutex;                                               // 互斥锁
        NodeMap _nodeMap;                                                // key-node*映射
        //std::unordered_map<int, FreqList<Key, Value>*> _freqToFreqList; // 访问频率与链表映射--这个版本会内存泄漏，改用智能指针
        std::unordered_map<int, std::shared_ptr<FreqList<Key, Value>>> _freqToFreqList; // 访问频率与链表映射
    };
}

#endif