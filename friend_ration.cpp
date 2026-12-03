// Задача о рационе, решаемая табличным симплекс-методом
// (метод искусственных переменных, "большое M").
//
// Пользователь вводит N продуктов: название, белки/жиры/углеводы на 100 г,
// цену за 100 г и максимальное количество граммов, которое можно съесть.
// Калорийность 100 г продукта считается по формуле Этуотера:
//     ккал = 4*Б + 9*Ж + 4*У
//
// Переменные: X_i - количество продукта i в единицах по 100 г.
//   W = sum(цена_i * X_i) -> min                       (минимальная стоимость)
//   sum(ккал_i * X_i) >= K * D                          (калории на D дней)
//   X_i <= max_i / 100                                  (не больше, чем можно съесть за весь срок)
//   Бmin*D <= sum(Б_i * X_i) <= Бmax*D   (то же для Ж и У; 0 - ограничения нет)
//   X_i >= 0
//
// Калории и нормы БЖУ вводятся на один день и умножаются на число дней D,
// а ограничение в граммах на продукт - на весь срок. Поэтому при большом D
// самые дешёвые продукты заканчиваются и рацион получается разнообразнее.
#include <iostream>
#include <algorithm>
#include <cstdlib>
#include <iomanip>
#include <vector>
#include <string>
#include <sstream>
#include <limits>
#include <cmath>
#ifdef _WIN32
#include <windows.h>
#endif
using namespace std;

const double EPS = 1e-9;

// Число вида a + b*M, где M - "очень большое" положительное число
struct Big {
    double a = 0, b = 0;
    Big() {}
    Big(double a_, double b_ = 0) : a(a_), b(b_) {}
    Big operator+(const Big& o) const { return Big(a + o.a, b + o.b); }
    Big operator-(const Big& o) const { return Big(a - o.a, b - o.b); }
    Big operator*(double k) const { return Big(a * k, b * k); }
};
// x < y ? (сначала сравниваем коэффициенты при M, потом свободные члены)
bool bigLess(const Big& x, const Big& y) {
    if (fabs(x.b - y.b) > EPS) return x.b < y.b;
    return x.a < y.a - EPS;
}
bool isNeg(const Big& x) { return bigLess(x, Big(0, 0)); }

// число без экспоненциальной записи: около 4 значащих цифр, не больше 6 знаков после запятой
string num(double v) {
    if (fabs(v) < 1e-9) return "0";
    int mag = (int)floor(log10(fabs(v)));
    int dec = max(0, min(6, 3 - mag));
    ostringstream s;
    s << fixed << setprecision(dec) << v;
    string r = s.str();
    if (r.find('.') != string::npos) {
        while (r.back() == '0') r.pop_back();
        if (r.back() == '.') r.pop_back();
    }
    if (r == "-0") r = "0";
    return r;
}
// длина строки в видимых символах (UTF-8: байты-продолжения 10xxxxxx не считаем)
size_t visLen(const string& s) {
    size_t n = 0;
    for (unsigned char c : s) if ((c & 0xC0) != 0x80) n++;
    return n;
}
string padRight(const string& s, size_t w) { size_t l = visLen(s); return l >= w ? s + " " : s + string(w - l, ' '); }
string padLeft(const string& s, size_t w)  { size_t l = visLen(s); return l >= w ? " " + s : string(w - l, ' ') + s; }

string fmt(const Big& x) {
    if (fabs(x.b) < EPS) return num(x.a);
    string r;
    if (fabs(x.b - 1) < EPS) r = "M";
    else if (fabs(x.b + 1) < EPS) r = "-M";
    else r = num(x.b) + "M";
    if (fabs(x.a) > EPS) r += (x.a > 0 ? "+" : "") + num(x.a);
    return r;
}

int m, n;                       // число ограничений, число столбцов
vector<vector<double>> A;       // матрица ограничений (m x n)
vector<double> B;               // правые части
vector<Big> C;                  // коэффициенты целевой функции (n)
vector<int> basis;              // номер переменной, стоящей в базисе, для каждой строки
vector<bool> artificial;        // является ли переменная искусственной

Big thetaOf(int e) {            // оценка столбца: sum(c_j * a_je) - c_e
    Big t(0, 0);
    for (int r = 0; r < m; r++) t = t + C[basis[r]] * A[r][e];
    return t - C[e];
}
Big objective() {               // значение целевой функции: sum(c_j * b_j)
    Big w(0, 0);
    for (int r = 0; r < m; r++) w = w + C[basis[r]] * B[r];
    return w;
}

