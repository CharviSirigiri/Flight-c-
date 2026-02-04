#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <iomanip>
#include <chrono>
#include <cctype>
using namespace std;
using namespace std::chrono;

//csv path for both implementations
static const string CSV_PATH = "flight_passenger_data.csv";

// ---- small input cleanup helpers (keeps your structure the same) ----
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
    return cls; // keep as-is if already correct
}

namespace ArrayMode
{
    //constants
    const int MAX_ROWS              = 30;
    const int MAX_COLS              = 6;                          // A-F
    const int MAX_SEATS_PER_FLIGHT  = MAX_ROWS * MAX_COLS;       // 180
    const int MAX_FLIGHTS           = 200;
    const int MAX_PASSENGERS        = MAX_FLIGHTS * MAX_SEATS_PER_FLIGHT; // 36 000

    //passenger struct
    struct Passenger {
        int    id;
        string name;
        int    seatRow;        // 1-30
        char   seatColumn;     // A-F
        string flightClass;    // First / Business / Economy
        string flightID;       // FL001 …
    };

    //  global state
    Passenger passengers[MAX_PASSENGERS];
    int       passengerCount = 0;

    // seats[flightIdx*MAX_ROWS + row][col]  →  passengerID  or  -1
    int       seats[MAX_FLIGHTS * MAX_ROWS][MAX_COLS];
    string    flightIDs[MAX_FLIGHTS];
    int       flightCount = 0;

    // validation helpers
    bool isValidSeatColumn(char col){
        return (col >= 'A' && col <= 'F');
    }
    bool isValidSeatRow(int row){
        return (row >= 1 && row <= MAX_ROWS);
    }
    bool isValidClass(const string& cls){
        return (cls == "First" || cls == "Business" || cls == "Economy");
    }

    // flight-ID helpers
    string generateFlightID(int flightNum){
        string numStr = to_string(flightNum);
        return "FL" + string(3 - numStr.length(), '0') + numStr;
    }

    int findFlightIndex(const string& flightID){
        for (int i = 0; i < flightCount; i++)
            if (flightIDs[i] == flightID) return i;
        return -1;
    }

    int createNewFlight(){
        if (flightCount >= MAX_FLIGHTS) return -1;
        int idx = flightCount;
        flightIDs[idx] = generateFlightID(flightCount + 1);
        for (int r = 0; r < MAX_ROWS; r++)
            for (int c = 0; c < MAX_COLS; c++)
                seats[idx * MAX_ROWS + r][c] = -1;
        flightCount++;
        return idx;
    }

    //seat helpers
    bool isSeatTaken(int flightIdx, int row, char col){
        return seats[flightIdx * MAX_ROWS + (row - 1)][col - 'A'] != -1;
    }

    int findAvailableFlightForSeat(int row, char col){
        for (int f = 0; f < flightCount; f++)
            if (!isSeatTaken(f, row, col)) return f;
        return -1;
    }

    // passenger lookup
    int findPassengerIndex(int passengerID){
        for (int i = 0; i < passengerCount; i++)
            if (passengers[i].id == passengerID) return i;
        return -1;
    }

    // CORE 1 – INSERT
    bool insertPassenger(int id, const string& name, int row, char col,
                         const string& cls, const string& flightID){

        string cleanName = trim(name);
        string cleanFlightID = trim(flightID);
        char cleanCol = up(col);
        string cleanCls = normalizeClass(cls);

        if (id <= 0 || cleanName.empty() || cleanFlightID.empty() ||
            !isValidSeatRow(row) || !isValidSeatColumn(cleanCol) || !isValidClass(cleanCls))
            return false;

        if (findPassengerIndex(id) != -1) return false;          // dupe ID

        int fIdx = findFlightIndex(cleanFlightID);
        if (fIdx == -1){                                         // new flight
            if (flightCount >= MAX_FLIGHTS) return false;
            fIdx = flightCount;
            flightIDs[fIdx] = cleanFlightID;
            for (int r = 0; r < MAX_ROWS; r++)
                for (int c = 0; c < MAX_COLS; c++)
                    seats[fIdx * MAX_ROWS + r][c] = -1;
            flightCount++;
        }

        int r = row - 1, c = cleanCol - 'A';
        if (seats[fIdx * MAX_ROWS + r][c] != -1) return false;  // seat taken
        if (passengerCount >= MAX_PASSENGERS)       return false;

        seats[fIdx * MAX_ROWS + r][c] = id;
        passengers[passengerCount] = {id, cleanName, row, cleanCol, cleanCls, cleanFlightID};
        passengerCount++;
        return true;
    }

    //CORE 2 – DELETE
    bool deletePassenger(int id){
        int index = findPassengerIndex(id);
        if (index == -1) return false;

        int fIdx = findFlightIndex(passengers[index].flightID);
        if (fIdx != -1)
            seats[fIdx * MAX_ROWS + (passengers[index].seatRow - 1)]
                 [passengers[index].seatColumn - 'A'] = -1;

        for (int i = index; i < passengerCount - 1; i++)
            passengers[i] = passengers[i + 1];
        passengerCount--;
        return true;
    }

