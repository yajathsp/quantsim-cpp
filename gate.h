// gate.h  -  PERSON 2
// Gate hierarchy (inheritance + virtual functions) and the Circuit class.
//
//   Gate  (abstract base class)
//    |-- PauliX    flips a qubit (0 <-> 1)
//    |-- Hadamard  makes an equal mix of 0 and 1
//    '-- CNOT      flips the target qubit only if the control qubit is 1
//
// Qubit numbering: qubit 0 is the RIGHTMOST bit of the state index.
// A gate on qubit t works on pairs of amplitudes (i, j) where
//   i has bit t = 0   and   j = i with bit t set to 1.
#ifndef GATE_H
#define GATE_H

#include <cmath>
#include <stdexcept>
#include <string>
#include "state.h"

// ---------------------------------------------------------------
// Abstract base class: no gate calculation of its own.
// ---------------------------------------------------------------
class Gate {
public:
    virtual void apply(State& s) const = 0;        // pure virtual: every gate MUST define it
    virtual std::string name() const = 0;          // e.g. "H(0)", used to describe a circuit
    virtual ~Gate() {}                             // virtual destructor: delete via Gate* is safe

protected:
    // Helper shared by all gates: make sure qubit q exists in this state.
    static void checkQubit(const State& s, int q) {
        if (q < 0 || q >= s.numQubits())
            throw std::out_of_range("Qubit index " + std::to_string(q) +
                                    " is out of range for " +
                                    std::to_string(s.numQubits()) + " qubit(s)");
    }
};

// ---------------------------------------------------------------
// Pauli-X (NOT): swaps the "0" and "1" amplitudes of the target qubit.
// ---------------------------------------------------------------
class PauliX : public Gate {
    int target;
public:
    PauliX(int t) : target(t) {}

    void apply(State& s) const override {
        checkQubit(s, target);
        for (int i = 0; i < s.size(); i++) {
            if (((i >> target) & 1) == 0) {         // bit t of i is 0
                int j = i | (1 << target);          // same index with bit t = 1
                Complex tmp = s[i];
                s[i] = s[j];
                s[j] = tmp;
            }
        }
    }
    std::string name() const override { return "X(" + std::to_string(target) + ")"; }
};

// ---------------------------------------------------------------
// Hadamard: new a = (a + b)/sqrt2 , new b = (a - b)/sqrt2
// ---------------------------------------------------------------
class Hadamard : public Gate {
    int target;
public:
    Hadamard(int t) : target(t) {}

    void apply(State& s) const override {
        checkQubit(s, target);
        const double r = 1.0 / std::sqrt(2.0);      // about 0.7071
        for (int i = 0; i < s.size(); i++) {
            if (((i >> target) & 1) == 0) {
                int j = i | (1 << target);
                Complex a = s[i], b = s[j];
                s[i] = (a + b) * r;
                s[j] = (a - b) * r;
            }
        }
    }
    std::string name() const override { return "H(" + std::to_string(target) + ")"; }
};

// ---------------------------------------------------------------
// CNOT: if the control qubit is 1, flip the target qubit.
// ---------------------------------------------------------------
class CNOT : public Gate {
    int control, target;
public:
    CNOT(int c, int t) : control(c), target(t) {}

    void apply(State& s) const override {
        checkQubit(s, control);
        checkQubit(s, target);
        if (control == target)
            throw std::invalid_argument("CNOT control and target must differ");
        for (int i = 0; i < s.size(); i++) {
            // control bit is 1 and target bit is 0 -> swap with the target-bit-1 partner
            if (((i >> control) & 1) == 1 && ((i >> target) & 1) == 0) {
                int j = i | (1 << target);
                Complex tmp = s[i];
                s[i] = s[j];
                s[j] = tmp;
            }
        }
    }
    std::string name() const override {
        return "CNOT(" + std::to_string(control) + "," + std::to_string(target) + ")";
    }
};

// ---------------------------------------------------------------
// Circuit: an ordered list of Gate* pointers (polymorphism in action).
// The circuit OWNS the gates and deletes them in its destructor.
// ---------------------------------------------------------------
class Circuit {
    static const int MAX_GATES = 50;
    Gate* gates[MAX_GATES];
    int count;

    // A circuit owns raw pointers, so copying it would double-delete. Forbid it.
    Circuit(const Circuit&);
    Circuit& operator=(const Circuit&);

public:
    Circuit() : count(0) {}

    ~Circuit() {
        for (int i = 0; i < count; i++) delete gates[i];
    }

    // Takes ownership of g. If the circuit is full, g is deleted (no leak) and an error is thrown.
    void addGate(Gate* g) {
        if (count >= MAX_GATES) {
            delete g;
            throw std::length_error("A circuit can hold at most " +
                                    std::to_string(MAX_GATES) + " gates");
        }
        gates[count++] = g;
    }

    int size() const { return count; }

    // The virtual call: each gate runs ITS OWN apply().
    void run(State& s) const {
        for (int i = 0; i < count; i++) gates[i]->apply(s);
    }

    std::string describe() const {
        std::string d;
        for (int i = 0; i < count; i++) {
            if (i > 0) d += ", ";
            d += gates[i]->name();
        }
        return d;
    }
};

#endif
