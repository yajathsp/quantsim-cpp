// main.cpp  -  PERSON 3
// Menu, measurement, file I/O, exception handling and built-in tests.
// Compile:  g++ -std=c++11 -Wall -Wextra main.cpp -o quantsim
#include <iostream>
#include <iomanip>
#include <fstream>
#include <vector>
#include <string>
#include <stdexcept>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <cctype>
#include "gate.h"          // gate.h includes state.h, which includes complex.h
using namespace std;

// Binary string of outcome i using n bits, e.g. i=3, n=2 -> "11"
string toBinary(int i, int n) {
    string bits;
    for (int b = n - 1; b >= 0; b--) bits += ((i >> b) & 1) ? '1' : '0';
    return bits;
}

// Measure once: pick a random point in [0,1) and see which
// probability segment it falls into.
int measure(const State& s) {
    double r = rand() / (RAND_MAX + 1.0);
    double cumulative = 0.0;
    for (int i = 0; i < s.size(); i++) {
        cumulative += s.probability(i);
        if (r < cumulative) return i;
    }
    return s.size() - 1;     // guard against floating point rounding
}

// Run the circuit once to get the final state, then measure it `shots` times.
// (The gates are deterministic, so running them once is enough and much faster.)
vector<int> runShots(const Circuit& c, int numQubits, int shots) {
    if (shots <= 0) throw invalid_argument("Number of shots must be positive");
    State s(numQubits);
    c.run(s);
    vector<int> counts(1 << numQubits, 0);
    for (int k = 0; k < shots; k++) counts[measure(s)]++;
    return counts;
}

void printResults(const string& name, int nq, int shots, const vector<int>& counts) {
    cout << "\nResults for " << name << " (" << shots << " shots):\n";
    // Remember the stream settings so we do not disturb later output.
    ios_base::fmtflags oldFlags = cout.flags();
    streamsize oldPrecision = cout.precision();
    for (size_t i = 0; i < counts.size(); i++) {
        double pct = 100.0 * counts[i] / shots;
        int bar = (int)(pct / 2.0);
        cout << "  |" << toBinary((int)i, nq) << "> : " << setw(5) << counts[i]
             << "  (" << fixed << setprecision(1) << pct << "%) "
             << string(bar, '#') << "\n";
    }
    cout.flags(oldFlags);            // restore formatting
    cout.precision(oldPrecision);
}

// ---------- file I/O ----------
void saveResults(const string& filename, const string& name, int nq,
                 int shots, const vector<int>& counts) {
    ofstream out(filename.c_str(), ios::app);          // append mode
    if (!out) throw runtime_error("Could not open file '" + filename + "' for writing");
    out << "Circuit: " << name << "\n";
    out << "Qubits: " << nq << "  Shots: " << shots << "\n";
    for (size_t i = 0; i < counts.size(); i++)
        out << toBinary((int)i, nq) << " " << counts[i] << "\n";
    out << "----\n";
    if (!out) throw runtime_error("Error while writing to file");
}

void showSavedFile(const string& filename) {
    ifstream in(filename.c_str());
    if (!in) throw runtime_error("No saved results found (file '" + filename + "' does not exist)");
    string line;
    cout << "\n--- contents of " << filename << " ---\n";
    while (getline(in, line)) cout << line << "\n";
    cout << "--- end ---\n";
}

// ---------- input helpers (throw on bad input) ----------
// Remove spaces/tabs/carriage-returns at both ends ("  5 " -> "5").
string trim(const string& s) {
    size_t b = 0, e = s.size();
    while (b < e && isspace((unsigned char)s[b])) b++;
    while (e > b && isspace((unsigned char)s[e - 1])) e--;
    return s.substr(b, e - b);
}

string readLine() {
    string s;
    if (!getline(cin, s)) { cout << "\nInput closed. Exiting.\n"; exit(0); }
    return trim(s);
}

int parseInt(const string& s) {
    size_t pos = 0;
    int v = 0;
    try { v = stoi(s, &pos); }
    catch (...) { throw invalid_argument("'" + s + "' is not a whole number"); }
    if (pos != s.size()) throw invalid_argument("'" + s + "' is not a whole number");
    return v;
}

string toUpper(string s) {
    for (size_t i = 0; i < s.size(); i++) s[i] = (char)toupper((unsigned char)s[i]);
    return s;
}

// Build a gate from user input; throws on invalid name or qubit index.
Gate* makeGate(const string& rawName, int a, int b, int numQubits) {
    string name = toUpper(rawName);
    if (name == "H" || name == "X") {
        if (a < 0 || a >= numQubits)
            throw out_of_range("Qubit index " + to_string(a) + " is out of range for " +
                               to_string(numQubits) + " qubit(s)");
        if (name == "H") return new Hadamard(a);
        return new PauliX(a);
    }
    if (name == "CNOT") {
        if (numQubits < 2) throw invalid_argument("CNOT needs a 2-qubit circuit");
        if (a < 0 || a >= numQubits || b < 0 || b >= numQubits)
            throw out_of_range("CNOT qubit index out of range");
        if (a == b) throw invalid_argument("CNOT control and target must differ");
        return new CNOT(a, b);
    }
    throw invalid_argument("Unknown gate '" + rawName + "' (use H, X or CNOT)");
}