    //CORE 3 – SEARCH
    void displayPassengerDetails(int id){
        int index = findPassengerIndex(id);
        if (index == -1){
            cout << "Passenger ID " << id << " not found!" << endl;
            return;
        }
        Passenger& p = passengers[index];
        cout << "\n========== PASSENGER DETAILS ==========" << endl;
        cout << "Passenger ID: " << p.id            << endl;
        cout << "Name:         " << p.name          << endl;
        cout << "Flight:       " << p.flightID      << endl;
        cout << "Seat:         " << p.seatRow << p.seatColumn << endl;
        cout << "Class:        " << p.flightClass   << endl;
        cout << "=======================================" << endl;
    }

    // CORE 4 – MANIFEST
    void displayManifest(){
        if (passengerCount == 0){
            cout << "\nNo passengers in the system." << endl;
            return;
        }
        cout << "\n==================== PASSENGER MANIFEST ====================" << endl;
        cout << left << setw(12) << "PassengerID"
                     << setw(20) << "Name"
                     << setw(10) << "Flight"
                     << setw(8)  << "Seat"
                     << setw(12) << "Class" << endl;
        cout << "============================================================" << endl;
        for (int i = 0; i < passengerCount; i++){
            Passenger& p = passengers[i];
            cout << left << setw(12) << p.id
                         << setw(20) << p.name
                         << setw(10) << p.flightID
                         << setw(8)  << (to_string(p.seatRow) + p.seatColumn)
                         << setw(12) << p.flightClass << endl;
        }
        cout << "============================================================" << endl;
        cout << "Total Passengers: " << passengerCount << endl;
        cout << "Total Flights:    " << flightCount    << endl;
    }

    void displayFlightManifest(const string& flightID){
        cout << "\n================ FLIGHT " << flightID << " MANIFEST ================" << endl;
        cout << left << setw(12) << "PassengerID"
                     << setw(20) << "Name"
                     << setw(8)  << "Seat"
                     << setw(12) << "Class" << endl;
        cout << "========================================================" << endl;
        int count = 0;
        for (int i = 0; i < passengerCount; i++){
            if (passengers[i].flightID == flightID){
                cout << left << setw(12) << passengers[i].id
                             << setw(20) << passengers[i].name
                             << setw(8)  << (to_string(passengers[i].seatRow) + passengers[i].seatColumn)
                             << setw(12) << passengers[i].flightClass << endl;
                count++;
            }
        }
        cout << "========================================================" << endl;
        cout << "Total Passengers on Flight " << flightID << ": " << count << endl;
    }

    // CORE 5 – SEAT CHART
    void displaySeatChart(const string& flightID){
        int fIdx = findFlightIndex(flightID);

        if (fIdx == -1){
            cout << "\nFlight " << flightID << " does not exist." << endl;
            return;
        }

        cout << "\n================ SEAT CHART FOR FLIGHT " << flightID << " ===============" << endl;
        cout << "Legend: [X] = Occupied, [ ] = Available" << endl;
        cout << "Flight Capacity: " << MAX_SEATS_PER_FLIGHT << " seats" << endl;
        cout << "=========================================" << endl;

        int occupiedCount   = 0;
        int maxOccupiedRow  = 0;
        for (int r = 0; r < MAX_ROWS; r++)
            for (int c = 0; c < MAX_COLS; c++)
                if (seats[fIdx * MAX_ROWS + r][c] != -1){
                    occupiedCount++;
                    if (r + 1 > maxOccupiedRow) maxOccupiedRow = r + 1;
                }

        if (occupiedCount == 0){
            cout << "\nNo seats occupied on flight " << flightID << "." << endl;
            return;
        }

        cout << "\nOccupied Seats:  " << occupiedCount << "/" << MAX_SEATS_PER_FLIGHT << endl;
        cout << "Available Seats: " << (MAX_SEATS_PER_FLIGHT - occupiedCount) << endl;

        int rowsToDisplay = (30 < maxOccupiedRow) ? 30 : maxOccupiedRow;

        cout << "\nDisplaying rows 1-" << rowsToDisplay << " (seats A-F):" << endl;
        cout << "========================================================" << endl;

        cout << "    ";
        for (char col = 'A'; col < 'A' + MAX_COLS; col++)
            cout << " " << col << " ";
        cout << endl;

        for (int r = 0; r < rowsToDisplay; r++){
            cout << setw(3) << (r + 1) << ": ";
            for (int c = 0; c < MAX_COLS; c++)
                cout << (seats[fIdx * MAX_ROWS + r][c] != -1 ? "[X]" : "[ ]");
            cout << endl;
        }

        if (maxOccupiedRow > rowsToDisplay)
            cout << "\n... (showing first " << rowsToDisplay
                 << " rows; last occupied row is " << maxOccupiedRow << ")" << endl;
        cout << "========================================================" << endl;
    }

