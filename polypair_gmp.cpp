#include<iostream>
#include<sstream>
#include<algorithm>
#include<stdexcept>
#include<gmpxx.h>
#include"polypair_gmp.h"
#include"polynomial_gmp.h"

using namespace std;

PolyPair::PolyPair(const mpz_class& m, const mpz_class& n) {
    if ((m == 0) or (n == 0)) {
        this -> a = new Polynomial();
        this -> b = new Polynomial();
    } else {
        this -> a = new Polynomial(m);
        this -> b = new Polynomial(n);
    }
}

PolyPair::PolyPair(const mpz_class& n, const Polynomial& new_b) {
    Polynomial * q = new Polynomial(n);
    this -> a = q;
    if (n != 0) {
        this -> b = new Polynomial(*(new_b.coeffs));
        this -> b -> eliminate_zeros();
        if (*(this -> b )== Polynomial()) {
            this -> a = new Polynomial();
        }
    } else {
        this -> b = new Polynomial();
    }
}

PolyPair::PolyPair(const Polynomial& new_a, const mpz_class& n) {
    Polynomial * q = new Polynomial(n);
    this -> b = q;
    if (n != 0) {
        this -> a = new Polynomial(*(new_a.coeffs));
        this -> a -> eliminate_zeros();
        if (*(this -> a) == Polynomial()) {
            this -> b = new Polynomial();
        }
    } else {
        this -> a = new Polynomial();
    }
}

PolyPair::PolyPair(const Polynomial& new_a, const Polynomial& new_b) {
    this -> a = new Polynomial(*(new_a.coeffs));
    this -> b = new Polynomial(*(new_b.coeffs));
    Polynomial zero = Polynomial();
    if (*(this -> a) == zero) {
        this -> b = new Polynomial();
    } else if (*(this -> b) == zero) {
        this -> a = new Polynomial();
    } else {
        this -> a -> eliminate_zeros();
        this -> b -> eliminate_zeros();
    }
}

PolyPair::~PolyPair() {
    delete this -> a;
    delete this -> b;
}

bool PolyPair::common_factor(const PolyPair& qq) const {
    if ((this -> a -> deg() == 0) and (qq.a -> deg() == 0)) {
        return true;
    }
    if ((this -> b -> deg() == 0) and (qq.b -> deg() == 0)) {
        return true;
    }
    mpq_class * q_ptr = &(this -> a -> proportional(*(qq.a)));
    if (*q_ptr) {
        delete q_ptr;
        return true;
    }
    delete q_ptr;
    q_ptr = &(this -> b -> proportional(*(qq.b)));
    if (*q_ptr) {
        delete q_ptr;
        return true;
    }
    delete q_ptr;
    return false;
}

bool PolyPair::common_factor(const Polynomial& q) const {
    if (this -> b -> deg() == 0) {
        return true;
    }
    if (q.deg() == 0) {
        return this -> common_factor((*q.coeffs)[0]);
    }
    return false;
}

bool PolyPair::common_factor(const mpz_class& n) const {
    if ((this -> a -> deg() == 0) or (this -> b -> deg() == 0)) {
        return true;
    }
    return false;
}

mpz_class PolyPair::eval(mpz_class n) {
    if (n == 0) {
        return ((this -> a) -> eval(n)) * ((this -> b) -> eval(n));
    }
    string s = "Can only evaluate PolyPair at n=0.";
    throw runtime_error(s);
}

bool operator== (const PolyPair& pp, const mpz_class& n) {
    if (pp.a -> deg() > 0 or pp.b -> deg() > 0) {
        return false;
    }
    // We know both are degree zero now
    if (((*(pp.a -> coeffs))[0])*((*(pp.b -> coeffs))[0]) == n) {
        return true;
    }
    return false;
}

bool operator== (const mpz_class& n, const PolyPair& pp) {
    return pp == n;
}

bool operator== (const PolyPair& pp, const Polynomial& p) {
    Polynomial * q;
    q = &(*pp.a * *pp.b);
    if (pp.b -> deg() == 0 and *q == p) {
        delete q;
        return true;
    }
    delete q;
    return false;
}

bool operator== (const Polynomial& p, const PolyPair& pp) {
    return pp == p;
}

bool operator== (const PolyPair& pp, const PolyPair& qq) {
    if ((pp.a -> deg() != qq.a -> deg()) or (pp.b -> deg() != qq.b -> deg())) {
        return false;
    }
    if ((*pp.a == *qq.a) and (*pp.b == *qq.b)) {
        return true;
    }
    // Check all ways that one or more polynomials are zero.
    const Polynomial zero = Polynomial();
    if ((*pp.a == zero) and ((*qq.a != zero) and (*qq.b != zero))) {
        return false;
    }
    if ((*pp.b == zero) and ((*qq.a != zero) and (*qq.b != zero))) {
        return false;
    }
    if ((*qq.a == zero) and ((*pp.a != zero) and (*pp.b != zero))) {
        return false;
    }
    if ((*qq.b == zero) and ((*pp.a != zero) and (*pp.b != zero))) {
        return false;
    }
    if (((*pp.a == zero) or (*pp.b == zero)) and 
            ((*qq.a == zero) or (*qq.b == zero))) {
        return true;
    }
    // Now we know all four polynomials are nonzero.
    // Gotta check for proportional cases, e.g. (2x)(3L) == (6x)(L)
    // I'm surprised but, e.g. mpq_class(3,3) == 1 comes up false.
    // Also (factor_a * factor_b).get_num() fails.  In general, gotta do
    //  the arithmetic operation as a separate step from anything else.
    mpq_class * fa_ptr = &(pp.a -> proportional(*qq.a));
    mpq_class factor_a = *fa_ptr;
    mpq_class * fb_ptr = &(pp.b -> proportional(*qq.b));
    mpq_class factor_b = *fb_ptr;
    mpq_class prod = factor_a * factor_b;
    // The multiplication and division each create a new instance that needs
    //  to be deallocated.
    Polynomial * a_0 = &(*pp.a * factor_a.get_num());
    Polynomial * a = &(*a_0/factor_a.get_den());
    delete a_0;
    Polynomial * b_0 = &(*pp.b * factor_b.get_num());
    Polynomial * b = &(*b_0/factor_b.get_den());
    delete b_0;
    bool result = false;
    if ((*a == *qq.a) and (*b == *qq.b) 
            and (prod.get_num() == prod.get_den())) {
        result = true;
    }
    delete fa_ptr;
    delete fb_ptr;
    delete a;
    delete b;
    return result;
}

bool operator!= (const PolyPair& pp, const mpz_class& n) {
    return not(pp == n);
}

bool operator!= (const mpz_class& n, const PolyPair& pp) {
    return not(n == pp);
}

bool operator!= (const PolyPair& pp, const Polynomial& p) {
    return not(pp == p);
}

bool operator!= (const Polynomial& p, const PolyPair& pp) {
    return not(p == pp);
}

bool operator!= (const PolyPair& pp, const PolyPair& qq) {
    return not(pp == qq);
}

PolyPair& operator+ (const PolyPair& pp, const mpz_class& n) {
    if (not (pp.common_factor(n))) {
        stringstream t;
        t << "Can't add " << pp << " and " << n << endl;
        throw runtime_error(t.str());
    }
    // So either pp.a -> deg() = 0 or pp.b -> deg() = 0.
    PolyPair * qq = new PolyPair();
    Polynomial * p = &(*pp.a * *pp.b);
    if (pp.b -> deg() == 0) {
        delete qq -> b;
        qq -> b = new Polynomial(1);
        delete qq -> a;
        qq -> a = &(*p + n);
        qq -> a -> eliminate_zeros();
        if (*(qq -> a) == 0) {
            delete qq -> b;
            qq -> b = new Polynomial(0);
        }
        delete p;
        return *qq;
    }
    delete qq -> a;
    qq -> a = new Polynomial(1);
    delete qq -> b;
    qq -> b = &(*p + n);
    qq -> b -> eliminate_zeros();
    // I"m pretty sure this is unnecessary because we can only get 0 if
    //  pp -> b -> deg() was 0 so we wouldn't get this far.
    if (*(qq -> b) == 0) {
        delete qq -> a;
        qq -> a = new Polynomial(0);
    }
    delete p;
    return *qq;
}

PolyPair& operator+ (const mpz_class& n, const PolyPair& pp) {
    return pp + n;
}

PolyPair& operator+ (const PolyPair& pp, const Polynomial& p) {
    if (not (pp.common_factor(p))) {
        stringstream t;
        t << "Can't add " << pp << " and " << p << endl;
        throw runtime_error(t.str());
    }
    // So we know pp.b -> deg() = 0
    PolyPair * qq = new PolyPair();
    delete qq -> b;
    qq -> b = new Polynomial(1);
    Polynomial * q = &(*pp.a * *pp.b);
    delete qq -> a;
    qq -> a = &(*q + p);
    delete q;
    qq -> b -> eliminate_zeros();
    if (*(qq -> a) == 0) {
        delete qq -> b;
        qq -> b = new Polynomial(0);
    }
    return *qq;
}

PolyPair& operator+ (const Polynomial& p, const PolyPair& pp) {
    return pp + p;
}

PolyPair& operator+ (const PolyPair& pp, const PolyPair& qq) {
    if (not (pp.common_factor(qq))) {
        stringstream t;
        t << "Can't add " << pp << " and " << qq << endl;
        throw runtime_error(t.str());
    }
    PolyPair * result = new PolyPair();
    Polynomial * p = &(*pp.a * *pp.b);
    Polynomial * q = &(*qq.a * *qq.b);
    Polynomial * s = &(*p + *q);
    delete p;
    delete q;
    delete result -> a;
    delete result -> b;
    if ((pp.a -> deg() == 0) and (qq.a -> deg() == 0)) {
        result -> a = new Polynomial(1);
        result -> b = s;
    } else if ((pp.b -> deg() == 0) and (qq.b -> deg() == 0)) {
        result -> b = new Polynomial(1);
        result -> a = s;
    } else {
        mpq_class * pr_ptr = &(pp.a -> proportional(*qq.a));
        mpq_class prop = *pr_ptr;
        if (prop.get_num()) {
            // pp.a/prop.get_den() should be same as qq.a/prop_get_num()
            p = &(*pp.a/prop.get_den());
            result -> a = p;
            p = &(prop.get_den()*(*pp.b));
            q = &(prop.get_num()*(*qq.b));
            delete s;
            s = &(*p + *q);
            result -> b = s;
            delete p;
            delete q;
        } else {
            delete pr_ptr;
            pr_ptr = &(pp.b -> proportional(*qq.b));
            prop = *pr_ptr;
            // pp.b/prop.get_den() should be same as qq.b/prop_get_num()
            p = &(*pp.b/prop.get_den());
            result -> b = p;
            p = &(prop.get_den()*(*pp.a));
            q = &(prop.get_num()*(*qq.a));
            delete s;
            s = &(*p + *q);
            result -> a = s;
            delete p;
            delete q;
        }
        delete pr_ptr;
    }
    result -> a -> eliminate_zeros();
    result -> b -> eliminate_zeros();
    if (*(result -> a) == 0) {
        delete result -> b;
        result -> b = new Polynomial(0); 
    } else if (*(result -> b) == 0) {
        delete result -> a;
        result -> a = new Polynomial(0);
    }
    return *result;
}

