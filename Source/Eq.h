#pragma once
#include <algorithm>
#include <cmath>
#include <complex>

// RBJ-cookbook biquad. No allocation, safe for the audio thread.
struct Biquad
{
    enum Type { LowShelf, Peak, HighShelf };
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;

    void set (Type t, double sr, double f, double gainDb, double q)
    {
        constexpr double pi = 3.14159265358979323846;
        f = std::min (std::max (f, 10.0), sr * 0.45);
        const double A  = std::pow (10.0, gainDb / 40.0);
        const double w0 = 2.0 * pi * f / sr;
        const double cw = std::cos (w0), sw = std::sin (w0);
        double n0, n1, n2, d0, d1, d2;

        if (t == Peak)
        {
            const double al = sw / (2.0 * std::max (q, 0.05));
            n0 = 1.0 + al * A;  n1 = -2.0 * cw;  n2 = 1.0 - al * A;
            d0 = 1.0 + al / A;  d1 = -2.0 * cw;  d2 = 1.0 - al / A;
        }
        else
        {
            const double al  = sw / std::sqrt (2.0);          // shelf slope S = 1
            const double tsa = 2.0 * std::sqrt (A) * al;
            if (t == LowShelf)
            {
                n0 = A * ((A + 1) - (A - 1) * cw + tsa);
                n1 = 2 * A * ((A - 1) - (A + 1) * cw);
                n2 = A * ((A + 1) - (A - 1) * cw - tsa);
                d0 = (A + 1) + (A - 1) * cw + tsa;
                d1 = -2 * ((A - 1) + (A + 1) * cw);
                d2 = (A + 1) + (A - 1) * cw - tsa;
            }
            else
            {
                n0 = A * ((A + 1) + (A - 1) * cw + tsa);
                n1 = -2 * A * ((A - 1) + (A + 1) * cw);
                n2 = A * ((A + 1) + (A - 1) * cw - tsa);
                d0 = (A + 1) - (A - 1) * cw + tsa;
                d1 = 2 * ((A - 1) - (A + 1) * cw);
                d2 = (A + 1) - (A - 1) * cw - tsa;
            }
        }
        b0 = n0 / d0;  b1 = n1 / d0;  b2 = n2 / d0;
        a1 = d1 / d0;  a2 = d2 / d0;
    }

    void reset() { z1 = z2 = 0.0; }

    float process (float x)
    {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return (float) y;
    }

    double magnitudeDb (double f, double sr) const
    {
        constexpr double pi = 3.14159265358979323846;
        const std::complex<double> zi = std::polar (1.0, -2.0 * pi * f / sr);
        const auto num = b0 + b1 * zi + b2 * zi * zi;
        const auto den = 1.0 + a1 * zi + a2 * zi * zi;
        return 20.0 * std::log10 (std::abs (num) / std::abs (den) + 1e-12);
    }
};