    //all flights
    void displayAllFlights(){
        cout << "\n================ ALL FLIGHTS ================" << endl;
        if (flightCount == 0){
            cout << "No flights (no passengers loaded)." << endl;
            return;
        }
        for (int f = 0; f < flightCount; f++){
            int occupied = 0;
            for (int r = 0; r < MAX_ROWS; r++)
                for (int c = 0; c < MAX_COLS; c++)
                    if (seats[f * MAX_ROWS + r][c] != -1) occupied++;
            cout << (f + 1) << ". " << flightIDs[f]
                 << " - Passengers: " << occupied
                 << " (Available: " << (MAX_SEATS_PER_FLIGHT - occupied) << ")" << endl;
        }
        cout << "=============================================" << endl;
        cout << "Total Flights: " << flightCount << endl;
        cout << "Capacity per Flight: " << MAX_SEATS_PER_FLIGHT << " seats" << endl;
    }

    //  CSV loader
    bool loadFromCSV(const string& filename){
        ifstream file(filename);
        if (!file.is_open()){
            cout << "Error: Could not open file " << filename << endl;
            return false;
        }
        string line;
        int successCount = 0, errorCount = 0;
        getline(file, line);                            // skip header

        cout << "\nLoading passenger data from " << filename << "..." << endl;
        cout << "Flight assignment: checking all flights before creating new ones..." << endl;
        cout << "(Each flight capacity: " << MAX_SEATS_PER_FLIGHT << " seats - "
             << MAX_ROWS << " rows x " << MAX_COLS << " columns)" << endl;

        while (getline(file, line)){
            if (line.empty()) continue;
            stringstream ss(line);
            string idStr, name, rowStr, colStr, cls;
            if (getline(ss, idStr, ',') && getline(ss, name, ',') &&
                getline(ss, rowStr, ',') && getline(ss, colStr, ',') &&
                getline(ss, cls)){
                try {
                    int  id  = stoi(idStr);
                    int  row = stoi(rowStr);

                    if (colStr.empty()) { errorCount++; continue; }
                    char col = up(colStr[0]);

                    name = trim(name);
                    cls  = normalizeClass(cls);

                    if (findPassengerIndex(id) != -1){ errorCount++; continue; }

                    int targetFIdx = findAvailableFlightForSeat(row, col);
                    string targetFlightID;
                    if (targetFIdx == -1){
                        targetFIdx = createNewFlight();
                        if (targetFIdx == -1){ errorCount++; continue; }
                    }
                    targetFlightID = flightIDs[targetFIdx];

                    if (insertPassenger(id, name, row, col, cls, targetFlightID))
                        successCount++;
                    else
                        errorCount++;
                } catch (...){ errorCount++; }
            }
        }
        file.close();
        cout << "\n========== LOAD SUMMARY ==========" << endl;
        cout << "Loaded: " << successCount << " passengers" << endl;
        cout << "Errors: " << errorCount   << endl;
        cout << "Total Flights: " << flightCount << endl;
        cout << "==================================" << endl;
        return successCount > 0;
    }

    // memory report
    void displayMemoryUsage(){
        size_t passengerArrayMem = sizeof(passengers);
        size_t seatsArrayMem     = sizeof(seats);
        size_t flightIDsBase     = sizeof(flightIDs);
        size_t staticTotal       = passengerArrayMem + seatsArrayMem + flightIDsBase;

        size_t dynamicStringMem  = 0;
        for (int i = 0; i < passengerCount; i++){
            dynamicStringMem += passengers[i].name.capacity();
            dynamicStringMem += passengers[i].flightClass.capacity();
            dynamicStringMem += passengers[i].flightID.capacity();
        }
        for (int i = 0; i < flightCount; i++)
            dynamicStringMem += flightIDs[i].capacity();

        size_t totalMemory = staticTotal + dynamicStringMem;

        cout << "\n========== MEMORY USAGE (ARRAY) ==========" << endl;
        cout << "Total Passengers:     " << passengerCount  << endl;
        cout << "Total Flights:        " << flightCount     << endl;
        cout << "Memory per Passenger: ~" << sizeof(Passenger) << " bytes" << endl;
        cout << "Static arrays:        ~" << staticTotal    << " bytes" << endl;
        cout << "Dynamic strings:      ~" << dynamicStringMem << " bytes" << endl;
        cout << "Total Memory:         ~" << totalMemory    << " bytes" << endl;
        cout << "                      ~" << fixed << setprecision(2)
             << (totalMemory / 1024.0) << " KB" << endl;
        cout << "                      ~" << (totalMemory / 1024.0 / 1024.0) << " MB" << endl;
        cout << "===================================" << endl;
    }

