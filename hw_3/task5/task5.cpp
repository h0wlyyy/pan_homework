// task5.cpp : Этот файл содержит функцию "main". Здесь начинается и заканчивается выполнение программы.
//

#include <iostream>
using namespace std;

class Autopilot
{
private:
    double courseAngle;
    double altitude;
public:
    Autopilot(double ang, double alt)
    {
        courseAngle = ang;
        altitude = alt;
    }
    void changeCourse(double delta)
    {
        courseAngle += delta;

    }
    void changeAltitude(double delta)
    {
        altitude += delta;

    }
    void printStatus()
    {
        cout << " Курс: " << courseAngle 
            << "°, высота: " << altitude << " м" << endl;
    }


};

int main()
{
    setlocale(LC_ALL, "RU");
    Autopilot a1(90, 1000);
    a1.changeCourse(10);
    a1.changeAltitude(500);
    a1.printStatus();

}
