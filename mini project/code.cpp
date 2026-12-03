// Electricity Billing Management System
// OOPS Using C++ Lab (25ECE121)
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <iomanip>
#include <limits>
#include <stdexcept>
using namespace std;
 
// ---------- Abstract base class for tariff (polymorphism) ----------
class Tariff {
public:
    virtual double calculateEnergyCharge(double units) const = 0;
    virtual double fixedCharge() const = 0;
    virtual string name() const = 0;
    virtual ~Tariff() {}
};
 
class DomesticTariff : public Tariff {
public:
    double calculateEnergyCharge(double u) const override {
        double c = 0;
        if (u <= 100)      c = u * 3.50;
        else if (u <= 200) c = 100 * 3.50 + (u - 100) * 5.00;
        else if (u <= 300) c = 100 * 3.50 + 100 * 5.00 + (u - 200) * 6.50;
        else               c = 100 * 3.50 + 100 * 5.00 + 100 * 6.50 + (u - 300) * 8.00;
        return c;
    }
    double fixedCharge() const override { return 50.0; }
    string name() const override { return "Domestic"; }
};
 
class CommercialTariff : public Tariff {
public:
    double calculateEnergyCharge(double u) const override {
        double c = 0;
        if (u <= 200)      c = u * 7.00;
        else if (u <= 500) c = 200 * 7.00 + (u - 200) * 8.50;
        else               c = 200 * 7.00 + 300 * 8.50 + (u - 500) * 10.00;
        return c;
    }
    double fixedCharge() const override { return 150.0; }
    string name() const override { return "Commercial"; }
};
 
// ---------- Customer ----------
class Customer {
    int id;
    string name;
    string address;
    int type;               // 1 = Domestic, 2 = Commercial
    double prevReading, currReading;
public:
    Customer() : id(0), type(1), prevReading(0), currReading(0) {}
    Customer(int i, const string& n, const string& a, int t, double p, double c)
        : id(i), name(n), address(a), type(t), prevReading(p), currReading(c) {}
 
    int getId() const { return id; }
    string getName() const { return name; }
    string getAddress() const { return address; }
    int getType() const { return type; }
    double getPrev() const { return prevReading; }
    double getCurr() const { return currReading; }
    double unitsConsumed() const { return currReading - prevReading; }
    void setReadings(double p, double c) {
        if (c < p)
            throw invalid_argument("Current reading cannot be less than previous reading.");
        prevReading = p; currReading = c;
    }
    string toRecord() const {
        ostringstream o;
        o << id << '|' << name << '|' << address << '|' << type << '|'
          << prevReading << '|' << currReading;
        return o.str();
    }
    static Customer fromRecord(const string& line) {
        stringstream ss(line);
        string f[6];
        for (int i = 0; i < 6; i++) getline(ss, f[i], '|');
        return Customer(stoi(f[0]), f[1], f[2], stoi(f[3]), stod(f[4]), stod(f[5]));
    }
};
 
// ---------- Bill ----------
class Bill {
    const Customer& cust;
    double units, energy, fixedChg, duty, total;
    string tariffName;
public:
    Bill(const Customer& c, const Tariff& t) : cust(c) {
        units = c.unitsConsumed();
        energy = t.calculateEnergyCharge(units);
        fixedChg = t.fixedCharge();
        duty = 0.05 * energy;                // 5% electricity duty
        total = energy + fixedChg + duty;
        tariffName = t.name();
    }
    double getTotal() const { return total; }
    // operator overloading: compare bills by amount
    bool operator>(const Bill& b) const { return total > b.total; }
    friend ostream& operator<<(ostream& os, const Bill& b) {
        os << fixed << setprecision(2);
        os << "\n=========================================================\n";
        os << "          ELECTRICITY BILL  (" << b.tariffName << ")\n";
        os << "=========================================================\n";
        os << "Consumer ID      : " << b.cust.getId() << "\n";
        os << "Name             : " << b.cust.getName() << "\n";
        os << "Address          : " << b.cust.getAddress() << "\n";
        os << "Previous Reading : " << b.cust.getPrev() << "\n";
        os << "Current Reading  : " << b.cust.getCurr() << "\n";
        os << "Units Consumed   : " << b.units << "\n";
        os << "---------------------------------------------------------\n";
        os << "Energy Charge    : Rs. " << b.energy << "\n";
        os << "Fixed Charge     : Rs. " << b.fixedChg << "\n";
        os << "Electricity Duty : Rs. " << b.duty << "  (5% of energy charge)\n";
        os << "---------------------------------------------------------\n";
        os << "TOTAL PAYABLE    : Rs. " << b.total << "\n";
        os << "=========================================================\n";
        return os;
    }
};
 
// ---------- Billing system (manager) ----------
class BillingSystem {
    vector<Customer> customers;
    const string file = "customers.txt";
 
    DomesticTariff dom;
    CommercialTariff com;
 
