// Flight Reservation System (FL001)
// Array + Linked List versions

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <iomanip>
#include <chrono>
#include <cctype>
#include <limits>

using namespace std;
using namespace std::chrono;

static const string CSV_PATH = "flight_passenger_data.csv";

//helpers
static inline string trim(string s){
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}
static inline char up(char c){
    return (char)toupper((unsigned char)c);
}
static inline string normalizeClass(string cls){
    cls = trim(cls);
    for (char &ch : cls) ch = (char)tolower((unsigned char)ch);
    if (cls == "first") return "First";
    if (cls == "business") return "Business";
    if (cls == "economy") return "Economy";
    return "Economy";
}

// ARRAY IMPLEMENTATION (ONE FLIGHT ONLY: FL001)

namespace ArrayMode
{
    const int MAX_ROWS = 30;
    const int MAX_COLS = 6;   // A-F
    const int MAX_PASSENGERS = 500;

    struct Passenger {
        int id;
        string name;
        int row;
        char col;
        string cls;
    };

    Passenger passengers[MAX_PASSENGERS];
    int passengerCount = 0;

    // seats[row][col] = passengerID or -1
    int seats[MAX_ROWS][MAX_COLS];

    static inline bool validRow(int r){ return r >= 1 && r <= MAX_ROWS; }
    static inline bool validCol(char c){
        c = up(c);
        return c >= 'A' && c <= 'F';
    }
    static inline int colIndex(char c){ return up(c) - 'A'; }

    void initSeats(){
        for (int r = 0; r < MAX_ROWS; r++)
            for (int c = 0; c < MAX_COLS; c++)
                seats[r][c] = -1;
    }

    int findPassengerIndex(int id){
        for (int i = 0; i < passengerCount; i++)
            if (passengers[i].id == id) return i;
        return -1;
    }

    bool seatTaken(int row, char col){
        if (!validRow(row) || !validCol(col)) return true;
        return seats[row - 1][colIndex(col)] != -1;
    }
    
    bool findFirstAvailableSeat(int &outRow, char &outCol){
        for (int r = 1; r <= MAX_ROWS; r++){
            for (char c = 'A'; c < 'A' + MAX_COLS; c++){
                if (!seatTaken(r, c)){
                    outRow = r;
                    outCol = c;
                    return true;
                }
            }
        }
        return false; // full
    }

    
    bool addPassenger(int id, string name, int row, char col, string cls){
        name = trim(name);
        col = up(col);
        cls = normalizeClass(cls);

        if (id <= 0 || name.empty()) return false;
        if (!validRow(row) || !validCol(col)) return false;
        if (findPassengerIndex(id) != -1) return false;
        if (passengerCount >= MAX_PASSENGERS) return false;
        if (seatTaken(row, col)) return false;

        seats[row - 1][colIndex(col)] = id;
        passengers[passengerCount++] = {id, name, row, col, cls};
        return true;
    }

    
    bool addPassengerAutoSeat(int id, string name, string cls){
        name = trim(name);
        cls  = normalizeClass(cls);

        if (id <= 0 || name.empty()) return false;
        if (findPassengerIndex(id) != -1) return false;
        if (passengerCount >= MAX_PASSENGERS) return false;

        int row; char col;
        if (!findFirstAvailableSeat(row, col)) return false;

        return addPassenger(id, name, row, col, cls);
    }


    bool cancelPassenger(int id){
        int idx = findPassengerIndex(id);
        if (idx == -1) return false;

        int row = passengers[idx].row;
        char col = passengers[idx].col;

        if (validRow(row) && validCol(col))
            seats[row - 1][colIndex(col)] = -1;

        
        for (int i = idx; i < passengerCount - 1; i++)
            passengers[i] = passengers[i + 1];
        passengerCount--;
        return true;
    }

    
    void searchPassengerByID(int id){
        int idx = findPassengerIndex(id);
        if (idx == -1){
            cout << "Not found.\n";
            return;
        }
        Passenger &p = passengers[idx];
        cout << "\n--- PASSENGER DETAILS (ARRAY) ---\n";
        cout << "ID:    " << p.id << "\n";
        cout << "Name:  " << p.name << "\n";
        cout << "Seat:  " << p.row << p.col << "\n";
        cout << "Class: " << p.cls << "\n";
    }

