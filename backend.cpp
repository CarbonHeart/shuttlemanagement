/*
 * ============================================================
 *  VIT ShuttlePass — Backend (C++)
 *  DSA Concepts Used:
 *   1. Hash Table  — O(1) student account lookup
 *   2. Prefix Sum  — O(1) ETA computation between stops
 *   3. Array / Counter — Shuttle seat capacity tracking
 *   4. Linked List (pending dues ledger) — append / delete
 *   5. Stack  — operation undo log (last-in first-out)
 * ============================================================
 */

#include <iostream>
#include <string>
#include <vector>
#include <stdexcept>
#include <iomanip>
#include <sstream>

// ─── CONSTANTS ────────────────────────────────────────────────
const int TABLE_SIZE       = 10;   // Hash table slots
const int SHUTTLE_CAPACITY = 20;   // Max passengers per shuttle
const int INITIAL_BALANCE  = 50;   // ₹50 wallet on signup
const int FARE             = 10;   // ₹10 per trip

// ─── DSA #1 : HASH TABLE ──────────────────────────────────────
// Each Student is one bucket in the hash table.
// Hash function: slot = registrationNo % TABLE_SIZE
// Collision strategy: linear probing

struct Student {
    int    regNo;
    std::string name;
    std::string pin;
    int    walletBalance;
    int    pendingDues;
    bool   occupied;   // slot in use?

    Student() : regNo(0), name(""), pin(""), walletBalance(0),
                pendingDues(0), occupied(false) {}
};

class HashTable {
private:
    Student table[TABLE_SIZE];

    int hashFn(int regNo) const {
        return regNo % TABLE_SIZE;         // Division-method hash
    }

public:
    // INSERT — O(1) average, O(n) worst (full table)
    bool insert(int regNo, const std::string& name,
                const std::string& pin) {
        int slot = hashFn(regNo);
        int start = slot;
        do {
            if (!table[slot].occupied) {
                table[slot].regNo          = regNo;
                table[slot].name           = name;
                table[slot].pin            = pin;
                table[slot].walletBalance  = INITIAL_BALANCE;
                table[slot].pendingDues    = 0;
                table[slot].occupied       = true;
                std::cout << "[HashTable] Inserted regNo=" << regNo
                          << " at slot " << slot
                          << "  (hashFn: " << regNo << " % "
                          << TABLE_SIZE << " = " << slot << ")\n";
                return true;
            }
            slot = (slot + 1) % TABLE_SIZE; // linear probing
        } while (slot != start);
        return false; // table full
    }

    // LOOKUP — O(1) average
    Student* find(int regNo) {
        int slot = hashFn(regNo);
        int start = slot;
        do {
            if (table[slot].occupied && table[slot].regNo == regNo)
                return &table[slot];
            if (!table[slot].occupied) break;
            slot = (slot + 1) % TABLE_SIZE;
        } while (slot != start);
        return nullptr;
    }

    void printTable() const {
        std::cout << "\n=== Hash Table Snapshot ===\n";
        std::cout << std::left
                  << std::setw(6)  << "Slot"
                  << std::setw(8)  << "RegNo"
                  << std::setw(14) << "Name"
                  << std::setw(10) << "Wallet"
                  << std::setw(10) << "Dues" << "\n";
        std::cout << std::string(48, '-') << "\n";
        for (int i = 0; i < TABLE_SIZE; i++) {
            if (table[i].occupied) {
                std::cout << std::setw(6)  << i
                          << std::setw(8)  << table[i].regNo
                          << std::setw(14) << table[i].name
                          << std::setw(10) << ("Rs." + std::to_string(table[i].walletBalance))
                          << std::setw(10) << ("Rs." + std::to_string(table[i].pendingDues))
                          << "\n";
            } else {
                std::cout << std::setw(6) << i << "[empty]\n";
            }
        }
        std::cout << "===========================\n\n";
    }
};

