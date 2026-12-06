#include<iostream>
#include<sstream>
#include<vector>
#include<stdexcept>
#include<gmp.h>
#include<gmpxx.h>
#include"polynomial_gmp.h"

using namespace std;

Polynomial::Polynomial(mpz_class n) {
    vector<mpz_class> * coeffs = new vector<mpz_class>({n});
    this -> coeffs = coeffs;
}

Polynomial::Polynomial(initializer_list<mpz_class> new_coeffs) {
    vector<mpz_class> * _coeffs = new vector<mpz_class>(new_coeffs);
    this -> coeffs = _coeffs;
}

Polynomial::Polynomial(vector<mpz_class> new_coeffs) {
    vector<mpz_class> * _coeffs = new vector<mpz_class>(new_coeffs);
    this -> coeffs = _coeffs;
}

Polynomial::~Polynomial() {
    delete this -> coeffs;
}

int Polynomial::deg() const {
    int deg = (this -> coeffs -> size()) - 1;
    while (deg > 0 and (*this -> coeffs)[deg] == 0) {
        deg--;
    }
    return deg;
}

void Polynomial::eliminate_zeros() {
    int sz = this -> coeffs -> size();
    while (sz > 1) {
        if ((*this -> coeffs)[sz-1] == 0) {
            this -> coeffs -> pop_back();
            sz--;
        } else {
            break;
        }
    }
}

mpz_class Polynomial::eval(mpz_class x) {
    mpz_class y(0);
    for (int i=this -> deg(); i>=0; i--) {
        y = y*x + (*this -> coeffs)[i];
    }
    return y;
}

Polynomial& Polynomial::der() {
    int deg = this -> deg();
    vector<mpz_class> q_coeffs(deg > 0 ? deg : 1);
    for (int i=0; i<deg; i++) {
        q_coeffs[i] = (*this -> coeffs)[i+1] * (i+1);
    }
    if (not deg) {
        q_coeffs[0] = 0;
    }
    Polynomial * q = new Polynomial(q_coeffs);
    return *q;
}

mpz_class& Polynomial::gcd() const {
    int this_deg = this -> deg();
    mpz_class rolling_gcd = abs((*this -> coeffs)[this_deg]);
    mpz_class* m = new mpz_class(rolling_gcd);
    mpz_class abs_coeff;
    if (this_deg > 0) {this_deg--;}
    while (this_deg >= 0) {
        if ((*this -> coeffs)[this_deg] != 0) {
            abs_coeff = abs((*this -> coeffs)[this_deg]);
            mpz_gcd(m -> get_mpz_t(), abs_coeff.get_mpz_t(), 
                rolling_gcd.get_mpz_t());
            rolling_gcd = *m;
        }
        this_deg--;
    }
    return *m;
}

mpq_class& Polynomial::proportional(const Polynomial& q) const {
    mpq_class* prop = new mpq_class(0);
    int this_deg = this -> deg();
    int q_deg = q.deg();
    // values of m, n = gcd of the collection of coeffs of this, q resp.
    mpz_class * m; mpz_class * n; 
    if (this_deg != q_deg) {
        return *prop;
    }
    m = &(this -> gcd());
    n = &(q.gcd());
    if (*m == 0 or *n == 0) {
        delete m; delete n;
        return *prop; // Still = 0 from initialization
    }
    if (((*this -> coeffs)[this_deg] < 0 and (*q.coeffs)[q_deg] > 0) or 
            ((*this -> coeffs)[this_deg] > 0 and (*q.coeffs)[q_deg] < 0)) {
        *n *= -1;
    }
    for (int i=0; i< this_deg; i++) {
        if (((*this -> coeffs)[i] / *m) != ((*q.coeffs)[i] / *n)) {
        delete m; delete n;
            return *prop;
        }
    }
    *prop = mpq_class(*n, *m);
    delete m; delete n;
    return *prop;
}