    void displayManifest(){
        cout << "\n================ MANIFEST (ARRAY) ================\n";
        if (passengerCount == 0){
            cout << "No passengers.\n";
            return;
        }
        cout << left << setw(12) << "PassengerID"
             << setw(22) << "Name"
             << setw(8)  << "Seat"
             << setw(12) << "Class" << "\n";
        cout << "==================================================\n";
        for (int i = 0; i < passengerCount; i++){
            Passenger &p = passengers[i];
            cout << left << setw(12) << p.id
                 << setw(22) << p.name
                 << setw(8)  << (to_string(p.row) + p.col)
                 << setw(12) << p.cls << "\n";
        }
        cout << "==================================================\n";
        cout << "Total: " << passengerCount << "\n";
    }

    
    void displaySeatChart(){
        cout << "\n================ SEAT CHART (ARRAY) FL001 ================\n";
        cout << "Legend: [X]=Occupied [ ]=Available\n\n";

        cout << "     ";
        for (char c = 'A'; c < 'A' + MAX_COLS; c++) cout << " " << c << " ";
        cout << "\n";

        int occupied = 0;
        for (int r = 0; r < MAX_ROWS; r++){
            cout << setw(3) << (r + 1) << " : ";
            for (int c = 0; c < MAX_COLS; c++){
                bool occ = (seats[r][c] != -1);
                if (occ) occupied++;
                cout << (occ ? "[X]" : "[ ]");
            }
            cout << "\n";
        }
        cout << "\nOccupied: " << occupied << "/" << (MAX_ROWS * MAX_COLS)
             << "  Available: " << ((MAX_ROWS * MAX_COLS) - occupied) << "\n";
        cout << "==========================================================\n";
    }

   
    void filterByClass(string cls){
        cls = normalizeClass(cls);
        cout << "\n--- FILTER (ARRAY): " << cls << " ---\n";
        bool found = false;
        for (int i = 0; i < passengerCount; i++){
            if (passengers[i].cls == cls){
                cout << "ID: " << setw(8) << passengers[i].id
                     << " Name: " << setw(20) << passengers[i].name
                     << " Seat: " << passengers[i].row << passengers[i].col
                     << "\n";
                found = true;
            }
        }
        if (!found) cout << "No matches.\n";
    }

    
    void filterByRow(int row){
        if (!validRow(row)){
            cout << "Invalid row.\n";
            return;
        }

        cout << "\n--- FILTER (ARRAY): Row " << row << " ---\n";
        bool found = false;

        
        for (int c = 0; c < MAX_COLS; c++){
            int pid = seats[row - 1][c];
            if (pid != -1){
                int idx = findPassengerIndex(pid);
                if (idx != -1){
                    Passenger &p = passengers[idx];
                    cout << "ID: " << setw(8) << p.id
                         << " Name: " << setw(20) << p.name
                         << " Seat: " << p.row << p.col
                         << " Class: " << p.cls << "\n";
                    found = true;
                }
            }
        }

        if (!found) cout << "No passengers in this row.\n";
    }

    
    void displayMemoryUsage(){
        size_t passengersMem = sizeof(passengers);
        size_t seatsMem = sizeof(seats);

        cout << "\n--- MEMORY (ARRAY) [ESTIMATE] ---\n";
        cout << "Passengers array: " << passengersMem << " bytes\n";
        cout << "Seats grid:       " << seatsMem << " bytes\n";
        cout << "Total (static):   " << (passengersMem + seatsMem) << " bytes\n";
        
    }