// ---------- preset circuits ----------
Circuit* buildPreset(int choice, int& nq, string& name) {
    Circuit* c = new Circuit();
    switch (choice) {
        case 1: nq = 1; name = "X on |0>";            c->addGate(new PauliX(0)); break;
        case 2: nq = 1; name = "Hadamard on |0>";     c->addGate(new Hadamard(0)); break;
        case 3: nq = 1; name = "H then H";            c->addGate(new Hadamard(0));
                                                      c->addGate(new Hadamard(0)); break;
        case 4: nq = 2; name = "Bell state (H, CNOT)"; c->addGate(new Hadamard(0));
                                                      c->addGate(new CNOT(0, 1)); break;
        default: delete c; throw invalid_argument("Unknown preset");
    }
    return c;
}

Circuit* buildCustom(int& nq, string& name) {
    cout << "Number of qubits (1 or 2): ";
    nq = parseInt(readLine());
    State test(nq);                    // throws if nq is invalid
    Circuit* c = new Circuit();
    name = "Custom circuit";
    cout << "Add gates: H, X or CNOT. Type DONE when finished.\n";
    while (true) {
        cout << "Gate> ";
        string g = toUpper(readLine());
        if (g == "DONE") break;
        try {
            int a = 0, b = 0;
            if (g != "H" && g != "X" && g != "CNOT")
                throw invalid_argument("Unknown gate '" + g + "' (use H, X or CNOT)");
            if (g == "CNOT") {
                if (nq < 2) throw invalid_argument("CNOT needs a 2-qubit circuit");  // check BEFORE asking
                cout << "  control qubit: "; a = parseInt(readLine());
                cout << "  target qubit : "; b = parseInt(readLine());
            } else if (nq == 2) {
                cout << "  qubit: "; a = parseInt(readLine());
            }
            c->addGate(makeGate(g, a, b, nq));
        } catch (const exception& e) {
            cout << "  Error: " << e.what() << "  (gate not added)\n";
        }
    }
    if (c->size() == 0) { delete c; throw invalid_argument("A circuit needs at least one gate"); }
    return c;
}

// ---------- built-in tests ----------
static int passed = 0, failed = 0;
void check(bool cond, const string& label) {
    cout << (cond ? "  [PASS] " : "  [FAIL] ") << label << "\n";
    if (cond) passed++; else failed++;
}

void runTests() {
    passed = failed = 0;
    cout << "\nRunning test cases...\n";
    const int N = 1000;

    { // T1: fresh state
        State s(1);
        check(fabs(s.probability(0) - 1.0) < 1e-9 && fabs(s.probability(1)) < 1e-9,
              "T1 fresh state has probability 1 for |0>");
    }
    { // T2: copy constructor is a deep copy
        State a(1);
        State b(a);
        b[0] = Complex(0, 0); b[1] = Complex(1, 0);
        check(fabs(a.probability(0) - 1.0) < 1e-9, "T2 copy constructor does not affect original");
    }
    { // T3: X gate
        Circuit c; c.addGate(new PauliX(0));
        vector<int> r = runShots(c, 1, N);
        check(r[0] == 0 && r[1] == N, "T3 X on |0> always gives 1");
    }
    { // T4: Hadamard
        Circuit c; c.addGate(new Hadamard(0));
        vector<int> r = runShots(c, 1, N);
        check(r[0] > 400 && r[0] < 600, "T4 Hadamard gives roughly 50/50 (got " +
              to_string(r[0]) + "/" + to_string(r[1]) + ")");
    }
    { // T5: H twice = identity
        Circuit c; c.addGate(new Hadamard(0)); c.addGate(new Hadamard(0));
        vector<int> r = runShots(c, 1, N);
        check(r[0] == N, "T5 H then H always gives 0 (interference)");
    }
    { // T6: Bell state
        Circuit c; c.addGate(new Hadamard(0)); c.addGate(new CNOT(0, 1));
        vector<int> r = runShots(c, 2, N);
        check(r[1] == 0 && r[2] == 0 && r[0] + r[3] == N,
              "T6 Bell state only gives 00 and 11 (got 00:" + to_string(r[0]) +
              " 11:" + to_string(r[3]) + ")");
    }
    { // T7: bad gate name
        bool caught = false;
        try { delete makeGate("Z", 0, 0, 1); } catch (const invalid_argument&) { caught = true; }
        check(caught, "T7 unknown gate name throws invalid_argument");
    }
    { // T8: bad qubit index
        bool caught = false;
        try { delete makeGate("H", 5, 0, 1); } catch (const out_of_range&) { caught = true; }
        check(caught, "T8 bad qubit index throws out_of_range");
    }
    { // T9: too many qubits
        bool caught = false;
        try { State s(3); } catch (const invalid_argument&) { caught = true; }
        check(caught, "T9 3 qubits throws invalid_argument");
    }
    { // T10: CNOT on 1 qubit
        bool caught = false;
        try { delete makeGate("CNOT", 0, 1, 1); } catch (const invalid_argument&) { caught = true; }
        check(caught, "T10 CNOT on 1-qubit circuit throws invalid_argument");
    }
    { // T11: probabilities always add up to 1
        State s(2);
        Hadamard(0).apply(s); Hadamard(1).apply(s); CNOT(1, 0).apply(s);
        double total = 0;
        for (int i = 0; i < s.size(); i++) total += s.probability(i);
        check(fabs(total - 1.0) < 1e-9, "T11 probabilities add up to 1 after several gates");
    }
    { // T12: CNOT truth table: X(0) then CNOT(0,1) gives 11
        Circuit c; c.addGate(new PauliX(0)); c.addGate(new CNOT(0, 1));
        vector<int> r = runShots(c, 2, N);
        check(r[3] == N, "T12 X(0) then CNOT(0,1) always gives 11");
    }
    { // T13: X on qubit 1 of 2 qubits gives 10 (qubit 0 is the rightmost bit)
        Circuit c; c.addGate(new PauliX(1));
        vector<int> r = runShots(c, 2, N);
        check(r[2] == N, "T13 X on qubit 1 always gives 10");
    }
    { // T14: a full circuit refuses extra gates instead of overflowing
        bool caught = false;
        Circuit c;
        try { for (int i = 0; i < 51; i++) c.addGate(new PauliX(0)); }
        catch (const length_error&) { caught = true; }
        check(caught && c.size() == 50, "T14 51st gate is rejected (circuit holds 50)");
    }
    { // T15: describe() lists the gates
        Circuit c; c.addGate(new Hadamard(0)); c.addGate(new CNOT(0, 1));
        check(c.describe() == "H(0), CNOT(0,1)", "T15 describe() gives \"H(0), CNOT(0,1)\"");
    }
    cout << "\nTests passed: " << passed << "   failed: " << failed << "\n";
}

