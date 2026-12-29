#pragma once

#include "omarchy.hpp"

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <random>

namespace life {

enum class Scene { BigBang, War, Panspermia, Invasion, Omarchy, Galaxy, Kaleidoscope, Eclipse, Circuit, Count };
inline constexpr const char* sceneNames[] = {
    "big-bang", "war", "panspermia", "invasion", "omarchy", "galaxy", "kaleidoscope", "eclipse", "circuit"
};

namespace scene_detail {

inline constexpr double Tau = 6.283185307179586;

struct Offset { int x; int y; };

template<class Put>
class Seeder {
public:
    Seeder(int width, int height, Rule rule, std::mt19937& random, Put& put)
        : w(width), h(height), span(std::min(w, h)), rule(rule), random(random), put(put) {}

    void small() {
        cloud(w / 2, h / 2, std::min(3.0, span * 0.35), 0, 0.40);
        ship(w / 2, h / 2, 1, 1, 1);
    }

    void bigBang() {
        const int cx = x(0.48), cy = y(0.50);
        const double phase = unit() * Tau;
        radial(cx, cy, span * 0.48, [&](int px, int py, double r, double angle) {
            const double t = angle + phase;
            const int team = std::cos(3 * t) < 0;
            const double ray = std::pow(std::max(0.0, std::cos(11 * t + r * 0.1)), 9);
            const double shell = std::abs(std::sin(r / span * 42 + 0.5 * std::sin(5 * t)));
            const double core = std::max(0.0, 1 - r / (span * 0.16));
            const double density = 0.68 * core + 0.34 * ray + 0.21 * (shell < 0.19) * (1 - r / span);
            ink(px, py, team, density * (1 - r / (span * 0.64)));
        });
        for (int i = 0; i < 11; ++i) {
            const double angle = phase + i * Tau / 11;
            const double radius = span * (0.23 + 0.23 * unit());
            const double dx = std::cos(angle), dy = std::sin(angle);
            ship(cx + snap(radius * dx), cy + snap(radius * dy), i % 2, sign(dx), sign(dy));
        }
        for (int i = 0; i < 5; ++i) {
            const double angle = phase + i * Tau / 5;
            bloom(cx + snap(span * 0.12 * std::cos(angle)),
                  cy + snap(span * 0.12 * std::sin(angle)), i % 2, i < 3 ? -1 : 1);
        }
    }

    void war() {
        const double phase = (unit() - 0.5) * 0.8;
        for (int team = 0; team < 2; ++team) {
            const int inward = team == 0 ? 1 : -1;
            for (int py = y(0.08); py <= y(0.92); ++py) {
                const double wave = std::cos(Tau * py / h + phase);
                const int edge = x(0.50 - inward * (0.12 + 0.06 * wave));
                for (int dx = 0; dx < std::max(3, span / 12); ++dx) {
                    const double density = dx < 2 ? 0.44 : (dx % 4 == 0 ? 0.30 : 0.09);
                    ink(edge - inward * dx, py, team, density);
                }
                if (py % std::max(7, h / 8) == 3) {
                    bloom(edge - inward * 2, py, team, inward);
                    ship(edge + inward * 2, py + 2, team, inward, sign(wave));
                }
            }
            const int squadrons = std::clamp(h / 7, 4, 14);
            for (int i = 0; i < squadrons; ++i) {
                const int py = y((i + 1.0) / (squadrons + 1));
                const double front = 0.25 + 0.043 * (i % 3);
                const int flank = i % 2 ? 1 : -1;
                ship(x(0.5 - inward * front), py, team, inward, flank);
                ship(x(0.5 - inward * (front + 0.08)), py + flank * 3, team, inward, flank);
            }
        }
        cloud(x(0.50), y(0.32), span * 0.055, 0, 0.48);
        cloud(x(0.50), y(0.68), span * 0.055, 1, 0.48);
    }

