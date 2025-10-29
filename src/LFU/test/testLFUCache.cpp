#include <iostream>
#include <vector>
#include <thread>
#include <chrono>
#include <random>
#include <atomic>
#include <functional>
#include "../LFUCache.hpp"

using namespace myCache;
using namespace std;
using namespace std::chrono;

// 性能基准测试
void testPerformanceBenchmark()
{
    cout << "=== 性能基准测试 ===" << endl;

    const int capacity = 1000;
    const int operations = 100000;
    LFUCache<int, int> cache(capacity);

    auto start = high_resolution_clock::now();

    // 写入测试
    for (int i = 0; i < operations; ++i)
    {
        cache.put(i % (capacity * 2), i); // 制造50%的未命中
    }

    // 读取测试
    int value;
    for (int i = 0; i < operations; ++i)
    {
        cache.get(i % (capacity * 2), value);
    }

    auto end = high_resolution_clock::now();
    auto duration = duration_cast<milliseconds>(end - start);

    cout << "操作数: " << operations * 2 << endl;
    cout << "总耗时: " << duration.count() << " ms" << endl;
    cout << "平均操作耗时: " << (duration.count() * 1000000.0) / (operations * 2) << " ns" << endl;
    cout << endl;
}

// 高并发压力测试
void testHighConcurrencyStress()
{
    cout << "=== 高并发压力测试 ===" << endl;

    const int capacity = 1000;
    const int numThreads = 32;
    const int operationsPerThread = 10000;
    LFUCache<int, int> cache(capacity);

    atomic<int> putsCompleted(0);
    atomic<int> getsCompleted(0);
    atomic<int> errors(0);

    vector<thread> threads;
    auto start = high_resolution_clock::now();

    for (int i = 0; i < numThreads; ++i)
    {
        threads.emplace_back([&, i]()
                             {
            random_device rd;
            mt19937 gen(rd());
            uniform_int_distribution<> dis(0, capacity * 3 - 1);
            
            for (int j = 0; j < operationsPerThread; ++j) {
                int key = dis(gen);
                
                try {
                    // 混合读写操作
                    if (j % 3 == 0) {
                        cache.put(key, i * 10000 + j);
                        putsCompleted++;
                    } else {
                        int value;
                        cache.get(key, value);
                        getsCompleted++;
                    }
                } catch (const exception& e) {
                    errors++;
                }
            } });
    }

    for (auto &t : threads)
    {
        t.join();
    }

    auto end = high_resolution_clock::now();
    auto duration = duration_cast<milliseconds>(end - start);

    cout << "线程数: " << numThreads << endl;
    cout << "总操作数: " << (putsCompleted + getsCompleted) << endl;
    cout << "写入操作: " << putsCompleted << endl;
    cout << "读取操作: " << getsCompleted << endl;
    cout << "错误数: " << errors << endl;
    cout << "总耗时: " << duration.count() << " ms" << endl;
    cout << "吞吐量: " << (putsCompleted + getsCompleted) / duration.count() << " ops/ms" << endl;
    cout << endl;
}

// 内存边界测试
void testMemoryBoundaries()
{
    cout << "=== 内存边界测试 ===" << endl;

    // 测试大容量缓存
    {
        // const int largeCapacity = 20000;
        // LFUCache<int, int> largeCache(largeCapacity);

        // auto start = high_resolution_clock::now();
        // int cnt = 0;
        // for (int i = 0; i < largeCapacity * 2; ++i)
        // {
        //     largeCache.put(i, i * 2);
        //     largeCache.get(i);
        //     ++cnt;
        // }
        // auto end = high_resolution_clock::now();

        // cout << "大容量测试 (" << largeCapacity << " 元素): "
        //      << duration_cast<milliseconds>(end - start).count() << " ms" << endl;
        // cout << "put and get: " << cnt + cnt << endl;

        const int largeCapacity = 18000;
        LFUCache<int, int> largeCache(largeCapacity);

        auto start = high_resolution_clock::now();
        int cnt = 0;
        for (int i = 0; i < largeCapacity * 2; ++i)
        {
            largeCache.put(i, i * 2);
            largeCache.get(i);
            ++cnt;
        }
        auto end = high_resolution_clock::now();

        cout << "大容量测试 (" << largeCapacity << " 元素): "
             << duration_cast<milliseconds>(end - start).count() << " ms" << endl;
        cout << "put and get: " << cnt + cnt << endl;
        cout << "sizeof Node: " << sizeof(LFUCache<int, int>::Node) * cnt << endl;
        cout << "sizeof FreqList: " << sizeof(FreqList<int,int>) * largeCache._freqToFreqList.size() << endl;
    }

    // 测试大数据值
    {
        struct LargeData
        {
            char data[1024]; // 1KB数据
            LargeData() { fill(data, data + sizeof(data), 'X'); }
        };

        LFUCache<int, LargeData> bigDataCache(100);

        // cout << "大数据值测试 (1KB/元素): " << endl;
        // LFUCache<int, int> bigDataCache(100);

        auto start = high_resolution_clock::now();
        for (int i = 0; i < 500; ++i)
        {
            // cout << "put " << i << endl;
            bigDataCache.put(i, LargeData{});
            // bigDataCache.put(i, i * 2);
        }
        auto end = high_resolution_clock::now();

        for (int i = 0; i < 500; ++i)
        {
            LargeData data;
            if (bigDataCache.get(i, data))
            {
                // cout << data.data << endl;
            }
        }

        cout << "大数据值测试 (1KB/元素): "
             << duration_cast<milliseconds>(end - start).count() << " ms" << endl;
    }
    cout << endl;
}

