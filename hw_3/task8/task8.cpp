// task8.cpp : Этот файл содержит функцию "main". Здесь начинается и заканчивается выполнение программы.
//

#include <iostream>
using namespace std;

class NavigationSystem
{
private:
    double x, y;
    double velocityX, velocityY;
    bool gpsAvailable;
public:
    NavigationSystem(double ix, double iy, double vx, double vy, bool gps)
    {
        x = ix;
        y = iy;
        velocityX = vx;
        velocityY = vy;
        gpsAvailable = gps;

    }
    void integratePosition(double dt)
    {
        x += velocityX * dt;
        y += velocityY * dt;

    }
    void correctGPS(double realX, double realY)
    {
        if (gpsAvailable)
        {
            x = (realX + x) / 2;
            y = (realY + y) / 2;

        }
        
    }
    void printPosition()
    {
        cout << "Скорректированные координаты: (" << x << ", " << y << ")" << endl;
    }
};

int main()
{
    setlocale(LC_ALL, "RU");
    NavigationSystem nav(0, 0, 100, 50, true);
    nav.integratePosition(1);
    nav.correctGPS(110, 60);
    nav.printPosition();

}