    //interactive menu
    void displayMenu(){
        cout << "\n========== ARRAY MODE MAIN MENU ==========" << endl;
        cout << " 1. Add New Passenger"                           << endl;
        cout << " 2. Cancel Reservation"                          << endl;
        cout << " 3. Search Passenger by ID"                      << endl;
        cout << " 4. Display Full Manifest (All Flights)"         << endl;
        cout << " 5. Display Specific Flight Manifest"            << endl;
        cout << " 6. Display Seat Chart (Specific Flight)"        << endl;
        cout << " 7. Display All Flights"                         << endl;
        cout << " 8. Display Memory Usage"                        << endl;
        cout << " 0. Back to Main Menu"                           << endl;
        cout << "=============================================" << endl;
    }

    void addNewPassenger(){
        int id, row; char col;
        string name, cls, flightID;
        cout << "\n-- NEW PASSENGER RESERVATION --" << endl;
        cout << "Enter Passenger ID: ";      cin >> id;   cin.ignore();
        cout << "Enter Name: ";              getline(cin, name);
        cout << "Enter Flight ID (e.g., FL001): "; cin >> flightID;
        cout << "Enter Seat Row (1-30): ";   cin >> row;
        cout << "Enter Seat Column (A-F): "; cin >> col;
        cout << "Enter Class (First/Business/Economy): "; cin >> cls;

        name = trim(name);
        flightID = trim(flightID);
        col = up(col);
        cls = normalizeClass(cls);

        auto start   = high_resolution_clock::now();
        bool success = insertPassenger(id, name, row, col, cls, flightID);
        auto end     = high_resolution_clock::now();
        cout << (success ? "  Reservation successful!" : "  Failed! (duplicate ID or seat occupied)")
             << "  Time: " << duration_cast<microseconds>(end - start).count() << " microseconds" << endl;
    }

    void cancelReservation(){
        int id;
        cout << "\n-- CANCEL RESERVATION --" << endl;
        cout << "Enter Passenger ID to cancel: "; cin >> id;
        auto start   = high_resolution_clock::now();
        bool success = deletePassenger(id);
        auto end     = high_resolution_clock::now();
        cout << (success ? "  Cancellation successful!" : "  Failed! Passenger not found.")
             << "  Time: " << duration_cast<microseconds>(end - start).count() << " microseconds" << endl;
    }

    void searchPassenger(){
        int id;
        cout << "\n-- SEARCH PASSENGER --" << endl;
        cout << "Enter Passenger ID: "; cin >> id;
        auto start = high_resolution_clock::now();
        displayPassengerDetails(id);
        auto end   = high_resolution_clock::now();
        cout << "Search time: " << duration_cast<microseconds>(end - start).count() << " microseconds" << endl;
    }

    void viewSeatChart(){
        string flightID;
        cout << "\n-- SEAT CHART --" << endl;
        cout << "Enter Flight ID (e.g., FL001): "; cin >> flightID;
        flightID = trim(flightID);
        displaySeatChart(flightID);
    }

    void viewFlightManifest(){
        string flightID;
        cout << "\n-- FLIGHT MANIFEST --" << endl;
        cout << "Enter Flight ID (e.g., FL001): "; cin >> flightID;
        flightID = trim(flightID);
        displayFlightManifest(flightID);
    }

    // run loop
    void run(){
        cout << "\n============================================================" << endl;
        cout << "   ARRAY-BASED FLIGHT RESERVATION SYSTEM" << endl;
        cout << "============================================================" << endl;

        auto loadStart = high_resolution_clock::now();
        loadFromCSV(CSV_PATH);
        auto loadEnd   = high_resolution_clock::now();
        cout << "Load time: " << duration_cast<milliseconds>(loadEnd - loadStart).count()
             << " milliseconds" << endl;

        int choice;
        while (true){
            displayMenu();
            cout << "Enter your choice: "; cin >> choice;
            switch (choice){
                case 0: return;                       // back to top menu
                case 1: addNewPassenger();     break;
                case 2: cancelReservation();   break;
                case 3: searchPassenger();     break;
                case 4: displayManifest();     break;
                case 5: viewFlightManifest();  break;
                case 6: viewSeatChart();       break;
                case 7: displayAllFlights();   break;
                case 8: displayMemoryUsage();  break;
                default: cout << "Invalid choice!" << endl; break;
            }
        }
    }
} // endArrayMode



//  NAMESPACE: LinkedListMode
namespace LinkedListMode
{
    // passenger node
    struct PassengerNode {
        int    passengerID;
        string name;
        int    seatRow;
        char   seatColumn;
        string flightClass;
        string flightID;
        PassengerNode* next;
        PassengerNode* prev;

        PassengerNode(int id, string n, int row, char col, string cls, string fid)
            : passengerID(id), name(n), seatRow(row), seatColumn(col),
              flightClass(cls), flightID(fid), next(nullptr), prev(nullptr) {}
    };