    bool loadFromCSV(const string& filename){
        ifstream file(filename);
        if (!file.is_open()){
            cout << "Error: cannot open " << filename << "\n";
            return false;
        }

        initSeats();
        passengerCount = 0;

        string line;
        getline(file, line); // header

        int ok = 0, bad = 0;

        while (getline(file, line)){
            if (trim(line).empty()) continue;

            stringstream ss(line);
            string idStr, name, rowStr, colStr, clsStr;

            if (!(getline(ss, idStr, ',') &&
                  getline(ss, name, ',') &&
                  getline(ss, rowStr, ',') &&
                  getline(ss, colStr, ',') &&
                  getline(ss, clsStr))) {
                bad++; continue;
            }

            idStr = trim(idStr);
            name  = trim(name);
            rowStr= trim(rowStr);
            colStr= trim(colStr);
            clsStr= trim(clsStr);

            if (idStr.empty() || name.empty()){
                bad++; continue;
            }

            try{
                int id = stoi(idStr);
                string cls = normalizeClass(clsStr);

                bool added = false;

             
                if (!rowStr.empty() && !colStr.empty()){
                    int row = stoi(rowStr);
                    char col = up(colStr[0]);
                    if (validRow(row) && validCol(col) && !seatTaken(row, col)){
                        added = addPassenger(id, name, row, col, cls);
                    }
                }

             
                if (!added){
                    added = addPassengerAutoSeat(id, name, cls);
                }

                if (!added) bad++;
                else ok++;

            } catch (...) {
                bad++;
            }
        }

        cout << "\n[ARRAY] Load summary: ok=" << ok << " bad=" << bad << " (Flight: FL001)\n";
        return ok > 0;
    }

    void run(){
        cout << "\n================ ARRAY MODE (FL001) ================\n";
        auto t1 = high_resolution_clock::now();
        loadFromCSV(CSV_PATH);
        auto t2 = high_resolution_clock::now();
        cout << "Load time: " << duration_cast<milliseconds>(t2 - t1).count() << " ms\n";

        while (true){
            cout << "\n[ARRAY MENU]\n"
                 << "1. Add Passenger\n"
                 << "2. Cancel Reservation\n"
                 << "3. Search Passenger by ID\n"
                 << "4. Display Manifest\n"
                 << "5. Display Seat Chart\n"
                 << "6. Filter by Class\n"
                 << "7. Filter by Row\n"
                 << "8. Memory Usage\n"
                 << "0. Back\n"
                 << "Choice: ";

            int choice;
            if (!(cin >> choice)){
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                continue;
            }
            if (choice == 0) return;

            if (choice == 1){
                int id;
                string name, cls;

                cout << "Passenger ID: "; cin >> id; cin.ignore();
                cout << "Name: "; getline(cin, name);
                cout << "Class (First/Business/Economy): "; cin >> cls;

                int row; char col;
                auto st = high_resolution_clock::now();
                bool hasSeat = findFirstAvailableSeat(row, col);
                bool ok = hasSeat && addPassengerAutoSeat(id, name, cls);
                auto en = high_resolution_clock::now();

                cout << (ok ? "Reservation successful.\n" : "Failed (flight full)\n");
                if (ok) cout << "Allocated seat: " << row << col << "\n";
                cout << "Insert time: " << duration_cast<microseconds>(en - st).count() << " us\n";
            }
            else if (choice == 2){
                int id;
                cout << "Passenger ID: "; cin >> id;

                auto st = high_resolution_clock::now();
                bool ok = cancelPassenger(id);
                auto en = high_resolution_clock::now();

                cout << (ok ? "Cancelled.\n" : "Not found.\n");
                cout << "Delete time: " << duration_cast<microseconds>(en - st).count() << " us\n";
            }
            else if (choice == 3){
                int id;
                cout << "Passenger ID: "; cin >> id;

                auto st = high_resolution_clock::now();
                int idx = findPassengerIndex(id);
                auto en = high_resolution_clock::now();

                cout << "Search time: " << duration_cast<microseconds>(en - st).count() << " us\n";
                if (idx == -1) cout << "Not found.\n";
                else searchPassengerByID(id);
            }
            else if (choice == 4){
                displayManifest();
            }
            else if (choice == 5){
                displaySeatChart();
            }
            else if (choice == 6){
                string cls;
                cout << "Class: "; cin >> cls;
                filterByClass(cls);
            }
            else if (choice == 7){
                int row;
                cout << "Row (1-30): "; cin >> row;
                filterByRow(row);
            }
            else if (choice == 8){
                displayMemoryUsage();
            }
            else {
                cout << "Invalid choice.\n";
            }
        }
    }
}


// LINKED LIST IMPLEMENTATION (ONE FLIGHT ONLY: FL001)
// Singly linked list

