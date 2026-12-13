// ============================================================================
//  ДЗ «Построение оптимальной программной траектории движения ЛА»
//  Курс «Принципы автономного наведения ЛА», МГТУ им. Н.Э. Баумана
//
//  Вариант 13: Як-40, тяга 110 % от номинальной,
//  начальная точка H = 500 м, V = 270 км/ч,
//  конечная точка  H = 6200 м, V = 770 км/ч.
//
//  Метод: динамическое программирование (уравнение Беллмана) на сетке V-H.
//  Из каждого узла возможны три элементарных перехода (рис. 2 методички):
//    A - «разгон»        (H = const, θ = 0)
//    B - «подъём»        (V = const)
//    C - «подъём-разгон» (по диагонали ячейки)
//  Расчёт идёт от конечной точки к начальной, затем по найденным
//  направлениям восстанавливается траектория от начальной точки.
//
//  Критерий: J = λ·Gт + (1-λ)·t,  λ = 0 - минимум времени, λ = 1 - минимум топлива.
//  Критерий выбирает пользователь в меню при запуске.
//
//  Структура программы:
//    Table                - таблица с линейной интерполяцией
//    Atmosphere           - стандартная атмосфера ГОСТ 4401-81
//    Aerodynamics         - Cy(α) и поляра Cx(Cy, M)
//    Engine               - тяга и удельный расход топлива силовой установки
//    Aircraft             - самолёт; считает один элементарный участок полёта
//    TrajectoryOptimizer  - сетка V-H и динамическое программирование
//    GraphWindow          - окно Windows (GDI) с четырьмя графиками из п. 7 отчёта
//    main()               - меню, проверка достижимости, вывод результатов
//
//  Результаты выводятся в консоль и в окно с графиками, файлы программа не создаёт.
// ============================================================================

#include <iostream>
#include <iomanip>
#include <vector>
#include <string>
#include <cmath>
#include <limits>
#include <sstream>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
// Файл сохранён в UTF-8: строки выводятся в UTF-8, консоль переключается на UTF-8
#pragma execution_character_set("utf-8")
#endif

using namespace std;

const double PI = 3.14159265358979323846;
const double INF = numeric_limits<double>::infinity();
const double KGF = 9.80665;   // 1 кгс в ньютонах

// ============================================================================
// ИСХОДНЫЕ ДАННЫЕ ВАРИАНТА 13
// ============================================================================
const double M0 = 13900.0;   // масса (взлётный вес), кг
const double S_WING = 70.0;      // площадь крыла, м^2
const int    N_ENG = 3;         // число двигателей АИ-25
const double THRUST_PART = 1.10;      // используемая тяга, доля от номинальной
const double PHI_P = 0.0;       // угол установки двигателя φр, рад (в данных не задан)

const double H_START = 500.0;     // начальная высота, м
const double V_START_KMH = 270.0;     // начальная скорость, км/ч
const double H_END = 6200.0;    // конечная высота, м
const double V_END_TASK = 770.0;     // конечная скорость по заданию, км/ч

// Разбиение области полёта (методичка: ΔH = 250...500 м, ΔM ≈ 0,05)
const int NV = 10;   // число шагов по скорости
const int NH = 12;   // число шагов по высоте -> ΔH = 475 м

// ============================================================================
// Класс Table - табличная функция y(x) с линейной интерполяцией.
// Нужен для всех характеристик, которые в задании даны таблицей или графиком.
// ============================================================================
class Table {
private:
    vector<double> x, y;   // узлы таблицы (x по возрастанию) и значения в них
public:
    Table() {}
    Table(const vector<double>& xs, const vector<double>& ys) : x(xs), y(ys) {}

    // Значение функции в точке v; за краями таблицы - крайнее значение
    double operator()(double v) const
    {
        if (v <= x.front()) return y.front();
        if (v >= x.back())  return y.back();
        for (size_t i = 0; i + 1 < x.size(); ++i) {
            if (v <= x[i + 1]) {
                double t = (v - x[i]) / (x[i + 1] - x[i]);
                return y[i] + t * (y[i + 1] - y[i]);
            }
        }
        return y.back();
    }
};

// ============================================================================
// Класс Atmosphere - стандартная атмосфера ГОСТ 4401-81.
// Все величины в функции геометрической высоты h, м.
// ============================================================================
class Atmosphere {
private:
    Table rhoTab;     // плотность воздуха, кг/м^3
    Table soundTab;   // скорость звука, м/с
    Table gTab;       // ускорение свободного падения, м/с^2
public:
    Atmosphere()
    {
        vector<double> h = { 0, 500, 1000, 2000, 3000, 4000, 5000, 6000,
                             7000, 8000, 9000, 10000, 11000, 12000 };
        rhoTab = Table(h, { 1.22500, 1.16727, 1.11166, 1.00655, 0.909254, 0.819347,
                            0.736429, 0.660111, 0.590018, 0.526783, 0.467063,
                            0.413510, 0.364801, 0.311937 });
        soundTab = Table(h, { 340.294, 338.370, 336.435, 332.532, 328.584, 324.589,
                              320.545, 316.452, 312.306, 308.105, 303.848, 299.532,
                              295.154, 295.069 });
        gTab = Table(h, { 9.8066, 9.8051, 9.8036, 9.8005, 9.7974, 9.7943, 9.7912,
                          9.7882, 9.7851, 9.7820, 9.7789, 9.7759, 9.7728, 9.7697 });
    }
    double density(double h) const { return rhoTab(h); }
    double sound(double h)   const { return soundTab(h); }
    double gravity(double h) const { return gTab(h); }
};