    void panspermia() {
        const int cx = x(0.67), cy = y(0.62);
        const double radius = span * 0.25;
        const double phase = unit() * Tau;
        radial(cx, cy, radius * 1.27, [&](int px, int py, double r, double angle) {
            const double slope = std::cos(angle + 0.65);
            const double bands = std::sin((py - cy) * 0.81 + std::sin((px - cx) * 0.36 + phase));
            const double shore = std::cos(5 * angle + phase) + 0.68 * std::sin(9 * angle - phase);
            if (r < radius) {
                const double edge = r > radius - 2 ? 0.34 : 0.05;
                ink(px, py, 0, edge + 0.28 * (bands > 0.18) * (0.62 + slope * 0.38));
            } else if (r < radius + 2 + shore) {
                ink(px, py, 1, 0.42);
            }
        });
        for (int i = 0; i < 3; ++i) {
            const double angle = 2.65 + i * 0.62;
            const int hx = cx + snap(std::cos(angle) * radius * 1.12);
            const int hy = cy - snap(std::sin(angle) * radius * 1.12);
            const int length = std::max(6, snap(span * (0.23 + i * 0.07)));
            for (int d = 2; d < length; ++d) {
                const int tx = hx - d, ty = hy - snap(d * (0.14 + 0.42 * i) + d * d * 0.18 / length);
                const double fade = 1 - static_cast<double>(d) / length;
                if (unit() < fade) cloud(tx, ty, 1 + 1.8 * fade, 1, 0.23 * fade);
            }
            bloom(hx, hy, 1, 1);
            ship(hx - 3, hy - 4, 1, 1, 1);
        }
        const int moon = x(0.84);
        cloud(moon, y(0.18), span * 0.060, 0, 0.45);
        bloom(moon, y(0.18), 0, -1);
    }

    void invasion() {
        const int cx = x(0.50), cy = y(0.19);
        const double radius = span * 0.23;
        radial(cx, cy, radius * 1.05, [&](int px, int py, double, double) {
            const double dx = px - cx, dy = (py - cy) * 2.4;
            const double r = std::hypot(dx, dy);
            if (std::abs(r - radius) < 1.6 || (std::abs(dy) < 3.6 && std::abs(dx) < radius * 0.76)) {
                ink(px, py, 1, 0.64);
            }
        });
        const int fleet = std::clamp(w / 13, 3, 11);
        for (int row = 0; row < 2; ++row) {
            for (int i = 0; i < fleet; ++i) {
                const double position = 0.17 + 0.66 * (i + 0.5 * row) / (fleet - 0.5);
                const int px = x(position), py = y(0.35 + row * 0.17 + std::abs(position - 0.5) * 0.28);
                if (span >= 30) {
                    pattern(px, py, 1, 1, 1, {{-4, -1}, {-3, 0}, {-2, 0}, {-2, 1}, {-1, 2},
                                             {0, 1}, {1, 2}, {2, 1}, {2, 0}, {3, 0}, {4, -1}});
                } else {
                    ship(px, py, 1, sign(0.5 - position), 1);
                }
                if (row == 1 && i % 2 == 0) ship(px, py + 5, 1, sign(0.5 - position), 1);
            }
        }
        for (int px = x(0.12); px <= x(0.88); px += std::max(4, w / 24)) {
            const double distance = static_cast<double>(px - cx) / w;
            const int py = y(0.87 - 0.66 * distance * distance);
            if (unit() < 0.8) cloud(px, py, std::max(2.0, span * 0.044), 0, 0.42);
            if (unit() < 0.35) ship(px, py - 3, 0, sign(-distance), -1);
        }
    }

    void galaxy() {
        const int cx = x(0.50), cy = y(0.50);
        const double radius = span * 0.45;
        const double phase = unit() * Tau;
        radial(cx, cy, radius, [&](int px, int py, double r, double angle) {
            const double fraction = r / radius;
            const double twist = angle - 4.2 * fraction + phase;
            const double core = std::max(0.0, 1 - fraction * (4 + 2 * std::abs(std::sin(angle + phase))));
            const double lane = std::max(0.0, std::cos(2 * twist));
            const double clumps = 0.85 + 0.15 * std::sin(r * 0.38 + angle * 2);
            const double density = 0.76 * core + 1.05 * lane * lane * clumps * (1 - fraction * 0.38);
            ink(px, py, std::cos(twist) > 0, density);
        });
        for (int arm = 0; arm < 2; ++arm) {
            for (int i = 2; i <= 6; ++i) {
                const double fraction = i / 7.0;
                const double angle = arm * Tau / 2 + 4.2 * fraction - phase;
                const double dx = std::cos(angle), dy = std::sin(angle);
                const int px = cx + snap(dx * fraction * radius), py = cy + snap(dy * fraction * radius);
                if (i % 2 == 0) bloom(px, py, 1 - arm, sign(-dy));
                else ship(px, py, 1 - arm, sign(-dy), sign(dx));
            }
        }
    }

