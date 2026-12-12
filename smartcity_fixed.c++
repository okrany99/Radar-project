// Smart City - short data-structures version
// Name: Abdelrhman Mohamed | Student ID: 25030273
#include <iostream>
#include <string>
#include <vector>
#include <iomanip>
#include <algorithm>
using namespace std;

struct Traffic   { int vehicles = 1250; int congestion = 0; float speed = 0, efficiency = 0; };
struct Energy    { float solar = 150, wind = 120, grid = 200, consumption = 380, efficiency = 0; };
struct Water     { float storage = 500, dailyUse = 250, quality = 92, efficiency = 0; };
struct Pollution { float airIndex = 65, noise = 72, efficiency = 0; };
struct Citizen   { int id; string name; int age; string address, status; float taxes; };

void update(Traffic& t, Energy& e, Water& w, Pollution& p) {      // recalculates every system
    t.congestion = min(100, t.vehicles / 40);                       // 40 cars = 1% congestion
    t.speed = max(8.0f, 60 - t.congestion * 0.5f);
    t.efficiency = 100 - t.congestion;
    e.efficiency = (e.solar + e.wind) / (e.solar + e.wind + e.grid) * 100;   // renewable ratio
    w.storage = max(0.0f, w.storage - w.dailyUse / 30);             // water is consumed
    w.efficiency = (w.storage >= 80 && w.quality >= 70) ? w.quality : w.quality * 0.6f;
    p.efficiency = max(0.0f, 100 - p.airIndex);
}

void health(const Traffic& t, const Energy& e, const Water& w, const Pollution& p) {
    float avg = (t.efficiency + e.efficiency + w.efficiency + p.efficiency) / 4;
    cout << "Average efficiency: " << avg << "% -> "
         << (avg >= 80 ? "EXCELLENT" : avg >= 60 ? "GOOD" : avg >= 40 ? "FAIR" : "CRITICAL") << "\n";
}

void dashboard(const Traffic& t, const Energy& e, const Water& w, const Pollution& p, float budget, int n) {
    cout << "===== SMART CITY DASHBOARD =====\nBudget: $" << budget << " | Citizens: " << n << "\n";
    cout << "[Traffic]   " << t.vehicles << " vehicles, congestion " << t.congestion << "%, speed " << t.speed
         << " km/h, efficiency " << t.efficiency << "% -> "
         << (t.congestion >= 80 ? "HIGH" : t.congestion >= 50 ? "MODERATE" : "LIGHT") << "\n";
    cout << "[Energy]    solar " << e.solar << " + wind " << e.wind << " + grid " << e.grid << " MW, use "
         << e.consumption << " MW, renewable " << e.efficiency << "% -> "
         << (e.consumption > e.solar + e.wind + e.grid + 5 ? "POWER ALERT" : "STABLE") << "\n";
    cout << "[Water]     storage " << w.storage << " ML, use " << w.dailyUse << " ML, quality " << w.quality
         << "%, efficiency " << w.efficiency << "% -> " << (w.storage < 100 ? "LOW RESERVE" : "ADEQUATE") << "\n";
    cout << "[Pollution] air index " << p.airIndex << ", noise " << p.noise << " dB, efficiency " << p.efficiency
         << "% -> " << (p.airIndex >= 150 ? "UNHEALTHY" : p.airIndex >= 100 ? "POOR AIR" : "ACCEPTABLE") << "\n";
    health(t, e, w, p);
}

int main() {
    cout << fixed << setprecision(1);
    Traffic t; Energy e; Water w; Pollution p;                      // the 4 systems (structs)
    vector<Citizen> citizens = {                                    // the citizens list (vector of structs)
        {1, "Alice Johnson", 28, "123 Main Street", "Employed", 0},
        {2, "Bob Smith", 35, "456 Park Avenue", "Employed", 0},
        {3, "Carol White", 42, "789 Oak Road", "Self-Employed", 0},
        {4, "David Brown", 31, "321 Hill Drive", "Employed", 0},
        {5, "Emma Davis", 26, "654 Lake View", "Unemployed", 0}};
    float budget = 50000000;
    update(t, e, w, p);
    dashboard(t, e, w, p, budget, citizens.size());
    int choice = 0;
    while (choice != 7) {
        cout << "\n1-Dashboard 2-Health 3-Add citizen 4-List citizens 5-Pay tax 6-Update systems 7-Exit\nChoose: ";
        if (!(cin >> choice)) { if (cin.eof()) break; cin.clear(); choice = 0; }   // bad input -> ignore
        cin.ignore(10000, '\n');
        if (choice == 1) dashboard(t, e, w, p, budget, citizens.size());
        else if (choice == 2) health(t, e, w, p);
        else if (choice == 3) {
            Citizen c = {(int)citizens.size() + 1, "", 0, "", "", 0};
            cout << "Name: ";    getline(cin, c.name);
            cout << "Age: ";     cin >> c.age; cin.ignore(10000, '\n');
            cout << "Address: "; getline(cin, c.address);
            cout << "Status: ";  getline(cin, c.status);
            citizens.push_back(c);
        }
        else if (choice == 4)
            for (const Citizen& c : citizens)
                cout << c.id << " | " << c.name << " | " << c.age << " | " << c.address << " | " << c.status << " | taxes $" << c.taxes << "\n";
        else if (choice == 5) {
            int id; float amount;
            cout << "Citizen ID and tax amount: ";
            if (cin >> id >> amount && id >= 1 && id <= (int)citizens.size()) citizens[id - 1].taxes += max(0.0f, amount);
            else { cout << "Invalid input\n"; cin.clear(); }
            cin.ignore(10000, '\n');
        }
        else if (choice == 6) update(t, e, w, p);
    }
}