// ============================================================================
// Класс Aerodynamics - аэродинамические характеристики Як-40.
//   Cy(α)  - линейный участок кривой 1 (крейсерская конфигурация, α в градусах)
//   Cx     - поляра Cx = Cx0(M) + A(M)·Cy^2, коэффициенты сняты с графика
//            поляр для M = 0,2; 0,4; 0,6; 0,7; 0,75.
// Проверка: при M = 0,2 Kmax = 1/(2·sqrt(Cx0·A)) ≈ 15,1 при α ≈ 8,5° -
// совпадает с графиком K(α) (Kmax ≈ 15,5).
// ============================================================================
class Aerodynamics {
private:
    double alpha0;    // угол нулевой подъёмной силы, град
    double cyAlpha;   // производная Cy по α, 1/град
    double cyMax;     // максимальный Cy (кривая 1)
    Table  cx0Tab;    // Cx0 при Cy = 0 в функции числа Маха
    Table  aTab;      // коэффициент A индуктивного сопротивления от числа Маха
public:
    Aerodynamics() : alpha0(0.5), cyAlpha(0.083), cyMax(1.40)
    {
        vector<double> mach = { 0.20, 0.40, 0.60, 0.70, 0.75 };
        cx0Tab = Table(mach, { 0.022, 0.0235, 0.026, 0.030, 0.034 });
        aTab = Table(mach, { 0.050, 0.050,  0.055, 0.065, 0.080 });
    }
    double maxCy() const { return cyMax; }

    // Угол атаки (град), при котором получается заданный Cy
    double alphaDeg(double cy) const { return alpha0 + cy / cyAlpha; }

    // Коэффициент лобового сопротивления по поляре
    double cx(double cy, double mach) const
    {
        return cx0Tab(mach) + aTab(mach) * cy * cy;
    }
};

// ============================================================================
// Класс Engine - силовая установка (3 двигателя АИ-25, номинальный режим).
//   Тяга одного двигателя:  P(H, V) = P0·φ(V)·(ρ/ρ0)^n
//     P0   - тяга на земле при V = 0 (таблица режимов, режим 2)
//     φ(V) - спад тяги со скоростью (график P(V), кривая 2)
//     n    - подбирается по второй точке таблицы: H = 6000 м, V = 550 км/ч, P = 530 кгс
//   Удельный расход Cp - линейно по высоте между значениями таблицы
//   (0,560 на земле и 0,781 на 6000 м).
// ============================================================================
class Engine {
private:
    Atmosphere atm;
    int    count;   // число двигателей
    double share;   // используемая доля номинальной тяги (1,10 = 110 %)
    double p0;      // тяга одного двигателя на земле, кгс
    double nRho;    // показатель степени в зависимости тяги от плотности
    Table  phi;     // φ(V), аргумент - скорость в км/ч
public:
    Engine(const Atmosphere& a, int n, double sh) : atm(a), count(n), share(sh), p0(1110.0)
    {
        phi = Table({ 0, 100, 200, 300, 400, 500, 600 },
            { 1.000, 0.876, 0.770, 0.708, 0.673, 0.650, 0.637 });
        // Показатель n: тяга 530 кгс на H = 6000 м, V = 550 км/ч
        double ratio = 530.0 / (p0 * phi(550.0));
        nRho = log(ratio) / log(atm.density(6000.0) / atm.density(0.0));
    }
    double exponent() const { return nRho; }

    // Суммарная располагаемая тяга всех двигателей, кгс (v - скорость, м/с)
    double thrustKgf(double h, double v) const
    {
        double one = p0 * phi(v * 3.6) * pow(atm.density(h) / atm.density(0.0), nRho);
        return count * share * one;
    }

    // Удельный расход топлива Cp, кг/(кгс·ч)
    double specificFuel(double h) const { return 0.560 + (0.781 - 0.560) * h / 6000.0; }
};

// ============================================================================
// Результат расчёта одного элементарного участка
// ============================================================================
struct Segment {
    bool   ok;           // false - переход невозможен (не хватает тяги или Cy)
    double dt;           // время на участке, с
    double dG;           // расход топлива, кг
    double dL;           // пройденная дальность, м
    double alpha;        // угол атаки, град
    double theta;        // угол наклона траектории, град
};

// ============================================================================
// Класс Aircraft - самолёт Як-40: масса, крыло и подсистемы
// (атмосфера, аэродинамика, двигатели). Главный метод - segment():
// расчёт одного перехода между двумя узлами сетки.
// ============================================================================
class Aircraft {
public:
    double mass0;          // начальная масса, кг
    double wingArea;       // площадь крыла, м^2
    Atmosphere   atm;
    Aerodynamics aero;
    Engine       engine;

    Aircraft() : mass0(M0), wingArea(S_WING), engine(atm, N_ENG, THRUST_PART) {}