namespace LinkedListMode
{
    const int MAX_ROWS = 30;
    const int MAX_COLS = 6;

    struct Node {
        int id;
        string name;
        int row;
        char col;
        string cls;
        Node* next;
    };

    Node* head = nullptr;
    int nodeCount = 0;

    
    int seats[MAX_ROWS][MAX_COLS];

    static inline bool validRow(int r){ return r >= 1 && r <= MAX_ROWS; }
    static inline bool validCol(char c){
        c = up(c);
        return c >= 'A' && c <= 'F';
    }
    static inline int colIndex(char c){ return up(c) - 'A'; }

    void initSeats(){
        for (int r = 0; r < MAX_ROWS; r++)
            for (int c = 0; c < MAX_COLS; c++)
                seats[r][c] = -1;
    }

    void clearList(){
        Node* cur = head;
        while (cur){
            Node* tmp = cur;
            cur = cur->next;
            delete tmp;
        }
        head = nullptr;
        nodeCount = 0;
        initSeats();
    }

    Node* search(int id){
        Node* cur = head;
        while (cur){
            if (cur->id == id) return cur;
            cur = cur->next;
        }
        return nullptr;
    }

    bool seatTaken(int row, char col){
        if (!validRow(row) || !validCol(col)) return true;
        return seats[row - 1][colIndex(col)] != -1;
    }

    
    bool findFirstAvailableSeat(int &outRow, char &outCol){
        for (int r = 1; r <= MAX_ROWS; r++){
            for (char c = 'A'; c < 'A' + MAX_COLS; c++){
                if (!seatTaken(r, c)){
                    outRow = r;
                    outCol = c;
                    return true;
                }
            }
        }
        return false;
    }

    
    bool addPassenger(int id, string name, int row, char col, string cls){
        name = trim(name);
        col  = up(col);
        cls  = normalizeClass(cls);

        if (id <= 0 || name.empty()) return false;
        if (!validRow(row) || !validCol(col)) return false;
        if (search(id) != nullptr) return false;
        if (seatTaken(row, col)) return false;

        Node* n = new Node{id, name, row, col, cls, head};
        head = n;
        nodeCount++;

        seats[row - 1][colIndex(col)] = id;
        return true;
    }

    
    bool addPassengerAutoSeat(int id, string name, string cls){
        name = trim(name);
        cls  = normalizeClass(cls);

        if (id <= 0 || name.empty()) return false;
        if (search(id) != nullptr) return false;

        int row; char col;
        if (!findFirstAvailableSeat(row, col)) return false;

        return addPassenger(id, name, row, col, cls);
    }

    
    bool cancelPassenger(int id){
        Node* cur = head;
        Node* prev = nullptr;

        while (cur){
            if (cur->id == id){
                // free seat
                int row = cur->row;
                char col = cur->col;
                if (validRow(row) && validCol(col))
                    seats[row - 1][colIndex(col)] = -1;

                // remove node
                if (prev) prev->next = cur->next;
                else head = cur->next;
                delete cur;
                nodeCount--;
                return true;
            }
            prev = cur;
            cur = cur->next;
        }
        return false;
    }

   
    void searchPassengerByID(int id){
        Node* p = search(id);
        if (!p){
            cout << "Not found.\n";
            return;
        }
        cout << "\n--- PASSENGER DETAILS (LINKED LIST) ---\n";
        cout << "ID:    " << p->id << "\n";
        cout << "Name:  " << p->name << "\n";
        cout << "Seat:  " << p->row << p->col << "\n";
        cout << "Class: " << p->cls << "\n";
    }

   
    void displayManifest(){
        cout << "\n================ MANIFEST (LINKED LIST) ================\n";
        if (!head){
            cout << "No passengers.\n";
            return;
        }
        cout << left << setw(12) << "PassengerID"
             << setw(22) << "Name"
             << setw(8)  << "Seat"
             << setw(12) << "Class" << "\n";
        cout << "========================================================\n";

        Node* cur = head;
        int count = 0;
        while (cur){
            cout << left << setw(12) << cur->id
                 << setw(22) << cur->name
                 << setw(8)  << (to_string(cur->row) + cur->col)
                 << setw(12) << cur->cls << "\n";
            cur = cur->next;
            count++;
        }
        cout << "========================================================\n";
        cout << "Total: " << count << "\n";
    }

   
    void displaySeatChart(){
        cout << "\n================ SEAT CHART (LINKED LIST) FL001 ================\n";
        cout << "Legend: [X]=Occupied [ ]=Available\n\n";

        cout << "     ";
        for (char c = 'A'; c < 'A' + MAX_COLS; c++) cout << " " << c << " ";
        cout << "\n";

        int occupied = 0;
        for (int r = 0; r < MAX_ROWS; r++){
            cout << setw(3) << (r + 1) << " : ";
            for (int c = 0; c < MAX_COLS; c++){
                bool occ = (seats[r][c] != -1);
                if (occ) occupied++;
                cout << (occ ? "[X]" : "[ ]");
            }
            cout << "\n";
        }

        cout << "\nOccupied: " << occupied << "/" << (MAX_ROWS * MAX_COLS)
             << "  Available: " << ((MAX_ROWS * MAX_COLS) - occupied) << "\n";
        cout << "===============================================================\n";
    }

    
    void filterByClass(string cls){
        cls = normalizeClass(cls);
        cout << "\n--- FILTER (LINKED LIST): " << cls << " ---\n";
        bool found = false;
        Node* cur = head;
        while (cur){
            if (cur->cls == cls){
                cout << "ID: " << setw(8) << cur->id
                     << " Name: " << setw(20) << cur->name
                     << " Seat: " << cur->row << cur->col
                     << "\n";
                found = true;
            }
            cur = cur->next;
        }
        if (!found) cout << "No matches.\n";
    }

