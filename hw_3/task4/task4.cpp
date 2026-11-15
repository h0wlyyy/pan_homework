// task4.cpp : Этот файл содержит функцию "main". Здесь начинается и заканчивается выполнение программы.
//

#include <iostream>
using namespace std;

class Gyroscope
{
private:
    double angularVelocity;
    bool calibrationRequired;
public:
    Gyroscope(double av, bool cal)
    {
        angularVelocity = av;
        calibrationRequired = cal;

    }
    void calibrate()
    {
        calibrationRequired = false;

    }
    void printStatus()
    {
        cout << "Скорость: " << angularVelocity;
        if (calibrationRequired)
        {
            cout << " °/с | Калибровка требуется" << endl;
        }
        else
        {
            cout << " °/с | Калибровка не требуется" << endl;
        }
    }
};

int main()
{
    setlocale(LC_ALL, "RU");
    Gyroscope g1(120.5, true);
    g1.printStatus();
    g1.calibrate();
    g1.printStatus();

}
