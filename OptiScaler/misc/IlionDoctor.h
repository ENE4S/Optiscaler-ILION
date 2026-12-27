#pragma once

// ILION designs: the Doctor, whether frame generation keeps inside what plays well. Only its rules: what it is fed
// comes from counters that already exist, and it is drawn by the menu. Nothing of OptiScaler nor drawing here, so it can
// be tested on its own.
//   Frame()   every present, a few comparisons: finds the hitches of the game's own frames
//   Second()  once a second, with the figures read then
// The game is judged while it is played. The open menu costs frames too, so the figures of the last seconds of play stay
// while it is open, until a setting changes: from then on they are the live ones.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <deque>
#include <string>

namespace IlionDoctor
{
enum Level : int
{
    Unknown = -1,
    Good = 0,
    Fair = 1,
    Bad = 2
};

// Where a figure is in its scale: 0 worst, 1 best, with bad / fair / good in equal thirds
struct Scale
{
    double worst, bad, good, best;

    float Place(double value) const
    {
        const auto part = [&](double from, double to) { return std::clamp((value - from) / (to - from), 0.0, 1.0); };
        const bool up = best > worst;
        if (up ? value < bad : value > bad)
            return (float) (part(worst, bad) / 3.0);
        if (up ? value < good : value > good)
            return (float) (1.0 / 3.0 + part(bad, good) / 3.0);
        return (float) (2.0 / 3.0 + part(good, best) / 3.0);
    }

    Level Of(double value) const
    {
        const bool up = best > worst;
        return (up ? value < bad : value > bad) ? Bad : (up ? value < good : value > good) ? Fair : Good;
    }
};

inline constexpr Scale kRealFps { 0.0, 45.0, 60.0, 120.0 };
inline constexpr Scale kLatency { 100.0, 60.0, 40.0, 10.0 };   // ms
inline constexpr Scale kHitches { 12.0, 6.0, 2.0, 0.0 };       // in the last minute of play
inline constexpr Scale kVram { 100.0, 95.0, 85.0, 40.0 };      // % of what Windows lets the game use
inline constexpr Scale kUpscaler { 14.0, 10.0, 3.0, 0.5 };     // ms
inline constexpr Scale kHeight { 360.0, 530.0, 700.0, 1080.0 }; // lines the game renders
inline constexpr Scale kRatio { 3.5, 2.95, 2.05, 1.0 };         // screen / what the game renders

// The picture the upscaler starts from: its lines, and how much it has to enlarge them (that alone is never bad)
inline float PicturePlace(double height, double ratio) { return (std::min)(kHeight.Place(height), (std::max)(kRatio.Place(ratio), 0.34f)); }
inline Level LevelAt(float place) { return place < 1.0f / 3.0f ? Bad : place < 2.0f / 3.0f ? Fair : Good; }

// A lamp doesn't blink: a new state has to last three seconds
struct Lamp
{
    Level shown = Unknown, next = Unknown;
    int held = 0;

    void Feed(Level now)
    {
        if (now == shown || shown == Unknown || now == Unknown)
        {
            shown = next = now;
            held = 0;
            return;
        }
        held = now == next ? held + 1 : 1;
        next = now;
        if (held >= 3)
        {
            shown = now;
            held = 0;
        }
    }
};

// What is read once a second; negative: not measured
struct Reading
{
    double realFps = -1.0, finalFps = -1.0, latencyMs = -1.0, vramUsedGb = -1.0, vramShare = -1.0;
    int asked = 0, applied = 0; // multiplier; applied 0: not counted
    double times = 0.0;         // the same counted, whole or not
    bool failed = false;        // the generator says it can't, or its frames don't reach the screen
};

struct Figures : Reading
{
    bool any = false;
    bool live = false; // read now, with the menu open; else the last seconds of play
    int hitches = -1;  // last minute of play, -1 not enough play yet
};

class Doctor
{
  public:
    static constexpr double kSettleMs = 3000.0, kMinuteMs = 60000.0;
    static constexpr size_t kWindow = 30, kEnough = 5;

