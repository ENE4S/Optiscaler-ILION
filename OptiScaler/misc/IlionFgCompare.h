#pragma once

// ILION: comparison of the frame generators that can be switched while the game runs. The player stands still with FG
// still and asks for each test from Benchmark: the reference without FG is taken first, each one is kept in its own column.
//   base FPS   PRESENT_START markers of the game, one per game frame, the same counter with and without FG. A game
//              without them: its presents with FG off, its DLSSG evaluations with FG on (both one per game frame)
//   final FPS  presents of the game's swapchain, generated frames included
//   latency    IlionLatency: simulation start -> end of the GPU work of the game's own frame, generated ones left out.
//              Only shown as a change over the reference
//   multiplier final / base
// Everything is counted in the same window. A second counter checks the first; when they disagree, the multiplier isn't
// a whole number or the figures are missing, the test is refused with its reason and nothing is shown for it. The
// margins are the 95 % interval of the one second blocks of each test: a change inside its margin is not a change.
// No drawing and nothing of OptiScaler here, so it can be tested on its own.

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace IlionFgCompare
{
// Counters, always on: one addition each
inline std::atomic<uint64_t> gameFrames { 0 };
inline std::atomic<uint64_t> presents { 0 };
inline std::atomic<uint64_t> syncedPresents { 0 };

inline void NoteMarker(uint32_t type)
{
    if (type == 4) // PRESENT_START
        gameFrames.fetch_add(1, std::memory_order_relaxed);
}

inline void NotePresent(uint32_t syncInterval)
{
    presents.fetch_add(1, std::memory_order_relaxed);
    if (syncInterval > 0)
        syncedPresents.fetch_add(1, std::memory_order_relaxed);
}

constexpr double kSettleMs = 3000.0;
constexpr double kMeasureMs = 10000.0;
constexpr double kBlockMs = 1000.0;
constexpr int kMaxMultiplier = 8;

struct Input
{
    double nowMs = 0.0;
    bool menuOpen = false;
    bool generating = false;
    bool live = true;       // the generator can be switched without a restart
    bool failed = false;    // the generator reports it generates nothing: its presents would be repeated frames
    bool dynamic = false;   // the multiplier changes by itself
    bool limited = false;   // an FPS limit or V-Sync holds the rate
    std::string provider;
    int asked = 0;          // multiplier asked for
    uint64_t frames = 0, evaluations = 0, presents = 0;
    uint64_t latencyFrames = 0;
    double latencyMs = 0.0;
    std::string conditions; // what has to stay the same; empty: not known now
};

struct Value
{
    double mean = 0.0;
    double margin = 0.0; // 95 % interval
    bool valid = false;
};

struct Figures
{
    Value base, latency;
    double finalFps = 0.0;
    double multiplier = 0.0;
    bool markers = false; // base counted by the game's markers
    bool limited = false;
};

enum class Refusal
{
    None,
    Counters,   // the two counters of real frames disagree
    Multiplier, // not a whole multiplier, or none
    NoFrames,
    Source,     // counted by another counter than the reference
};

struct Cell
{
    bool measured = false;
    Refusal refusal = Refusal::None;
    Figures figures;
    double storedMs = 0.0;
};

struct Column
{
    std::string provider;
    std::array<Cell, kMaxMultiplier + 1> cells {}; // by multiplier
};

enum class Phase
{
    Idle,
    NeedOff,    // no reference yet and FG is on
    CloseMenu,
    Settling,
    Measuring,
    Ready,      // waits for the next generator
    NotLive,
    Failed,
    Dynamic,
    Changed,    // the conditions changed: the figures stay, a new start is needed
};

struct Change
{
    double percent = 0.0;
    double margin = 0.0;
    bool valid = false;
    bool Same() const { return std::fabs(percent) <= std::max(margin, 1.0); }
};

// The margin is the noise inside one test. The same generator measured again moved up to 3 points, so nothing is called
// better than another for less than that
constexpr double kLeadPoints = 3.0;
inline bool Leads(const Change& lower, const Change& other)
{
    return lower.valid && other.valid && other.percent - lower.percent > std::max(kLeadPoints, std::hypot(lower.margin, other.margin));
}

// 95 % interval of a ratio of two means, in percent
inline Change ChangeOf(const Value& value, const Value& reference)
{
    Change c;
    if (!value.valid || !reference.valid || value.mean <= 0.0 || reference.mean <= 0.0)
        return c;
    const double ratio = value.mean / reference.mean;
    c.percent = (ratio - 1.0) * 100.0;
    c.margin = 100.0 * ratio * std::hypot(value.margin / value.mean, reference.margin / reference.mean);
    c.valid = true;
    return c;
}

class Comparison
{
  public:
    Phase phase = Phase::Idle;
    bool hasReference = false;
    Figures reference;
    double referenceAt = 0.0;
    Refusal referenceRefusal = Refusal::None;
    bool hasClosing = false; // the reference again, after the tests
    Figures closing;
    std::vector<Column> columns;
    double progressMs = 0.0;
    std::string testing; // generator and multiplier asked for, empty for the reference
    int stored = 0;      // goes up with every test kept

    bool Running() const { return phase != Phase::Idle && phase != Phase::Changed; }

    void Start()
    {
        *this = Comparison {};
        phase = Phase::NeedOff;
        armed = true;
    }

    // One test of what runs now: the reference with FG off, else its generator and multiplier. Asked for again, again
    void Arm()
    {
        if (!Running())
            return;
        armed = true;
        Restart();
    }

    void Disarm()
    {
        armed = false;
        Restart();
        if (Running())
            phase = Phase::Ready;
    }

    bool SameConditions(const std::string& now) const { return !hasReference || now.empty() || now == conditions; }

    void Stop()
    {
        phase = Phase::Idle;
        Restart();
    }

    void Update(const Input& in)
    {
        if (!Running())
            return;

        // Other conditions for two seconds in a row: what follows can't be compared with the reference
        if (hasReference && !in.conditions.empty() && in.conditions != conditions)
        {
            if (changedSince <= 0.0)
                changedSince = in.nowMs;
            if (in.nowMs - changedSince >= 2000.0)
            {
                phase = Phase::Changed;
                Restart();
                return;
            }
        }
        else
            changedSince = 0.0;

        const std::string key = in.generating ? in.provider + "\n" + std::to_string(in.asked) : std::string();
        if (key != lastKey || in.generating != lastGenerating)
        {
            lastKey = key;
            lastGenerating = in.generating;
            Restart();
        }

        // A stall (a load, the game minimized): the test starts over
        if (lastMs > 0.0 && in.nowMs - lastMs > 1500.0)
            Restart();
        lastMs = in.nowMs;

        const auto wait = [&](Phase why)
        {
            phase = why;
            Restart();
        };

        if (!armed)
            return wait(Phase::Ready);
        if (in.generating && !hasReference)
            return wait(Phase::NeedOff);
        if (in.generating && !in.live)
            return wait(Phase::NotLive);
        if (in.generating && in.failed)
            return wait(Phase::Failed);
        if (in.generating && in.dynamic)
            return wait(Phase::Dynamic);
        if (in.menuOpen)
            return wait(Phase::CloseMenu);

        testing = in.generating ? in.provider + " \xC3\x97" + std::to_string(in.asked) : std::string();

        if (settleStart <= 0.0)
            settleStart = in.nowMs;

        if (measureStart <= 0.0)
        {
            phase = Phase::Settling;
            progressMs = in.nowMs - settleStart;
            if (progressMs < kSettleMs)
                return;

            measureStart = in.nowMs;
            first = block = in;
            blocks.clear();
            limited = false;
        }

        phase = Phase::Measuring;
        progressMs = in.nowMs - measureStart;
        limited = limited || in.limited;

        if (in.nowMs - block.nowMs >= kBlockMs)
        {
            blocks.push_back(Delta(block, in));
            block = in;
        }

        // Whole blocks only: the same window for every counter
        if (progressMs >= kMeasureMs && blocks.size() >= 8)
            Finish(in);
    }

  private:
    struct Window
    {
        double seconds = 0.0, frames = 0.0, evaluations = 0.0, presents = 0.0, latencyFrames = 0.0, latencyMs = 0.0;
    };

    static Window Delta(const Input& a, const Input& b)
    {
        return { (b.nowMs - a.nowMs) / 1000.0,     (double) (b.frames - a.frames),
                 (double) (b.evaluations - a.evaluations), (double) (b.presents - a.presents),
                 (double) (b.latencyFrames - a.latencyFrames), b.latencyMs - a.latencyMs };
    }

    void Restart()
    {
        settleStart = 0.0;
        measureStart = 0.0;
        progressMs = 0.0;
        blocks.clear();
    }

    // Mean over the whole window, margin from its blocks (Student's t, 95 %)
    template <typename F> Value Spread(double mean, F value) const
    {
        Value v;
        std::vector<double> x;
        for (const auto& w : blocks)
        {
            const double one = value(w);
            if (one > 0.0)
                x.push_back(one);
        }
        if (x.size() < 5 || mean <= 0.0)
            return v;

        double average = 0.0, squares = 0.0;
        for (const double one : x)
            average += one / (double) x.size();
        for (const double one : x)
            squares += (one - average) * (one - average);

        static constexpr double t[] = { 2.776, 2.571, 2.447, 2.365, 2.306, 2.262, 2.228 }; // 4 to 10 degrees of freedom
        const size_t degrees = x.size() - 1;
        const double factor = t[std::min<size_t>(degrees - 4, 6)];
        v.mean = mean;
        v.margin = factor * std::sqrt(squares / (double) degrees / (double) x.size());
        v.valid = true;
        return v;
    }

    void Finish(const Input& in)
    {
        const Window all = Delta(first, block);
        const bool generating = in.generating;
        armed = false;
        measureStart = 0.0;
        settleStart = 0.0;

        Figures f;
        Refusal refusal = Refusal::None;
        f.limited = limited;
        f.markers = all.frames > 0.0;

        // The second counter of the same thing: the DLSSG evaluations while generating, the presents without FG
        const double other = generating ? all.evaluations : all.presents;
        const double frames = f.markers ? all.frames : other;

        if (frames < 50.0 || all.seconds <= 0.0)
            refusal = Refusal::NoFrames;
        else if (f.markers && std::fabs(other - frames) > std::max(3.0, frames * 0.02))
            refusal = Refusal::Counters;
        else if (generating && f.markers != reference.markers)
            refusal = Refusal::Source;

        if (refusal == Refusal::None)
        {
            const bool byMarkers = f.markers;
            f.base = Spread(frames / all.seconds,
                            [&](const Window& w)
                            { return (byMarkers ? w.frames : generating ? w.evaluations : w.presents) / w.seconds; });
            f.finalFps = all.presents / all.seconds;
            f.multiplier = all.presents / frames;

            // Most of the real frames, or none: a mean of the few that could be measured could be of the odd ones
            if (all.latencyFrames >= frames * 0.8 && all.latencyFrames <= frames * 1.05)
                f.latency = Spread(all.latencyMs / all.latencyFrames,
                                   [](const Window& w) { return w.latencyFrames > 0.0 ? w.latencyMs / w.latencyFrames : 0.0; });

            if (!f.base.valid)
                refusal = Refusal::NoFrames;
        }

        phase = Phase::Ready;
        stored++;

        if (!generating)
        {
            if (hasReference)
            {
                hasClosing = refusal == Refusal::None;
                closing = f;
                return;
            }
            referenceRefusal = refusal;
            if (refusal != Refusal::None)
                return;
            reference = f;
            referenceAt = in.nowMs;
            hasReference = true;
            conditions = in.conditions;
            return;
        }

        // Under the multiplier it really gives, whatever was asked
        int row = in.asked;
        if (refusal == Refusal::None)
        {
            const int whole = (int) std::lround(f.multiplier);
            if (whole < 2 || whole > kMaxMultiplier || std::fabs(f.multiplier - whole) > 0.1)
                refusal = Refusal::Multiplier;
            else
                row = whole;
        }
        row = std::clamp(row, 2, kMaxMultiplier);

        auto column = std::find_if(columns.begin(), columns.end(), [&](const Column& c) { return c.provider == in.provider; });
        if (column == columns.end())
        {
            columns.push_back({ in.provider });
            column = columns.end() - 1;
        }
        auto& cell = column->cells[(size_t) row];
        // A refused try doesn't erase a figure already measured
        if (refusal == Refusal::None || !cell.measured || cell.refusal != Refusal::None)
            cell = { true, refusal, f, in.nowMs };
        hasClosing = false;
    }

    std::string conditions, lastKey;
    bool lastGenerating = false;
    bool armed = false;   // a test has been asked for and not finished
    bool limited = false;
    double changedSince = 0.0, lastMs = 0.0, settleStart = 0.0, measureStart = 0.0;
    Input first, block;
    std::vector<Window> blocks;
};

// On the game's screen with the menu closed; not saved
inline bool onScreen = false;
inline Comparison comparison;
inline bool testing = false; // a test asked for from the menu runs with the menu hidden: its progress is always drawn
inline bool benchTesting = false; // the same for the upscaling test
inline bool Draws() { return testing || benchTesting || (onScreen && comparison.hasReference); }
} // namespace IlionFgCompare