    void kaleidoscope() {
        const int cx = (w - 1) / 2, cy = (h - 1) / 2;
        const double radius = span * 0.46;
        const double phase = (unit() - 0.5) * 0.8;
        for (int dx = 0; dx <= radius; ++dx) {
            for (int dy = 0; dy <= dx; ++dy) {
                const double distance = std::hypot(dx, dy) / radius;
                if (distance > 1) continue;
                const double angle = std::atan2(dy, dx);
                const double petal = 0.21 * std::cos(8 * angle);
                const double ribbon = std::sin(18 * distance + phase + 5 * petal);
                const double tessera = std::sin((dx + dy) * 0.82) * std::sin((dx - dy) * 0.82);
                const double density = 0.53 * (std::abs(ribbon) < 0.29)
                    + 0.36 * (tessera > 0.21 && distance < 0.78 + petal)
                    + 0.53 * (distance < 0.10);
                if (unit() >= density) continue;
                const int layer = static_cast<int>(distance * 5);
                for (int sx : {-1, 1}) {
                    for (int sy : {-1, 1}) {
                        const int team = (layer + (sx != sy)) % 2;
                        cell(cx + sx * dx, cy + sy * dy, team);
                        cell(cx + sx * dy, cy + sy * dx, team);
                    }
                }
            }
        }
    }

    void eclipse() {
        const int cx = x(0.50), cy = y(0.51);
        const double radius = span * 0.32;
        const double phase = -0.70 + (unit() - 0.5) * 0.8;
        const double mx = radius * 0.18 * std::cos(phase), my = radius * 0.18 * std::sin(phase);
        radial(cx, cy, radius * 1.42, [&](int px, int py, double r, double angle) {
            const double shadow = std::hypot(px - cx + mx, py - cy + my);
            if (shadow < radius * 0.98) return;
            const double rays = std::pow(std::max(0.0, std::cos(15 * angle + r * 0.25)), 3);
            const double glow = std::max(0.0, 1 - std::abs(r - radius) / (radius * 0.42));
            const double density = r > radius ? 0.69 * glow * glow * rays : 0.26 + 0.69 * glow;
            ink(px, py, std::sin(angle - phase) < 0, density);
        });
        for (int i = 0; i < 9; ++i) {
            const double angle = phase + (i - 4) * 0.24;
            const double dx = std::cos(angle), dy = std::sin(angle);
            const double ejection = radius * (1.15 + unit() * 0.30);
            ship(cx + snap(ejection * dx), cy + snap(ejection * dy), i % 2, sign(dx), sign(dy));
        }
        bloom(cx - snap(radius * 1.3), cy + snap(radius * 0.64), 0, -1);
    }

    void circuit() {
        const int cx = x(0.50), cy = y(0.50);
        const int chip = std::max(4, span / 7);
        chipFrame(cx, cy, chip, 0);
        for (int side : {-1, 1}) {
            const int endpoint = cx + side * (w / 3);
            for (int lane = -2; lane <= 2; ++lane) {
                const int py = cy + lane * std::max(2, chip / 3);
                const int bentY = cy + lane * std::max(5, h / 12) + side * 3;
                const int start = cx + side * chip;
                const int elbow = start + (endpoint - start) * (5 - std::abs(lane)) / 7;
                const int team = side > 0;
                trace(start, py, elbow, py, team);
                trace(elbow, py, elbow, bentY, team);
                trace(elbow, bentY, endpoint, bentY, team);
                cloud(endpoint, bentY, std::max(2.0, span * 0.046), team, 0.51);
                ship(elbow + side * 3, bentY + 2, team, -side, -1);
            }
            const int satelliteY = cy - side * h / 4;
            const int satelliteX = cx + side * w / 8;
            trace(cx, cy - side * chip, cx, satelliteY, side > 0);
            trace(cx, satelliteY, satelliteX, satelliteY, side > 0);
            chipFrame(satelliteX, satelliteY, std::max(2, chip / 2), side > 0);
        }
        bloom(cx, cy, 0, 1);
    }

private:
    static int snap(double value) { return static_cast<int>(std::lround(value)); }
    static int sign(double value) { return value < 0 ? -1 : 1; }
    int x(double fraction) const { return snap((w - 1) * fraction); }
    int y(double fraction) const { return snap((h - 1) * fraction); }

    double unit() { return std::generate_canonical<double, 32>(random); }

    static int wrap(int value, int bound) {
        const int remainder = value % bound;
        return remainder < 0 ? remainder + bound : remainder;
    }

    void cell(int px, int py, int team) { put(wrap(px, w), wrap(py, h), team); }

    void ink(int px, int py, int team, double density) {
        if (unit() < density) cell(px, py, team);
    }