    // Every present. realFrames: the counter of the game's own frames
    void Frame(double now, uint64_t realFrames, bool playing)
    {
        if (!playing)
        {
            _last = 0.0;
            _settle = now + kSettleMs;
            return;
        }
        if (_last > 0.0 && realFrames == _frames)
            return;
        const double taken = _last > 0.0 && realFrames > _frames ? (now - _last) / (double) (realFrames - _frames) : 0.0;
        _last = now;
        _frames = realFrames;
        if (taken <= 0.0)
            return;
        // A load or a switch of window, not a hitch
        if (taken > 1000.0)
        {
            _settle = now + kSettleMs;
            return;
        }
        if (now < _settle)
        {
            _usual = _usual <= 0.0 ? taken : _usual + (taken - _usual) * 0.1;
            return;
        }
        _played += taken;
        if (_usual > 0.0 && taken > _usual * 2.0 && taken - _usual > 12.0 && (_hitches.empty() || _played - _hitches.back() > 500.0))
            _hitches.push_back(_played);
        _usual = _usual <= 0.0 ? taken : _usual + ((std::min)(taken, _usual * 2.0) - _usual) * 0.05;
        while (!_hitches.empty() && _played - _hitches.front() > kMinuteMs)
            _hitches.pop_front();
    }

    // Once a second while it generates. conditions: whatever makes the older figures not comparable
    void Second(double now, const Reading& reading, bool menuOpen, const std::string& conditions)
    {
        if (conditions != _conditions)
        {
            _conditions = conditions;
            _play.clear();
            _live.clear();
            _hitches.clear();
            _played = 0.0;
            _usual = 0.0;
            _changed = now;
            _settle = now + kSettleMs;
        }
        if (!menuOpen)
            _live.clear();
        if (now < (menuOpen ? _changed + 2000.0 : _settle))
            return;
        auto& window = menuOpen ? _live : _play;
        window.push_back(reading);
        while (window.size() > (menuOpen ? (size_t) 4 : kWindow))
            window.pop_front();

        const Figures f = Get();
        real.Feed(f.realFps > 0.0 ? kRealFps.Of(f.realFps) : Unknown);
        latency.Feed(f.latencyMs >= 0.0 ? kLatency.Of(f.latencyMs) : Unknown);
        hitches.Feed(f.hitches >= 0 ? kHitches.Of(f.hitches) : Unknown);
        multiplier.Feed(f.failed ? Bad : f.applied <= 0 || f.asked <= 0 ? Unknown : (f.times > 0.0 ? f.times < f.asked - 0.25 : f.applied < f.asked) ? Fair : Good);
        vram.Feed(f.vramShare >= 0.0 ? kVram.Of(f.vramShare) : Unknown);
    }

    void Clear()
    {
        const Doctor fresh;
        *this = fresh;
    }

    Figures Get() const
    {
        const bool play = _play.size() >= kEnough || _live.empty();
        const auto& window = play ? _play : _live;
        Figures f;
        if (window.empty())
            return f;
        f.any = true;
        f.live = !play;
        const auto mean = [&](double Reading::* what)
        {
            double sum = 0.0;
            int n = 0;
            for (const auto& r : window)
                if (r.*what >= 0.0)
                    sum += r.*what, n++;
            return n > 0 ? sum / n : -1.0;
        };
        const Reading& last = window.back();
        f.realFps = mean(&Reading::realFps);
        f.finalFps = mean(&Reading::finalFps);
        f.latencyMs = mean(&Reading::latencyMs);
        f.vramUsedGb = last.vramUsedGb;
        f.vramShare = last.vramShare;
        f.asked = last.asked;
        f.applied = last.applied;
        f.times = last.times;
        f.failed = last.failed;
        f.hitches = _played >= 10000.0 ? (int) _hitches.size() : -1;
        return f;
    }

    Lamp real, latency, hitches, multiplier, vram;

  private:
    double _last = 0.0, _settle = 0.0, _changed = 0.0, _usual = 0.0, _played = 0.0;
    uint64_t _frames = 0;
    std::deque<double> _hitches; // when, in milliseconds of play
    std::deque<Reading> _play, _live;
    std::string _conditions;
};
} // namespace IlionDoctor