    // ------------------------------------------------------------------------
    // Участок от (v1, h1) до (v2, h2) при массе m. Скорости в м/с, высоты в м.
    //
    // Уравнения движения в траекторной СК (см. «Задание»):
    //   m·dV/dt   = P·cos(α+φр) - X - m·g·sinθ
    //   m·V·dθ/dt = P·sin(α+φр) + Y - m·g·cosθ
    //   dH/dt = V·sinθ,  dL/dt = V·cosθ,  dm/dt = -P·Cp/3600
    // Параметры берутся в средней точке участка, dθ/dt ≈ 0, поэтому
    //   Y = m·g·cosθ - P·sin(α+φр)  ->  Cy -> α, Cx по поляре.
    // Умножив первое уравнение на V и добавив m·g·dH/dt, получаем скорость роста
    // энергетической высоты Hэ = H + V²/2g:
    //   dHэ/dt = (P·cos(α+φр) - X)·V / (m·g)
    // Отсюда для любого из трёх переходов:
    //   Δt   = ΔHэ·m·g / ((P·cos(α+φр) - X)·V),  ΔHэ = ΔH + (V2² - V1²)/(2g)
    //   sinθ = ΔH / (V·Δt),  ΔGт = Cp·P·Δt/3600,  ΔL = V·cosθ·Δt
    // ------------------------------------------------------------------------
    Segment segment(double v1, double h1, double v2, double h2, double m) const
    {
        Segment s = { false, 0, 0, 0, 0, 0 };

        double vm = 0.5 * (v1 + v2);                // средняя скорость
        double hm = 0.5 * (h1 + h2);                // средняя высота
        double g = atm.gravity(hm);
        double q = 0.5 * atm.density(hm) * vm * vm; // скоростной напор
        double mach = vm / atm.sound(hm);
        double pKgf = engine.thrustKgf(hm, vm);
        double P = pKgf * KGF;                      // тяга в ньютонах

        double dHe = (h2 - h1) + (v2 * v2 - v1 * v1) / (2.0 * g);
        double theta = 0.0, alpha = 0.0, dt = 0.0;

        // θ и α зависят друг от друга - уточняем итерациями
        for (int it = 0; it < 20; ++it) {
            double aRad = alpha * PI / 180.0 + PHI_P;
            double cy = (m * g * cos(theta) - P * sin(aRad)) / (q * wingArea);
            if (cy > aero.maxCy()) return s;        // не хватает подъёмной силы
            alpha = aero.alphaDeg(cy);
            aRad = alpha * PI / 180.0 + PHI_P;

            double X = aero.cx(cy, mach) * q * wingArea;   // лобовое сопротивление
            double excess = P * cos(aRad) - X;              // избыток тяги, Н
            if (excess <= 0.0) return s;                    // разгон/набор невозможен

            dt = dHe * m * g / (excess * vm);
            double sinT = (h2 - h1) / (vm * dt);
            if (sinT >= 1.0) return s;
            theta = asin(sinT);
        }

        s.ok = true;
        s.dt = dt;
        s.dG = engine.specificFuel(hm) * pKgf * dt / 3600.0;
        s.dL = vm * cos(theta) * dt;
        s.alpha = alpha;
        s.theta = theta * 180.0 / PI;
        return s;
    }

    // Максимальная скорость (м/с) установившегося горизонтального полёта на
    // высоте h, т.е. наибольшая V, при которой ещё есть избыток тяги P - X > 0
    double maxLevelSpeed(double h) const
    {
        double vmax = 0.0;
        for (double v = 50.0; v <= 300.0; v += 0.5) {
            if (segment(v, h, v + 0.5, h, mass0).ok) vmax = v;
        }
        return vmax;
    }
};

// ============================================================================
// Точка рассчитанной траектории (узел сетки с накопленными величинами)
// ============================================================================
struct PathPoint {
    double V, H;       // скорость (м/с) и высота (м)
    double t, L, G;    // накопленные время (с), дальность (м), расход топлива (кг)
    double m;          // текущая масса, кг
    double alpha;      // угол атаки на участке, приведшем в эту точку, град
    double theta;      // угол наклона траектории на этом участке, град
    char   mode;       // 'A' разгон, 'B' подъём, 'C' подъём-разгон, ' ' - старт
};

// ============================================================================
// Класс TrajectoryOptimizer - сетка V-H и динамическое программирование.
//   Узел (i, j): скорость V = vStart + i·ΔV, высота H = hStart + j·ΔH,
//   i = 0..nV, j = 0..nH. Старт - узел (0, 0), финиш - узел (nV, nH).
//   cost[i][j] - минимальное значение J на пути из узла (i, j) в финиш,
//   dir[i][j]  - оптимальное направление из этого узла (A, B или C).
// ============================================================================
class TrajectoryOptimizer {
private:
    const Aircraft& ac;
    double vStart, vEnd;      // скорости старта и финиша, м/с
    double hStart, hEnd;      // высоты старта и финиша, м
    int    nV, nH;            // число ячеек по скорости и высоте
    double dV, dH;            // шаги сетки
    vector<vector<double>> cost;
    vector<vector<char>>   dir;

    double nodeV(int i) const { return vStart + i * dV; }
    double nodeH(int j) const { return hStart + j * dH; }