    // class
    class PassengerLinkedList
    {
    private:
        PassengerNode* head;
        PassengerNode* tail;
        int            size;

        static const int MAX_ROWS             = 30;
        static const int MAX_COLS             = 6;
        static const int MAX_SEATS_PER_FLIGHT = MAX_ROWS * MAX_COLS;

        bool isValidSeatColumn(char col){ return (col >= 'A' && col <= 'F'); }
        bool isValidSeatRow(int row)    { return (row >= 1 && row <= MAX_ROWS); }
        bool isValidClass(const string& cls){
            return (cls == "First" || cls == "Business" || cls == "Economy");
        }

        string generateFlightID(int flightNum){
            string numStr = to_string(flightNum);
            return "FL" + string(3 - numStr.length(), '0') + numStr;
        }

    public:
        PassengerLinkedList() : head(nullptr), tail(nullptr), size(0) {}

        ~PassengerLinkedList(){
            PassengerNode* cur = head;
            while (cur){
                PassengerNode* tmp = cur;
                cur = cur->next;
                delete tmp;
            }
        }

        int getSize() const { return size; }

        int getFlightCount() const {
            string* seen = new string[size ? size : 1];
            int seenCount = 0;
            PassengerNode* cur = head;
            while (cur){
                bool exists = false;
                for (int i = 0; i < seenCount; i++)
                    if (seen[i] == cur->flightID){ exists = true; break; }
                if (!exists) seen[seenCount++] = cur->flightID;
                cur = cur->next;
            }
            delete[] seen;
            return seenCount;
        }

        bool isSeatTakenInFlight(int row, char col, const string& flightID){
            PassengerNode* cur = head;
            while (cur){
                if (cur->flightID == flightID &&
                    cur->seatRow == row &&
                    cur->seatColumn == col) return true;
                cur = cur->next;
            }
            return false;
        }

        // returns the flightID where (row,col) is free, or "" if none
        string findAvailableFlightForSeat(int row, char col){
            string* flights = new string[size ? size : 1];
            int flightCount = 0;
            PassengerNode* cur = head;
            while (cur){
                bool exists = false;
                for (int i = 0; i < flightCount; i++)
                    if (flights[i] == cur->flightID){ exists = true; break; }
                if (!exists) flights[flightCount++] = cur->flightID;
                cur = cur->next;
            }
            for (int i = 0; i < flightCount; i++){
                if (!isSeatTakenInFlight(row, col, flights[i])){
                    string ans = flights[i];
                    delete[] flights;
                    return ans;
                }
            }
            delete[] flights;
            return "";
        }

        //CORE 1 – INSERT
        bool insertPassenger(int id, string name, int row, char col,
                             string cls, string flightID){

            name = trim(name);
            flightID = trim(flightID);
            col = up(col);
            cls = normalizeClass(cls);

            if (id <= 0 || !isValidSeatRow(row) || !isValidSeatColumn(col) ||
                !isValidClass(cls) || name.empty() || flightID.empty())
                return false;
            if (searchPassenger(id) != nullptr) return false;
            if (isSeatTakenInFlight(row, col, flightID)) return false;

            PassengerNode* newNode = new PassengerNode(id, name, row, col, cls, flightID);
            if (!head){
                head = tail = newNode;
            } else {
                tail->next   = newNode;
                newNode->prev = tail;
                tail         = newNode;
            }
            size++;
            return true;
        }

        //CORE 2 – DELETE
        bool deletePassenger(int id){
            if (!head) return false;
            PassengerNode* cur = searchPassenger(id);
            if (!cur) return false;

            if (cur == head && cur == tail)          head = tail = nullptr;
            else if (cur == head){ head = head->next; head->prev = nullptr; }
            else if (cur == tail){ tail = tail->prev; tail->next = nullptr; }
            else { cur->prev->next = cur->next; cur->next->prev = cur->prev; }

            delete cur;
            size--;
            return true;
        }

        //CORE 3 – SEARCH
        PassengerNode* searchPassenger(int id){
            PassengerNode* cur = head;
            while (cur){
                if (cur->passengerID == id) return cur;
                cur = cur->next;
            }
            return nullptr;
        }

        void displayPassengerDetails(int id){
            PassengerNode* p = searchPassenger(id);
            if (!p){
                cout << "Passenger ID " << id << " not found!" << endl;
                return;
            }
            cout << "\n========== PASSENGER DETAILS ==========" << endl;
            cout << "Passenger ID: " << p->passengerID         << endl;
            cout << "Name:         " << p->name                << endl;
            cout << "Flight:       " << p->flightID            << endl;
            cout << "Seat:         " << p->seatRow << p->seatColumn << endl;
            cout << "Class:        " << p->flightClass         << endl;
            cout << "=======================================" << endl;
        }

        bool isSeatAvailable(int row, char col, const string& flightID){
            return !isSeatTakenInFlight(row, col, flightID);
        }

