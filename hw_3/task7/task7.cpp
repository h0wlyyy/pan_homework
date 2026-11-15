// task7.cpp : Этот файл содержит функцию "main". Здесь начинается и заканчивается выполнение программы.
//

#include <iostream>
#include <iomanip>
using namespace std;

class FlightComputer
{
private:
	double altitude;
	double velocity;
	double fuel;
	double thrust;
	double time = 0;
public:
	FlightComputer(double al, double v, double f, double th)
	{
		altitude = al;
		velocity = v;
		fuel = f;
		thrust = th;
	}
	void simulateStep(double dt)
	{
		velocity += (thrust / 1000 - 9.8)* dt;
		altitude += velocity * dt;
		fuel -= dt * 2;
		time += dt;

	}
	void printStatus()
	{
		cout << fixed << setprecision(1);
		cout << "t=" << time << "c: высота=" << altitude
			<< "м, скорость=" << velocity
			<< "м/с, топливо=" << fuel << endl;
	}
};

int main()
{
	setlocale(LC_ALL, "RU");
	FlightComputer fc(0, 0, 100, 12000);
	for (int i = 0; i < 5; i++) {
		fc.simulateStep(0.5);
		fc.printStatus();
	}
}