// ---------- main menu ----------
void printMenu(const string& current, int shots) {
    cout << "\n=========== Quantum Simulator ===========\n";
    cout << " Current circuit: " << (current.empty() ? "(none)" : current)
         << "   Shots: " << shots << "\n";
    cout << " 1. Preset: X on |0>\n";
    cout << " 2. Preset: Hadamard on |0>\n";
    cout << " 3. Preset: H then H\n";
    cout << " 4. Preset: Bell state\n";
    cout << " 5. Build a custom circuit\n";
    cout << " 6. Show final state (amplitudes) of current circuit\n";
    cout << " 7. Run shots\n";
    cout << " 8. Change number of shots\n";
    cout << " 9. Save last results to file\n";
    cout << "10. View saved results file\n";
    cout << "11. Run built-in tests\n";
    cout << " 0. Exit\n";
    cout << "Choice: ";
}

int main() {
    srand((unsigned)time(0));            // seed random numbers once

    const string FILENAME = "results.txt";
    Circuit* current = nullptr;
    int nq = 0, shots = 1000;
    string name;
    vector<int> lastCounts;
    int lastShots = 0, lastQubits = 0;
    string lastName;

    while (true) {
        printMenu(name, shots);
        try {
            int choice = parseInt(readLine());
            if (choice == 0) break;

            switch (choice) {
                case 1: case 2: case 3: case 4: {
                    Circuit* c = buildPreset(choice, nq, name);
                    delete current; current = c;
                    cout << "Loaded: " << name << "  [" << current->describe() << "]\n";
                    break;
                }
                case 5: {
                    int newNq; string newName;
                    Circuit* c = buildCustom(newNq, newName);
                    delete current; current = c; nq = newNq; name = newName;
                    cout << "Built: [" << current->describe() << "]\n";
                    break;
                }
                case 6: {
                    if (!current) throw runtime_error("Choose or build a circuit first");
                    State s(nq);
                    current->run(s);
                    cout << "Final state of [" << current->describe() << "]:\n";
                    s.print();
                    break;
                }
                case 7: {
                    if (!current) throw runtime_error("Choose or build a circuit first");
                    lastCounts = runShots(*current, nq, shots);
                    lastShots = shots; lastQubits = nq; lastName = name;
                    printResults(lastName, lastQubits, lastShots, lastCounts);
                    break;
                }
                case 8: {
                    cout << "New number of shots: ";
                    int s = parseInt(readLine());
                    if (s <= 0 || s > 1000000)
                        throw invalid_argument("Shots must be between 1 and 1000000");
                    shots = s;
                    break;
                }
                case 9: {
                    if (lastCounts.empty()) throw runtime_error("Run shots first, nothing to save yet");
                    saveResults(FILENAME, lastName, lastQubits, lastShots, lastCounts);
                    cout << "Saved to " << FILENAME << "\n";
                    break;
                }
                case 10: showSavedFile(FILENAME); break;
                case 11: runTests(); break;
                default: throw invalid_argument("Menu choice must be between 0 and 11");
            }
        } catch (const exception& e) {
            cout << "Error: " << e.what() << "\n";    // program keeps running
        }
    }

    delete current;
    cout << "Goodbye!\n";
    return 0;
}
