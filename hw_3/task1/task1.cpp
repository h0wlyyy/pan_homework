// task1.cpp : Этот файл содержит функцию "main". Здесь начинается и заканчивается выполнение программы.
//

#include <iostream>
using namespace std;


class Sensor {
private:
    double signalStrength;
    bool isActive;
public:
    Sensor(double strength) {
        setSignalStrength(strength);

        isActive = true;
    }
    void activate() {
        isActive = true;
    }
    void deactivate()
    {
        isActive = false;
    }
    void setSignalStrength(double s)
    {
        if (s < 0)
        {
            signalStrength = 0;
        }
        else
        {
            signalStrength = s;
        }
    }
    double getSignalStrength()
    {
        return signalStrength;
    }
    void printStatus()
    {
        if (isActive)
        {
            cout << "Датчик активен";
        }
        else
        {
            cout << "Датчик неактивен";
        }
        cout << " | Сила сигнала: " << signalStrength << " дБ" << endl;
    }

};


int main()
{
    setlocale(LC_ALL, "RU");
    Sensor s1(45.5);
    s1.printStatus();
    s1.setSignalStrength(-10);
    s1.printStatus();
    s1.deactivate();
    s1.printStatus();

}