        // CORE 4 – MANIFEST
        void displayManifest(){
            if (!head){
                cout << "\nNo passengers in the system." << endl;
                return;
            }
            cout << "\n==================== PASSENGER MANIFEST ====================" << endl;
            cout << left << setw(12) << "PassengerID"
                         << setw(20) << "Name"
                         << setw(10) << "Flight"
                         << setw(8)  << "Seat"
                         << setw(12) << "Class" << endl;
            cout << "============================================================" << endl;
            PassengerNode* cur = head;
            int count = 0;
            while (cur){
                cout << left << setw(12) << cur->passengerID
                             << setw(20) << cur->name
                             << setw(10) << cur->flightID
                             << setw(8)  << (to_string(cur->seatRow) + cur->seatColumn)
                             << setw(12) << cur->flightClass << endl;
                cur = cur->next;
                count++;
            }
            cout << "============================================================" << endl;
            cout << "Total Passengers: " << count          << endl;
            cout << "Total Flights:    " << getFlightCount() << endl;
        }

        void displayFlightManifest(const string& flightID){
            cout << "\n================ FLIGHT " << flightID << " MANIFEST ================" << endl;
            cout << left << setw(12) << "PassengerID"
                         << setw(20) << "Name"
                         << setw(8)  << "Seat"
                         << setw(12) << "Class" << endl;
            cout << "========================================================" << endl;
            PassengerNode* cur = head;
            int count = 0;
            while (cur){
                if (cur->flightID == flightID){
                    cout << left << setw(12) << cur->passengerID
                                 << setw(20) << cur->name
                                 << setw(8)  << (to_string(cur->seatRow) + cur->seatColumn)
                                 << setw(12) << cur->flightClass << endl;
                    count++;
                }
                cur = cur->next;
            }
            cout << "========================================================" << endl;
            cout << "Total Passengers on Flight " << flightID << ": " << count << endl;
        }

        // CORE 5 – SEAT CHART
        void displaySeatChart(const string& flightID){
            cout << "\n============= SEATING CHART – FLIGHT " << flightID << " =============" << endl;
            cout << "Legend: [X] = Occupied, [ ] = Available" << endl;
            cout << "Flight Capacity: " << MAX_SEATS_PER_FLIGHT << " seats" << endl;
            cout << "========================================================" << endl;

            bool seatOccupied[MAX_ROWS][MAX_COLS];
            for (int r = 0; r < MAX_ROWS; r++)
                for (int c = 0; c < MAX_COLS; c++)
                    seatOccupied[r][c] = false;

            PassengerNode* cur = head;
            int occupiedCount  = 0, maxOccupiedRow = 0;
            while (cur){
                if (cur->flightID == flightID){
                    int ri = cur->seatRow - 1, ci = cur->seatColumn - 'A';
                    if (ri >= 0 && ri < MAX_ROWS && ci >= 0 && ci < MAX_COLS){
                        seatOccupied[ri][ci] = true;
                        occupiedCount++;
                        if (ri + 1 > maxOccupiedRow) maxOccupiedRow = ri + 1;
                    }
                }
                cur = cur->next;
            }

            if (occupiedCount == 0){
                cout << "\nNo seats occupied on flight " << flightID << "." << endl;
                return;
            }
            cout << "\nOccupied:  " << occupiedCount   << "/" << MAX_SEATS_PER_FLIGHT << endl;
            cout << "Available: " << (MAX_SEATS_PER_FLIGHT - occupiedCount) << endl;

            int rowsToDisplay = (30 < maxOccupiedRow) ? 30 : maxOccupiedRow;
            cout << "\nDisplaying rows 1-" << rowsToDisplay << " (seats A-F):" << endl;
            cout << "========================================================" << endl;

            cout << "     ";
            for (char col = 'A'; col < 'A' + MAX_COLS; col++)
                cout << " " << col << " ";
            cout << endl;

            for (int row = 0; row < rowsToDisplay; row++){
                cout << setw(3) << (row + 1) << ": ";
                for (int col = 0; col < MAX_COLS; col++)
                    cout << (seatOccupied[row][col] ? "[X]" : "[ ]");
                cout << endl;
            }
            if (maxOccupiedRow > rowsToDisplay)
                cout << "\n... (showing first " << rowsToDisplay
                     << " rows; last occupied row is " << maxOccupiedRow << ")" << endl;
            cout << "========================================================" << endl;
        }

