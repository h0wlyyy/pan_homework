// task3.cpp : Этот файл содержит функцию "main". Здесь начинается и заканчивается выполнение программы.
//

#include <iostream>
using namespace std;

class Engine
{
private:
	double thrust;
	double fuelFlow;
public:
	Engine(double T, double F)
	{
		thrust = T;
		fuelFlow = F;

	}
	double getSpecificimpulse()
	{
		return thrust / (fuelFlow * 9.81);
	}
	void printinfo()
	{
		cout << "Тяга: " << thrust << "H | Расход: " << fuelFlow <<
			" кг/с | Удельный импульс: " << getSpecificimpulse() << "c" << endl;

	}
};

int main()
{
	setlocale(LC_ALL, "RU");
	Engine e1(5000, 2.5);
	e1.printinfo();

}