ostream& operator<< (ostream& os, const Polynomial& p) {
    bool first = true;
    for (int i=p.deg(); i>=0; i--) {
        if ((*p.coeffs)[i] != 0) {
            if (not first) {
                os << " + ";
            } else {
                first = false;
            }
            if ((*p.coeffs)[i] == -1 and i > 0) {
                os << "-";
            } else if ((*p.coeffs)[i] != 1 or i == 0) {
                os << (*p.coeffs)[i];
            }  
            if (i > 0) {
                os << "x";
                if (i > 1) {
                    os << "^" << i;
                }
            }
        }
    }
    if (p.deg() == 0 and (*p.coeffs)[0] == 0) {
        os << "0";
    }
    return os;
}

bool operator== (const Polynomial& p, const mpz_class& n) {
    Polynomial q = Polynomial(n);
    return *(p.coeffs) == *(q.coeffs);
}

bool operator== (const mpz_class& n, const Polynomial& p) {
    return p == n;
}

bool operator== (const Polynomial& p, const Polynomial& q) {
    return *(p.coeffs) == *(q.coeffs);
}

bool operator!= (const Polynomial& p, const mpz_class& n) {
    Polynomial q = Polynomial(n);
    return *(p.coeffs) != *(q.coeffs);
}

bool operator!= (const mpz_class& n, const Polynomial& p) {
    Polynomial q = Polynomial(n);
    return *(p.coeffs) != *(q.coeffs);
}

bool operator!= (const Polynomial& p, const Polynomial& q) {
    return not(p == q);
}

Polynomial& operator+ (const Polynomial& p, const mpz_class& n) {
    vector<mpz_class> r_coeffs(p.deg() + 1);
    Polynomial * r = new Polynomial(r_coeffs);
    for (int i=1; i<p.deg() + 1; i++) {
        (*r -> coeffs)[i] = (*p.coeffs)[i];
    }
    (*r -> coeffs)[0] = (*p.coeffs)[0] + n;
    return *r;
}

Polynomial& operator+ (const mpz_class& n, const Polynomial& p) {
    return p + n;
}

Polynomial& operator+ (const Polynomial& p, const Polynomial& q) {
    int p_deg = p.deg(), q_deg = q.deg(), r_deg = p_deg > q_deg ? p_deg : q_deg;
    vector<mpz_class> r_coeffs(r_deg + 1);
    Polynomial * r = new Polynomial(r_coeffs);
    for (int i=0; i<r_deg + 1; i++) {
        if (i > p_deg) {
            (*r -> coeffs)[i] = (*q.coeffs)[i];
        } else if (i > q_deg) {
            (*r -> coeffs)[i] = (*p.coeffs)[i];
        } else {
            (*r -> coeffs)[i] = (*p.coeffs)[i] + (*q.coeffs)[i];
        }
    }
    r -> eliminate_zeros();
    return *r;
}

Polynomial& operator- (const Polynomial& p, const mpz_class& n) {
    return p + (-n);
}

Polynomial& operator- (const mpz_class& n, const Polynomial& p) {
    Polynomial q = Polynomial(n);
    return q - p;
}

Polynomial& operator- (const Polynomial& p, const Polynomial& q) {
    int p_deg = p.deg(), q_deg = q.deg(), r_deg = p_deg > q_deg ? p_deg : q_deg;
    vector<mpz_class> r_coeffs(r_deg + 1);
    Polynomial * r = new Polynomial(r_coeffs);
    for (int i=0; i<r_deg + 1; i++) {
        if (i > p_deg) {
            (*r -> coeffs)[i] = -(*q.coeffs)[i];
        } else if (i > q_deg) {
            (*r -> coeffs)[i] = (*p.coeffs)[i];
        } else {
            (*r -> coeffs)[i] = (*p.coeffs)[i] - (*q.coeffs)[i];
        }
    }
    r -> eliminate_zeros();
    return *r;
}

Polynomial& operator* (const Polynomial& p, const mpz_class& n) {
    vector<mpz_class> r_coeffs(p.deg() + 1);
    for (int i=0; i<p.deg() + 1; i++) {
        r_coeffs[i] = n * (*p.coeffs)[i];
    }
    Polynomial * r = new Polynomial(r_coeffs);
    r -> eliminate_zeros();
    return *r;
}