// ─── DSA #2 : PREFIX SUM ARRAY ────────────────────────────────
// stopTimes[i] = travel time (min) from stop i to stop i+1
// prefixETA[i] = cumulative time from stop 0 to stop i
// Query: time from stop A to stop B = prefixETA[B] - prefixETA[A]  → O(1)

class RouteETA {
private:
    std::vector<std::string> stops;
    std::vector<int> segmentTime; // time between consecutive stops
    std::vector<int> prefixETA;  // prefix sum array

public:
    RouteETA() {
        stops        = { "Main Gate", "SJT", "TT Block", "Hostels" };
        segmentTime  = { 0, 5, 5, 5 }; // minute between stops
        // Build prefix sum: O(n) once
        prefixETA.resize(stops.size(), 0);
        for (int i = 1; i < (int)stops.size(); i++)
            prefixETA[i] = prefixETA[i-1] + segmentTime[i];
    }

    // ETA from stop A → stop B in O(1)
    int eta(int fromIdx, int toIdx) const {
        if (toIdx <= fromIdx) return 0;
        return prefixETA[toIdx] - prefixETA[fromIdx];
    }

    void printETA(int currentStop) const {
        std::cout << "\n=== Prefix Sum ETA Table ===\n";
        std::cout << "Shuttle currently at: " << stops[currentStop] << "\n";
        for (int i = currentStop + 1; i < (int)stops.size(); i++) {
            std::cout << "  → " << std::setw(12) << stops[i]
                      << "  ETA: " << eta(currentStop, i) << " min"
                      << "  [prefix[" << i << "] - prefix["
                      << currentStop << "] = "
                      << prefixETA[i] << " - " << prefixETA[currentStop]
                      << "]\n";
        }
        std::cout << "============================\n\n";
    }
};

// ─── DSA #3 : ARRAY (Capacity Counter) ────────────────────────
// Simple integer array tracks booked vs available seats per shuttle

class Shuttle {
public:
    int   id;
    int   bookedSeats;
    int   capacity;
    int   currentStopIdx;

    Shuttle(int id, int cap, int startStop)
        : id(id), bookedSeats(0), capacity(cap), currentStopIdx(startStop) {}

    bool isFull() const { return bookedSeats >= capacity; }

    // Book one seat — O(1)
    bool bookSeat() {
        if (isFull()) return false;
        bookedSeats++;
        std::cout << "[Shuttle " << id << "] Seat booked. "
                  << bookedSeats << "/" << capacity << " used.\n";
        return true;
    }

    int seatsLeft() const { return capacity - bookedSeats; }
};

// ─── DSA #4 : LINKED LIST (Dues Ledger) ───────────────────────
// Each due entry is a node; new dues are appended; clearing removes the node

struct DueNode {
    int    regNo;
    int    amount;
    std::string reason;
    DueNode* next;

    DueNode(int r, int a, const std::string& rsn)
        : regNo(r), amount(a), reason(rsn), next(nullptr) {}
};

class DuesLedger {
private:
    DueNode* head;
public:
    DuesLedger() : head(nullptr) {}
    ~DuesLedger() { while (head) { DueNode* t = head; head = head->next; delete t; } }

    // Append — O(n) traversal, O(1) insert at tail
    void addDue(int regNo, int amount, const std::string& reason) {
        DueNode* node = new DueNode(regNo, amount, reason);
        if (!head) { head = node; return; }
        DueNode* cur = head;
        while (cur->next) cur = cur->next;
        cur->next = node;
        std::cout << "[Ledger] Due added: regNo=" << regNo
                  << " amount=Rs." << amount
                  << " reason=" << reason << "\n";
    }

    // Remove first matching due — O(n)
    bool clearDue(int regNo) {
        DueNode** cur = &head;
        while (*cur) {
            if ((*cur)->regNo == regNo) {
                DueNode* del = *cur;
                *cur = del->next;
                std::cout << "[Ledger] Due cleared for regNo=" << regNo
                          << " (Rs." << del->amount << ")\n";
                delete del;
                return true;
            }
            cur = &(*cur)->next;
        }
        return false;
    }

