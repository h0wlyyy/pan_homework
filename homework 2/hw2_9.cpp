#include <iostream>
#include <vector>
#include <iomanip>
#include <cstdlib> 

using namespace std;

int main() {
    vector<double> h = { 10.0, 20.0, 35.0, 50.0, 60.0, 55.0, 40.0, 20.0, 0.0 };
    size_t n = h.size();

    for (size_t i = 0; i < n; ++i) {
        double rand_noise = (rand() % 100) / 50.0 - 1.0;
        h[i] += rand_noise;
    }

    vector<double> smoothed(n);

    smoothed[0] = h[0];
    smoothed[n - 1] = h[n - 1];

    for (size_t i = 1; i + 1 < n; ++i) {
        smoothed[i] = (h[i - 1] + h[i] + h[i + 1]) / 3.0;
    }

    cout << fixed << setprecision(2);
    cout << setw(15) << right << "Original (Noise)"
        << setw(15) << right << "Smoothed" << endl;
    
    for (size_t i = 0; i < n; ++i) {
        cout << setw(15) << right << h[i]
            << setw(15) << right << smoothed[i] << endl;
    }

    return 0;
}
