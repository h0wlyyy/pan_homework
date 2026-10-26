#include <iostream>
#include <vector>
#include <algorithm> 
#include <iterator>  
#include <iomanip>

using namespace std;

int main() {
    setlocale(LC_ALL, "Russian");
    vector<double> heights1 = { 0.0, 45.2, 120.5, 85.1, 0.0 };
    vector<double> times1 = { 0.0,  1.0,   2.0,  3.0, 4.0 };

    vector<double> heights2 = { 0.0, 60.0, 110.3, 115.0, 90.4, 40.0, 0.0 };
    vector<double> times2 = { 0.0,  1.0,   2.0,   3.0,  4.0,  5.0, 6.0 };

    auto it_max1 = max_element(heights1.begin(), heights1.end());
    double max1 = *it_max1;
    auto idx_max1 = distance(heights1.begin(), it_max1);
    double t_max1 = times1[idx_max1];
    double t_fall1 = times1.back();

    auto it_max2 = max_element(heights2.begin(), heights2.end());
    double max2 = *it_max2;
    auto idx_max2 = distance(heights2.begin(), it_max2);
    double t_max2 = times2[idx_max2];
    double t_fall2 = times2.back();

    
    if (max1 > max2) {
        cout << "Ракета 1 поднялась выше ( " << max1 << " м против " << max2 << " м )" << endl;
    }
    else if (max2 > max1) {
        cout << "Ракета 2 поднялась выше ( " << max2 << " м против " << max1 << " м )" << endl;
    }
    else {
        cout << " Обе ракеты поднялись на одинаковую высоту (" << max1 << " м)" << endl;
    }

    if (t_fall1 > t_fall2) {
        cout << "Ракета 1 находилась в воздухе дольше ( " << t_fall1 << " с против " << t_fall2 << " с )" << endl;
    }
    else if (t_fall2 > t_fall1) {
        cout << "Ракета 2 находилась в воздухе дольше ( " << t_fall2 << " с против " << t_fall1 << " с )" << endl;
    }
    else {
        cout << " Обе ракеты летели одинаковое время (" << t_fall1 << " с)" << endl;
    }

    cout << endl;

    
    cout << fixed << setprecision(2);
    cout << setw(10) << left << "Rocket"
        << setw(15) << right << "max_height"
        << setw(15) << right << "time_of_max"
        << setw(15) << right << "time_of_fall" << endl;

    cout << setw(10) << left << "Rocket 1"
        << setw(15) << right << max1
        << setw(15) << right << t_max1
        << setw(15) << right << t_fall1 << endl;

    cout << setw(10) << left << "Rocket 2"
        << setw(15) << right << max2
        << setw(15) << right << t_max2
        << setw(15) << right << t_fall2 << endl;

    return 0;
}