PolyPair& operator- (const PolyPair& pp, const mpz_class& n) {
    if (not (pp.common_factor(n))) {
        stringstream t;
        t << "Can't subtract " << pp << " and " << n << endl;
        throw runtime_error(t.str());
    }
    return pp + (-n);
}

PolyPair& operator- (const mpz_class& n, const PolyPair& pp) {
    if (not (pp.common_factor(n))) {
        stringstream t;
        t << "Can't subtract " << pp << " and " << n << endl;
        throw runtime_error(t.str());
    }
    PolyPair * qq = &((-1)*pp);
    PolyPair * result = &(n + *qq);
    delete qq;
    return *result;
}

PolyPair& operator- (const PolyPair& pp, const Polynomial& p) {
    if (not (pp.common_factor(p))) {
        stringstream t;
        t << "Can't subtract " << pp << " and " << p << endl;
        throw runtime_error(t.str());
    }
    Polynomial * q = &((-1)*p);
    PolyPair * result = &(pp + *q);
    delete q;
    return *result;
}

PolyPair& operator- (const Polynomial& p, const PolyPair& pp) {
    if (not (pp.common_factor(p))) {
        stringstream t;
        t << "Can't subtract " << pp << " and " << p << endl;
        throw runtime_error(t.str());
    }
    PolyPair * qq = &((-1)*pp);
    PolyPair * result = &(p + *qq);
    delete qq;
    return *result;
}

PolyPair& operator- (const PolyPair& pp, const PolyPair& qq) {
    if (not (pp.common_factor(qq))) {
        stringstream t;
        t << "Can't subtract " << pp << " and " << qq << endl;
        throw runtime_error(t.str());
    }
    PolyPair * rr = &((-1)*qq);
    PolyPair * result = &(pp + *rr);
    delete rr;
    return *result;
}

PolyPair& operator* (const PolyPair& pp, const mpz_class& n) {
    Polynomial * p = &((*pp.a) * n);
    PolyPair * result = new PolyPair(*p, (*pp.b));
    delete p;
    return *result;
}

PolyPair& operator* (const mpz_class& n, const PolyPair& pp) {
    return pp * n;
}

PolyPair& operator* (const PolyPair& pp, const Polynomial& p) {
    Polynomial * q = &((p)*(*pp.a));
    PolyPair * result = new PolyPair(*q, (*pp.b));
    delete q;
    return *result;
}

PolyPair& operator* (const Polynomial& p, const PolyPair& pp) {
    return pp * p;
}

PolyPair& operator* (const PolyPair& pp, const PolyPair& qq) {
    Polynomial * a = &((*pp.a)*(*qq.a));
    Polynomial * b = &((*pp.b)*(*qq.b));
    PolyPair * result = new PolyPair(*a, *b);
    delete a;
    delete b;
    return *result;
}

PolyPair& operator/ (const PolyPair& pp, const mpz_class& n) {
    // The challenge here is that we might need to break n into two factors
    //  i,j so that pp.a/i and pp.b/j, e.g. (3x)(2L)/6
    mpz_class * k_ptr = &(pp.a -> gcd());
    mpz_class * m_ptr = &(pp.b -> gcd());
    mpz_class k = *k_ptr, m = *m_ptr, i, j;
    PolyPair * qq = new PolyPair();
    if ((k*m) % n != 0) {return (*qq);}
    mpz_gcd(i.get_mpz_t(), k.get_mpz_t(), n.get_mpz_t());
    Polynomial * qq_a = new Polynomial(*(pp.a -> coeffs));
    Polynomial * qq_b = new Polynomial(*(pp.b -> coeffs));
    j = n/i;
    delete qq -> a; delete qq -> b;
    qq -> a = &(*qq_a / i);
    qq -> b = &(*qq_b / j);
    delete k_ptr;
    delete m_ptr;
    delete qq_a;
    delete qq_b;
    return *qq; 
}

mpz_class& operator/ (const mpz_class& n, const PolyPair& pp) {
    mpz_class * m = new mpz_class(0);
    if ((pp.a -> deg() > 0) or (pp.b -> deg() > 0)) {
        return *m;
    }
    *m =  n / ((*(pp.a -> coeffs))[0] * (*(pp.b -> coeffs))[0]);
    return *m;
}

PolyPair& operator/ (const PolyPair& pp, const Polynomial& p) {
    if (p.deg() > 0) {
        stringstream t;
        t << "Division by polynomial with deg > 0 not implemented." << endl;
        throw runtime_error(t.str());
    }
    return pp / ((*(p.coeffs))[0]);
}

Polynomial& operator/ (const Polynomial& p, const PolyPair& pp) {
    if ((pp.a -> deg() > 0) or (pp.b -> deg() > 0)) {
        stringstream t;
        t << "Division by polynomial with deg > 0 not implemented." << endl;
        throw runtime_error(t.str());
    }
    return p / ((*(pp.a -> coeffs))[0] * (*(pp.b -> coeffs))[0]);
}

PolyPair& operator/ (const PolyPair& pp, const PolyPair& qq) {
    if ((qq.a -> deg() > 0) or (qq.b -> deg() > 0)) {
        stringstream t;
        t << "Division by polynomial with deg > 0 not implemented." << endl;
        throw runtime_error(t.str());
    }
    return pp / ((*(qq.a -> coeffs))[0] * (*(qq.b -> coeffs))[0]);
}

ostream& operator<< (ostream& os, const PolyPair& pp) {
    string s;
    stringstream t;
    t << *(pp.b);
    s = t.str();
    replace(s.begin(), s.end(), 'x', 'L');
    os << "(" << *(pp.a) << ")(" << s << ")";
    return os;
}