    void filterByRow(int row){
        if (!validRow(row)){
            cout << "Invalid row.\n";
            return;
        }

        cout << "\n--- FILTER (LINKED LIST): Row " << row << " ---\n";
        bool found = false;

        for (int c = 0; c < MAX_COLS; c++){
            int pid = seats[row - 1][c];
            if (pid != -1){
                Node* p = search(pid);
                if (p){
                    cout << "ID: " << setw(8) << p->id
                         << " Name: " << setw(20) << p->name
                         << " Seat: " << p->row << p->col
                         << " Class: " << p->cls << "\n";
                    found = true;
                }
            }
        }

        if (!found) cout << "No passengers in this row.\n";
    }

   
    void displayMemoryUsage(){
        size_t nodeMem = sizeof(Node) * (size_t)nodeCount;
        size_t seatMem = sizeof(seats);

        cout << "\n--- MEMORY (LINKED LIST) [ESTIMATE] ---\n";
        cout << "Nodes:           " << nodeCount << "\n";
        cout << "Node structs:    " << nodeMem << " bytes\n";
        cout << "Seats grid:      " << seatMem << " bytes\n";
        cout << "Total estimate:  " << (nodeMem + seatMem) << " bytes\n";
        
    }

    
    bool loadFromCSV(const string& filename){
        ifstream file(filename);
        if (!file.is_open()){
            cout << "Error: cannot open " << filename << "\n";
            return false;
        }

        clearList();

        string line;
        getline(file, line); // header

        int ok = 0, bad = 0;

        while (getline(file, line)){
            if (trim(line).empty()) continue;

            stringstream ss(line);
            string idStr, name, rowStr, colStr, clsStr;

            if (!(getline(ss, idStr, ',') &&
                  getline(ss, name, ',') &&
                  getline(ss, rowStr, ',') &&
                  getline(ss, colStr, ',') &&
                  getline(ss, clsStr))) {
                bad++; continue;
            }

            idStr = trim(idStr);
            name  = trim(name);
            rowStr= trim(rowStr);
            colStr= trim(colStr);
            clsStr= trim(clsStr);

            if (idStr.empty() || name.empty()){
                bad++; continue;
            }

            try{
                int id = stoi(idStr);
                string cls = normalizeClass(clsStr);

                bool added = false;

               
                if (!rowStr.empty() && !colStr.empty()){
                    int row = stoi(rowStr);
                    char col = up(colStr[0]);
                    if (validRow(row) && validCol(col) && !seatTaken(row, col)){
                        added = addPassenger(id, name, row, col, cls);
                    }
                }

               
                if (!added){
                    added = addPassengerAutoSeat(id, name, cls);
                }

                if (!added) bad++;
                else ok++;

            } catch (...) {
                bad++;
            }
        }

        cout << "\n[LL] Load summary: ok=" << ok << " bad=" << bad << " (Flight: FL001)\n";
        return ok > 0;
    }