    void print() const {
        std::cout << "\n=== Dues Ledger (Linked List) ===\n";
        DueNode* cur = head;
        if (!cur) { std::cout << "  [No pending dues]\n"; }
        while (cur) {
            std::cout << "  regNo=" << cur->regNo
                      << "  Rs." << cur->amount
                      << "  → " << cur->reason << "\n";
            cur = cur->next;
        }
        std::cout << "=================================\n\n";
    }
};

// ─── DSA #5 : STACK (Undo / Operation Log) ────────────────────
// LIFO: every action is pushed; "undo" pops the last one

struct LogEntry {
    std::string action;
    int regNo;
};

class OperationStack {
private:
    std::vector<LogEntry> stk;
public:
    void push(const std::string& action, int regNo) {
        stk.push_back({ action, regNo });
    }

    LogEntry pop() {
        if (stk.empty()) throw std::underflow_error("Stack is empty");
        LogEntry top = stk.back();
        stk.pop_back();
        return top;
    }

    void print() const {
        std::cout << "\n=== Operation Stack (top→bottom) ===\n";
        for (int i = (int)stk.size()-1; i >= 0; i--)
            std::cout << "  [" << i << "] " << stk[i].action
                      << " (regNo=" << stk[i].regNo << ")\n";
        std::cout << "=====================================\n\n";
    }
};

// ─── SYSTEM CONTROLLER ────────────────────────────────────────

class ShuttleSystem {
private:
    HashTable    accounts;
    RouteETA     eta;
    DuesLedger   ledger;
    OperationStack opLog;
    std::vector<Shuttle> shuttles;

public:
    ShuttleSystem() {
        shuttles.emplace_back(1, SHUTTLE_CAPACITY, 0); // Shuttle 1 at Main Gate
    }

    // 1. CREATE ACCOUNT
    void createAccount(int regNo, const std::string& name,
                       const std::string& pin) {
        accounts.insert(regNo, name, pin);
        opLog.push("CREATE_ACCOUNT", regNo);
    }

    // 2. LOGIN — O(1) hash lookup
    Student* login(int regNo, const std::string& pin) {
        Student* s = accounts.find(regNo);
        if (!s || s->pin != pin) {
            std::cout << "[Auth] FAIL — invalid credentials for " << regNo << "\n";
            return nullptr;
        }
        std::cout << "[Auth] SUCCESS — Welcome, " << s->name << "!\n";
        opLog.push("LOGIN", regNo);
        return s;
    }

    // 3. BOOK SEAT + POST-PAID DUE
    bool bookSeat(int shuttleId, int regNo) {
        Shuttle& sh = shuttles[shuttleId - 1];
        Student* s  = accounts.find(regNo);
        if (!s) { std::cout << "[Book] Student not found\n"; return false; }

        if (sh.isFull()) {
            std::cout << "[Book] REJECTED — shuttle full ("
                      << sh.capacity << "/" << sh.capacity << ")\n";
            return false;
        }
        sh.bookSeat();
        s->pendingDues += FARE;
        ledger.addDue(regNo, FARE, "Route A Booking");
        opLog.push("BOOK_SEAT", regNo);
        std::cout << "[Book] SUCCESS — ₹" << FARE
                  << " added to pendingDues (post-paid)\n";
        return true;
    }

    // 4. CLEAR DUES
    bool clearDues(int regNo) {
        Student* s = accounts.find(regNo);
        if (!s) return false;
        if (s->walletBalance < s->pendingDues) {
            std::cout << "[Dues] REJECTED — insufficient balance (Rs."
                      << s->walletBalance << " < Rs."
                      << s->pendingDues << ")\n";
            return false;
        }
        s->walletBalance -= s->pendingDues;
        int cleared = s->pendingDues;
        s->pendingDues = 0;
        ledger.clearDue(regNo);
        opLog.push("CLEAR_DUES", regNo);
        std::cout << "[Dues] Rs." << cleared
                  << " deducted. New balance: Rs."
                  << s->walletBalance << "\n";
        return true;
    }

