// task6.cpp : Этот файл содержит функцию "main". Здесь начинается и заканчивается выполнение программы.
//

#include <iostream>
using namespace std;

class RocketStage
{
private:
    double thrust;
    double burnTime;
    double mass;
public:
    RocketStage(double th, double bt, double m)
    {
        thrust = th;
        burnTime = bt;
        mass = m;

    }
    double getDeltaV()
    {
        return thrust * burnTime / mass;
    }
    void printInfo()
    {
        cout << "Тяга: "<< thrust << "H| Время работы: " << burnTime << 
            "с| Масса: " << mass << "кг Ступени" << endl;
    }

};

int main()
{
    setlocale(LC_ALL, "RU");
    RocketStage s1(5000, 10, 1000);
    RocketStage s2(7000, 8, 900);
    RocketStage s3(9000, 6, 800);
    s1.printInfo();

    double totalV = s1.getDeltaV() + s2.getDeltaV() + s3.getDeltaV();
    cout << "Итоговая скорость ракеты: " << totalV << " м/с" << endl;
}