int main() {
    int testing_total = 0;
    cout << "Testing constructor and << overload" << endl;
    Polynomial p_0 = Polynomial();
    Polynomial p_1 = Polynomial(1);
    Polynomial p_2 = Polynomial({1, 1});
    Polynomial p_3 = Polynomial({-1, -1});
    Polynomial p_4 = Polynomial({-6, 5, -4, 3, -2, 1});
    Polynomial p_5 = Polynomial({0, 0, 0, 0, 0, 1});

    // Tests require == for PolyPair
    PolyPair pp_00 = PolyPair();
    cout << "pp_00 = " << pp_00 << endl;
    testing_total += not(pp_00 == 0);
    PolyPair pp_0 = PolyPair(0);
    cout << "PolyPair(0) = " << pp_0 << endl;
    testing_total += not(pp_0 == 0);
    PolyPair pp_04 = PolyPair(0, p_4);
    cout << "pp_04 = " << pp_04 << endl;
    testing_total += not(pp_04 == 0);
    PolyPair pp_40 = PolyPair(p_4, p_0);
    cout << "pp_40 = " << pp_40 << endl;
    testing_total += not(pp_40 == 0);
    PolyPair pp_11 = PolyPair(1);
    cout << "pp_11 = " << pp_11 << endl;
    cout << "PolyPair(mpz_class(1)) = " << PolyPair(mpz_class(1)) << endl;
    testing_total += not(PolyPair(mpz_class(1)) == 1);  
    cout << "PolyPair(0, 1) = " << PolyPair(0, 1) << endl;
    testing_total += not(PolyPair(0, 1) == 0);  
    cout << "PolyPair(1, 0) = " << PolyPair(1, 0) << endl;
    testing_total += not(PolyPair(1, 0) == 0);  
    cout << "PolyPair(0, p_2) = " << PolyPair(0, p_2) << endl;
    testing_total += not(PolyPair(0, p_2) == 0);  
    cout << "PolyPair(p_2, 0) = " << PolyPair(p_2, 0) << endl;
    testing_total += not(PolyPair(p_2, 0) == 0);  
    cout << "PolyPair(p_0, 2) = " << PolyPair(p_0, 2) << endl;
    testing_total += not(PolyPair(p_0, 2) == 0);  
    cout << "PolyPair(2, p_0) = " << PolyPair(2, p_0) << endl;
    testing_total += not(PolyPair(2, p_0) == 0);  
    PolyPair pp_12 = PolyPair(1, p_2);
    cout << "pp_12 = " << pp_12 << endl;
    PolyPair pp_13 = PolyPair(p_1, p_3);
    cout << "pp_13 = " << pp_13 << endl;
    PolyPair pp_14 = PolyPair(p_1, p_4);
    cout << "pp_14 = " << pp_14 << endl;
    PolyPair pp_15 = PolyPair(p_1, p_5);
    cout << "pp_15 = " << pp_15 << endl;
    PolyPair pp_21 = PolyPair(p_2);
    cout << "pp_21 = " << pp_21 << endl;
    PolyPair pp_22 = PolyPair(p_2, p_2);
    cout << "pp_22 = " << pp_22 << endl;
    PolyPair pp_23 = PolyPair(p_2, p_3);
    cout << "pp_23 = " << pp_23 << endl;
    PolyPair pp_24 = PolyPair(p_2, p_4);
    cout << "pp_24 = " << pp_24 << endl;
    PolyPair pp_25 = PolyPair(p_2, p_5);
    cout << "pp_25 = " << pp_25 << endl;
    PolyPair pp_31 = PolyPair(p_3, 1);
    cout << "pp_31 = " << pp_31 << endl;
    PolyPair pp_32 = PolyPair(p_3, p_2);
    cout << "pp_32 = " << pp_32 << endl;
    PolyPair pp_33 = PolyPair(p_3, p_3);
    cout << "pp_33 = " << pp_33 << endl;
    PolyPair pp_34 = PolyPair(p_3, p_4);
    cout << "pp_34 = " << pp_34 << endl;
    PolyPair pp_35 = PolyPair(p_3, p_5);
    cout << "pp_35 = " << pp_35 << endl;
    PolyPair pp_41 = PolyPair(p_4, p_1);
    cout << "pp_41 = " << pp_41 << endl;
    PolyPair pp_42 = PolyPair(p_4, p_2);
    cout << "pp_42 = " << pp_42 << endl;
    PolyPair pp_43 = PolyPair(p_4, p_3);
    cout << "pp_43 = " << pp_43 << endl;
    PolyPair pp_44 = PolyPair(p_4, p_4);
    cout << "pp_44 = " << pp_44 << endl;
    PolyPair pp_45 = PolyPair(p_4, p_5);
    cout << "pp_45 = " << pp_45 << endl;
    PolyPair pp_51 = PolyPair(p_5, p_1);
    cout << "pp_51 = " << pp_51 << endl;
    PolyPair pp_52 = PolyPair(p_5, p_2);
    cout << "pp_52 = " << pp_52 << endl;
    PolyPair pp_53 = PolyPair(p_5, p_3);
    cout << "pp_53 = " << pp_53 << endl;
    PolyPair pp_54 = PolyPair(p_5, p_4);
    cout << "pp_54 = " << pp_54 << endl;
    PolyPair pp_55 = PolyPair(p_5, p_5);
    cout << "pp_55 = " << pp_55 << endl;
    if (testing_total > 0) {cout << "!!! Failed Tests: " << testing_total 
        << endl;}

    cout << endl << "Testing ==" << endl;
    cout << "Should all be true: " << endl;
    cout << pp_45 << " == " << PolyPair(p_4, p_5) << ": " << (pp_45 == 
        PolyPair(p_4, p_5)) << endl;
    testing_total += not (pp_45 == PolyPair(p_4, p_5));
    cout << pp_00 << " == " << pp_00 << ": " << (pp_00 == pp_00) << endl;
    testing_total += not (pp_00 == pp_00);
    cout << pp_00 << " == " << pp_04 << ": " << (pp_00 == pp_04) << endl;
    testing_total += not (pp_00 == pp_04);
    cout << pp_40 << " == " << pp_00 << ": " << (pp_40 == pp_00) << endl;
    testing_total += not (pp_40 == pp_00);
    cout << "PolyPair(0, p_4) == PolyPair(p_4, 0): " << (PolyPair(0, p_4) ==
        PolyPair(p_4, 0)) << endl;
    testing_total += not (PolyPair(0, p_4) == PolyPair(p_4, 0));
    cout << pp_11 << " == " << p_1 << ": " << (pp_11 == p_1) << endl;
    testing_total += not (pp_11 == p_1);
    cout << p_1 << " == " << pp_11 << ": " << (p_1 == pp_11) << endl;
    testing_total += not (p_1 == pp_11);
    cout << pp_11 << " == " << 1 << ": " << (pp_11 == 1) << endl;
    testing_total += not (pp_11 == 1);
    cout << 1 << " == " << pp_11 << ": " << (1 == pp_11) << endl;
    testing_total += not (1 == pp_11);
    cout << p_3 << " == " << PolyPair(p_2, -1) << ": " << 
        (p_3 == PolyPair(p_2, -1)) << endl;
    testing_total += not (p_3 == PolyPair(p_2, -1));
    cout << PolyPair(p_2, -1) << " == " << p_3 << ": " << 
        (PolyPair(p_2, -1) == p_3) << endl;
    testing_total += not (PolyPair(p_2, -1) == p_3);
    cout << pp_51 << " == " << p_5 << ": " << (pp_51 == p_5) << endl;
    testing_total += not (pp_51 == p_5);
    cout << p_5 << " == " << pp_51 << ": " << (p_5 == pp_51) << endl;
    testing_total += not (p_5 == pp_51);
    cout << pp_23 << " == " << pp_32 << ": " << (pp_23 == pp_32) << endl;
    testing_total += not (pp_23 == pp_32);
    cout << "(" << 3*p_2 << ")(" << p_2 << ")" << " == " << "(" << p_3 << ")("
        << 3*p_3 << "): " << (PolyPair(3*p_2, p_2) == PolyPair(p_3, 3*p_3)) 
        << endl;
    testing_total += not (PolyPair(3*p_2, p_2) == PolyPair(p_3, 3*p_3));
    cout << "(-3p_2(x))(-2p_5(L)) == (6p_2(x))(p_5(L)): " << 
        (PolyPair(-3*p_2, -2*p_5) == PolyPair(6*p_2, p_5)) << endl;
    testing_total += not (PolyPair(-3*p_2, -2*p_5) == PolyPair(6*p_2, p_5));
    cout << PolyPair(-3, -2) << " == " << PolyPair(6, 1) << ": " <<
        (PolyPair(-3, -2) == PolyPair(6, 1)) << endl;
    testing_total += not (PolyPair(-3, -2) == PolyPair(6, 1));
    cout << PolyPair(-3, -2) << " == " << 6 << ": " <<
        (PolyPair(-3, -2) == 6) << endl;
    testing_total += not (PolyPair(-3, -2) == 6);
    cout << 6 << " == " << PolyPair(-3, -2) << ": " <<
        (6 == PolyPair(-3, -2)) << endl;
    testing_total += not (PolyPair(-3, -2) == 6);
    cout << "Should all be False: " << endl;
    cout << pp_12 << " == " << pp_23 << ": " << (pp_12 == pp_23) << endl;
    testing_total += (pp_12 == pp_23);
    cout << pp_12 << " == " << p_2 << ": " << (pp_12 == p_2) << endl;
    testing_total += (pp_12 == p_2);
    cout << p_2 << " == " << pp_12 << ": " << (p_2 == pp_12) << endl;
    testing_total += (p_2 == pp_12);
    cout << pp_21 << " == " << p_3 << ": " << (pp_21 == p_3) << endl;
    testing_total += (pp_21 == p_3);
    cout << p_3 << " == " << pp_21 << ": " << (p_3 == pp_21) << endl;
    testing_total += (p_3 == pp_21);
    cout << 1 << " == " << pp_12 << ": " << (1 == pp_12) << endl;
    testing_total += (1 == pp_12);
    cout << pp_12 << " == " << 1 << ": " << (pp_12 == 1) << endl;
    testing_total += (pp_12 == 1);
    cout << 1 << " == " << pp_21 << ": " << (1 == pp_21) << endl;
    testing_total += (1 == pp_21);
    cout << pp_21 << " == " << 1 << ": " << (pp_21 == 1) << endl;
    testing_total += (pp_21 == 1);
    cout << "PolyPair(0, p_4) == " << pp_24 << ": " << 
        (PolyPair(0, p_4) == pp_24) << endl;
    testing_total += (PolyPair(0, p_4) == pp_24);
    cout << "PolyPair(p_4, 0) == " << pp_24 << ": " << 
        (PolyPair(p_4, 0) == pp_24) << endl;
    testing_total += (PolyPair(p_4, 0) == pp_24);
    cout << pp_24 << " == PolyPair(0, p_4): " << (pp_24 == PolyPair(0, p_4)) 
        << endl;
    testing_total += (pp_24 == PolyPair(0, p_4));
    cout << pp_24 << " == PolyPair(p_4, 0): " << (pp_24 == PolyPair(p_4, 0)) 
        << endl;
    testing_total += (pp_24 == PolyPair(p_4, 0));
    cout << PolyPair(-3, -2) << " == " << -6 << ": " <<
        (PolyPair(-3, -2) == -6) << endl;
    testing_total += (PolyPair(-3, -2) == -6);
    cout << -6 << " == " << PolyPair(-3, -2) << ": " <<
        (-6 == PolyPair(-3, -2)) << endl;
    testing_total += (-6 == PolyPair(-3, -2));
    cout << pp_22 << " == " << pp_23 << ": " << (pp_22 == pp_23) << endl;
    testing_total += (pp_22 == pp_23);
    cout << pp_12 << " == " << pp_21 << ": " << (pp_12 == pp_21) << endl;
    testing_total += (pp_12 == pp_21);
    if (testing_total > 0) {cout << "!!! Failed Tests: " << testing_total 
        << endl;}

    cout << endl << "Testing !=" << endl;
    cout << "Should all be false: " << endl;
    cout << pp_45 << " != " << PolyPair(p_4, p_5) << ": " << (pp_45 != 
        PolyPair(p_4, p_5)) << endl;
    testing_total += (pp_45 != PolyPair(p_4, p_5));
    cout << pp_00 << " != " << pp_00 << ": " << (pp_00 != pp_00) << endl;
    testing_total += (pp_00 != pp_00);
    cout << pp_00 << " != " << pp_04 << ": " << (pp_00 != pp_04) << endl;
    testing_total += (pp_00 != pp_04);
    cout << pp_40 << " != " << pp_00 << ": " << (pp_40 != pp_00) << endl;
    testing_total += (pp_40 != pp_00);
    cout << "PolyPair(0, p_4) != PolyPair(p_4, 0): " << (PolyPair(0, p_4) !=
        PolyPair(p_4, 0)) << endl;
    testing_total += (PolyPair(0, p_4) != PolyPair(p_4, 0));
    cout << pp_11 << " != " << p_1 << ": " << (pp_11 != p_1) << endl;
    testing_total += (pp_11 != p_1);
    cout << p_1 << " != " << pp_11 << ": " << (p_1 != pp_11) << endl;
    testing_total += (p_1 != pp_11);
    cout << pp_11 << " != " << 1 << ": " << (pp_11 != 1) << endl;
    testing_total += (pp_11 != 1);
    cout << 1 << " != " << pp_11 << ": " << (1 != pp_11) << endl;
    testing_total += (1 != pp_11);
    cout << p_3 << " != " << PolyPair(p_2, -1) << ": " << 
        (p_3 != PolyPair(p_2, -1)) << endl;
    testing_total += (p_3 != PolyPair(p_2, -1));
    cout << PolyPair(p_2, -1) << " != " << p_3 << ": " << 
        (PolyPair(p_2, -1) != p_3) << endl;
    testing_total += (PolyPair(p_2, -1) != p_3);
    cout << pp_51 << " != " << p_5 << ": " << (pp_51 != p_5) << endl;
    testing_total += (pp_51 != p_5);
    cout << p_5 << " != " << pp_51 << ": " << (p_5 != pp_51) << endl;
    testing_total += (p_5 != pp_51);
    cout << pp_23 << " != " << pp_32 << ": " << (pp_23 != pp_32) << endl;
    testing_total += (pp_23 != pp_32);
    cout << "(" << 3*p_2 << ")(" << p_2 << ")" << " != " << "(" << p_3 << ")("
        << 3*p_3 << "): " << (PolyPair(3*p_2, p_2) != PolyPair(p_3, 3*p_3)) 
        << endl;
    testing_total += (PolyPair(3*p_2, p_2) != PolyPair(p_3, 3*p_3));
    cout << "(-3p_2(x))(-2p_5(L)) != (6p_2(x))(p_5(L)): " << 
        (PolyPair(-3*p_2, -2*p_5) != PolyPair(6*p_2, p_5)) << endl;
    testing_total += (PolyPair(-3*p_2, -2*p_5) != PolyPair(6*p_2, p_5));
    cout << PolyPair(-3, -2) << " != " << PolyPair(6, 1) << ": " <<
        (PolyPair(-3, -2) != PolyPair(6, 1)) << endl;
    testing_total += (PolyPair(-3, -2) != PolyPair(6, 1));
    cout << PolyPair(-3, -2) << " != " << 6 << ": " <<
        (PolyPair(-3, -2) != 6) << endl;
    testing_total += (PolyPair(-3, -2) != 6);
    cout << 6 << " != " << PolyPair(-3, -2) << ": " <<
        (6 != PolyPair(-3, -2)) << endl;
    testing_total += (PolyPair(-3, -2) != 6);
    cout << "Should all be true: " << endl;
    cout << pp_12 << " != " << pp_23 << ": " << (pp_12 != pp_23) << endl;
    testing_total += not (pp_12 != pp_23);
    cout << pp_12 << " != " << p_2 << ": " << (pp_12 != p_2) << endl;
    testing_total += not (pp_12 != p_2);
    cout << p_2 << " != " << pp_12 << ": " << (p_2 != pp_12) << endl;
    testing_total += not (p_2 != pp_12);
    cout << pp_21 << " != " << p_3 << ": " << (pp_21 != p_3) << endl;
    testing_total += not (pp_21 != p_3);
    cout << p_3 << " != " << pp_21 << ": " << (p_3 != pp_21) << endl;
    testing_total += not (p_3 != pp_21);
    cout << 1 << " != " << pp_12 << ": " << (1 != pp_12) << endl;
    testing_total += not (1 != pp_12);
    cout << pp_12 << " != " << 1 << ": " << (pp_12 != 1) << endl;
    testing_total += not (pp_12 != 1);
    cout << 1 << " != " << pp_21 << ": " << (1 != pp_21) << endl;
    testing_total += not (1 != pp_21);
    cout << pp_21 << " != " << 1 << ": " << (pp_21 != 1) << endl;
    testing_total += not (pp_21 != 1);
    cout << "PolyPair(0, p_4) != " << pp_24 << ": " << 
        (PolyPair(0, p_4) != pp_24) << endl;
    testing_total += not (PolyPair(0, p_4) != pp_24);
    cout << "PolyPair(p_4, 0) != " << pp_24 << ": " << 
        (PolyPair(p_4, 0) != pp_24) << endl;
    testing_total += not (PolyPair(p_4, 0) != pp_24);
    cout << pp_24 << " != PolyPair(0, p_4): " << (pp_24 != PolyPair(0, p_4)) 
        << endl;
    testing_total += not (pp_24 != PolyPair(0, p_4));
    cout << pp_24 << " != PolyPair(p_4, 0): " << (pp_24 != PolyPair(p_4, 0)) 
        << endl;
    testing_total += not (pp_24 != PolyPair(p_4, 0));
    cout << PolyPair(-3, -2) << " != " << -6 << ": " <<
        (PolyPair(-3, -2) != -6) << endl;
    testing_total += not (PolyPair(-3, -2) != -6);
    cout << -6 << " != " << PolyPair(-3, -2) << ": " <<
        (-6 != PolyPair(-3, -2)) << endl;
    testing_total += not (-6 != PolyPair(-3, -2));
    cout << pp_22 << " != " << pp_23 << ": " << (pp_22 != pp_23) << endl;
    testing_total += not (pp_22 != pp_23);
    cout << pp_12 << " != " << pp_21 << ": " << (pp_12 != pp_21) << endl;
    testing_total += not (pp_12 != pp_21);
    if (testing_total > 0) {cout << "!!! Failed Tests: " << testing_total 
        << endl;}

    cout << endl << "Testing .common_factor():" << endl;
    cout << "Should all be true:" << endl;
    cout << pp_00 << ".common_factor(" << pp_00 << "): " << 
            pp_00.common_factor(pp_00) << endl;
    testing_total += not (pp_00.common_factor(pp_00)); 
    cout << pp_00 << ".common_factor(" << p_1 << "): " << 
            pp_00.common_factor(p_1) << endl;
    testing_total += not (pp_00.common_factor(p_1)); 
    cout << pp_00 << ".common_factor(" << 5 << "): " << 
            pp_00.common_factor(5) << endl;
    testing_total += not (pp_00.common_factor(5)); 
    cout << pp_11 << ".common_factor(" << pp_00 << "): " << 
            pp_11.common_factor(pp_00) << endl;
    testing_total += not (pp_11.common_factor(pp_00)); 
    cout << pp_11 << ".common_factor(" << pp_11 << "): " << 
            pp_11.common_factor(pp_11) << endl;
    testing_total += not (pp_11.common_factor(pp_11)); 
    cout << pp_11 << ".common_factor(" << 37*p_1 << "): " << 
            pp_11.common_factor(37*p_1) << endl;
    testing_total += not (pp_11.common_factor(37*p_1)); 
    cout << pp_11 << ".common_factor(" << 5 << "): " << 
            pp_11.common_factor(5) << endl;
    testing_total += not (pp_11.common_factor(5)); 
    cout << pp_12 << ".common_factor(" << pp_13 << "): " << 
            pp_12.common_factor(pp_13) << endl;
    testing_total += not (pp_12.common_factor(pp_13)); 
    cout << pp_12 << ".common_factor(" << 37*p_1 << "): " << 
            pp_12.common_factor(37*p_1) << endl;
    testing_total += not (pp_12.common_factor(37*p_1)); 
    cout << pp_12 << ".common_factor(" << 5 << "): " << 
            pp_12.common_factor(5) << endl;
    testing_total += not (pp_12.common_factor(5)); 
    cout << pp_21 << ".common_factor(" << pp_31 << "): " << 
            pp_21.common_factor(pp_31) << endl;
    testing_total += not (pp_21.common_factor(pp_31)); 
    cout << pp_21 << ".common_factor(" << 37*p_1 << "): " << 
            pp_21.common_factor(37*p_1) << endl;
    testing_total += not (pp_21.common_factor(37*p_1)); 
    cout << pp_21 << ".common_factor(" << 5 << "): " << 
            pp_21.common_factor(5) << endl;
    testing_total += not (pp_21.common_factor(5));
    cout << pp_41 << ".common_factor(" << 5*p_4 << "): " <<
        pp_41.common_factor(5*p_4) << endl;
    testing_total += not (pp_41.common_factor(5*p_4));
    cout << pp_42 << ".common_factor(" << pp_52 << "): " << 
            pp_42.common_factor(pp_52) << endl;
    testing_total += not (pp_42.common_factor(pp_52)); 
    cout << pp_42 << ".common_factor(" << pp_53 << "): " << 
            pp_42.common_factor(pp_53) << endl;
    testing_total += not (pp_42.common_factor(pp_53)); 
    cout << pp_22 << ".common_factor(" << pp_22 << "): " << 
            pp_22.common_factor(pp_22) << endl;
    testing_total += not (pp_22.common_factor(pp_22)); 
    cout << pp_22 << ".common_factor(" << pp_23 << "): " << 
            pp_22.common_factor(pp_23) << endl;
    testing_total += not (pp_22.common_factor(pp_23)); 
    cout << pp_22 << ".common_factor(" << pp_32 << "): " << 
            pp_22.common_factor(pp_32) << endl;
    testing_total += not (pp_22.common_factor(pp_32)); 
    cout << pp_22 << ".common_factor(" << pp_33 << "): " << 
            pp_22.common_factor(pp_33) << endl;
    testing_total += not (pp_22.common_factor(pp_33)); 
    cout << pp_44 << ".common_factor(" << pp_45 << "): " << 
            pp_44.common_factor(pp_45) << endl;
    testing_total += not (pp_44.common_factor(pp_45)); 
    cout << pp_55 << ".common_factor(" << pp_45 << "): " << 
            pp_55.common_factor(pp_45) << endl;
    testing_total += not (pp_55.common_factor(pp_45)); 
    cout << "Should all be false:" << endl;
    cout << pp_25 << ".common_factor(" << pp_53 << "): " << 
            pp_25.common_factor(pp_53) << endl;
    testing_total += (pp_25.common_factor(pp_53)); 
    cout << pp_24 << ".common_factor(" << pp_42 << "): " << 
            pp_24.common_factor(pp_42) << endl;
    testing_total += (pp_24.common_factor(pp_42)); 
    cout << pp_35 << ".common_factor(" << pp_53 << "): " << 
            pp_35.common_factor(pp_53) << endl;
    testing_total += (pp_35.common_factor(pp_53)); 
    cout << pp_45 << ".common_factor(" << pp_54 << "): " << 
            pp_45.common_factor(pp_54) << endl;
    testing_total += (pp_45.common_factor(pp_54)); 
    cout << pp_54 << ".common_factor(" << pp_35 << "): " << 
            pp_54.common_factor(pp_35) << endl;
    testing_total += (pp_54.common_factor(pp_35)); 
    cout << pp_55 << ".common_factor(" << pp_43 << "): " << 
            pp_55.common_factor(pp_43) << endl;
    testing_total += (pp_55.common_factor(pp_43));
    cout << pp_33 << ".common_factor(" << p_5 << "): " <<
        pp_33.common_factor(p_5) << endl;
    testing_total += (pp_33.common_factor(p_5));
    cout << pp_33 << ".common_factor(" << 5 << "): " <<
        pp_33.common_factor(5) << endl;
    testing_total += (pp_33.common_factor(5));
    if (testing_total > 0) {cout << "!!! Failed Tests: " << testing_total 
        << endl;}

    cout << endl << "Testing .eval()" << endl;
    cout << pp_00 << ".eval(0): " << pp_00.eval(0) << endl;
    testing_total += not (pp_00.eval(0) == 0);
    cout << pp_11 << ".eval(0): " << pp_11.eval(0) << endl;
    testing_total += not (pp_11.eval(0) == 1);
    cout << pp_22 << ".eval(0): " << pp_22.eval(0) << endl;
    testing_total += not (pp_22.eval(0) == 1);
    cout << pp_23 << ".eval(0): " << pp_23.eval(0) << endl;
    testing_total += not (pp_23.eval(0) == -1);
    cout << pp_32 << ".eval(0): " << pp_32.eval(0) << endl;
    testing_total += not (pp_32.eval(0) == -1);
    cout << pp_42 << ".eval(0): " << pp_42.eval(0) << endl;
    testing_total += not (pp_42.eval(0) == -6);
    cout << pp_24 << ".eval(0): " << pp_24.eval(0) << endl;
    testing_total += not (pp_24.eval(0) == -6);
    cout << pp_52 << ".eval(0): " << pp_52.eval(0) << endl;
    testing_total += not (pp_52.eval(0) == 0);
    cout << pp_25 << ".eval(0): " << pp_25.eval(0) << endl;
    testing_total += not (pp_25.eval(0) == 0);
    cout << pp_45 << ".eval(0): " << pp_45.eval(0) << endl;
    testing_total += not (pp_45.eval(0) == 0);
    cout << pp_54 << ".eval(0): " << pp_54.eval(0) << endl;
    testing_total += not (pp_54.eval(0) == 0);
    // Will crash:
    // cout << pp_33.eval(1);
    if (testing_total > 0) {cout << "!!! Failed Tests: " << testing_total 
        << endl;}

    cout << endl << "Testing +" << endl;
    cout << pp_00 << " + 5: " << pp_00 + 5 << endl;
    testing_total += not (pp_00 + 5 == 5);
    cout << pp_11 << " + (-1): " << pp_11 + (-1) << endl;
    testing_total += not (pp_11 + (-1) == 0);
    cout << pp_21 << " + 5: " << pp_21 + 5 << endl;
    testing_total += not (pp_21 + 5 == Polynomial({6, 1}));
    cout << pp_31 << " + 5: " << pp_31 + 5 << endl;
    testing_total += not (pp_31 + 5 == Polynomial({4, -1}));
    cout << pp_41 << " + 5: " << pp_41 + 5 << endl;
    testing_total += not (pp_41 + 5 == Polynomial({-1, 5, -4, 3, -2, 1}));
    cout << pp_51 << " + 5: " << pp_51 + 5 << endl;
    testing_total += not (pp_51 + 5 == Polynomial({5, 0, 0, 0, 0, 1}));
    cout << PolyPair(p_2, 5) << " + 3: " << (PolyPair(p_2, 5) + 3) << endl;
    testing_total += not (PolyPair(p_2, 5) + 3 == Polynomial({8, 5}));
    cout << PolyPair(p_3, 5) << " + 3: " << (PolyPair(p_3, 5) + 3) << endl;
    testing_total += not (PolyPair(p_3, 5) + 3 == Polynomial({-2, -5}));
    cout << PolyPair(p_4, 5) << " + 3: " << (PolyPair(p_4, 5) + 3) << endl;
    testing_total += not (PolyPair(p_4, 5) + 3 == Polynomial({-27, 25, -20,
        15, -10, 5}));
    cout << PolyPair(p_5, 5) << " + 3: " << (PolyPair(p_5, 5) + 3) << endl;
    testing_total += not (PolyPair(p_5, 5) + 3 == Polynomial({3, 0, 0, 0, 0, 
        5}));
    cout << "5 + " << pp_00 << ": " << 5 + pp_00 << endl;
    testing_total += not (5 + pp_00 == 5);
    cout << "(-1) + " << pp_11 << ": " << (-1) + pp_11 << endl;
    testing_total += not ((-1) + pp_11 == 0);
    cout << "5 + " << pp_21 << ": " << 5 + pp_21 << endl;
    testing_total += not (5 + pp_21 == Polynomial({6, 1}));
    cout << "5 + " << pp_31 << ": " << 5 + pp_31 << endl;
    testing_total += not (5 + pp_31 == Polynomial({4, -1}));
    cout << "5 + " << pp_41 << ": " << 5 + pp_41 << endl;
    testing_total += not (5 + pp_41 == Polynomial({-1, 5, -4, 3, -2, 1}));
    cout << "5 + " << pp_51 << ": " << 5 + pp_51 << endl;
    testing_total += not (5 + pp_51 == Polynomial({5, 0, 0, 0, 0, 1}));
    cout << "3 + " << PolyPair(p_2, 5) << ": " << (3 + PolyPair(p_2, 5)) 
        << endl;
    testing_total += not (3 + PolyPair(p_2, 5) == Polynomial({8, 5}));
    cout << "3 + " << PolyPair(p_3, 5) << ": " << (3 + PolyPair(p_3, 5)) 
        << endl;
    testing_total += not (3 + PolyPair(p_3, 5) == Polynomial({-2, -5}));
    cout << "3 + " << PolyPair(p_4, 5) << ": " << (3 + PolyPair(p_4, 5))
         << endl;
    testing_total += not (3 + PolyPair(p_4, 5) == Polynomial({-27, 25, -20,
        15, -10, 5}));
    cout << "3 + " << PolyPair(p_5, 5) << ": " << (3 + PolyPair(p_5, 5)) << endl;
    testing_total += not (3 + PolyPair(p_5, 5) == Polynomial({3, 0, 0, 0, 0, 
        5}));
    // All of the next four cause crashes.
    // cout << pp_33 + 3;
    // cout << 3 + pp_33;
    // cout << pp_33 + Polynomial({1, 2});
    // cout << Polynomial({1, 2}) + pp_33;
    cout << pp_00 << " + " << p_1 << ": " << pp_00 + p_1 << endl;
    testing_total += not (pp_00 + p_1 == 1);
    cout << pp_21 << " + " << p_1 << ": " << pp_21 + p_1 << endl;
    testing_total += not (pp_21 + p_1 == Polynomial({2, 1}));
    cout << pp_21 << " + " << p_2 << ": " << pp_21 + p_2 << endl;
    testing_total += not (pp_21 + p_2 == Polynomial({2, 2}));
    cout << pp_21 << " + " << p_3 << ": " << pp_21 + p_3 << endl;
    testing_total += not (pp_21 + p_3 == 0);
    cout << pp_21 << " + " << p_4 << ": " << pp_21 + p_4 << endl;
    testing_total += not (pp_21 + p_4 == Polynomial({-5, 6, -4, 3, -2, 1}));
    cout << pp_21 << " + " << p_5 << ": " << pp_21 + p_5 << endl;
    testing_total += not (pp_21 + p_5 == Polynomial({1, 1, 0, 0, 0, 1}));
    cout << p_1 << " + " << pp_00 << ": " << p_1 + pp_00 << endl;
    testing_total += not (p_1 + pp_00 == 1);
    cout << p_1 << " + " << pp_21 << ": " << p_1 + pp_21 << endl;
    testing_total += not (p_1 + pp_21 == Polynomial({2, 1}));
    cout << p_2 << " + " << pp_21 << ": " << p_2 + pp_21 << endl;
    testing_total += not (p_2 + pp_21 == Polynomial({2, 2}));
    cout << p_3 << " + " << pp_21 << ": " << p_3 + pp_21 << endl;
    testing_total += not (p_3 + pp_21 == 0);
    cout << p_4 << " + " << pp_21 << ": " << p_4 + pp_21 << endl;
    testing_total += not (p_4 + pp_21 == Polynomial({-5, 6, -4, 3, -2, 1}));
    cout << p_5 << " + " << pp_21 << ": " << p_5 + pp_21 << endl;
    testing_total += not (p_5 + pp_21 == Polynomial({1, 1, 0, 0, 0, 1}));
    cout << PolyPair(3*p_2, 5) << " + " << PolyPair((-2)*p_2, 3) << ": " 
        << (PolyPair(3*p_2, 5) + PolyPair((-2)*p_2, 3)) << endl;
    testing_total += not(PolyPair(3*p_2, 5) + PolyPair((-2)*p_2, 3) ==
        Polynomial({9, 9}));
    cout << PolyPair(5, 3*p_2) << " + " << PolyPair(3, (-2)*p_2) << ": " 
        << (PolyPair(5, 3*p_2) + PolyPair(3, (-2)*p_2)) << endl;
    testing_total += not(PolyPair(5, 3*p_2) + PolyPair(3, (-2)*p_2) ==
        PolyPair(1, Polynomial({9, 9})));
    cout << pp_42 << " + " << PolyPair(Polynomial({0, -5, 4, -3, 2, -1}), p_2)
         << ": " << (pp_42 + PolyPair(Polynomial({0, -5, 4, -3, 2, -1}), p_2))
         << endl;
    testing_total += not (pp_42 + PolyPair(Polynomial({0, -5, 4, -3, 2, -1}), 
        p_2) == PolyPair(-6, p_2));
    // Also check that zeros are eliminated
    testing_total += not ((pp_42 + PolyPair(Polynomial({0, -5, 4, -3, 2, -1}), 
        p_2)).a -> coeffs -> size() == 1);
    cout << pp_52 << " + " << pp_53 << ": " << pp_52 + pp_53 << endl;
    testing_total += not(pp_52 + pp_53 == 0);
    cout << pp_25 << " + " << pp_35 << ": " << pp_25 + pp_35 << endl;
    testing_total += not(pp_25 + pp_35 == 0);
    if (testing_total > 0) {cout << "!!! Failed Tests: " << testing_total 
        << endl;} 

    cout << endl << "Testing -" << endl;
    cout << pp_00 << " - 5: " << pp_00 - 5 << endl;
    testing_total += not (pp_00 - 5 == -5);
    cout << pp_11 << " - 1: " << pp_11 - 1 << endl;
    testing_total += not (pp_11 - 1 == 0);
    cout << pp_21 << " - 5: " << pp_21 - 5 << endl;
    testing_total += not (pp_21 - 5 == Polynomial({-4, 1}));
    cout << pp_31 << " - 5: " << pp_31 - 5 << endl;
    testing_total += not (pp_31 - 5 == Polynomial({-6, -1}));
    cout << pp_41 << " - 5: " << pp_41 - 5 << endl;
    testing_total += not (pp_41 - 5 == Polynomial({-11, 5, -4, 3, -2, 1}));
    cout << pp_51 << " - 5: " << pp_51 - 5 << endl;
    testing_total += not (pp_51 - 5 == Polynomial({-5, 0, 0, 0, 0, 1}));
    cout << PolyPair(p_2, 5) << " - 3: " << (PolyPair(p_2, 5) - 3) << endl;
    testing_total += not (PolyPair(p_2, 5) - 3 == Polynomial({2, 5}));
    cout << PolyPair(p_3, 5) << " - 3: " << (PolyPair(p_3, 5) - 3) << endl;
    testing_total += not (PolyPair(p_3, 5) - 3 == Polynomial({-8, -5}));
    cout << PolyPair(p_4, 5) << " - 3: " << (PolyPair(p_4, 5) - 3) << endl;
    testing_total += not (PolyPair(p_4, 5) - 3 == Polynomial({-33, 25, -20,
        15, -10, 5}));
    cout << PolyPair(p_5, 5) << " - 3: " << (PolyPair(p_5, 5) - 3) << endl;
    testing_total += not (PolyPair(p_5, 5) - 3 == Polynomial({-3, 0, 0, 0, 0, 
        5}));
    cout << "5 - " << pp_00 << ": " << 5 - pp_00 << endl;
    testing_total += not (5 - pp_00 == 5);
    cout << "1 - " << pp_11 << ": " << 1 - pp_11 << endl;
    testing_total += not (1 - pp_11 == 0);
    cout << "5 - " << pp_21 << ": " << 5 - pp_21 << endl;
    testing_total += not (5 - pp_21 == Polynomial({4, -1}));
    cout << "5 - " << pp_31 << ": " << 5 - pp_31 << endl;
    testing_total += not (5 - pp_31 == Polynomial({6, 1}));
    cout << "5 - " << pp_41 << ": " << 5 - pp_41 << endl;
    testing_total += not (5 - pp_41 == Polynomial({11, -5, 4, -3, 2, -1}));
    cout << "5 - " << pp_51 << ": " << 5 - pp_51 << endl;
    testing_total += not (5 - pp_51 == Polynomial({5, 0, 0, 0, 0, -1}));
    cout << "3 - " << PolyPair(p_2, 5) << ": " << (3 - PolyPair(p_2, 5)) 
        << endl;
    testing_total += not (3 - PolyPair(p_2, 5) == Polynomial({-2, -5}));
    cout << "3 - " << PolyPair(p_3, 5) << ": " << (3 - PolyPair(p_3, 5)) 
        << endl;
    testing_total += not (3 - PolyPair(p_3, 5) == Polynomial({8, 5}));
    cout << "3 - " << PolyPair(p_4, 5) << ": " << (3 - PolyPair(p_4, 5))
         << endl;
    testing_total += not (3 - PolyPair(p_4, 5) == Polynomial({33, -25, 20,
        -15, 10, -5}));
    cout << "3 - " << PolyPair(p_5, 5) << ": " << (3 - PolyPair(p_5, 5)) 
        << endl;
    testing_total += not (3 - PolyPair(p_5, 5) == Polynomial({3, 0, 0, 0, 0, 
        -5}));
    // All of the next four cause crashes.
    // cout << pp_33 - 3;
    // cout << 3 - pp_33;
    // cout << pp_33 - Polynomial({1, 2});
    // cout << Polynomial({1, 2}) + pp_33;
    cout << pp_00 << " - " << p_1 << ": " << pp_00 - p_1 << endl;
    testing_total += not (pp_00 - p_1 == -1);
    cout << pp_21 << " - " << p_1 << ": " << pp_21 - p_1 << endl;
    testing_total += not (pp_21 - p_1 == Polynomial({0, 1}));
    cout << pp_21 << " - " << p_2 << ": " << pp_21 - p_2 << endl;
    testing_total += not (pp_21 - p_2 == 0);
    cout << pp_21 << " - " << p_3 << ": " << pp_21 - p_3 << endl;
    testing_total += not (pp_21 - p_3 == Polynomial({2, 2}));
    cout << pp_21 << " - " << p_4 << ": " << pp_21 - p_4 << endl;
    testing_total += not (pp_21 - p_4 == Polynomial({7, -4, 4, -3, 2, -1}));
    cout << pp_21 << " - " << p_5 << ": " << pp_21 - p_5 << endl;
    testing_total += not (pp_21 - p_5 == Polynomial({1, 1, 0, 0, 0, -1}));
    cout << p_1 << " - " << pp_00 << ": " << p_1 - pp_00 << endl;
    testing_total += not (p_1 - pp_00 == 1);
    cout << p_1 << " - " << pp_21 << ": " << p_1 - pp_21 << endl;
    testing_total += not (p_1 - pp_21 == Polynomial({0, -1}));
    cout << p_2 << " - " << pp_21 << ": " << p_2 - pp_21 << endl;
    testing_total += not (p_2 - pp_21 == 0);
    cout << p_3 << " - " << pp_21 << ": " << p_3 - pp_21 << endl;
    testing_total += not (p_3 - pp_21 == Polynomial({-2, -2}));
    cout << p_4 << " - " << pp_21 << ": " << p_4 - pp_21 << endl;
    testing_total += not (p_4 - pp_21 == Polynomial({-7, 4, -4, 3, -2, 1}));
    cout << p_5 << " - " << pp_21 << ": " << p_5 - pp_21 << endl;
    testing_total += not (p_5 - pp_21 == Polynomial({-1, -1, 0, 0, 0, 1}));
    cout << PolyPair(3*p_2, 5) << " - " << PolyPair((-2)*p_2, 3) << ": " 
        << (PolyPair(3*p_2, 5) - PolyPair((-2)*p_2, 3)) << endl;
    testing_total += not(PolyPair(3*p_2, 5) - PolyPair((-2)*p_2, 3) ==
        Polynomial({21, 21}));
    cout << PolyPair(5, 3*p_2) << " - " << PolyPair(3, (-2)*p_2) << ": " 
        << (PolyPair(5, 3*p_2) - PolyPair(3, (-2)*p_2)) << endl;
    testing_total += not(PolyPair(5, 3*p_2) - PolyPair(3, (-2)*p_2) ==
        PolyPair(1, Polynomial({21, 21})));
    cout << pp_42 << " - " << PolyPair(Polynomial({0, -5, 4, -3, 2, -1}), p_2)
         << ": " << (pp_42 - PolyPair(Polynomial({0, -5, 4, -3, 2, -1}), p_2))
         << endl;
    testing_total += not (pp_42 - PolyPair(Polynomial({0, 5, -4, 3, -2, 1}), 
        p_2) == PolyPair(-6, p_2));
    // Also check that zeros are eliminated
    testing_total += not ((pp_42 - PolyPair(Polynomial({0, 5, -4, 3, -2, 1}), 
        p_2)).a -> coeffs -> size() == 1);
    cout << pp_52 << " - " << PolyPair(Polynomial({0,0,0,0,0,1}), 
        Polynomial({1,1})) << ": " << pp_52 - PolyPair(Polynomial(
        {0,0,0,0,0,1}), Polynomial({1,1})) << endl;
    testing_total += not(pp_52 - PolyPair(Polynomial({0,0,0,0,0,1}), 
        Polynomial({1,1})) == 0);
    cout << pp_25 << " - " << PolyPair(Polynomial({1,1}), Polynomial(
        {0,0,0,0,0,1})) << ": " << pp_25 - PolyPair(Polynomial({1,1}), 
        Polynomial({0,0,0,0,0,1})) << endl;
    testing_total += not(pp_25 - PolyPair(Polynomial({1,1}), Polynomial(
        {0,0,0,0,0,1})) == 0);
    if (testing_total > 0) {cout << "!!! Failed Tests: " << testing_total 
        << endl;} 

    cout << endl << "Testing *" << endl;
    cout << "0 * " << pp_24 << ": " << 0 * pp_24 << endl;
    testing_total += not (0 * pp_24 == 0);
    cout << "5 * " << pp_24 << ": " << 5 * pp_24 << endl;
    testing_total += not (5 * pp_24 == PolyPair(Polynomial({5, 5}), p_4));
    cout << pp_24 << " * 5: " << pp_24 * 5 << endl;
    testing_total += not (pp_24 * 5 == PolyPair(Polynomial({5, 5}), p_4));
    cout << "5L * " << pp_24 << ": " << 5L * pp_24 << endl;
    testing_total += not (5L * pp_24 == PolyPair(Polynomial({5, 5}), p_4));
    cout << pp_24 << " * 5L: " << pp_24 * 5L << endl;
    testing_total += not (pp_24 * 5L == PolyPair(Polynomial({5, 5}), p_4));
    cout << "mpz_class(5) * " << pp_24 << ": " << mpz_class(5) * pp_24 << endl;
    testing_total += not (mpz_class(5) * pp_24 == PolyPair(Polynomial({5, 5}), 
        p_4));
    cout << pp_24 << " * mpz_class(5): " << pp_24 * mpz_class(5) << endl;
    testing_total += not (pp_24 * mpz_class(5) == PolyPair(Polynomial({5, 5}), 
        p_4));
    cout << p_0 << " * " << pp_24 << ": " << p_0 * pp_24 << endl;
    testing_total += not (p_0 * pp_24 == 0);
    cout << pp_24 << " * " << p_5 << ": " << pp_24 * p_5 << endl;
    testing_total += not (pp_24 * p_5 == PolyPair(Polynomial({0,0,0,0,0,1,1}), 
        p_4));
    cout << p_5 << " * " << pp_24 << ": " << p_5 * pp_24 << endl;
    testing_total += not (p_5 * pp_24 == PolyPair(Polynomial({0,0,0,0,0,1,1}), 
        p_4));
    cout << pp_04 << " * " << pp_35 << ": " << pp_04 * pp_35 << endl;
    testing_total += not (pp_04 * pp_24 == 0);
    cout << pp_40 << " * " << pp_35 << ": " << pp_04 * pp_35 << endl;
    testing_total += not (pp_40 * pp_24 == 0);
    cout << pp_53 << " * " << pp_24 << ": " << pp_53 * pp_24 << endl;
    testing_total += not (pp_53 * pp_24 == PolyPair(Polynomial({0,0,0,0,0,1,1}), 
        Polynomial({6, 1, -1, 1, -1, 1, -1})));
    if (testing_total > 0) {cout << "!!! Failed Tests: " << testing_total 
        << endl;} 

    cout << endl << "Testing /" << endl;
    cout << PolyPair(6*p_2, p_5) << "/3: " << PolyPair(6*p_2, p_5)/3 << endl;
    testing_total += not (PolyPair(6*p_2, p_5)/3 == PolyPair(2*p_2, p_5));
    cout << PolyPair(p_2, 6*p_5) << "/3: " << PolyPair(p_2, 6*p_5)/3 << endl;
    testing_total += not (PolyPair(p_2, 6*p_5)/3 == PolyPair(2*p_2, p_5));
    cout << PolyPair(3*p_2, 2*p_5) << "/6: " << PolyPair(3*p_2, 2*p_5)/6 
        << endl;
    testing_total += not (PolyPair(3*p_2, 2*p_5)/6 == pp_25);
    cout << "30/PolyPair(6): " << 30/PolyPair(6) << endl;
    testing_total += not (30/PolyPair(6) == 5);
    cout << "30/PolyPair(1,6): " << 30/PolyPair(1,6) << endl;
    testing_total += not (30/PolyPair(1,6) == 5);
    cout << "30/PolyPair(3,2): " << 30/PolyPair(3,2) << endl;
    testing_total += not (30/PolyPair(3,2) == 5);
    cout << PolyPair(12*p_2, 5*p_5) << "/Polynomial(6): " 
        << PolyPair(12*p_2, 5*p_5)/Polynomial(6) << endl;
    testing_total += not (PolyPair(12*p_2, 5*p_5)/Polynomial(6) == PolyPair(
        2*p_2, 5*p_5));
    cout << PolyPair(5*p_2, 12*p_5) << "/Polynomial(6): " 
        << PolyPair(5*p_2, 12*p_5)/Polynomial(6) << endl;
    testing_total += not (PolyPair(5*p_2, 12*p_5)/Polynomial(6) == PolyPair(
        5*p_2, 2*p_5));
    cout << PolyPair(3*p_2, 10*p_5) << "/Polynomial(6): " 
        << PolyPair(3*p_2, 10*p_5)/Polynomial(6) << endl;
    testing_total += not (PolyPair(3*p_2, 10*p_5)/Polynomial(6) == PolyPair(
        p_2, 5*p_5));
    cout << "(" << 30*p_3 << ")/PolyPair(6): " << 30*p_3/PolyPair(6) 
            << endl;
    testing_total += not (30*p_3/PolyPair(6) == 5*p_3);
    cout << "(" << 30*p_3 << ")/PolyPair(1,-6): " << 30*p_3/PolyPair(1,-6) 
            << endl;
    testing_total += not (30*p_3/PolyPair(1,-6) == -5*p_3);
    cout << "(" << 30*p_3 << ")/PolyPair(-2,3): " << 30*p_3/PolyPair(-2,3) 
            << endl;
    testing_total += not (30*p_3/PolyPair(-2,3) == -5*p_3);
    cout << PolyPair(12*p_2, 5*p_5) << "/PolyPair(-2,3): " 
            << PolyPair(12*p_2, 5*p_5)/PolyPair(-2,3) << endl;
    testing_total += not (PolyPair(12*p_2, 5*p_5)/PolyPair(-2,3) == PolyPair(
        2*p_2, -5*p_5));
    cout << PolyPair(5*p_2, 12*p_5) << "/PolyPair(-2,3): " 
            << PolyPair(5*p_2, 12*p_5)/PolyPair(-2,3) << endl;
    testing_total += not (PolyPair(5*p_2, 12*p_5)/PolyPair(-2,3) == PolyPair(
        5*p_2, -2*p_5));
    cout << PolyPair(3*p_2, 10*p_5) << "/PolyPair(-2,3): " 
            << PolyPair(3*p_2, 10*p_5)/PolyPair(-2,3) << endl;
    testing_total += not (PolyPair(3*p_2, 10*p_5)/PolyPair(-2,3) == PolyPair(
        p_2, -5*p_5));
    // All of the next seven cause crashes.
    // cout << pp_54 / 0;
    // cout << pp_54 / p_0;
    // cout << pp_54 / pp_40;
    // cout << pp_24 / p_2;
    // cout << p_2 / pp_21;
    // cout << pp_21 / pp_21;
    // cout << pp_22 / pp_12;
    if (testing_total > 0) {cout << "!!! Failed Tests: " << testing_total 
        << endl;} 

    cout << endl << "Testing to make sure changes don't cross objects" << endl;
    PolyPair tt = pp_21 + 5;
    tt = tt + 5;
    PolyPair uu = pp_31 + 5;
    uu = uu + 5;
    PolyPair vv = pp_21 - 5;
    vv = vv - 5;
    PolyPair ww = pp_31 - 5;
    ww = ww - 5;
    cout << "Should be pp_21 + 10: " << tt << endl;
    testing_total += not (tt == Polynomial({11, 1}));
    cout << "Should be pp_31 + 10: " << uu << endl;
    testing_total += not (uu == Polynomial({9, -1}));
    cout << "Should be pp_21 - 10: " << vv << endl;
    testing_total += not (vv == Polynomial({-9, 1}));
    cout << "Should be pp_31 - 10: " << ww << endl;
    testing_total += not (ww == Polynomial({-11, -1}));
    if (testing_total > 0) {cout << "!!! Failed Tests: " << testing_total 
        << endl;} 

    cout << endl << "Testing destructor/testing for memory leaks:" << endl;
    PolyPair * pp;
    PolyPair * qq;
    PolyPair * rr;
    Polynomial * p;
    Polynomial * q;
    Polynomial * r;
    mpz_class * z;
    bool cf;
    // Test with all the different constructors
    for (int i=0; i<2e+7; i++) {
        pp = new PolyPair();
        delete pp;
    }
    cout << "." << flush;
    for (int i=0; i<2e+7; i++) {
        pp = new PolyPair(5);
        delete pp;
    }
    cout << "." << flush;
    for (int i=0; i<2e+7; i++) {
        p = new Polynomial({0, 1});
        pp = new PolyPair(*p);
        delete p;
        delete pp;
    }
    cout << "." << flush;
    for (int i=0; i<2e+7; i++) {
        pp = new PolyPair(5, 3);
        delete pp;
    }
    cout << "." << flush;
    for (int i=0; i<2e+7; i++) {
        p = new Polynomial({0, 1});
        pp = new PolyPair(5, *p);
        delete p;
        delete pp;
    }
    cout << "." << flush;
    for (int i=0; i<2e+7; i++) {
        p = new Polynomial({0, 1});
        pp = new PolyPair(*p, 5);
        delete p;
        delete pp;
    }
    cout << "." << flush;
    for (int i=0; i<2e+7; i++) {
        p = new Polynomial({0, 1});
        q = new Polynomial({0, -1});
        pp = new PolyPair(*p, *q);
        delete p;
        delete q;
        delete pp;
    }
    cout << "." << flush;
    for (int i=0; i<2e+7; i++) {
        cf = pp_22.common_factor(pp_22);
    }
    cout << "." << flush;
    for (int i=0; i<2e+7; i++) {
        cf = pp_42.common_factor(pp_52);
    }
    cout << "." << flush;
    for (int i=0; i<2e+7; i++) {
        cf = pp_54.common_factor(pp_53);
    }
    cout << "." << flush;
    for (int i=0; i<2e+7; i++) {
        cf = pp_53.common_factor(pp_22);
    }
    cout << "." << flush;
    for (int i=0; i<2e+7; i++) {
        cf = pp_44.common_factor(pp_55);
    }
    cout << "." << flush;
    for (int i=0; i<2e+7; i++) {
        p = &(37 * p_5);
        cf = pp_52.common_factor(*p);
        delete p;
    }
    cout << "." << flush;
    for (int i=0; i<2e+7; i++) {
        p = &(37 * p_2);
        cf = pp_52.common_factor(*p);
        delete p;
    }
    cout << "." << flush;
    for (int i=0; i<2e+7; i++) {
        p = &(37 * p_5);
        cf = pp_53.common_factor(*p);
        delete p;
    }
    cout << "." << flush;
    for (int i=0; i<2e+7; i++) {
        p = &(37 * p_4);
        cf = pp_53.common_factor(*p);
        delete p;
    }
    cout << "." << flush;
    for (int i=0; i<2e+7; i++) {
        cf = pp_53.common_factor(37);
    }
    cout << "." << flush;
    for (int i=0; i<2e+7; i++) {
        cf = pp_22.common_factor(37);
    }
    cout << "." << flush;
    z = new mpz_class(0);
    for (int i=0; i<2e+7; i++) {
        pp_44.eval(*z);
    }
    cout << "." << flush;
    for (int i=0; i<2e+7; i++) {
        cf = (pp_55 == 1);
    }
    cout << "." << flush;
    pp = new PolyPair(-3, -2);
    for (int i=0; i<2e+7; i++) {
        *pp == 6;
    }
    cout << "." << flush;
    for (int i=0; i<2e+7; i++) {
        *pp == -6;
    }
    cout << "." << flush;
    for (int i=0; i<2e+7; i++) {
        pp_52 == p_5;
    }
    cout << "." << flush;
    for (int i=0; i<2e+7; i++) {
        pp_25 == pp_45;
    }
    cout << "." << flush;
    for (int i=0; i<2e+7; i++) {
        pp_45 == pp_45;
    }
    cout << "." << flush;
    for (int i=0; i<2e+7; i++) {
        pp_04 == pp_45;
    }
    cout << "." << flush;
    for (int i=0; i<2e+7; i++) {
        pp_40 == pp_45;
    }
    cout << "." << flush;
    for (int i=0; i<2e+7; i++) {
        pp_45 == pp_04;
    }
    cout << "." << flush;
    for (int i=0; i<2e+7; i++) {
        pp_45 == pp_40;
    }
    cout << "." << flush;
    for (int i=0; i<2e+7; i++) {
        pp_40 == pp_04;
    }
    cout << "." << flush;
    for (int i=0; i<1e+6; i++) {
        p = &(-3*p_5);
        q = &(-2*p_4);
        pp = new PolyPair(*p, *q);
        delete p;
        delete q;
        p = &(6*p_5);
        qq = new PolyPair(*p, p_4);
        *pp == *qq;
        delete pp;
        delete qq;
        delete p;
    }
    cout << "." << flush;
    for (int i=0; i<1e+6; i++) {
        p = &(-3*p_5);
        q = &(2*p_4);
        pp = new PolyPair(*p, *q);
        delete p;
        delete q;
        p = &(6*p_5);
        qq = new PolyPair(*p, p_4);
        *pp == *qq;
        delete pp;
        delete qq;
        delete p;
    }
    cout << "." << flush;
    for (int i=0; i<1e+7; i++) {
        pp = new PolyPair(p_4, p_1);
        qq = &(*pp + 5);
        delete pp;
        delete qq;
    }
    cout << "." << flush;
    for (int i=0; i<1e+7; i++) {
        pp = new PolyPair(-5, 1);
        qq = &(*pp + 5);
        delete pp;
        delete qq;
    }
    cout << "." << flush;
    for (int i=0; i<1e+7; i++) {
        pp = new PolyPair(3, p_4);
        qq = &(*pp + 5);
        delete pp;
        delete qq;
    }
    cout << "." << flush;
    for (int i=0; i<1e+7; i++) {
        pp = new PolyPair(1, -5);
        qq = &(*pp + 5);
        delete pp;
        delete qq;
    }
    cout << "." << flush;
    for (int i=0; i<1e+7; i++) {
        pp = new PolyPair(p_2, 1);
        qq = &(*pp + p_5);
        delete pp;
        delete qq;
    }
    cout << "." << flush;
    for (int i=0; i<1e+6; i++) {
        pp = new PolyPair(p_2, p_4);
        qq = new PolyPair(p_3, p_5);
        rr = &(*pp + *qq);
        delete pp;
        delete qq;
        delete rr;
    }
    cout << "." << flush;
    for (int i=0; i<1e+6; i++) {
        pp = new PolyPair(p_4, p_2);
        qq = new PolyPair(p_5, p_3);
        rr = &(*pp + *qq);
        delete pp;
        delete qq;
        delete rr;
    }
    cout << "." << flush;
    for (int i=0; i<1e+6; i++) {
        pp = new PolyPair(2, p_4);
        qq = new PolyPair(3, p_5);
        rr = &(*pp + *qq);
        delete pp;
        delete qq;
        delete rr;
    }
    cout << "." << flush;
    for (int i=0; i<1e+6; i++) {
        pp = new PolyPair(p_4, 4);
        qq = new PolyPair(p_5, 5);
        rr = &(*pp + *qq);
        delete pp;
        delete qq;
        delete rr;
    }
    cout << "." << flush;
    for (int i=0; i<1e+7; i++) {
        pp = new PolyPair(p_4, p_1);
        qq = &(*pp - 5);
        delete pp;
        delete qq;
    }
    cout << "." << flush;
    for (int i=0; i<1e+7; i++) {
        pp = new PolyPair(-5, 1);
        qq = &(*pp - 5);
        delete pp;
        delete qq;
    }
    cout << "." << flush;
    for (int i=0; i<1e+7; i++) {
        pp = new PolyPair(3, p_4);
        qq = &(*pp - 5);
        delete pp;
        delete qq;
    }
    cout << "." << flush;
    for (int i=0; i<1e+7; i++) {
        pp = new PolyPair(1, -5);
        qq = &(*pp - 5);
        delete pp;
        delete qq;
    }
    cout << "." << flush;
    for (int i=0; i<1e+7; i++) {
        pp = new PolyPair(p_2, 1);
        qq = &(*pp - p_5);
        delete pp;
        delete qq;
    }
    cout << "." << flush;
    for (int i=0; i<1e+6; i++) {
        pp = new PolyPair(p_2, p_4);
        qq = new PolyPair(p_3, p_5);
        rr = &(*pp - *qq);
        delete pp;
        delete qq;
        delete rr;
    }
    cout << "." << flush;
    for (int i=0; i<1e+6; i++) {
        pp = new PolyPair(p_4, p_2);
        qq = new PolyPair(p_5, p_3);
        rr = &(*pp - *qq);
        delete pp;
        delete qq;
        delete rr;
    }
    cout << "." << flush;
    for (int i=0; i<1e+6; i++) {
        pp = new PolyPair(2, p_4);
        qq = new PolyPair(3, p_5);
        rr = &(*pp - *qq);
        delete pp;
        delete qq;
        delete rr;
    }
    cout << "." << flush;
    for (int i=0; i<1e+6; i++) {
        pp = new PolyPair(p_4, 4);
        qq = new PolyPair(p_5, 5);
        rr = &(*pp - *qq);
        delete pp;
        delete qq;
        delete rr;
    }
    cout << "." << flush;
    for (int i=0; i<1e+7; i++) {
        pp = new PolyPair(p_4, p_1);
        qq = &(5 - *pp);
        delete pp;
        delete qq;
    }
    cout << "." << flush;
    for (int i=0; i<1e+7; i++) {
        pp = new PolyPair(-5, 1);
        qq = &(5 - *pp);
        delete pp;
        delete qq;
    }
    cout << "." << flush;
    for (int i=0; i<1e+7; i++) {
        pp = new PolyPair(3, p_4);
        qq = &(5 - *pp);
        delete pp;
        delete qq;
    }
    cout << "." << flush;
    for (int i=0; i<1e+7; i++) {
        pp = new PolyPair(1, -5);
        qq = &(5 - *pp);
        delete pp;
        delete qq;
    }
    cout << "." << flush;
    for (int i=0; i<1e+7; i++) {
        pp = new PolyPair(p_2, 1);
        qq = &(p_5 - *pp);
        delete pp;
        delete qq;
    }
    cout << "." << flush;
    for (int i=0; i<1e+6; i++) {
        pp = new PolyPair(p_2, p_4);
        qq = new PolyPair(p_3, p_5);
        rr = &(*qq - *pp);
        delete pp;
        delete qq;
        delete rr;
    }
    cout << "." << flush;
    for (int i=0; i<1e+6; i++) {
        pp = new PolyPair(p_4, p_2);
        qq = new PolyPair(p_5, p_3);
        rr = &(*qq - *pp);
        delete pp;
        delete qq;
        delete rr;
    }
    cout << "." << flush;
    for (int i=0; i<1e+6; i++) {
        pp = new PolyPair(2, p_4);
        qq = new PolyPair(3, p_5);
        rr = &(*qq - *pp);
        delete pp;
        delete qq;
        delete rr;
    }
    cout << "." << flush;
    for (int i=0; i<1e+6; i++) {
        pp = new PolyPair(p_4, 4);
        qq = new PolyPair(p_5, 5);
        rr = &(*qq - *pp);
        delete pp;
        delete qq;
        delete rr;
    }
    cout << "." << flush;
    for (int i=0; i<1e+7; i++) {
        pp = new PolyPair(p_4, p_5);
        qq = &(*pp * 5);
        delete pp;
        delete qq;
    }
    cout << "." << flush;
    for (int i=0; i<1e+7; i++) {
        pp = new PolyPair(p_4, p_5);
        qq = &(5 * (*pp));
        delete pp;
        delete qq;
        pp = new PolyPair(p_4, p_5);
        qq = new PolyPair(p_5, p_4);
        rr = &((*qq) * (*pp));
        delete rr;
        delete pp;
        delete qq;
    }
    cout << "." << flush;
    for (int i=0; i<1e+6; i++) {
        pp = new PolyPair(p_4, p_5);
        p = new Polynomial({0, 1, 0, 1});
        qq = &(*pp * (*p));
        delete p;
        delete pp;
        delete qq;
    }
    cout << "." << flush;
    for (int i=0; i<1e+6; i++) {
        pp = new PolyPair(p_4, p_5);
        p = new Polynomial({0, 1, 0, 1});
        qq = &(*p * (*pp));
        delete p;
        delete pp;
        delete qq;
    }
    cout << "." << flush;
    for (int i=0; i<1e+6; i++) {
        pp = new PolyPair(p_4, p_5);
        qq = new PolyPair(p_5, p_4);
        rr = &((*qq) * (*pp));
        delete rr;
        delete pp;
        delete qq;
    }
    cout << "." << flush;
    for (int i=0; i<1e+6; i++) {
        p = new Polynomial({6, 6});
        pp = new PolyPair(*p, p_4);
        qq = &(*pp / 3);
        delete p;
        delete pp;
        delete qq;
    }
    cout << "." << flush;
    for (int i=0; i<1e+7; i++) {
        p = new Polynomial(3);
        q = new Polynomial(2);
        pp = new PolyPair(*p, *q);
        z = &(30 / *pp); 
        delete pp;
        delete p;
        delete q;
        delete z;
    }
    cout << "." << flush;
    for (int i=0; i<1e+6; i++) {
        p = &(3*p_2);
        q = &(10*p_5);
        pp = new PolyPair(*p, *q);
        r = new Polynomial(6);
        qq = &(*pp / *r); 
        delete pp;
        delete qq;
        delete p;
        delete q;
        delete r;
    }
    cout << "." << flush;
    for (int i=0; i<1e+7; i++) {
        p = new Polynomial(-2);
        q = new Polynomial(3);
        pp = new PolyPair(*p, *q);
        r = new Polynomial({-30 -30});
        delete p;
        p = &(*r / *pp); 
        delete pp;
        delete p;
        delete q;
        delete r;
    }
    cout << "." << flush;
    for (int i=0; i<1e+6; i++) {
        p = new Polynomial(-2);
        q = new Polynomial(3);
        pp = new PolyPair(*p, *q);
        delete p;
        delete q;
        p = new Polynomial({3, 3});
        q = new Polynomial({0, 0, 0, 0, 0, 10});
        qq = new PolyPair(*p, *q);
        rr = &(*qq / *pp); 
        delete pp;
        delete qq;
        delete rr;
        delete p;
        delete q;
    }
    cout << "." << flush;
    if (testing_total == 0) {cout << endl << "ALL TESTS PASS!" << endl;}
    else {cout << testing_total << " tests failed." << endl; }
}