void printTable(int iter) {
    // ширина столбца = длина самого длинного значения в таблице + 2 пробела
    size_t maxLen = 5;                              // "W'=-W"
    for (int j = 0; j < n; j++) {
        maxLen = max(maxLen, fmt(C[j]).size());
        maxLen = max(maxLen, fmt(thetaOf(j)).size());
        for (int r = 0; r < m; r++) maxLen = max(maxLen, num(A[r][j]).size());
    }
    for (int r = 0; r < m; r++) maxLen = max(maxLen, num(B[r]).size());
    maxLen = max(maxLen, fmt(objective()).size());
    const int W = (int)maxLen + 2;
    cout << "\n--- Симплекс-таблица " << iter << " ---\n";
    cout << setw(W) << "C" << setw(W) << "" << setw(W) << "";
    for (int j = 0; j < n; j++) cout << setw(W) << fmt(C[j]);
    cout << "\n" << setw(W) << "" << setw(W) << "X" << setw(W) << "B";
    for (int j = 0; j < n; j++) cout << setw(W) << ("A" + to_string(j + 1));
    cout << "\n";
    for (int r = 0; r < m; r++) {
        cout << setw(W) << fmt(C[basis[r]]) << setw(W) << ("X" + to_string(basis[r] + 1))
             << setw(W) << num(B[r]);
        for (int j = 0; j < n; j++) cout << setw(W) << num(A[r][j]);
        cout << "\n";
    }
    cout << setw(W) << "" << setw(W) << "W'=-W" << setw(W) << fmt(objective());
    for (int j = 0; j < n; j++) cout << setw(W) << fmt(thetaOf(j));
    cout << "\n";
}

void printArt() {
    cout << R"ART(
           _.---._                                      _.---._
         .'  ___  `.               |||||              .'  ___  `.
        /   (   )   \            .-"""""-.           /   (   )   \
       |     `-'     |          /  o   o  \         |     `-'     |
        \    ___    /          |           |         \    ___    /
         `. /   \ .'            \  '---'  /           `. /   \ .'
           |     |               `-.___.-'              |     |
           |     |             ____|   |____            |     |
            \     \___________/             \__________/     /
             \                                              /
              `-.______       ######   ######       _____.-'
                       |      ######   ######      |
                       |                           |
                        \       ===  |  ===       /
                         \      ===  |  ===      /
                          |     ===  |  ===     |
                          |     ===  |  ===     |
                           \___________________/
                            |        |        |
                            |        |        |
                            |        |        |
                            |        |        |
                       _____|        |        |_____
                      (______________|______________)

                               Рацион готов!
)ART";
}

