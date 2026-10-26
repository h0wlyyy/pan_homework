#include <iostream>
#include <vector>
#include <algorithm>
#include <clocale>

using namespace std;

int main() {
    setlocale(LC_ALL, "Russian");

    vector<double> times = { 0.0, 0.5, 1.0, 1.5, 2.0, 2.5, 3.0 };
    vector<double> heights = { 10.0, 7.5, 4.0, 0.5, -2.0, -5.5, -10.0 };

    auto it = find_if(heights.begin(), heights.end(),
        [](double h) { return h <= 0.0; });

    if (it == heights.end()) {
        cout << "Падения не было в заданном диапазоне.\n";
    }
    else {
        size_t idx = distance(heights.begin(), it);
        double t_fall = times[idx];
        cout << "Момент падения: t = " << t_fall << " с\n";
        cout << "Высота в этот момент: " << heights[idx] << " м\n";
    }

    return 0;
}