    const Tariff& tariffFor(const Customer& c) const {
        if (c.getType() == 1) return dom;
        return com;
    }
    int find(int id) const {
        for (size_t i = 0; i < customers.size(); i++)
            if (customers[i].getId() == id) return (int)i;
        return -1;
    }
public:
    BillingSystem() { load(); }
    ~BillingSystem() { save(); }
 
    void load() {
        ifstream in(file);
        string line;
        while (getline(in, line))
            if (!line.empty()) customers.push_back(Customer::fromRecord(line));
    }
    void save() const {
        ofstream out(file);
        for (const auto& c : customers) out << c.toRecord() << "\n";
    }
    void addCustomer(int id, const string& n, const string& a,
                     int t, double p, double c) {
        if (find(id) != -1) throw runtime_error("Consumer ID already exists.");
        if (t != 1 && t != 2)
            throw invalid_argument("Type must be 1 (Domestic) or 2 (Commercial).");
        if (c < p || p < 0)
            throw invalid_argument("Invalid meter readings.");
        customers.push_back(Customer(id, n, a, t, p, c));
    }
    void generateBill(int id) const {
        int i = find(id);
        if (i == -1) throw runtime_error("Consumer not found.");
        Bill b(customers[i], tariffFor(customers[i]));
        cout << b;
        ofstream out("bill_" + to_string(id) + ".txt");
        out << b;
    }
    void updateReading(int id, double newCurr) {
        int i = find(id);
        if (i == -1) throw runtime_error("Consumer not found.");
        customers[i].setReadings(customers[i].getCurr(), newCurr);
    }
    void listAll() const {
        if (customers.empty()) { cout << "No records.\n"; return; }
        cout << fixed << setprecision(2);
        cout << left << setw(8) << "ID" << setw(18) << "Name" << setw(12) << "Type"
             << setw(10) << "Units" << "Amount(Rs.)\n";
        cout << string(60, '-') << "\n";
        for (const auto& c : customers) {
            Bill b(c, tariffFor(c));
            cout << left << setw(8) << c.getId() << setw(18) << c.getName()
                 << setw(12) << tariffFor(c).name() << setw(10) << c.unitsConsumed()
                 << b.getTotal() << "\n";
        }
    }
    void deleteCustomer(int id) {
        int i = find(id);
        if (i == -1) throw runtime_error("Consumer not found.");
        customers.erase(customers.begin() + i);
    }
    void highestBill() const {
        if (customers.empty()) { cout << "No records.\n"; return; }
        size_t best = 0;
        for (size_t i = 1; i < customers.size(); i++) {
            Bill a(customers[i], tariffFor(customers[i]));
            Bill b(customers[best], tariffFor(customers[best]));
            if (a > b) best = i;
        }
        Bill top(customers[best], tariffFor(customers[best]));
        cout << "Highest bill: " << customers[best].getName() << " (ID "
             << customers[best].getId() << ") Rs. " << fixed << setprecision(2)
             << top.getTotal() << "\n";
    }
};
 
// ---------- helpers ----------
template <typename T>
T readValue(const string& prompt) {
    T v;
    while (true) {
        cout << prompt;
        if (cin >> v) { cin.ignore(numeric_limits<streamsize>::max(), '\n'); return v; }
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Try again.\n";
    }
}
 
int main() {
    BillingSystem sys;
    int ch;
    do {
        cout << "\n====== ELECTRICITY BILLING MANAGEMENT SYSTEM ======\n"
             << "1. Add Consumer\n2. Generate Bill\n3. Update Meter Reading\n"
             << "4. View All Consumers\n5. Delete Consumer\n6. Highest Bill\n0. Exit\n";
        ch = readValue<int>("Enter choice: ");
        try {
            if (ch == 1) {
                int id = readValue<int>("Consumer ID: ");
                string n, a;
                cout << "Name: "; getline(cin, n);
                cout << "Address: "; getline(cin, a);
                int t = readValue<int>("Type (1-Domestic, 2-Commercial): ");
                double p = readValue<double>("Previous reading: ");
                double c = readValue<double>("Current reading: ");
                sys.addCustomer(id, n, a, t, p, c);
                cout << "Consumer added successfully.\n";
            } else if (ch == 2) {
                sys.generateBill(readValue<int>("Consumer ID: "));
            } else if (ch == 3) {
                int id = readValue<int>("Consumer ID: ");
                double c = readValue<double>("New current reading: ");
                sys.updateReading(id, c);
                cout << "Reading updated.\n";
            } else if (ch == 4) {
                sys.listAll();
            } else if (ch == 5) {
                sys.deleteCustomer(readValue<int>("Consumer ID: "));
                cout << "Consumer deleted.\n";
            } else if (ch == 6) {
                sys.highestBill();
            } else if (ch != 0) {
                cout << "Invalid choice.\n";
            }
        } catch (const exception& e) {
            cout << "Error: " << e.what() << "\n";
        }
    } while (ch != 0);
    cout << "Thank you.\n";
    return 0;
}