Polynomial& operator* (const mpz_class& n, const Polynomial& p) {
    return p * n;
}

Polynomial& operator* (const Polynomial& p, const Polynomial& q) {
    int p_deg = p.deg(), q_deg = q.deg(), r_deg = p_deg + q_deg;
    vector<mpz_class> r_coeffs(r_deg + 1);
    Polynomial * r = new Polynomial(r_coeffs);
    for (int i=0; i<r_deg + 1; i++) {
        (*r -> coeffs)[i] == 0;
    }
    for (int i=0; i<p_deg + 1; i++) {
        for (int j=0; j<q_deg + 1; j++) {
            (*r -> coeffs)[i+j] += (*p.coeffs)[i] * (*q.coeffs)[j];
        }
    }
    r -> eliminate_zeros();
    return *r;
}

Polynomial& operator/ (const Polynomial& p, const mpz_class n) {
    vector<mpz_class> r_coeffs(p.deg() + 1);
    Polynomial * r = new Polynomial(r_coeffs);
    for (int i=0; i<p.deg() + 1; i++) {
        if ((*p.coeffs)[i] % n == 0) {
            (*r -> coeffs)[i] = (*p.coeffs)[i] / n;
        } else {
            delete r;
            r = new Polynomial();
            break;
        }
    }
    return *r;
}

Polynomial& operator/ (const Polynomial& p, const Polynomial& q) {
    if (q.deg() > 0) {
        stringstream t;
        t << "Division by polynomial with deg > 0 not implemented." << endl;
        throw runtime_error(t.str());
    }
    return p / (*q.coeffs)[0];
}

Polynomial& operator/ (const mpz_class& n, const Polynomial& p) {
    Polynomial * r = new Polynomial();
    if ((p.deg() > 0) or (n % (*p.coeffs)[0] != 0)) {
        stringstream t;
        t << "Division by polynomial with deg > 0 not implemented." << endl;
        throw runtime_error(t.str());
    }
    (*r -> coeffs)[0] = n / (*p.coeffs)[0];
    return *r;
}

