// task11.cpp : Этот файл содержит функцию "main". Здесь начинается и заканчивается выполнение программы.
//

#include <iostream>
#include <iomanip>
using namespace std;

class Engine {
private:
    double thrust;     
    double fuelFlow;   
    double fuel;       

public:
    Engine(double th, double flow, double f) {
        thrust = th;
        fuelFlow = flow;
        fuel = f;
    }

    double getThrust() { return thrust; }
    double getFuel() { return fuel; }          

    bool hasFuel() { return fuel > 0; }

    void burn(double dt) {
        if (fuel > 0) {
            fuel -= fuelFlow * dt;
            if (fuel < 0) fuel = 0;           
        }
    }
};

class Navigation {
private:
    double altitude;
    double velocity;
    double acceleration;
    double mass;

public:
    Navigation(double alt, double vel, double m) {
        altitude = alt;
        velocity = vel;
        mass = m;
        acceleration = 0;
    }

    double getAltitude() { return altitude; }

    void update(double thrust, double dt) {
        acceleration = thrust / mass - 9.81;
        altitude += velocity * dt;             
        velocity += acceleration * dt;
    }

    void printStatus(double time) {
        cout << fixed << setprecision(2);
        cout << "t=" << time << "с | h=" << altitude
            << "м | v=" << velocity
            << "м/с | a=" << acceleration << "м/с^2" << endl;
    }
};

class AutonomousFlightSystem {
private:
    Engine engine;
    Navigation nav;
    double time;

public:
    AutonomousFlightSystem(Engine e, Navigation n) : engine(e), nav(n) {
        time = 0;
    }

    void simulate(double dt, double totalTime) {
        while (time < totalTime && engine.hasFuel()) {
            engine.burn(dt);
            nav.update(engine.getThrust(), dt);
            nav.printStatus(time);
            time += dt;
        }
    }

    void printSummary() {
        cout << "--- Полет завершен ---" << endl;
        cout << "Итоговая высота: " << nav.getAltitude() << " м" << endl;
        cout << "Оставшееся топливо: " << engine.getFuel() << " кг" << endl;
    }
};

int main() {
    setlocale(LC_ALL, "Russian");

    Engine engine(20000, 50, 200);        
    Navigation nav(0, 0, 1000);           
    AutonomousFlightSystem system(engine, nav);

    system.simulate(1.0, 10.0);
    system.printSummary();
}