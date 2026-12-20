// state.h  -  Quantum state (state vector) of n qubits
// A state of n qubits is a list of 2^n complex amplitudes.
// Index i in binary gives the basis state, e.g. for 2 qubits:
//   s[0] = |00>,  s[1] = |01>,  s[2] = |10>,  s[3] = |11>
// Qubit 0 is the RIGHTMOST bit of the index (same convention as gate.h).
//
// gate.h uses:  s.numQubits(),  s.size(),  s[i] (read and write)
#ifndef STATE_H
#define STATE_H

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include "complex.h"

class State {
    int n;                              // number of qubits
    std::vector<Complex> amp;           // 2^n amplitudes (vector handles memory + safe copying)

public:
    static const int MAX_QUBITS = 20;   // 2^20 amplitudes is the practical limit

    // New state starts as |00...0>  (amplitude 1 at index 0, everything else 0)
    explicit State(int numQubits) : n(numQubits) {
        if (numQubits < 1 || numQubits > MAX_QUBITS)
            throw std::invalid_argument("Number of qubits must be between 1 and " +
                                        std::to_string(MAX_QUBITS));
        amp.assign(1 << n, Complex(0, 0));
        amp[0] = Complex(1, 0);
    }

    int numQubits() const { return n; }
    int size() const { return (int)amp.size(); }          // 2^n

    // Access an amplitude (bounds-checked)
    Complex& operator[](int i) {
        if (i < 0 || i >= size()) throw std::out_of_range("State index out of range");
        return amp[i];
    }
    const Complex& operator[](int i) const {
        if (i < 0 || i >= size()) throw std::out_of_range("State index out of range");
        return amp[i];
    }

    // Probability of measuring basis state i  =  |amplitude|^2
    double probability(int i) const { return (*this)[i].normSq(); }

    // Sum of all probabilities (should always be 1)
    double totalProbability() const {
        double sum = 0;
        for (int i = 0; i < size(); i++) sum += amp[i].normSq();
        return sum;
    }

    // Go back to |00...0>
    void reset() {
        for (int i = 0; i < size(); i++) amp[i] = Complex(0, 0);
        amp[0] = Complex(1, 0);
    }

    // Binary label of basis state i, e.g. label(2) = "|10>" for 2 qubits
    std::string label(int i) const {
        std::string s;
        for (int b = n - 1; b >= 0; b--) s += (((i >> b) & 1) ? '1' : '0');
        return "|" + s + ">";
    }

    // Measure ALL qubits: pick a basis state at random using the probabilities,
    // then collapse the state to that basis state. Returns the index measured.
    // (Call srand(...) once in main.cpp for different results each run.)
    int measure() {
        double r = (double)std::rand() / RAND_MAX;
        double cumulative = 0;
        int result = size() - 1;                           // fallback for rounding error
        for (int i = 0; i < size(); i++) {
            cumulative += probability(i);
            if (r <= cumulative) { result = i; break; }
        }
        for (int i = 0; i < size(); i++) amp[i] = Complex(0, 0);
        amp[result] = Complex(1, 0);
        return result;
    }

    // Print only the non-zero amplitudes with their probabilities
    void print(std::ostream& os = std::cout) const {
        const double eps = 1e-10;
        for (int i = 0; i < size(); i++) {
            if (amp[i].normSq() > eps)
                os << "  " << label(i) << "  amplitude = " << amp[i]
                   << "   probability = " << probability(i) << "\n";
        }
    }
};

#endif