    // Узел, в который ведёт переход d из узла (i, j)
    static void nextNode(char d, int i, int j, int& ni, int& nj)
    {
        ni = i; nj = j;
        if (d == 'A' || d == 'C') ni++;   // разгон и диагональ увеличивают скорость
        if (d == 'B' || d == 'C') nj++;   // подъём и диагональ увеличивают высоту
    }

public:
    TrajectoryOptimizer(const Aircraft& a, double hS, double vS, double hE, double vE,
        int numV, int numH)
        : ac(a), vStart(vS), vEnd(vE), hStart(hS), hEnd(hE), nV(numV), nH(numH)
    {
        dV = (vEnd - vStart) / nV;
        dH = (hEnd - hStart) / nH;
    }
    double stepV() const { return dV; }
    double stepH() const { return dH; }

    // Решение для заданного λ. Возвращает траекторию от старта к финишу
    // или пустой вектор, если финиш недостижим.
    vector<PathPoint> solve(double lambda)
    {
        cost.assign(nV + 1, vector<double>(nH + 1, INF));
        dir.assign(nV + 1, vector<char>(nH + 1, '-'));
        cost[nV][nH] = 0.0;
        const char modes[3] = { 'A', 'B', 'C' };

        // Обратный ход: от финиша к старту (дискретное уравнение Беллмана)
        //   cost[i][j] = min по переходам { λ·ΔG + (1-λ)·Δt + cost[следующий узел] }
        for (int i = nV; i >= 0; --i) {
            for (int j = nH; j >= 0; --j) {
                if (i == nV && j == nH) continue;
                for (char d : modes) {
                    int ni, nj;
                    nextNode(d, i, j, ni, nj);
                    if (ni > nV || nj > nH || cost[ni][nj] == INF) continue;
                    // В DP масса считается постоянной (m0): расход топлива за манёвр -
                    // около 3 % массы, на выбор пути почти не влияет. Точный учёт
                    // массы делается при восстановлении траектории.
                    Segment s = ac.segment(nodeV(i), nodeH(j), nodeV(ni), nodeH(nj), ac.mass0);
                    if (!s.ok) continue;
                    double c = lambda * s.dG + (1.0 - lambda) * s.dt + cost[ni][nj];
                    if (c < cost[i][j]) { cost[i][j] = c; dir[i][j] = d; }
                }
            }
        }

        vector<PathPoint> path;
        if (cost[0][0] == INF) return path;

        // Прямой ход: идём от старта по сохранённым направлениям
        int i = 0, j = 0;
        PathPoint p = { nodeV(0), nodeH(0), 0, 0, 0, ac.mass0, 0, 0, ' ' };
        path.push_back(p);
        while (!(i == nV && j == nH)) {
            char d = dir[i][j];
            int ni, nj;
            nextNode(d, i, j, ni, nj);
            Segment s = ac.segment(nodeV(i), nodeH(j), nodeV(ni), nodeH(nj), p.m);
            p.V = nodeV(ni);  p.H = nodeH(nj);
            p.t += s.dt;  p.L += s.dL;  p.G += s.dG;  p.m -= s.dG;
            p.alpha = s.alpha;  p.theta = s.theta;  p.mode = d;
            path.push_back(p);
            i = ni; j = nj;
        }
        path[0].alpha = path[1].alpha;   // в стартовой точке показываем α первого участка
        return path;
    }
};

// ============================================================================
// Класс GraphWindow - окно Windows, в котором рисуются четыре графика (п. 7):
//   1) траектория в области V-H;  2) угол атаки по времени полёта;
//   3) высота от дальности;       4) расход топлива от дальности.
// Рисование средствами GDI (windows.h), устанавливать ничего не нужно.
// Окно открывается методом show() и работает, пока пользователь его не закроет.
// Вне Windows вместо окна выводится сообщение.
// ============================================================================
#ifdef _WIN32
class GraphWindow {
private:
    // Одна линия на графике
    struct Series {
        vector<double> x, y;   // координаты точек
        COLORREF color;        // цвет линии
        bool     step;         // true - ступенчатая линия (угол атаки постоянен на участке)
        int      marker;       // маркер в узлах: 0 - нет, 1 - круг, 2 - квадрат
    };
    // Данные, которые рисует окно (обработчик окна статический, поэтому данные тоже)
    struct Data {
        vector<PathPoint> res[2];   // [0] - минимум времени, [1] - минимум топлива
        bool has[2];                // какие из траекторий рассчитаны
    };
    static Data data;

    static COLORREF colorOf(int k) { return k == 0 ? RGB(0, 114, 178) : RGB(213, 94, 0); }
    static const wchar_t* nameOf(int k) { return k == 0 ? L"минимум времени" : L"минимум топлива"; }

    // «Красивый» шаг делений оси (1, 2 или 5 · 10^n) и округлённые границы [lo, hi]
    static void niceScale(double lo, double hi, double& nlo, double& nhi, double& step)
    {
        if (hi - lo < 1e-9) { lo -= 0.5; hi += 0.5; }
        double raw = (hi - lo) / 6.0;
        double mag = pow(10.0, floor(log10(raw)));
        double f = raw / mag;
        step = (f <= 1.0 ? 1.0 : f <= 2.0 ? 2.0 : f <= 5.0 ? 5.0 : 10.0) * mag;
        nlo = floor(lo / step + 1e-9) * step;
        nhi = ceil(hi / step - 1e-9) * step;
    }

    // Сколько знаков после запятой нужно для подписей с таким шагом
    static int decimals(double step)
    {
        int d = 0;
        double s = step;
        while (d < 6 && fabs(s - floor(s + 0.5)) > 1e-9) { s *= 10.0; d++; }
        return d;
    }