// 算法正确性暴力验证
void testAlgorithmCorrectness()
{
    cout << "=== 算法正确性暴力验证 ===" << endl;

    LFUCache<int, int> cache(5);
    vector<int> accessPattern;

    // 生成复杂的访问模式
    for (int i = 0; i < 100; ++i)
    {
        accessPattern.push_back(i % 20); // 重复访问0-19
    }
    for (int i = 0; i < 50; ++i)
    {
        accessPattern.push_back(i % 5); // 重点访问0-4
    }

    // 执行访问模式
    for (int key : accessPattern)
    {
        int value;
        if (!cache.get(key, value))
        {
            cache.put(key, key * 10);
        }
    }

    // 验证最终状态
    cout << "最终缓存状态验证:" << endl;
    vector<int> testKeys = {0, 1, 2, 3, 4, 15, 16, 17, 18, 19};
    for (int key : testKeys)
    {
        int value;
        if (cache.get(key, value))
        {
            cout << "键 " << key << " 存在，值: " << value;
            // 验证值是否正确
            if (value == key * 10)
            {
                cout << " ✓ 值正确" << endl;
            }
            else
            {
                cout << " ✗ 值错误" << endl;
            }
        }
        else
        {
            cout << "键 " << key << " 不存在 ✗" << endl;
        }
    }
    cout << endl;
}

// 频率衰减机制测试
void testFrequencyAging()
{
    cout << "=== 频率衰减机制测试 ===" << endl;

    LFUCache<int, int> cache(3, 5); // 最大平均访问次数为5

    // 创建热点数据
    cache.put(1, 100);
    cache.put(2, 200);
    cache.put(3, 300);

    // 大幅提高键1的频率
    int value;
    for (int i = 0; i < 20; ++i)
    {
        cache.get(1, value);
    }

    cout << "高频访问后尝试触发频率衰减..." << endl;

    // 添加新数据，可能触发频率调整
    cache.put(4, 400);
    cache.put(5, 500);

    // 检查缓存内容
    vector<int> keys = {1, 2, 3, 4, 5};
    for (int key : keys)
    {
        if (cache.get(key, value))
        {
            cout << "键" << key << "仍在缓存中" << endl;
        }
    }
    cout << endl;
}

// 极端场景测试
void testEdgeCaseScenarios()
{
    cout << "=== 极端场景测试 ===" << endl;

    // 测试空缓存操作
    {
        LFUCache<int, int> emptyCache(0);
        emptyCache.put(1, 100);
        int value;
        bool found = emptyCache.get(1, value);
        cout << "容量为0的缓存操作: " << (found ? "找到" : "未找到") << " (期望: 未找到)" << endl;
    }

    // 测试重复键操作
    {
        LFUCache<string, string> cache(5);
        for (int i = 0; i < 10; ++i)
        {
            cache.put("same_key", "value_" + to_string(i));
        }

        string value;
        cache.get("same_key", value);
        cout << "重复键操作最终值: " << value << " (期望: value_9)" << endl;
    }

    // 测试连续淘汰
    {
        LFUCache<int, int> smallCache(2);
        for (int i = 0; i < 100; ++i)
        {
            smallCache.put(i, i);
        }

        int value;
        int count = 0;
        for (int i = 0; i < 100; ++i)
        {
            if (smallCache.get(i, value))
                count++;
        }
        cout << "连续淘汰后剩余元素: " << count << " (期望: 2)" << endl;
    }
    cout << endl;
}

// 内存泄漏检测辅助
void testMemoryLeakDetection()
{
    cout << "=== 内存泄漏检测（长时间运行） ===" << endl;

    LFUCache<int, vector<int>> cache(100);

    auto start = high_resolution_clock::now();

    // 长时间运行，频繁分配释放内存
    for (int iteration = 0; iteration < 10; ++iteration)
    {
        for (int i = 0; i < 1000; ++i)
        {
            cache.put(i, vector<int>(100, i)); // 分配较大内存
        }

        // 读取操作
        vector<int> value;
        for (int i = 0; i < 2000; ++i)
        {
            cache.get(i % 500, value);
        }
    }

    auto end = high_resolution_clock::now();

    cout << "长时间内存操作测试完成" << endl;
    cout << "耗时: " << duration_cast<seconds>(end - start).count() << " 秒" << endl;
    cout << "建议使用valgrind或address sanitizer进一步检测内存泄漏" << endl;
    cout << endl;
}

int main()
{
    try
    {
        cout << "开始LFU缓存暴力测试套件..." << endl;
        cout << "=========================================" << endl;

        // testPerformanceBenchmark();
        // testHighConcurrencyStress();
        testMemoryBoundaries();
        // testAlgorithmCorrectness();
        // testFrequencyAging();
        // testEdgeCaseScenarios();
        // testMemoryLeakDetection();

        cout << "=========================================" << endl;
        cout << "所有暴力测试完成！" << endl;
        cout << "建议在Valgrind下运行以检测内存问题：" << endl;
        cout << "valgrind --leak-check=full ./lfu_test" << endl;
        // cout << sizeof(typename FreqList<int,int>::Node) << endl;
        return 0;
    }
    catch (const exception &e)
    {
        cerr << "测试过程中发生异常: " << e.what() << endl;
        return 1;
    }
}