int readInt(const string& prompt, int lo, int hi) {
    int v;
    while (true) {
        cout << prompt;
        if (cin >> v && v >= lo && v <= hi) return v;
        if (cin.eof()) exit(1);
        cin.clear(); cin.ignore(10000, '\n');
        cout << "Неверный ввод, повторите.\n";
    }
}
double readDouble(const string& prompt, double lo = -1e18) {
    double v;
    while (true) {
        cout << prompt;
        if (cin >> v && v >= lo) return v;
        if (cin.eof()) exit(1);
        cin.clear(); cin.ignore(10000, '\n');
        cout << "Неверный ввод, повторите.\n";
    }
}
string readLine(const string& prompt) {
    string s;
    cin.ignore(numeric_limits<streamsize>::max(), '\n');   // убираем остаток предыдущей строки
    while (true) {
        cout << prompt;
        if (!getline(cin, s)) exit(1);
        if (!s.empty()) return s;
        cout << "Название не может быть пустым, повторите.\n";
    }
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif
    cout << "\nСоставление самого дешёвого рациона симплекс-методом\n";
    int mode = readInt("Выберите вариант (1 - заготовленный набор продуктов, 2 - ввести самому): ", 1, 2);

    int D = readInt("На сколько дней рассчитать продукты: ", 1, 3650);

    int N;
    double K;
    vector<string> name;
    vector<double> prot, fat, carb, price, maxG, kcal;

    if (mode == 1) {
        // Заготовленный набор: название, белки, жиры, углеводы, цена (лей за 100 г)
        struct Preset { const char* name; double p, f, c, price; };
        const Preset presets[] = {
            {"Куриное бедро", 18, 12, 0, 6.5},
            {"Свинина", 19, 15, 0, 10.5},
            {"Булгур", 12, 1.3, 76, 3.2},
            {"Перловка", 9.3, 1.1, 73.7, 1.9},
            {"Горох", 23, 1.6, 57, 2.5},
            {"Яйца", 12.7, 10.9, 0.7, 5.8},
            {"Кефир 2.5%", 3, 2.5, 4, 2.2},
            {"Сыр твёрдый", 25, 28, 0.5, 14},
            {"Хлеб белый", 8, 3, 49, 1.8},
            {"Изюм", 3, 0.5, 79, 8},
            {"Семечки подсолнечника", 21, 51, 20, 5.5},
            {"Апельсины", 0.9, 0.2, 11.8, 2.6},
        };
        N = sizeof(presets) / sizeof(presets[0]);
        name.resize(N); prot.resize(N); fat.resize(N); carb.resize(N);
        price.resize(N); maxG.resize(N); kcal.resize(N);

        K = readDouble("Необходимое количество калорий в день (ккал): ", 0);
        cout << "\nЗаготовленные продукты (на 100 г):\n";
        // выравнивание по числу видимых символов (кириллица в UTF-8 занимает 2 байта)
        const int NW = 24;
        cout << "      " << padRight("Продукт", NW) << padLeft("Б", 7) << padLeft("Ж", 7)
             << padLeft("У", 7) << padLeft("ккал", 8) << padLeft("лей", 7) << "\n";
        for (int i = 0; i < N; i++) {
            name[i] = presets[i].name;
            prot[i] = presets[i].p; fat[i] = presets[i].f; carb[i] = presets[i].c;
            price[i] = presets[i].price;
            kcal[i] = 4 * prot[i] + 9 * fat[i] + 4 * carb[i];
            cout << "  " << setw(2) << i + 1 << ". " << padRight(name[i], NW)
                 << padLeft(num(prot[i]), 7) << padLeft(num(fat[i]), 7)
                 << padLeft(num(carb[i]), 7) << padLeft(num(kcal[i]), 8)
                 << padLeft(num(price[i]), 7) << "\n";
        }
        cout << "\nВведите, сколько граммов каждого продукта можно съесть максимум за весь срок "
                "(0 - продукт не использовать):\n";
        for (int i = 0; i < N; i++)
            maxG[i] = readDouble("  " + name[i] + ": ", 0);
    } else {
        N = readInt("Количество продуктов: ", 1, 50);
        K = readDouble("Необходимое количество калорий в день (ккал): ", 0);
        name.resize(N); prot.resize(N); fat.resize(N); carb.resize(N);
        price.resize(N); maxG.resize(N); kcal.resize(N);
        for (int i = 0; i < N; i++) {
            cout << "\nПродукт " << i + 1 << ":\n";
            name[i]  = readLine("  Название: ");
            prot[i]  = readDouble("  Белки на 100 г: ", 0);
            fat[i]   = readDouble("  Жиры на 100 г: ", 0);
            carb[i]  = readDouble("  Углеводы на 100 г: ", 0);
            price[i] = readDouble("  Цена за 100 г (лей): ", 0);
            maxG[i]  = readDouble("  Сколько граммов можно съесть максимум за весь срок: ", 0);
            kcal[i]  = 4 * prot[i] + 9 * fat[i] + 4 * carb[i];
            cout << "  -> калорийность: " << num(kcal[i]) << " ккал на 100 г\n";
        }
    }

    cout << "\nМинимальные нормы на день (0 - без ограничения):\n";
    double minP = readDouble("  Белки не меньше (г): ", 0);
    double minF = readDouble("  Жиры не меньше (г): ", 0);
    double minC = readDouble("  Углеводы не меньше (г): ", 0);

    cout << "\nМаксимальные нормы на день (0 - без ограничения):\n";
    auto readMax = [](const string& prompt, double mn) {
        while (true) {
            double v = readDouble(prompt, 0);
            if (v == 0 || v >= mn) return v;
            cout << "Максимум не может быть меньше минимума (" << num(mn) << "), повторите.\n";
        }
    };
    double maxP = readMax("  Белки не больше (г): ", minP);
    double maxF = readMax("  Жиры не больше (г): ", minF);
    double maxC = readMax("  Углеводы не больше (г): ", minC);

    // ---- Построение расширенной задачи (M-задачи) ----
    // Ограничения вида ">=": калории (всегда) и нормы Б/Ж/У (если заданы > 0).
    struct GeRow { string title; vector<double> coef; double rhs; };
    vector<GeRow> ge;
    ge.push_back({"калории (ккал)", kcal, K * D});
    if (minP > 0) ge.push_back({"белки (г)", prot, minP * D});
    if (minF > 0) ge.push_back({"жиры (г)", fat, minF * D});
    if (minC > 0) ge.push_back({"углеводы (г)", carb, minC * D});
    int G = ge.size();

    // Ограничения вида "<=" на Б/Ж/У (если максимум задан > 0).
    struct LeRow { string title; vector<double> coef; double rhs; };
    vector<LeRow> le;
    if (maxP > 0) le.push_back({"белки (г)", prot, maxP * D});
    if (maxF > 0) le.push_back({"жиры (г)", fat, maxF * D});
    if (maxC > 0) le.push_back({"углеводы (г)", carb, maxC * D});
    int L = le.size();

    // столбцы: X1..XN            - продукты (по 100 г),
    //          XN+1..X2N         - дополнительные для ограничений X_i <= max_i/100,
    //          X2N+1..X2N+L      - дополнительные для ограничений Б/Ж/У <= max,
    //          далее по паре на каждое ">=": вычитаемая дополнительная + искусственная.
    m = N + L + G;
    n = 2 * N + L + 2 * G;
    A.assign(m, vector<double>(n, 0));
    B.assign(m, 0);
    C.assign(n, Big(0, 0));
    artificial.assign(n, false);
    basis.assign(m, -1);

    for (int i = 0; i < N; i++) {
        C[i] = Big(-price[i]);              // min W  =  max (-W)
        A[i][i] = 1;                        // X_i + S_i = max_i / 100
        A[i][N + i] = 1;
        B[i] = maxG[i] / 100.0;
        basis[i] = N + i;
    }
    for (int l = 0; l < L; l++) {
        int r = N + l, sCol = 2 * N + l;
        for (int i = 0; i < N; i++) A[r][i] = le[l].coef[i];
        A[r][sCol] = 1;
        B[r] = le[l].rhs;
        basis[r] = sCol;
    }
    for (int g = 0; g < G; g++) {
        int r = N + L + g;
        int sCol = 2 * N + L + 2 * g, aCol = sCol + 1;
        for (int i = 0; i < N; i++) A[r][i] = ge[g].coef[i];
        A[r][sCol] = -1;
        A[r][aCol] = 1;
        artificial[aCol] = true;
        C[aCol] = Big(0, -1);               // штраф -M (задача на max)
        B[r] = ge[g].rhs;
        basis[r] = aCol;
    }

    cout << "\nОбозначения (рацион на " << D << " дн.):\n";
    for (int i = 0; i < N; i++)
        cout << "  X" << i + 1 << " - " << name[i] << " (в сотнях граммов)\n";
    cout << "  X" << N + 1 << "..X" << 2 * N << " - дополнительные переменные (ограничения по массе)\n";
    for (int l = 0; l < L; l++)
        cout << "  X" << 2 * N + l + 1 << " - дополнительная: " << le[l].title
             << " <= " << num(le[l].rhs) << "\n";
    for (int g = 0; g < G; g++)
        cout << "  X" << 2 * N + L + 2 * g + 1 << " - дополнительная, X" << 2 * N + L + 2 * g + 2
             << " - искусственная (штраф -M): " << ge[g].title << " >= " << num(ge[g].rhs) << "\n";
    cout << "Задача на min стоимости W сведена к задаче на max для W' = -W.\n";

    // ---- Симплекс-итерации ----
    int iter = 0;
    while (true) {
        printTable(iter);
        // направляющий столбец: минимальная отрицательная оценка
        int e = -1; Big best(0, 0);
        for (int j = 0; j < n; j++) {
            Big t = thetaOf(j);
            if (isNeg(t) && (e == -1 || bigLess(t, best))) { e = j; best = t; }
        }
        if (e == -1) { cout << "\nВсе оценки >= 0 - решение оптимально.\n"; break; }
        // направляющая строка: минимальное отношение b / a
        int p = -1; double bestR = 0;
        for (int r = 0; r < m; r++) if (A[r][e] > EPS) {
            double q = B[r] / A[r][e];
            if (p == -1 || q < bestR - EPS) { p = r; bestR = q; }
        }
        if (p == -1) {
            cout << "\nВ столбце A" << e + 1 << " нет положительных элементов: "
                    "целевая функция неограничена.\n";
            return 0;
        }
        cout << "Направляющий столбец: A" << e + 1 << ", направляющая строка: X"
             << basis[p] + 1 << " (направляющий элемент = " << num(A[p][e]) << ")\n";
        // шаг преобразования Жордана-Гаусса
        double piv = A[p][e];
        for (int j = 0; j < n; j++) A[p][j] /= piv;
        B[p] /= piv;
        for (int r = 0; r < m; r++) if (r != p && fabs(A[r][e]) > EPS) {
            double f = A[r][e];
            for (int j = 0; j < n; j++) A[r][j] -= f * A[p][j];
            B[r] -= f * B[p];
        }
        basis[p] = e;
        if (++iter > 1000) { cout << "Превышено число итераций.\n"; return 1; }
    }

    // ---- Анализ результата ----
    for (int r = 0; r < m; r++)
        if (artificial[basis[r]] && B[r] > 1e-7) {
            cout << "\nИскусственная переменная X" << basis[r] + 1
                 << " осталась в базисе и не равна нулю: решения нет.\n";
            // все коэффициенты неотрицательны, поэтому максимум каждой величины
            // достигается, если съесть максимум всех продуктов
            bool found = false;
            for (int g = 0; g < G; g++) {
                double best = 0;
                for (int i = 0; i < N; i++) best += ge[g].coef[i] * maxG[i] / 100.0;
                if (best < ge[g].rhs - 1e-7)
                    cout << "Не получается набрать " << ge[g].title << ": нужно " << num(ge[g].rhs)
                         << ", а даже если съесть максимум всех продуктов, получится только "
                         << num(best) << ".\n";
                if (best < ge[g].rhs - 1e-7) found = true;
            }
            if (!found)
                cout << "Каждую норму по отдельности набрать можно, но не все одновременно: "
                        "максимальные значения БЖУ мешают набрать калории или минимальные нормы.\n";
            return 0;
        }

    vector<double> x(n, 0);
    for (int r = 0; r < m; r++) x[basis[r]] = B[r];

    double cost = 0, totK = 0, totP = 0, totF = 0, totC = 0;
    for (int i = 0; i < N; i++) {
        cost += price[i] * x[i];
        totK += kcal[i] * x[i];
        totP += prot[i] * x[i];
        totF += fat[i] * x[i];
        totC += carb[i] * x[i];
    }
    // текст нормы: "(норма: от a до b)", "(норма: не меньше a)" и т.п.
    auto norm = [](double mn, double mx) -> string {
        if (mn > 0 && mx > 0) return " (норма: от " + num(mn) + " до " + num(mx) + ")";
        if (mn > 0) return " (норма: не меньше " + num(mn) + ")";
        if (mx > 0) return " (норма: не больше " + num(mx) + ")";
        return "";
    };

    cout << "\nОптимальный рацион на " << D << " дн. (сколько купить):\n";
    for (int i = 0; i < N; i++)
        if (x[i] * 100 > 1e-6) {
            cout << "  " << name[i] << ": " << num(x[i] * 100) << " г";
            if (D > 1) cout << "  (в среднем " << num(x[i] * 100 / D) << " г в день)";
            cout << "\n";
        }
    cout << "\nЗа " << D << " дн.:\n";
    cout << "  Калории: " << num(totK) << " ккал (норма: не меньше " << num(K * D) << ")\n";
    cout << "  Белки: " << num(totP) << " г" << norm(minP * D, maxP * D) << "\n";
    cout << "  Жиры: " << num(totF) << " г" << norm(minF * D, maxF * D) << "\n";
    cout << "  Углеводы: " << num(totC) << " г" << norm(minC * D, maxC * D) << "\n";
    cout << "  Минимальная стоимость W(min) = " << num(cost) << " лей\n";
    if (D > 1) {
        cout << "\nВ среднем за день: " << num(totK / D) << " ккал, Б " << num(totP / D)
             << " г, Ж " << num(totF / D) << " г, У " << num(totC / D) << " г, "
             << num(cost / D) << " лей\n";
    }
    printArt();
    return 0;
}