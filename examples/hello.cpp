#include <iostream>
#include <vector>
#include <algorithm>

int main() {
    std::vector<int> v;
    for (int i = 1; i <= 9; i++) v.push_back(i);
    int s = 0;
    for (size_t i = 0; i < v.size(); i++) s += v[i];
    std::sort(v.begin(), v.end(), [](int a, int b) { return a > b; });
    std::cout << "C++ 版：" << s << std::endl;
    return 0;
}