    static wstring fmt(double v, int dec)
    {
        if (fabs(v) < 1e-12) v = 0.0;
        wostringstream os;
        os << fixed << setprecision(dec) << v;
        return os.str();
    }

    // Данные одного из четырёх графиков (номер 0..3)
    static vector<Series> makeSeries(int graph)
    {
        vector<Series> out;
        for (int k = 0; k < 2; ++k) {
            if (!data.has[k]) continue;
            const vector<PathPoint>& p = data.res[k];
            Series s;
            s.color = colorOf(k);
            s.step = (graph == 1);
            s.marker = (graph == 1) ? 0 : (k == 0 ? 1 : 2);
            if (graph == 1) {
                // Угол атаки задан на участке между узлами (k-1, k) и равен p[k].alpha:
                // рисуем ступеньки
                for (size_t i = 1; i < p.size(); ++i) {
                    s.x.push_back(p[i - 1].t);  s.y.push_back(p[i].alpha);
                    s.x.push_back(p[i].t);      s.y.push_back(p[i].alpha);
                }
            }
            else {
                for (size_t i = 0; i < p.size(); ++i) {
                    if (graph == 0) { s.x.push_back(p[i].V * 3.6);      s.y.push_back(p[i].H); }
                    else if (graph == 2) { s.x.push_back(p[i].L / 1000.0);   s.y.push_back(p[i].H); }
                    else { s.x.push_back(p[i].L / 1000.0);   s.y.push_back(p[i].G); }
                }
            }
            out.push_back(s);
        }
        return out;
    }

    // Рисование маркера в точке (X, Y)
    static void drawMarker(HDC dc, int shape, int X, int Y, int m)
    {
        if (shape == 1) Ellipse(dc, X - m, Y - m, X + m + 1, Y + m + 1);
        if (shape == 2) Rectangle(dc, X - m, Y - m, X + m + 1, Y + m + 1);
    }

    // Один график в прямоугольнике r: рамка, сетка, подписи, линии
    static void drawPlot(HDC dc, RECT r, const wchar_t* title, const wchar_t* xlabel,
        const wchar_t* ylabel, const vector<Series>& ss, double k,
        HFONT fText, HFONT fBold)
    {
        auto S = [k](int v) { return (int)(v * k + 0.5); };   // масштаб под DPI экрана
        RECT p = { r.left + S(64), r.top + S(40), r.right - S(18), r.bottom - S(46) };   // область графика
        if (p.right - p.left < 60 || p.bottom - p.top < 60 || ss.empty()) return;

        // Границы данных и «красивые» границы осей
        double xmin = INF, xmax = -INF, ymin = INF, ymax = -INF;
        for (const Series& s : ss)
            for (size_t i = 0; i < s.x.size(); ++i) {
                xmin = min(xmin, s.x[i]);  xmax = max(xmax, s.x[i]);
                ymin = min(ymin, s.y[i]);  ymax = max(ymax, s.y[i]);
            }
        double x0, x1, sx, y0, y1, sy;
        niceScale(xmin, xmax, x0, x1, sx);
        niceScale(ymin, ymax, y0, y1, sy);
        auto px = [&](double x) { return p.left + (int)((x - x0) / (x1 - x0) * (p.right - p.left) + 0.5); };
        auto py = [&](double y) { return p.bottom - (int)((y - y0) / (y1 - y0) * (p.bottom - p.top) + 0.5); };

        SetBkMode(dc, TRANSPARENT);

        // Заголовок графика и подпись вертикальной оси
        SelectObject(dc, fBold);
        SetTextColor(dc, RGB(30, 30, 30));
        SetTextAlign(dc, TA_CENTER | TA_TOP);
        TextOutW(dc, (p.left + p.right) / 2, r.top + S(2), title, (int)wcslen(title));
        SelectObject(dc, fText);
        TEXTMETRICW tm;
        GetTextMetricsW(dc, &tm);
        SetTextColor(dc, RGB(90, 90, 90));
        SetTextAlign(dc, TA_LEFT | TA_TOP);
        TextOutW(dc, r.left + S(6), p.top - tm.tmHeight - S(4), ylabel, (int)wcslen(ylabel));

        // Сетка и подписи делений
        HPEN gridPen = CreatePen(PS_SOLID, 1, RGB(226, 226, 226));
        SelectObject(dc, gridPen);
        SetTextColor(dc, RGB(70, 70, 70));
        int nx = (int)floor((x1 - x0) / sx + 0.5), ny = (int)floor((y1 - y0) / sy + 0.5);
        int dx = decimals(sx), dy = decimals(sy);
        SetTextAlign(dc, TA_CENTER | TA_TOP);
        for (int i = 0; i <= nx; ++i) {
            double x = x0 + i * sx;
            int X = px(x);
            MoveToEx(dc, X, p.top, NULL);  LineTo(dc, X, p.bottom);
            wstring t = fmt(x, dx);
            TextOutW(dc, X, p.bottom + S(4), t.c_str(), (int)t.size());
        }
        SetTextAlign(dc, TA_RIGHT | TA_TOP);
        for (int j = 0; j <= ny; ++j) {
            double y = y0 + j * sy;
            int Y = py(y);
            MoveToEx(dc, p.left, Y, NULL);  LineTo(dc, p.right, Y);
            wstring t = fmt(y, dy);
            TextOutW(dc, p.left - S(6), Y - tm.tmHeight / 2, t.c_str(), (int)t.size());
        }
        SelectObject(dc, GetStockObject(BLACK_PEN));
        DeleteObject(gridPen);

        // Подпись горизонтальной оси
        SetTextColor(dc, RGB(90, 90, 90));
        SetTextAlign(dc, TA_CENTER | TA_TOP);
        TextOutW(dc, (p.left + p.right) / 2, p.bottom + S(6) + tm.tmHeight, xlabel, (int)wcslen(xlabel));

        // Линии графиков (обрезаются по рамке)
        int saved = SaveDC(dc);
        IntersectClipRect(dc, p.left, p.top, p.right + 1, p.bottom + 1);
        for (const Series& s : ss) {
            vector<POINT> pts;
            for (size_t i = 0; i < s.x.size(); ++i) {
                POINT q = { px(s.x[i]), py(s.y[i]) };
                pts.push_back(q);
            }
            HPEN pen = CreatePen(PS_SOLID, S(2), s.color);
            HBRUSH br = CreateSolidBrush(s.color);
            SelectObject(dc, pen);
            SelectObject(dc, br);
            if (pts.size() >= 2) Polyline(dc, pts.data(), (int)pts.size());
            if (s.marker != 0)
                for (const POINT& q : pts) drawMarker(dc, s.marker, q.x, q.y, S(3));
            SelectObject(dc, GetStockObject(BLACK_PEN));
            SelectObject(dc, GetStockObject(WHITE_BRUSH));
            DeleteObject(pen);
            DeleteObject(br);
        }
        RestoreDC(dc, saved);

        // Рамка графика
        HPEN frame = CreatePen(PS_SOLID, 1, RGB(80, 80, 80));
        SelectObject(dc, frame);
        SelectObject(dc, GetStockObject(NULL_BRUSH));
        Rectangle(dc, p.left, p.top, p.right + 1, p.bottom + 1);
        SelectObject(dc, GetStockObject(BLACK_PEN));
        DeleteObject(frame);
    }

