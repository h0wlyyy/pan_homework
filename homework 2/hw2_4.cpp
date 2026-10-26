#include <iostream>
using namespace std;
#include<vector>
#include<iomanip>
#include<numeric>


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
		//times.push_back(t);
		velocities.push_back(v);



	}
	if (velocities.empty())
	{
		cout << "список не содержит ни одной скорости";
		return 1;

	}
	double sum = accumulate(velocities.begin(), velocities.end(), 0.0);
	double avg = sum / velocities.size();	
	cout << "Average velocity is: " << fixed << setprecision(2) << avg;


}