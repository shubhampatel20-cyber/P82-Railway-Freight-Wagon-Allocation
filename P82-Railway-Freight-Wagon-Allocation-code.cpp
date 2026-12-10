#include <iostream>
#include <iomanip>
#include <cstring>
#include <exception>

using namespace std;

class InvalidWeightException : public exception {
private:
    char message[128];
public:
    InvalidWeightException(const char* msg) {
        strncpy(message, msg, 127);
        message[127] = '\0';
    }
    const char* what() const noexcept override {
        return message;
    }
};

class Consignment {
private:
    int id;
    char description[40];
    double weight;
    int assignedWagonId;

public:
    Consignment() : id(0), weight(0.0), assignedWagonId(-1) {
        strcpy(description, "N/A");
    }

    void setDetails(int cId, const char* desc, double wt) {
        if (wt <= 0.0) {
            throw InvalidWeightException("Consignment weight must be greater than 0 tons.");
        }
        id = cId;
        strncpy(description, desc, 39);
        description[39] = '\0';
        weight = wt;
        assignedWagonId = -1;
    }

    int getId() const { return id; }
    const char* getDescription() const { return description; }
    double getWeight() const { return weight; }
    int getAssignedWagonId() const { return assignedWagonId; }
    bool isLoaded() const { return assignedWagonId != -1; }

    void assignToWagon(int wagonId) {
        assignedWagonId = wagonId;
    }
};

class Wagon {
private:
    int id;
    double maxCapacity;
    double currentLoad;
    int loadedConsignmentIds[50];
    int loadedCount;

public:
    Wagon() : id(0), maxCapacity(0.0), currentLoad(0.0), loadedCount(0) {}

    void setDetails(int wId, double cap) {
        if (cap <= 0.0) {
            throw InvalidWeightException("Wagon capacity must be greater than 0 tons.");
        }
        id = wId;
        maxCapacity = cap;
        currentLoad = 0.0;
        loadedCount = 0;
    }

    int getId() const { return id; }
    double getMaxCapacity() const { return maxCapacity; }
    double getCurrentLoad() const { return currentLoad; }
    double getFreeCapacity() const { return maxCapacity - currentLoad; }
    double getUtilisationPercent() const {
        return (maxCapacity > 0.0) ? (currentLoad / maxCapacity) * 100.0 : 0.0;
    }

    bool canFit(double weight) const {
        return getFreeCapacity() >= weight;
    }

    bool loadConsignment(Consignment& c) {
        if (!canFit(c.getWeight())) {
            return false;
        }
        currentLoad += c.getWeight();
        if (loadedCount < 50) {
            loadedConsignmentIds[loadedCount++] = c.getId();
        }
        c.assignToWagon(id);
        return true;
    }

    void printLoadedIds() const {
        if (loadedCount == 0) {
            cout << "None";
            return;
        }
        for (int i = 0; i < loadedCount; ++i) {
            cout << "C" << loadedConsignmentIds[i];
            if (i < loadedCount - 1) cout << ", ";
        }
    }
};

class FreightYard {
private:
    Wagon* wagons;
    Consignment* consignments;
    int numWagons;
    int numConsignments;

public:
    FreightYard(int wCount, int cCount) : wagons(nullptr), consignments(nullptr), numWagons(wCount), numConsignments(cCount) {
        if (wCount <= 0 || cCount <= 0) {
            throw InvalidWeightException("Number of wagons and consignments must be positive.");
        }
        wagons = new Wagon[numWagons];
        consignments = new Consignment[numConsignments];
    }

    ~FreightYard() {
        delete[] wagons;
        delete[] consignments;
        cout << "\n[Memory Cleanup] Dynamically allocated Wagon and Consignment arrays freed.\n";
    }

    void configureWagon(int index, int id, double capacity) {
        wagons[index].setDetails(id, capacity);
    }

    void configureConsignment(int index, int id, const char* desc, double weight) {
        consignments[index].setDetails(id, desc, weight);
    }

    void allocateFirstFit() {
        for (int i = 0; i < numConsignments; ++i) {
            for (int j = 0; j < numWagons; ++j) {
                if (wagons[j].loadConsignment(consignments[i])) {
                    break;
                }
            }
        }
    }

