#include <iostream>
#include<iomanip>
#include<vector>
using namespace std;


struct Point { double x, y, z; };

int main()
{
	double vx = 20.0;
	double vy = 30.0;
	double vz = 40.0;
	double dt = 1.0;
	double t_max = 60.0;
	double x = 0.0;
	double y = 0.0;
	double z = 0.0;
	vector<Point> traj;
	vector<double> times;
	traj.reserve(int(t_max/dt));
	for (double t = 0.0; t <= t_max; t += dt)
	{
		x += vx * dt;
		y += vy * dt;
		z += vz * dt;
		traj.push_back({ x, y, z });
		times.push_back(t);

	}

	cout << setw(2) << "t" << setw(10) << "x" << setw(10) << "y" << setw(10) << "z"<< endl;
	for (int i = 0; i < traj.size(); i++)
	{
		cout << setprecision(2) << fixed << setw(1) << times[i]
			<< setw(10) << right << traj[i].x
			<< setw(10) << right << traj[i].y
			<< setw(10) << right << traj[i].z << endl;
	}
}