int main() {
    int testing_total = 0;

    cout << "Testing constructor and << overload:" << endl;
    Polynomial p_0 = Polynomial();
    Polynomial p_1 = Polynomial(1);
    Polynomial p_2 = Polynomial({1, 1});
    Polynomial p_3 = Polynomial({-1, -1});
    Polynomial p_4 = Polynomial({-6, 5, -4, 3, -2, 1});
    vector<mpz_class> p_5_coeffs = {0, 0, 0, 0, 0, 1};
    Polynomial p_5 = Polynomial(p_5_coeffs);

    cout << "p_0 = " << p_0 << endl;
    cout << "p_1 = " << p_1 << endl;
    cout << "p_2 = " << p_2 << endl;
    cout << "p_3 = " << p_3 << endl;
    cout << "p_4 = " << p_4 << endl;
    cout << "p_5 = " << p_5 << endl;
    
    cout << endl << "Testing .deg():" << endl;
    cout << "p_0.deg()= " << p_0.deg() << endl;
    testing_total += not (p_0.deg() == 0);
    cout << "p_1.deg()= " << p_1.deg() << endl;
    testing_total += not (p_1.deg() == 0);
    cout << "p_2.deg()= " << p_2.deg() << endl;
    testing_total += not (p_2.deg() == 1);
    cout << "p_3.deg()= " << p_3.deg() << endl;
    testing_total += not (p_3.deg() == 1);
    cout << "p_4.deg()= " << p_4.deg() << endl;
    testing_total += not (p_4.deg() == 5);
    cout << "p_5.deg()= " << p_5.deg() << endl;
    testing_total += not (p_5.deg() == 5);
    if (testing_total > 0) {cout << "!!! Failed Tests: " << testing_total 
        << endl;}

    cout << endl << "Testing .eliminate_zeros():" << endl;
    Polynomial p = Polynomial({1, 0, 1, 0, 0, 0, 0, 0});
    p.eliminate_zeros();
    cout << "p: " << p << ", p.deg(): " << p.deg() << ", coeffs -> size(): " 
        << p.coeffs -> size() << endl;
    testing_total += not (p.deg() == 2);
    testing_total += not (p.coeffs -> size() == 3);
    if (testing_total > 0) {cout << "!!! Failed Tests: " << testing_total 
        << endl;}

    cout << endl << "Testing .eval():" << endl;
    cout << "p_0(0) = " << p_0.eval(0) << endl;
    testing_total += not (p_0.eval(0) == 0);
    cout << "p_0(1) = " << p_0.eval(1) << endl;
    testing_total += not (p_0.eval(1) == 0);
    cout << "p_0(-1) = " << p_0.eval(-1) << endl;
    testing_total += not (p_0.eval(-1) == 0);
    cout << "p_4(0) = " << p_4.eval(0) << endl;
    testing_total += not (p_4.eval(0) == -6);
    cout << "p_4(1) = " << p_4.eval(1) << endl;
    testing_total += not (p_4.eval(1) == -3);
    cout << "p_4(-1) = " << p_4.eval(-1) << endl;
    testing_total += not (p_4.eval(-1) == -21);
    if (testing_total > 0) {cout << "!!! Failed Tests: " << testing_total 
        << endl;}

    // Some tests require == operator for Polynomial
    cout << endl << "Testing .der():" << endl;
    cout << "p_0'(x) = " << p_0.der() << endl;
    testing_total += not (p_0.der() == 0);
    cout << "p_1'(x) = " << p_1.der() << endl;
    testing_total += not (p_1.der() == 0);
    cout << "p_2'(x) = " << p_2.der() << endl;
    testing_total += not (p_2.der() == 1);
    cout << "p_3'(x) = " << p_3.der() << endl;
    testing_total += not (p_3.der() == -1);
    cout << "p_4'(x) = " << p_4.der() << endl;
    testing_total += not (p_4.der() == Polynomial({5, -8, 9, -8, 5}));
    cout << "p_5'(x) = " << p_5.der() << endl;
    testing_total += not (p_5.der() == Polynomial({0, 0, 0, 0, 5}));
    if (testing_total > 0) {cout << "!!! Failed Tests: " << testing_total 
        << endl;}

    cout << endl << "Testing gcd():" << endl;
    cout << "p_0.gcd(): " << p_0.gcd() << endl;
    testing_total += not (p_0.gcd() == 0);
    cout << "p_1.gcd(): " << p_1.gcd() << endl;
    testing_total += not (p_1.gcd() == 1);
    cout << "p_2.gcd(): " << p_2.gcd() << endl;
    testing_total += not (p_2.gcd() == 1);
    cout << "p_3.gcd(): " << p_3.gcd() << endl;
    testing_total += not (p_3.gcd() == 1);
    cout << "p_4.gcd(): " << p_4.gcd() << endl;
    testing_total += not (p_4.gcd() == 1);
    cout << "p_5.gcd(): " << p_5.gcd() << endl;
    testing_total += not (p_5.gcd() == 1);
    p.coeffs -> clear();
    p.coeffs -> push_back(126);
    p.coeffs -> push_back(-234);
    p.coeffs -> push_back(0);
    p.coeffs -> push_back(81);
    cout << "p: " << p << ", p.gcd(): " << p.gcd() << endl;
    testing_total += not (p.gcd() == 9);
    Polynomial q({-84, 156, 0, -54});
    cout << "q: " << q << ", q.gcd(): " << q.gcd() << endl;
    testing_total += not (q.gcd() == 6);
    if (testing_total > 0) {cout << "!!! Failed Tests: " << testing_total 
        << endl;}

    cout << endl << "Testing .proportional():" << endl;
    cout << "p_0.proportional(p_1) = " << p_0.proportional(p_1) << endl;
    testing_total += not (p_0.proportional(p_1) == 0);
    cout << "p_0.proportional(p_2) = " << p_0.proportional(p_2) << endl;
    testing_total += not (p_0.proportional(p_1) == 0);
    cout << "p_1.proportional(p_2) = " << p_1.proportional(p_2) << endl;
    testing_total += not (p_1.proportional(p_2) == 0);
    cout << "p_2.proportional(p_3) = " << p_2.proportional(p_3) << endl;
    testing_total += not (p_2.proportional(p_3) == -1);
    cout << "p: " << p << ", q: " << q << endl;
    cout << "p.proportional(q) = " << p.proportional(q) << endl;
    testing_total += not (p.proportional(q) == mpq_class(-6, 9));
    if (testing_total > 0) {cout << "!!! Failed Tests: " << testing_total 
        << endl;}

    cout << endl << "Testing ==:" << endl;
    cout << "Should all be true:" << endl;
    cout << "p_0 == 0: " << (p_0 == 0) << endl;
    testing_total += not (p_0 == 0);
    cout << "p_1 == 1: " << (p_1 == 1) << endl;
    testing_total += not (p_1 == 1);
    cout << "p_1 == mpz_class(1): " << (p_1 == mpz_class(1)) << endl;
    testing_total += not (p_1 == mpz_class(1));
    cout << "0 == p_0: " << (0 == p_0) << endl;
    testing_total += not (0 == p_0);
    cout << "1 == p_1: " << (1 == p_1) << endl;
    testing_total += not (1 == p_1);
    cout << "mpz_class(1) == p_1: " << (mpz_class(1) == p_1) << endl;
    testing_total += not (mpz_class(1) == p_1);
    p.coeffs -> clear();
    p.coeffs -> push_back(1);
    p.coeffs -> push_back(1);
    cout << "p: " << p << ", p_2 == p: " << (p_2 == p) << endl;
    testing_total += not (p_2 == p);
    cout << "Should all be false:" << endl;
    cout << "p_1 == 0: " << (p_1 == 0) << endl;
    testing_total += (p_1 == 0);
    cout << "0 == p_1: " << (0 == p_1) << endl;
    testing_total += (0 == p_1);
    cout << "p_2 == p_3: " << (p_2 == p_3) << endl;
    testing_total += (p_2 == p_3);
    if (testing_total > 0) {cout << "!!! Failed Tests: " << testing_total 
        << endl;}

    cout << endl << "Testing !=:" << endl;
    cout << "Should all be false:" << endl;
    cout << "p_0 != 0: " << (p_0 != 0) << endl;
    testing_total += (p_0 != 0);
    cout << "p_1 != 1: " << (p_1 != 1) << endl;
    testing_total += (p_1 != 1);
    cout << "p_1 != mpz_class(1): " << (p_1 != mpz_class(1)) << endl;
    testing_total += (p_1 != mpz_class(1));
    cout << "0 != p_0: " << (0 != p_0) << endl;
    testing_total += (0 != p_0);
    cout << "1 != p_1: " << (1 != p_1) << endl;
    testing_total += (1 != p_1);
    cout << "mpz_class(1) != p_1: " << (mpz_class(1) != p_1) << endl;
    testing_total += (mpz_class(1) != p_1);
    cout << "p: " << p << ", p_2 != p: " << (p_2 != p) << endl;
    testing_total += (p_2 != p);
    cout << "Should all be true:" << endl;
    cout << "p_1 != 0: " << (p_1 != 0) << endl;
    testing_total += not (p_1 != 0);
    cout << "0 != p_1: " << (0 != p_1) << endl;
    testing_total += not (0 != p_1);
    cout << "p_2 != p_3: " << (p_2 != p_3) << endl;
    testing_total += not (p_2 != p_3);
    if (testing_total > 0) {cout << "!!! Failed Tests: " << testing_total 
        << endl;}

    cout << endl << "Testing +:" << endl;
    cout << "p_0 + 0 = " << p_0 + 0 << endl;
    testing_total += not (p_0 + 0 == 0);
    cout << "0 + p_0 = " << 0 + p_0 << endl;
    testing_total += not (0 + p_0 == 0);
    cout << "p_0 + p_0 = " << p_0 + p_0 << endl;
    testing_total += not (p_0 + p_0 == 0);
    cout << "p_0 + 5 = " << p_0 + 5 << endl;
    testing_total += not (p_0 + 5 == 5);
    cout << "5 + p_0 = " << 5 + p_0 << endl;
    testing_total += not (5 + p_0 == 5);
    cout << "p_0 + p_1 = " << p_0 + p_1 << endl;
    testing_total += not (p_0 + p_1 == 1);
    cout << "p_0 + p_5 = " << p_0 + p_5 << endl;
    testing_total += not (p_0 + p_5 == p_5);
    cout << "p_2 + p_3 = " << p_2 + p_3 << endl;
    testing_total += not (p_2 + p_3 == 0);
    if (testing_total > 0) {cout << "!!! Failed Tests: " << testing_total 
        << endl;}

    cout << endl << "Testing -:" << endl;
    cout << "p_0 - 0 = " << p_0 - 0 << endl;
    testing_total += not (p_0 - 0 == 0);
    cout << "0 - p_0 = " << 0 - p_0 << endl;
    testing_total += not (0 - p_0 == 0);
    cout << "p_0 - p_0 = " << p_0 - p_0 << endl;
    testing_total += not (p_0 - p_0 == 0);
    cout << "p_0 - 5 = " << p_0 - 5 << endl;
    testing_total += not (p_0 - 5 == -5);
    cout << "5 - p_0 = " << 5 - p_0 << endl;
    testing_total += not (5 - p_0 == 5);
    cout << "p_0 - p_1 = " << p_0 - p_1 << endl;
    testing_total += not (p_0 - p_1 == -1);
    cout << "p_0 - p_5 = " << p_0 - p_5 << endl;
    p.coeffs -> clear();
    for (int i=0; i<5; i++) {p.coeffs -> push_back(0);}
    p.coeffs -> push_back(-1);
    testing_total += not (p_0 - p_5 == p);
    cout << "p_2 - p_3 = " << p_2 - p_3 << endl;
    p.coeffs -> clear();
    p.coeffs -> push_back(2);
    p.coeffs -> push_back(2);
    testing_total += not (p_2 - p_3 == p);
    if (testing_total > 0) {cout << "!!! Failed Tests: " << testing_total 
        << endl;}
    
    cout << endl << "Testing *:" << endl;
    cout << "p_5 * 0 = " << p_5 * 0 << endl;
    testing_total += not (p_5 * 0 == 0);
    cout << "0 * p_5 = " << 0 * p_5 << endl;
    testing_total += not (0 * p_5 == 0);
    cout << "p_0 * 5 = " << p_0 * 5 << endl;
    testing_total += not (p_0 * 5 == 0);
    cout << "5 * p_0 = " << 5 * p_0 << endl;
    testing_total += not (5 * p_0 == 0);
    cout << "p_1 * 5 = " << p_1 * 5 << endl;
    testing_total += not (p_1 * 5 == 5);
    cout << "5 * p_1 = " << 5 * p_1 << endl;
    testing_total += not (5 * p_1 == 5);
    p.coeffs -> clear();
    p.coeffs -> push_back(5);
    p.coeffs -> push_back(5);
    cout << "p_2 * 5 = " << p_2 * 5 << endl;
    testing_total += not (p_2 * 5 == p);
    cout << "5 * p_2 = " << 5 * p_2 << endl;
    testing_total += not (5 * p_2 == p);
    p.coeffs -> clear();
    p.coeffs -> push_back(36);
    p.coeffs -> push_back(-60);
    p.coeffs -> push_back(73);
    p.coeffs -> push_back(-76);
    p.coeffs -> push_back(70);
    p.coeffs -> push_back(-56);
    p.coeffs -> push_back(35);
    p.coeffs -> push_back(-20);
    p.coeffs -> push_back(10);
    p.coeffs -> push_back(-4);
    p.coeffs -> push_back(1);
    cout << "p_4 * p_4 = " << p_4 * p_4 << endl;
    testing_total += not (p_4 * p_4 == p);
    if (testing_total > 0) {cout << "!!! Failed Tests: " << testing_total 
        << endl;}

    cout << endl << "Testing /:" << endl;
    p.coeffs -> clear();
    p.coeffs -> push_back(126);
    p.coeffs -> push_back(-234);
    p.coeffs -> push_back(0);
    p.coeffs -> push_back(81);
    q.coeffs -> clear();
    q.coeffs -> push_back(14);
    q.coeffs -> push_back(-26);
    q.coeffs -> push_back(0);
    q.coeffs -> push_back(9);
    cout << "p: " << p << ", p/9: " << p/9 << endl;
    testing_total += not (p/9 == q);
    cout << "Polynomial(111)/3: " << Polynomial(111)/3 << endl;
    testing_total += not (Polynomial(111)/3 == 37);
    cout << "111/Polynomial(3): " << 111/Polynomial(3) << endl;
    testing_total += not (111/Polynomial(3) == 37);
    // If den does not divide num, just return 0.
    cout << "Polynomial(101)/3: " << Polynomial(101)/3 << endl;
    testing_total += not (Polynomial(101)/3 == 0);
    cout << "101/Polynomial(3): " << 101/Polynomial(3) << endl;
    testing_total += not (101/Polynomial(3) == 0);
    // The next four should all crash
    // cout << "1/Polynomial(0): " << 1/Polynomial(0) << endl;
    // cout << "Polynomial(1)/0: " << Polynomial(1)/0 << endl;
    // cout << 1 / p_2 << endl;
    // cout << p_2 / p_2 << endl;
    if (testing_total > 0) {cout << "!!! Failed Tests: " << testing_total 
        << endl;}

    cout << endl <<  "Testing destructor" << endl;
    // These loops took 20-25 seconds to run on the desktop and did not 
    //  show any increse in memory usage.  That time is without -Ofast and
    //  -ffast-math.  Those cut the time by ~3x.
    Polynomial * q_ptr = new Polynomial({5,4,3,2,1});
    for (int i=0; i<1e+8; i++) {
        delete q_ptr;
        q_ptr = new Polynomial({5,4,3,2,1});
    }
    cout << "." << flush;
    Polynomial * p_ptr;
    for (int i=0; i<4e+7; i++) {
        p_ptr = &(p_2 + p_2);
        delete p_ptr;
    }
    cout << "." << flush;
    for (int i=0; i<4e+7; i++) {
        p_ptr = &(p_2 - p_3);
        delete p_ptr;
    }
    cout << "." << flush;
    for (int i=0; i<1.5e+7; i++) {
        p_ptr = &(p_2 * p_2);
        delete p_ptr;
    }
    cout << "." << flush;
    Polynomial num = Polynomial({111, 123, 57, 78, 234, 252});
    for (int i=0; i<2e+7; i++) {
        p_ptr = &(num / 3);
        delete p_ptr;
    }
    cout << "." << flush;
    for (int i=0; i<5e+7; i++) {
        p_ptr = new Polynomial({5, 4, 3, 2, 1});
        p_ptr -> eval(0);
        delete p_ptr;
    }
    cout << "." << flush;
    // Same double dealloc problem with *p_ptr = q.der();
    for (int i=0; i<4e+7; i++) {
        p_ptr = &(p_5.der());
        delete p_ptr;
    }
    cout << "." << flush;
    mpz_class * g = new mpz_class();
    p_ptr = new Polynomial({111, 123, 57, 78, 234, 252});
    for (int i=0; i<1.5e+8; i++) {
        g = &(p_ptr -> gcd());
        delete g;
    }
    cout << "." << flush;
    mpq_class * prop;
    for (int i=0; i<1.5e+7; i++) {
        p_ptr = new Polynomial({111, 123, 57, 78, 234, 252});
        q_ptr = new Polynomial({37, 41, 19, 26, 78, 84});
        prop = &(p_ptr -> proportional(*q_ptr));
        delete p_ptr;
        delete q_ptr;
        delete prop;
    }
    cout << "." << flush;
    if (testing_total == 0) {cout << endl << "ALL TESTS PASS!" << endl;}
    else {cout << testing_total << " tests failed." << endl; }
}