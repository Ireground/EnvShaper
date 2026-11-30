#pragma once
#include <cmath>
#include <algorithm>
#include <cstring>

// The envelope: 4 points, 3 bendable segments.
// x = time (0..1 of the TIME range), y = level (1 = 0 dB / unchanged, 0 = silence).
namespace Env
{
    struct Shape
    {
        float y0 = 1.0f;                 // start level (point 0 is always at time 0)
        float x1 = 0.03f, y1 = 1.0f;     // attack peak
        float x2 = 0.35f, y2 = 1.0f;     // hold end
        float x3 = 1.0f,  y3 = 0.0f;     // release end (level is held after this)
        float b1 = 0.0f, b2 = 0.0f, b3 = 0.35f;  // bends, -1..1

        bool operator== (const Shape& o) const
        {
            return std::memcmp (this, &o, sizeof (Shape)) == 0;
        }
        bool operator!= (const Shape& o) const { return ! (*this == o); }

        // keep the points in time order
        Shape sanitised() const
        {
            Shape s = *this;
            s.x1 = std::clamp (s.x1, 0.0f, 1.0f);
            s.x2 = std::clamp (s.x2, s.x1, 1.0f);
            s.x3 = std::clamp (s.x3, s.x2, 1.0f);
            return s;
        }
    };

    constexpr float bendRange = 10.0f;

    // 0..1 -> 0..1. bend 0 = straight line.
    inline float bendCurve (float t, float bend)
    {
        const float k = bend * bendRange;
        if (std::abs (k) < 1.0e-3f) return t;
        return (std::exp (k * t) - 1.0f) / (std::exp (k) - 1.0f);
    }

    // value of bendCurve at t = 0.5 -> bend (for dragging the middle handle)
    inline float bendFromMidValue (float f)
    {
        f = std::clamp (f, 0.005f, 0.995f);
        return std::clamp (2.0f * std::log (1.0f / f - 1.0f) / bendRange, -1.0f, 1.0f);
    }

    inline float segment (float u, float xa, float ya, float xb, float yb, float bend)
    {
        if (xb - xa < 1.0e-6f) return yb;
        const float t = std::clamp ((u - xa) / (xb - xa), 0.0f, 1.0f);
        return ya + (yb - ya) * bendCurve (t, bend);   // flat segment stays exactly flat
    }

    // u = 0..1 (time across the graph). Shape must be sanitised.
    inline float evalY (const Shape& s, float u)
    {
        if (u <= s.x1) return segment (u, 0.0f, s.y0, s.x1, s.y1, s.b1);
        if (u <= s.x2) return segment (u, s.x1, s.y1, s.x2, s.y2, s.b2);
        if (u <= s.x3) return segment (u, s.x2, s.y2, s.x3, s.y3, s.b3);
        return s.y3;
    }

    // Vertical axis is in dB: top = 0 dB, each 20 % = 12 dB, bottom = silence.
    constexpr float dbRange = 60.0f;

    inline float yToDb (float y) { return (y - 1.0f) * dbRange; }

    inline float yToGain (float y)
    {
        if (y >= 1.0f) return 1.0f;                     // exactly unity: bit-for-bit untouched
        if (y <= 0.0f) return 0.0f;
        float g = std::pow (10.0f, yToDb (y) * 0.05f);
        if (y < 0.05f) g *= y / 0.05f;                  // smooth slide into true silence
        return g;
    }
}
