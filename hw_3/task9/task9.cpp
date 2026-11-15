// task9.cpp : Этот файл содержит функцию "main". Здесь начинается и заканчивается выполнение программы.
//

#include <iostream>
using namespace std;

class AutonomousControl {
private:
    double altitude;
    double thrust;
    double targetAltitude;

public:
    
    AutonomousControl(double alt, double th, double target) {
        altitude = alt;
        thrust = th;
        targetAltitude = target;
    }

    void updateControl() {
        if (altitude < targetAltitude) thrust += 100;   
        else thrust -= 100;                             
    }

    void simulateStep(double dt) {
        altitude += thrust / 500 * dt;
    }

    void printStatus() {
        cout << "Высота: " << altitude << "м, тяга: " << thrust << endl;
    }
};

int main() {
    setlocale(LC_ALL, "Russian");

    AutonomousControl ac(0, 2000, 5000);
    for (int i = 0; i < 5; ++i) {
        ac.updateControl();
        ac.simulateStep(1.0);
        ac.printStatus();
    }
}