    // 5. RECHARGE WALLET
    void recharge(int regNo, int amount) {
        Student* s = accounts.find(regNo);
        if (!s) return;
        s->walletBalance += amount;
        opLog.push("RECHARGE", regNo);
        std::cout << "[Wallet] Rs." << amount
                  << " recharged. New balance: Rs."
                  << s->walletBalance << "\n";
    }

    // PRINT HELPERS
    void showTable()   { accounts.printTable(); }
    void showETA(int stop) { eta.printETA(stop); }
    void showLedger()  { ledger.print(); }
    void showLog()     { opLog.print(); }
    void showShuttle(int id) {
        Shuttle& sh = shuttles[id-1];
        std::cout << "[Shuttle " << id << "] "
                  << sh.bookedSeats << "/" << sh.capacity
                  << " seats booked ("
                  << sh.seatsLeft() << " left)\n";
    }
};

// ─── DEMO MAIN ────────────────────────────────────────────────

int main() {
    std::cout << "============================================\n";
    std::cout << "  VIT ShuttlePass — Backend Simulation\n";
    std::cout << "  DSA: Hash Table | Prefix Sum | Array\n";
    std::cout << "       Linked List | Stack\n";
    std::cout << "============================================\n\n";

    ShuttleSystem sys;

    // ── STEP 1: Initialize accounts ──────────────────────────
    std::cout << "--- [1] System Initialization ---\n";
    sys.createAccount(1001, "Arjun R.",   "1234");
    sys.createAccount(1002, "Sneha P.",   "1234");
    sys.createAccount(1003, "Karthik M.", "1234");
    sys.createAccount(1004, "Divya S.",   "1234");
    sys.createAccount(1005, "Rajan T.",   "1234");
    sys.showTable();

    // ── STEP 2: Login ─────────────────────────────────────────
    std::cout << "--- [2] Student Login (O(1) hash lookup) ---\n";
    Student* arjun = sys.login(1001, "1234");
    sys.login(9999, "0000"); // invalid attempt
    std::cout << "\n";

    // ── STEP 3: Live ETA (prefix sum) ────────────────────────
    std::cout << "--- [3] Prefix Sum ETA ---\n";
    sys.showETA(0); // shuttle at Main Gate

    // ── STEP 4: Book seat (capacity check + post-paid) ───────
    std::cout << "--- [4] Booking a Seat ---\n";
    sys.bookSeat(1, 1001);
    sys.showShuttle(1);
    sys.showLedger();
    sys.showTable();

    // ── STEP 5: Clear dues ────────────────────────────────────
    std::cout << "--- [5] Clearing Dues ---\n";
    sys.clearDues(1001);
    sys.showTable();
    sys.showLedger();

    // ── STEP 6: Insufficient balance scenario ─────────────────
    std::cout << "--- [6] Insufficient Balance Test ---\n";
    sys.bookSeat(1, 1004); // Divya books a seat
    // drain Divya's wallet manually via recharge of -ve (simulate low balance)
    // just show the rejection by lowering balance:
    sys.recharge(1004, -45); // pull wallet to Rs.5, dues = Rs.10
    sys.clearDues(1004);     // should reject

    // ── STEP 7: Operation log (stack) ────────────────────────
    std::cout << "\n--- [7] Operation Stack (LIFO) ---\n";
    sys.showLog();

    std::cout << "============================================\n";
    std::cout << "  All DSA concepts demonstrated.\n";
    std::cout << "  Open index.html for the frontend UI.\n";
    std::cout << "============================================\n";
    return 0;
}