        // all flights
        void displayAllFlights(){
            cout << "\n================ ALL FLIGHTS ================" << endl;
            if (!head){
                cout << "No flights (no passengers loaded)." << endl;
                return;
            }
            string* flights = new string[size];
            int flightCount = 0;
            PassengerNode* cur = head;
            while (cur){
                bool exists = false;
                for (int i = 0; i < flightCount; i++)
                    if (flights[i] == cur->flightID){ exists = true; break; }
                if (!exists) flights[flightCount++] = cur->flightID;
                cur = cur->next;
            }
            for (int i = 0; i < flightCount; i++){
                int occupied = 0;
                PassengerNode* p = head;
                while (p){
                    if (p->flightID == flights[i]) occupied++;
                    p = p->next;
                }
                cout << (i + 1) << ". " << flights[i]
                     << " - Passengers: " << occupied
                     << " (Available: " << (MAX_SEATS_PER_FLIGHT - occupied) << ")" << endl;
            }
            cout << "=============================================" << endl;
            cout << "Total Flights: " << flightCount << endl;
            cout << "Capacity per Flight: " << MAX_SEATS_PER_FLIGHT << " seats" << endl;
            delete[] flights;
        }

        // CSV loader
        bool loadFromCSV(const string& filename){
            ifstream file(filename);
            if (!file.is_open()){
                cout << "Error: Could not open file " << filename << endl;
                return false;
            }
            string line;
            int successCount = 0, errorCount = 0;
            // derive flightCounter from existing flights so IDs never collide
            int flightCounter = getFlightCount() + 1;

            getline(file, line);  // skip header

            cout << "\nLoading passenger data from " << filename << "..." << endl;
            cout << "Flight assignment: checking all flights before creating new ones..." << endl;
            cout << "(Each flight capacity: " << MAX_SEATS_PER_FLIGHT << " seats - "
                 << MAX_ROWS << " rows x " << MAX_COLS << " columns)" << endl;

            while (getline(file, line)){
                if (line.empty()) continue;
                stringstream ss(line);
                string idStr, name, rowStr, colStr, cls;
                if (getline(ss, idStr, ',') && getline(ss, name, ',') &&
                    getline(ss, rowStr, ',') && getline(ss, colStr, ',') &&
                    getline(ss, cls)){
                    try {
                        int  id  = stoi(idStr);
                        int  row = stoi(rowStr);

                        if (colStr.empty()) { errorCount++; continue; }
                        char col = up(colStr[0]);

                        name = trim(name);
                        cls  = normalizeClass(cls);

                        if (searchPassenger(id) != nullptr){ errorCount++; continue; }

                        string targetFlight = findAvailableFlightForSeat(row, col);
                        if (targetFlight.empty()){
                            targetFlight = generateFlightID(flightCounter);
                            flightCounter++;
                        }
                        if (insertPassenger(id, name, row, col, cls, targetFlight))
                            successCount++;
                        else
                            errorCount++;
                    } catch (...){ errorCount++; }
                }
            }
            file.close();
            cout << "\n========== LOAD SUMMARY ==========" << endl;
            cout << "Loaded:        " << successCount     << " passengers" << endl;
            cout << "Errors:        " << errorCount       << endl;
            cout << "Total Flights: " << getFlightCount() << endl;
            cout << "==================================" << endl;
            return successCount > 0;
        }

        // memory
        size_t calculateMemoryUsage(){
            size_t total = (size_t)size * sizeof(PassengerNode);
            PassengerNode* cur = head;
            while (cur){
                total += cur->name.capacity();
                total += cur->flightClass.capacity();
                total += cur->flightID.capacity();
                cur = cur->next;
            }
            return total;
        }

        void displayMemoryUsage(){
            size_t mem = calculateMemoryUsage();
            cout << "\n========== MEMORY USAGE (LINKED LIST) ==========" << endl;
            cout << "Total Passengers:  " << size               << endl;
            cout << "Total Flights:     " << getFlightCount()   << endl;
            cout << "Memory per Node:   ~" << sizeof(PassengerNode) << " bytes" << endl;
            cout << "Total Memory:      ~" << mem               << " bytes" << endl;
            cout << "                   ~" << fixed << setprecision(2)
                 << (mem / 1024.0)  << " KB" << endl;
            cout << "                   ~" << (mem / 1024.0 / 1024.0) << " MB" << endl;
            cout << "===================================" << endl;
        }
    };   // end class

    // -------------------------------------------------------- free helpers (menu / IO)
    void displayMenu(){
        cout << "\n========== LINKED LIST MODE MAIN MENU ==========" << endl;
        cout << " 1. Add New Passenger"                                << endl;
        cout << " 2. Cancel Reservation"                               << endl;
        cout << " 3. Search Passenger by ID"                           << endl;
        cout << " 4. Display Full Manifest (All Flights)"              << endl;
        cout << " 5. Display Specific Flight Manifest"                 << endl;
        cout << " 6. Display Seat Chart (Specific Flight)"             << endl;
        cout << " 7. Display All Flights"                              << endl;
        cout << " 8. Display Memory Usage"                             << endl;
        cout << " 0. Back to Main Menu"                                << endl;
        cout << "=================================================" << endl;
    }