    void printAllocationReport() const {
        cout << "\n================================================================================\n";
        cout << "                         WAGON-WISE LOADING & UTILISATION                       \n";
        cout << "================================================================================\n";
        cout << left << setw(10) << "Wagon ID"
             << setw(15) << "Capacity (t)"
             << setw(15) << "Loaded (t)"
             << setw(15) << "Free (t)"
             << setw(15) << "Utilisation"
             << "Consignments\n";
        cout << "--------------------------------------------------------------------------------\n";

        cout << fixed << setprecision(2);
        for (int i = 0; i < numWagons; ++i) {
            cout << "W" << left << setw(9) << wagons[i].getId()
                 << setw(15) << wagons[i].getMaxCapacity()
                 << setw(15) << wagons[i].getCurrentLoad()
                 << setw(15) << wagons[i].getFreeCapacity()
                 << setw(6) << wagons[i].getUtilisationPercent() << setw(9) << "%";
            wagons[i].printLoadedIds();
            cout << "\n";
        }

        cout << "\n================================================================================\n";
        cout << "                           CONSIGNMENT ALLOCATION STATUS                        \n";
        cout << "================================================================================\n";
        cout << left << setw(10) << "ID"
             << setw(25) << "Cargo Description"
             << setw(15) << "Weight (t)"
             << "Status\n";
        cout << "--------------------------------------------------------------------------------\n";

        int rejectedCount = 0;
        for (int i = 0; i < numConsignments; ++i) {
            cout << "C" << left << setw(9) << consignments[i].getId()
                 << setw(25) << consignments[i].getDescription()
                 << setw(15) << consignments[i].getWeight();
            if (consignments[i].isLoaded()) {
                cout << "Loaded -> Wagon W" << consignments[i].getAssignedWagonId() << "\n";
            } else {
                cout << "REJECTED (Exceeds available wagon capacity)\n";
                rejectedCount++;
            }
        }

        cout << "--------------------------------------------------------------------------------\n";
        cout << "Total Consignments: " << numConsignments
             << " | Loaded: " << (numConsignments - rejectedCount)
             << " | Rejected: " << rejectedCount << "\n";
    }
};

void runSamplePreset() {
    cout << "\n--- Running Sample Preset (4 Wagons, 8 Consignments) ---\n";
    FreightYard yard(4, 8);

    yard.configureWagon(0, 101, 50.0);
    yard.configureWagon(1, 102, 40.0);
    yard.configureWagon(2, 103, 60.0);
    yard.configureWagon(3, 104, 30.0);

    yard.configureConsignment(0, 1, "Coal Blocks", 22.0);
    yard.configureConsignment(1, 2, "Steel Coils", 25.0);
    yard.configureConsignment(2, 3, "Cement Bags", 18.0);
    yard.configureConsignment(3, 4, "Grain Sacks", 30.0);
    yard.configureConsignment(4, 5, "Timber Logs", 15.0);
    yard.configureConsignment(5, 6, "Heavy Machinery", 65.0);
    yard.configureConsignment(6, 7, "Fertilizer", 12.0);
    yard.configureConsignment(7, 8, "Auto Parts", 20.0);

    yard.allocateFirstFit();
    yard.printAllocationReport();
}

void runCustomInput() {
    int wCount, cCount;
    cout << "\nEnter number of wagons: ";
    cin >> wCount;
    cout << "Enter number of consignments: ";
    cin >> cCount;

    FreightYard yard(wCount, cCount);

    for (int i = 0; i < wCount; ++i) {
        int id;
        double cap;
        cout << "Wagon " << (i + 1) << " ID and Max Capacity (tons): ";
        cin >> id >> cap;
        yard.configureWagon(i, id, cap);
    }

    for (int i = 0; i < cCount; ++i) {
        int id;
        double wt;
        char desc[40];
        cout << "Consignment " << (i + 1) << " ID, Weight (tons), and Description (single word): ";
        cin >> id >> wt >> desc;
        yard.configureConsignment(i, id, desc, wt);
    }

    yard.allocateFirstFit();
    yard.printAllocationReport();
}

int main() {
    int choice;
    cout << "====================================================\n";
    cout << "   P82: RAILWAY FREIGHT WAGON ALLOCATION SYSTEM     \n";
    cout << "====================================================\n";
    cout << "1. Run Sample Simulation (4 Wagons & 8 Consignments)\n";
    cout << "2. Enter Custom Wagons & Consignments\n";
    cout << "3. Test Exception Handling (Invalid Weight)\n";
    cout << "Enter choice: ";
    cin >> choice;

    try {
        if (choice == 1) {
            runSamplePreset();
        } else if (choice == 2) {
            runCustomInput();
        } else if (choice == 3) {
            FreightYard testYard(2, 2);
            testYard.configureWagon(0, 101, 50.0);
            testYard.configureConsignment(0, 1, "InvalidCargo", -10.0);
        } else {
            cout << "Invalid choice.\n";
        }
    } catch (const InvalidWeightException& ex) {
        cerr << "\n[Exception Caught] " << ex.what() << "\n";
    } catch (const exception& ex) {
        cerr << "\n[System Error] " << ex.what() << "\n";
    }

    return 0;
}