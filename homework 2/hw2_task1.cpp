// hw2_1.cpp : Этот файл содержит функцию "main". Здесь начинается и заканчивается выполнение программы.
//

#include <iostream>
using namespace std;
#include <vector>

int main()
{
    setlocale(LC_ALL, "Russian");
    double v0 = 50;
    double g = 9.8;
    double dt = 1;
    vector<double> times;
    vector<double> heights; 
    for (double t = 0; t <= 100; t += dt)
    {
        double h = v0 * t - 0.5 * g * t * t;
        if (h < 0)
        {
            cout << "Ракета упала"<< endl;
            break;
        }
        times.push_back(t);
        heights.push_back(h);


    }
    cout << "Время     Высота " << endl;
    for (int i = 0;i < times.size(); i += 1)
    {
        cout << times[i] << "         " << heights[i] << endl;
    }
    
}

