#include <bits/stdc++.h>
using namespace std;
// 使用滑动窗口解决BELADY缺页异常问题
// 参数：物理帧Frame+页面访问流
void print_frame(vector<int> &frame_pages)
{
    for (auto &page : frame_pages)
    {
        cout << page << " ";
    }
    // cout << endl;
}

int belady(vector<int> &token, int frameNum)
{
    cout << "本次进程访问页面顺序是=>";

    print_frame(token);
    cout << "\n本次为进程分配的物理页帧容量是=>" << frameNum << endl;
    int n = token.size();
    int pages_missing_count = 0;
    int l = 0, r = 0;
    // 保存主存中的工作集
    vector<int> pages_array;
    // 维护一个长度为frameNum的哈希表
    unordered_map<int, int> pages_map;
    while (r < n)
    {
        cout << "主存中的工作集为=>";
        print_frame(pages_array);
        int last = token[r];
        cout << "本次程序需要访问的页面号为=>" << last << "\n";
        if (pages_map[last] > 0)
        {
            cout << "因为页面: " << last << " 在物理页帧中的数量为" << pages_map[last] << ",所以不需要调入页面\n";
            r++;
            continue;
        }
        cout << "因为页面: " << last << " 不在物理页帧中,触发缺页异常：（ \n\n";
        cout << "缺页异常累计=>" << ++pages_missing_count << endl;
        cout << "下面进行页面调入工作=>\n";
        if (r - l + 1 > frameNum)
        {
            cout << "因为工作集合已满，所以需要先调出页面再调入页面,调出队首页面: " << pages_array.front() << " 再调入访问的页面后,工作集为=>\n";
            pages_map[pages_array[0]]--;
            pages_array.erase(pages_array.begin(), pages_array.begin() + 1);
            pages_array.push_back(last);
            print_frame(pages_array);
            pages_map[last]++;
            l++;
        }
        else
        {
            cout << "工作集合未满，直接调入页面=>\n";
            pages_array.push_back(last);
            cout << "调入页面后，工具集合为=>\n";
            print_frame(pages_array);
            pages_map[last]++;
        }

        r++;
    }

    return pages_missing_count;
}

// 生成指定范围随机数的函数，范围是 [minVal, maxVal]
int randomNumberInRange(int minVal, int maxVal)
{
    random_device rd;                               // 用于获取真随机数种子
    mt19937 gen(rd());                              // 使用梅森旋转算法的随机数生成器，以rd()获取的种子进行初始化
    uniform_int_distribution<> dis(minVal, maxVal); // 定义均匀分布，指定范围
    return dis(gen);
}
vector<int> result;
// 生成指定长度和元素范围的随机整数向量
vector<int> &generateRandomVector(int minSize, int maxSize, int minVal, int maxVal)
{
    int size = randomNumberInRange(minSize, maxSize); // 随机确定向量长度

    result.reserve(size); // 预先分配空间，提高效率
    for (int i = 0; i < size; ++i)
    {
        result.push_back(randomNumberInRange(minVal, maxVal));
    }
    return result;
}

int main()
{
    // vector<int> token1 = {3, 2, 1, 0, 3, 2, 4, 3, 2, 1, 0, 4};
    // vector<int> token2 = {3, 2, 1, 5, 3, 2, 4, 3, 2, 1, 5, 3, 2, 4, 1, 4, 3, 5, 2, 2, 1};

    string s = string(60, '=');
    cout << s;
    int a = belady(generateRandomVector(10, 15, 0, 3), 3);

    cout << s;
    cout << "物理帧为3缺页累计=>" << a << endl
         << "\n\n\n\n\n";
    int b = belady(generateRandomVector(10, 15, 0, 3), 4);

    cout << s;
    cout << "物理帧为4缺页累计=>" << b << endl
         << "\n\n\n\n\n";

    int c = belady(generateRandomVector(10, 10, 0, 3), 3);
    cout << s;
    cout << "物理帧为3缺页累计=>" << c << endl
         << "\n\n\n\n\n";

    int d = belady(generateRandomVector(10, 10, 0, 3), 4);
    cout << s;
    cout << "物理帧为4缺页累计=>" << d << endl
         << "\n\n\n\n\n";

    cout << "综上所述，各个缺页异常次数分别为=>\n"
         << a << "\n"
         << b << "\n"
         << c << "\n"
         << d << "\n\n";

    return 0;
}