    // Перерисовка всего окна размером w x h
    static void paint(HDC dc, int w, int h)
    {
        HDC screen = GetDC(NULL);
        double k = GetDeviceCaps(screen, LOGPIXELSY) / 96.0;
        ReleaseDC(NULL, screen);
        auto S = [k](int v) { return (int)(v * k + 0.5); };

        HBRUSH white = CreateSolidBrush(RGB(255, 255, 255));
        RECT all = { 0, 0, w, h };
        FillRect(dc, &all, white);
        DeleteObject(white);

        HFONT fText = CreateFontW(-S(13), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
            DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
        HFONT fBold = CreateFontW(-S(15), 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
            DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");

        // Легенда сверху: цвет и маркер линии + название критерия
        SelectObject(dc, fText);
        SetBkMode(dc, TRANSPARENT);
        TEXTMETRICW tm;
        GetTextMetricsW(dc, &tm);
        int items = (data.has[0] ? 1 : 0) + (data.has[1] ? 1 : 0);
        int itemW = S(230);
        int x = (w - items * itemW) / 2 + S(10);
        int ym = S(18);
        for (int i = 0; i < 2; ++i) {
            if (!data.has[i]) continue;
            HPEN pen = CreatePen(PS_SOLID, S(2), colorOf(i));
            HBRUSH br = CreateSolidBrush(colorOf(i));
            SelectObject(dc, pen);
            SelectObject(dc, br);
            MoveToEx(dc, x, ym, NULL);  LineTo(dc, x + S(36), ym);
            drawMarker(dc, i == 0 ? 1 : 2, x + S(18), ym, S(3));
            SelectObject(dc, GetStockObject(BLACK_PEN));
            SelectObject(dc, GetStockObject(WHITE_BRUSH));
            DeleteObject(pen);
            DeleteObject(br);
            SetTextColor(dc, RGB(30, 30, 30));
            SetTextAlign(dc, TA_LEFT | TA_TOP);
            TextOutW(dc, x + S(44), ym - tm.tmHeight / 2, nameOf(i), (int)wcslen(nameOf(i)));
            x += itemW;
        }

        // Сетка 2x2 из графиков под легендой
        int gap = S(10), top = S(40);
        int pw = (w - 3 * gap) / 2, ph = (h - top - 2 * gap) / 2;
        const wchar_t* titles[4] = { L"Траектория в области V–H", L"Угол атаки в течение полёта",
                                     L"Высота полёта от дальности", L"Расход топлива от дальности" };
        const wchar_t* xl[4] = { L"V, км/ч", L"t, с", L"L, км", L"L, км" };
        const wchar_t* yl[4] = { L"H, м", L"α, °", L"H, м", L"Gт, кг" };
        for (int g = 0; g < 4; ++g) {
            int col = g % 2, row = g / 2;
            RECT r = { gap + col * (pw + gap), top + row * (ph + gap), 0, 0 };
            r.right = r.left + pw;
            r.bottom = r.top + ph;
            drawPlot(dc, r, titles[g], xl[g], yl[g], makeSeries(g), k, fText, fBold);
        }

        SelectObject(dc, GetStockObject(SYSTEM_FONT));
        DeleteObject(fText);
        DeleteObject(fBold);
    }

    // Обработчик сообщений окна
    static LRESULT CALLBACK wndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
    {
        switch (msg) {
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            RECT rc;
            GetClientRect(hwnd, &rc);
            int w = rc.right - rc.left, h = rc.bottom - rc.top;
            if (w > 100 && h > 100) {
                // Рисуем в памяти и копируем на экран целиком - без мерцания
                HDC mem = CreateCompatibleDC(hdc);
                HBITMAP bmp = CreateCompatibleBitmap(hdc, w, h);
                HGDIOBJ old = SelectObject(mem, bmp);
                paint(mem, w, h);
                BitBlt(hdc, 0, 0, w, h, mem, 0, 0, SRCCOPY);
                SelectObject(mem, old);
                DeleteObject(bmp);
                DeleteDC(mem);
            }
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_SIZE:
            InvalidateRect(hwnd, NULL, FALSE);   // при изменении размера перерисовать
            return 0;
        case WM_ERASEBKGND:
            return 1;                            // фон рисуем сами
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        }
        return DefWindowProcW(hwnd, msg, wp, lp);
    }

public:
    // Открывает окно с графиками и ждёт, пока пользователь его закроет.
    // res[0] / res[1] - траектории по критериям времени / топлива, has[] - какие из них есть.
    static void show(const vector<PathPoint>* res, const bool* has, const wstring& title)
    {
        for (int k = 0; k < 2; ++k) { data.res[k] = res[k]; data.has[k] = has[k]; }

        SetProcessDPIAware();   // чёткий текст на экранах с масштабом 125-200 %
        HINSTANCE hInst = GetModuleHandleW(NULL);
        WNDCLASSW wc = {};
        wc.lpfnWndProc = wndProc;
        wc.hInstance = hInst;
        wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
        wc.lpszClassName = L"TrajectoryGraphsWindow";
        RegisterClassW(&wc);

        HDC screen = GetDC(NULL);
        double k = GetDeviceCaps(screen, LOGPIXELSX) / 96.0;
        ReleaseDC(NULL, screen);

        HWND hwnd = CreateWindowExW(0, wc.lpszClassName, title.c_str(),
            WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT,
            (int)(1180 * k), (int)(780 * k), NULL, NULL, hInst, NULL);
        if (!hwnd) { cout << "Не удалось открыть окно с графиками\n"; return; }

        MSG msg;
        while (GetMessageW(&msg, NULL, 0, 0) > 0) {   // цикл сообщений: работает до закрытия окна
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        UnregisterClassW(wc.lpszClassName, hInst);
    }
};
GraphWindow::Data GraphWindow::data;
#else
class GraphWindow {
public:
    static void show(const vector<PathPoint>*, const bool*, const wstring&)
    {
        cout << "\nОкно с графиками доступно только в Windows.\n";
    }
};
#endif

// ============================================================================
// ВЫВОД РЕЗУЛЬТАТОВ
// ============================================================================
string modeName(char d)
{
    if (d == 'A') return "разгон";
    if (d == 'B') return "подъём";
    if (d == 'C') return "подъём-разгон";
    return "старт";
}

// Дополнение строки пробелами до n символов (в UTF-8 русская буква = 2 байта,
// поэтому setw для выравнивания не подходит)
string padRight(const string& s, size_t n)
{
    size_t chars = 0;
    for (unsigned char c : s) if ((c & 0xC0) != 0x80) chars++;
    return s + string(chars < n ? n - chars : 1, ' ');
}

// Таблица расчёта (п. 7 отчёта) в консоль
void printPath(const vector<PathPoint>& path)
{
    cout << "  №   V,км/ч     H,м   режим              t,с    L,км    Gт,кг     m,кг    α,°    θ,°\n";
    for (size_t k = 0; k < path.size(); ++k) {
        const PathPoint& p = path[k];
        cout << setw(3) << k << fixed
            << setw(9) << setprecision(0) << p.V * 3.6
            << setw(8) << p.H << "   "
            << padRight(modeName(p.mode), 15)
            << setw(7) << setprecision(1) << p.t
            << setw(8) << setprecision(2) << p.L / 1000.0
            << setw(9) << setprecision(1) << p.G
            << setw(9) << setprecision(0) << p.m
            << setw(7) << setprecision(1) << p.alpha
            << setw(7) << p.theta << "\n";
    }
}

// Таблица Vmax горизонтального полёта по высотам сетки (проверка достижимости)
void printLevelFlightLimit(const Aircraft& ac)
{
    cout << "\nМаксимальная скорость установившегося горизонтального полёта (P = X):\n";
    cout << "   H, м    Vmax, км/ч\n";
    double dH = (H_END - H_START) / NH;
    for (int j = 0; j <= NH; ++j) {
        double h = H_START + j * dH;
        cout << setw(8) << fixed << setprecision(0) << h
            << setw(12) << ac.maxLevelSpeed(h) * 3.6 << "\n";
    }
}

// ============================================================================
// ВЫБОР КРИТЕРИЯ ОПТИМАЛЬНОСТИ
// ============================================================================
// Возвращает 1 - минимум времени, 2 - минимум топлива, 3 - оба критерия
int askCriterion()
{
    while (true) {
        cout << "\nВыберите критерий оптимальности:\n"
            << "  1 - минимум времени полёта      (λ = 0)\n"
            << "  2 - минимум расхода топлива     (λ = 1)\n"
            << "  3 - оба критерия и сравнение\n"
            << "Ваш выбор: ";
        int c;
        if (cin >> c && c >= 1 && c <= 3) {
            cin.ignore(10000, '\n');
            return c;
        }
        if (cin.eof()) return 3;          // ввода больше нет - считаем оба
        cin.clear();                      // сброс ошибки ввода (например, ввели букву)
        cin.ignore(10000, '\n');
        cout << "Нужно ввести 1, 2 или 3.\n";
    }
}

// ============================================================================
// ГЛАВНАЯ ПРОГРАММА
// ============================================================================
int main()
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);   // корректный вывод кириллицы и греческих букв
#endif

    Aircraft yak40;
    const double vStart = V_START_KMH / 3.6;

    cout << "=== Оптимальная программная траектория ЛА. Вариант 13, Як-40 ===\n\n";
    cout << "Масса " << M0 << " кг, S = " << S_WING << " м^2, " << N_ENG
        << " двигателя АИ-25, тяга " << THRUST_PART * 100 << " % от номинальной\n";
    cout << "S0: H = " << H_START << " м, V = " << V_START_KMH << " км/ч\n";
    cout << "Sk: H = " << H_END << " м, V = " << V_END_TASK << " км/ч (по заданию)\n";
    cout << "Показатель степени тяги по плотности n = " << fixed << setprecision(3)
        << yak40.engine.exponent() << "\n";

    printLevelFlightLimit(yak40);

    int choice = askCriterion();

    // Проверка достижимости конечной точки. Если из S0 в Sk попасть нельзя
    // (избыток тяги P - X <= 0 вблизи Sk), конечная скорость уменьшается
    // с шагом 10 км/ч до ближайшей достижимой.
    double vEndKmh = V_END_TASK;
    while (true) {
        TrajectoryOptimizer test(yak40, H_START, vStart, H_END, vEndKmh / 3.6, NV, NH);
        if (!test.solve(0.0).empty()) break;
        vEndKmh -= 10.0;
        if (vEndKmh <= V_START_KMH) {
            cout << "\nНи одна конечная точка на высоте " << H_END << " м не достижима.\n";
            return 1;
        }
    }
    if (vEndKmh < V_END_TASK) {
        cout << "\n!!! Заданная конечная точка (" << H_END << " м, " << setprecision(0)
            << V_END_TASK << " км/ч) НЕДОСТИЖИМА:\n"
            << "!!! на высоте " << H_END << " м располагаемая тяга меньше лобового\n"
            << "!!! сопротивления уже при V > Vmax (см. таблицу выше).\n"
            << "!!! Расчёт выполнен для ближайшей достижимой скорости Vk = "
            << vEndKmh << " км/ч.\n";
    }

    TrajectoryOptimizer opt(yak40, H_START, vStart, H_END, vEndKmh / 3.6, NV, NH);
    cout << "\nСетка: " << NV << " x " << NH << " ячеек, ΔV = " << setprecision(1)
        << opt.stepV() * 3.6 << " км/ч, ΔH = " << opt.stepH() << " м\n";

    // Какие критерии считать
    vector<double> lambdas;
    if (choice == 1 || choice == 3) lambdas.push_back(0.0);
    if (choice == 2 || choice == 3) lambdas.push_back(1.0);

    vector<PathPoint> results[2];   // [0] - минимум времени, [1] - минимум топлива
    bool has[2] = { false, false }; // какие траектории рассчитаны
    for (double lambda : lambdas) {
        int k = (lambda == 0.0) ? 0 : 1;
        has[k] = true;
        cout << "\n=== КРИТЕРИЙ: " << (k == 0 ? "МИНИМУМ ВРЕМЕНИ (λ = 0)"
            : "МИНИМУМ РАСХОДА ТОПЛИВА (λ = 1)") << " ===\n";
        results[k] = opt.solve(lambda);
        printPath(results[k]);
        const PathPoint& e = results[k].back();
        cout << fixed << setprecision(1)
            << "Время манёвра:    " << e.t << " с (" << e.t / 60.0 << " мин)\n"
            << "Расход топлива:   " << e.G << " кг\n"
            << "Дальность:        " << setprecision(2) << e.L / 1000.0 << " км\n";
    }

    // Итоговое сравнение (п. 8 отчёта: время и расход - вне зависимости от критерия)
    if (choice == 3) {
        cout << "\n=== СРАВНЕНИЕ КРИТЕРИЕВ ===\n"
            << "                      время, с   топливо, кг   дальность, км\n"
            << fixed;
        const char* names[2] = { "минимум времени    ", "минимум топлива   " };
        for (int k = 0; k < 2; ++k) {
            const PathPoint& e = results[k].back();
            cout << names[k] << setw(10) << setprecision(1) << e.t
                << setw(14) << e.G << setw(15) << setprecision(2) << e.L / 1000.0 << "\n";
        }
    }

    // Окно с графиками (п. 7 отчёта); программа ждёт, пока его закроют
    wostringstream title;
    title << L"Як-40, вариант 13:  V " << (int)V_START_KMH << L" → " << (int)vEndKmh
        << L" км/ч,  H " << (int)H_START << L" → " << (int)H_END << L" м";
    cout << "\nОткрыто окно с графиками. Закройте его, чтобы завершить программу.\n";
    GraphWindow::show(results, has, title.str());

    cout << "\nНажмите Enter для выхода...";
    cin.get();
    return 0;
}