    void addNewPassenger(PassengerLinkedList& sys){
        int id, row; char col;
        string name, cls, flightID;
        cout << "\n-- NEW PASSENGER RESERVATION --" << endl;
        cout << "Enter Passenger ID: ";      cin >> id;   cin.ignore();
        cout << "Enter Name: ";              getline(cin, name);
        cout << "Enter Flight ID (e.g., FL001): "; cin >> flightID;
        cout << "Enter Seat Row (1-30): ";   cin >> row;
        cout << "Enter Seat Column (A-F): "; cin >> col;
        cout << "Enter Class (First/Business/Economy): "; cin >> cls;

        name = trim(name);
        flightID = trim(flightID);
        col = up(col);
        cls = normalizeClass(cls);

        auto start   = high_resolution_clock::now();
        bool success = sys.insertPassenger(id, name, row, col, cls, flightID);
        auto end     = high_resolution_clock::now();
        cout << (success ? "  Reservation successful!" : "  Failed! (duplicate ID or seat occupied)")
             << "  Time: " << duration_cast<microseconds>(end - start).count() << " microseconds" << endl;
    }

    void cancelReservation(PassengerLinkedList& sys){
        int id;
        cout << "\n-- CANCEL RESERVATION --" << endl;
        cout << "Enter Passenger ID to cancel: "; cin >> id;
        auto start   = high_resolution_clock::now();
        bool success = sys.deletePassenger(id);
        auto end     = high_resolution_clock::now();
        cout << (success ? "  Cancellation successful!" : "  Failed! Passenger not found.")
             << "  Time: " << duration_cast<microseconds>(end - start).count() << " microseconds" << endl;
    }

    void searchPassenger(PassengerLinkedList& sys){
        int id;
        cout << "\n-- SEARCH PASSENGER --" << endl;
        cout << "Enter Passenger ID: "; cin >> id;
        auto start = high_resolution_clock::now();
        sys.displayPassengerDetails(id);
        auto end   = high_resolution_clock::now();
        cout << "Search time: " << duration_cast<microseconds>(end - start).count() << " microseconds" << endl;
    }

    void viewSeatChart(PassengerLinkedList& sys){
        string flightID;
        cout << "\n-- SEAT CHART --" << endl;
        cout << "Enter Flight ID (e.g., FL001): "; cin >> flightID;
        flightID = trim(flightID);
        sys.displaySeatChart(flightID);
    }

    void viewFlightManifest(PassengerLinkedList& sys){
        string flightID;
        cout << "\n-- FLIGHT MANIFEST --" << endl;
        cout << "Enter Flight ID (e.g., FL001): "; cin >> flightID;
        flightID = trim(flightID);
        sys.displayFlightManifest(flightID);
    }

    // run loop
    void run(){
        PassengerLinkedList sys;

        cout << "\n============================================================" << endl;
        cout << "   LINKED-LIST-BASED FLIGHT RESERVATION SYSTEM" << endl;
        cout << "============================================================" << endl;

        auto loadStart = high_resolution_clock::now();
        sys.loadFromCSV(CSV_PATH);
        auto loadEnd   = high_resolution_clock::now();
        cout << "Load time: " << duration_cast<milliseconds>(loadEnd - loadStart).count()
             << " milliseconds" << endl;

        int choice;
        while (true){
            displayMenu();
            cout << "Enter your choice: "; cin >> choice;
            switch (choice){
                case 0: return;                              // back to top menu
                case 1: addNewPassenger(sys);         break;
                case 2: cancelReservation(sys);       break;
                case 3: searchPassenger(sys);         break;
                case 4: sys.displayManifest();        break;
                case 5: viewFlightManifest(sys);      break;
                case 6: viewSeatChart(sys);           break;
                case 7: sys.displayAllFlights();      break;
                case 8: sys.displayMemoryUsage();     break;
                default: cout << "Invalid choice!" << endl; break;
            }
        }
    }
} // end namespace LinkedListMode


// ============================================================================
//  MAIN PROGRAM- combined array & linked-list
// ============================================================================
int main(){
    cout << "================================================================" << endl;
    cout << "   FLIGHT RESERVATION & SEATING MANAGEMENT SYSTEM              " << endl;
    cout << "   (Array-Based  +  Linked-List-Based)                         " << endl;
    cout << "================================================================" << endl;

    while (true){
        cout << "\n================ SELECT MODE ================" << endl;
        cout << " 1. Array-Based Implementation" << endl;
        cout << " 2. Linked-List-Based Implementation" << endl;
        cout << " 0. Exit" << endl;
        cout << "=============================================" << endl;
        cout << "Enter your choice: ";

        int choice;
        cin >> choice;

        switch (choice){
            case 1:
                ArrayMode::run();
                break;
            case 2:
                LinkedListMode::run();
                break;
            case 0:
                cout << "\nThank you for using the Flight Reservation System. Goodbye!" << endl;
                return 0;
            default:
                cout << "Invalid choice. Please enter 1, 2, or 0." << endl;
                break;
        }
    }
    return 0;
}
