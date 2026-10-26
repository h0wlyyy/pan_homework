#include <iostream>
#include <vector>
#include <algorithm>

using namespace std;

int main() {
    setlocale(LC_ALL, "Russian");

    vector<double> heights = { 5.0, 2.3, 8.7, 5.0, 3.2, 0.5, 9.9, 1.0 };

    cout << "Исходный список высот: ";
    for (double h : heights) {
        cout << h << " ";
    }
    cout << endl;

    auto new_end = remove_if(heights.begin(), heights.end(),
        [](double h) { return h < 10.0; });

    heights.erase(new_end, heights.end());

    cout << "Обновлённый список высот: ";
    for (double h : heights) {
        cout << h << " ";
    }
    cout << endl;

    cout << "Количество элементов: " << heights.size() << endl;

    return 0;
}