    template<class Draw>
    void radial(int cx, int cy, double radius, Draw draw) {
        const int bound = static_cast<int>(radius);
        for (int dy = std::max(-cy, -bound); dy <= std::min(h - cy - 1, bound); ++dy) {
            for (int dx = std::max(-cx, -bound); dx <= std::min(w - cx - 1, bound); ++dx) {
                const double distance = std::hypot(dx, dy);
                if (distance <= radius) draw(cx + dx, cy + dy, distance, std::atan2(dy, dx));
            }
        }
    }

    void cloud(int cx, int cy, double radius, int team, double density) {
        radial(cx, cy, radius, [&](int px, int py, double r, double) {
            ink(px, py, team, density * (1 - 0.48 * r / radius));
        });
    }

    void pattern(int px, int py, int team, int sx, int sy, std::initializer_list<Offset> offsets) {
        for (auto point : offsets) cell(px + sx * point.x, py + sy * point.y, team);
    }

    void ship(int px, int py, int team, int sx, int sy) {
        if (rule == Rule::Brain) {
            pattern(px, py, team, sx, sy, {{-1, -1}, {-1, 0}, {1, -1}});
        } else {
            pattern(px, py, team, sx, sy, {{0, -1}, {1, 0}, {-1, 1}, {0, 1}, {1, 1}});
        }
    }

    void bloom(int px, int py, int team, int sx) {
        if (rule == Rule::HighLife) {
            pattern(px, py, team, sx, 1, {{0, -2}, {1, -2}, {2, -2}, {-1, -1}, {2, -1}, {-2, 0},
                                       {2, 0}, {-2, 1}, {1, 1}, {-2, 2}, {-1, 2}, {0, 2}});
        } else if (rule == Rule::Brain) {
            pattern(px, py, team, sx, 1, {{-2, 0}, {-1, 0}, {1, -1}, {2, -1}, {1, 2}, {2, 2}});
        } else {
            pattern(px, py, team, sx, 1, {{-2, -1}, {0, 0}, {-3, 1}, {-2, 1}, {1, 1}, {2, 1}, {3, 1}});
        }
    }

    void trace(int x1, int y1, int x2, int y2, int team) {
        // All traces are horizontal or vertical. Gaps break the lines into short fuses.
        const int length = std::abs(x2 - x1) + std::abs(y2 - y1);
        const int dx = (x2 > x1) - (x2 < x1), dy = (y2 > y1) - (y2 < y1);
        for (int i = 0; i <= length; ++i) {
            if (i % 7 != 5) ink(x1 + i * dx, y1 + i * dy, team, 0.84);
        }
    }

    void chipFrame(int cx, int cy, int half, int team) {
        for (int side : {-1, 1}) {
            const int left = cx - half + 1, right = cx + half - 1;
            const int top = cy - half + 1, bottom = cy + half - 1;
            trace(left, cy + side * half, right, cy + side * half, team);
            trace(cx + side * half, top, cx + side * half, bottom, team);
            const int pitch = std::max(2, half / 3);
            for (int pin = -half + pitch; pin < half; pin += pitch) {
                cell(cx + pin, cy + side * (half + 1), team);
                cell(cx + side * (half + 1), cy + pin, team);
            }
        }
    }

    int w;
    int h;
    int span;
    Rule rule;
    std::mt19937& random;
    Put& put;
};

} // namespace scene_detail

template<class Put>
void seedScene(Scene scene, int w, int h, Rule rule, std::mt19937& rng, Put put) {
    if (w < 1 || h < 1) return;
    if (scene == Scene::Omarchy) {
        seedOmarchy(w, h, rng, put);
        return;
    }
    scene_detail::Seeder<Put> sceneSeeder(w, h, rule, rng, put);
    if (std::min(w, h) < 12) {
        sceneSeeder.small();
        return;
    }
    switch (scene) {
    case Scene::BigBang: sceneSeeder.bigBang(); break;
    case Scene::War: sceneSeeder.war(); break;
    case Scene::Panspermia: sceneSeeder.panspermia(); break;
    case Scene::Invasion: sceneSeeder.invasion(); break;
    case Scene::Galaxy: sceneSeeder.galaxy(); break;
    case Scene::Kaleidoscope: sceneSeeder.kaleidoscope(); break;
    case Scene::Eclipse: sceneSeeder.eclipse(); break;
    case Scene::Circuit: sceneSeeder.circuit(); break;
    case Scene::Omarchy:
    case Scene::Count: break;
    }
}

} // namespace life