    void run(){
        cout << "\n================ LINKED LIST MODE (FL001) ================\n";
        auto t1 = high_resolution_clock::now();
        loadFromCSV(CSV_PATH);
        auto t2 = high_resolution_clock::now();
        cout << "Load time: " << duration_cast<milliseconds>(t2 - t1).count() << " ms\n";

        while (true){
            cout << "\n[LL MENU]\n"
                 << "1. Add Passenger\n"
                 << "2. Cancel Reservation\n"
                 << "3. Search Passenger by ID\n"
                 << "4. Display Manifest\n"
                 << "5. Display Seat Chart\n"
                 << "6. Filter by Class\n"
                 << "7. Filter by Row\n"
                 << "8. Memory Usage\n"
                 << "0. Back\n"
                 << "Choice: ";

            int choice;
            if (!(cin >> choice)){
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                continue;
            }
            if (choice == 0) return;

            if (choice == 1){
                int id;
                string name, cls;

                cout << "Passenger ID: "; cin >> id; cin.ignore();
                cout << "Name: "; getline(cin, name);
                cout << "Class (First/Business/Economy): "; cin >> cls;

                int row; char col;
                auto st = high_resolution_clock::now();
                bool hasSeat = findFirstAvailableSeat(row, col);
                bool ok = hasSeat && addPassengerAutoSeat(id, name, cls);
                auto en = high_resolution_clock::now();

                cout << (ok ? "Reservation successful.\n" : "Failed (flight full)\n");
                if (ok) cout << "Allocated seat: " << row << col << "\n";
                cout << "Insert time: " << duration_cast<microseconds>(en - st).count() << " us\n";
            }
            else if (choice == 2){
                int id;
                cout << "Passenger ID: "; cin >> id;

                auto st = high_resolution_clock::now();
                bool ok = cancelPassenger(id);
                auto en = high_resolution_clock::now();

                cout << (ok ? "Cancelled.\n" : "Not found.\n");
                cout << "Delete time: " << duration_cast<microseconds>(en - st).count() << " us\n";
            }
            else if (choice == 3){
                int id;
                cout << "Passenger ID: "; cin >> id;

                auto st = high_resolution_clock::now();
                Node* p = search(id);
                auto en = high_resolution_clock::now();

                cout << "Search time: " << duration_cast<microseconds>(en - st).count() << " us\n";
                if (!p) cout << "Not found.\n";
                else searchPassengerByID(id);
            }
            else if (choice == 4){
                displayManifest();
            }
            else if (choice == 5){
                displaySeatChart();
            }
            else if (choice == 6){
                string cls;
                cout << "Class: "; cin >> cls;
                filterByClass(cls);
            }
            else if (choice == 7){
                int row;
                cout << "Row (1-30): "; cin >> row;
                filterByRow(row);
            }
            else if (choice == 8){
                displayMemoryUsage();
            }
            else {
                cout << "Invalid choice.\n";
            }
        }
    }
}


// MAIN

int main(){
    cout << "============================================================\n";
    cout << " FLIGHT RESERVATION & SEATING MANAGEMENT SYSTEM (One Flight)\n";
    cout << " Flight ID: FL001\n";
    cout << " Array-Based + Linked-List-Based\n";
    cout << "============================================================\n";

    while (true){
        cout << "\nSelect mode:\n"
             << "1. Array-Based\n"
             << "2. Linked-List-Based\n"
             << "0. Exit\n"
             << "Choice: ";

        int choice;
        if (!(cin >> choice)){
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
        }

        if (choice == 0) break;
        if (choice == 1) ArrayMode::run();
        else if (choice == 2) LinkedListMode::run();
        else cout << "Invalid.\n";
    }

    cout << "Goodbye!\n";
    return 0;
}
