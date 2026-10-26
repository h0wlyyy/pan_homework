#include <iostream>
using namespace std;
#include<vector>
#include<iomanip>


int main()
{
	setlocale(LC_ALL, "Russian");
	double v0 = 100.0;
	double g = 9.8;
	double dt = 1.0;
	vector<double> times, velocities;
	double t_vchange = v0 / g;
	for (double t = 0.0; ; t += dt)
	{

		double v = v0 - g * t;
		if (v < -2 * v0)
		{

			break;
		}
		times.push_back(t);
		velocities.push_back(v);


	}
	cout << " t" << setw(9) << "v" << endl;
	for (int i = 0; i < times.size(); i++)
	{
		cout << fixed << setprecision(1) << setw(1) << right << times[i] << fixed << setprecision(2) << setw(10) << right << velocities[i] << endl;
	}


}