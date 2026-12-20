
// complex.h  -  Complex number class (operator overloading)
// Amplitudes of a quantum state are complex numbers: a + b*i
// gate.h needs:  Complex + Complex,  Complex - Complex,  Complex * double
#ifndef COMPLEX_H
#define COMPLEX_H
 
#include <cmath>
#include <iostream>
 
class Complex {
    double re, im;                                   // real and imaginary parts
public:
    // Constructors (default = 0 + 0i)
    Complex(double r = 0.0, double i = 0.0) : re(r), im(i) {}
 
    // Getters
    double real() const { return re; }
    double imag() const { return im; }
 
    // |z|^2 = re^2 + im^2  -> this is the PROBABILITY of a basis state
    double normSq() const { return re * re + im * im; }
 
    // |z|
    double magnitude() const { return std::sqrt(normSq()); }
 
    // Complex conjugate: a + bi -> a - bi
    Complex conj() const { return Complex(re, -im); }
 
    // ---- operator overloading ----
    Complex operator+(const Complex& o) const { return Complex(re + o.re, im + o.im); }
    Complex operator-(const Complex& o) const { return Complex(re - o.re, im - o.im); }
 
    // (a+bi)(c+di) = (ac - bd) + (ad + bc)i
    Complex operator*(const Complex& o) const {
        return Complex(re * o.re - im * o.im, re * o.im + im * o.re);
    }
 
    // scaling by a real number (used by the Hadamard gate: (a+b) * 1/sqrt2)
    Complex operator*(double k) const { return Complex(re * k, im * k); }
 
    Complex& operator+=(const Complex& o) { re += o.re; im += o.im; return *this; }
    Complex& operator-=(const Complex& o) { re -= o.re; im -= o.im; return *this; }
 
    bool operator==(const Complex& o) const { return re == o.re && im == o.im; }
    bool operator!=(const Complex& o) const { return !(*this == o); }
 
    // double * Complex  (so  0.5 * z  also works)
    friend Complex operator*(double k, const Complex& z) { return z * k; }
 
    // Printing: 0.7071+0i
    friend std::ostream& operator<<(std::ostream& os, const Complex& z) {
        os << z.re;
        if (z.im >= 0) os << "+";
        os << z.im << "i";
        return os;
    }
};
 
#endif
// complex.h  -  Complex number class (operator overloading)
// Amplitudes of a quantum state are complex numbers: a + b*i
// gate.h needs:  Complex + Complex,  Complex - Complex,  Complex * double
#ifndef COMPLEX_H
#define COMPLEX_H
 
#include <cmath>
#include <iostream>
 
class Complex {
    double re, im;                                   // real and imaginary parts
public:
    // Constructors (default = 0 + 0i)
    Complex(double r = 0.0, double i = 0.0) : re(r), im(i) {}
 
    // Getters
    double real() const { return re; }
    double imag() const { return im; }
 
    // |z|^2 = re^2 + im^2  -> this is the PROBABILITY of a basis state
    double normSq() const { return re * re + im * im; }
 
    // |z|
    double magnitude() const { return std::sqrt(normSq()); }
 
    // Complex conjugate: a + bi -> a - bi
    Complex conj() const { return Complex(re, -im); }
 
    // ---- operator overloading ----
    Complex operator+(const Complex& o) const { return Complex(re + o.re, im + o.im); }
    Complex operator-(const Complex& o) const { return Complex(re - o.re, im - o.im); }
 
    // (a+bi)(c+di) = (ac - bd) + (ad + bc)i
    Complex operator*(const Complex& o) const {
        return Complex(re * o.re - im * o.im, re * o.im + im * o.re);
    }
 
    // scaling by a real number (used by the Hadamard gate: (a+b) * 1/sqrt2)
    Complex operator*(double k) const { return Complex(re * k, im * k); }
 
    Complex& operator+=(const Complex& o) { re += o.re; im += o.im; return *this; }
    Complex& operator-=(const Complex& o) { re -= o.re; im -= o.im; return *this; }
 
    bool operator==(const Complex& o) const { return re == o.re && im == o.im; }
    bool operator!=(const Complex& o) const { return !(*this == o); }
 
    // double * Complex  (so  0.5 * z  also works)
    friend Complex operator*(double k, const Complex& z) { return z * k; }
 
    // Printing: 0.7071+0i
    friend std::ostream& operator<<(std::ostream& os, const Complex& z) {
        os << z.re;
        if (z.im >= 0) os << "+";
        os << z.im << "i";
        return os;
    }
};
 
#endif