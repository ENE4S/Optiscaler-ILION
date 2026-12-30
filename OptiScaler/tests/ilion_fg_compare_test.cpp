// The frame generation comparison (misc/IlionFgCompare.h) against synthetic games with known figures
#include <misc/IlionFgCompare.h>
#include <cstdio>
#include <random>
using namespace IlionFgCompare;
static int ok = 0, bad = 0;
static void Check(bool c, const char* what) { if (c) ok++; else { bad++; printf("FAIL %s\n", what); } }
struct Game
{
    Input in; double f = 0, p = 0, e = 0, lf = 0; std::mt19937 r { 5 };
    double fps = 100, latency = 20, mult = 1, noise = 0, evalScale = 1, latencyShare = 1; bool markers = true;
    Comparison c;
    void Run(double seconds)
    {
        for (double t = 0; t < seconds * 1000; t += 10)
        {
            in.nowMs += 10; const double k = 1 + noise * std::normal_distribution<double>()(r);
            const double d = fps * k / 100; f += d; p += d * mult; if (in.generating) e += d * evalScale;
            lf += d * latencyShare; in.latencyMs += d * latencyShare * latency * k;
            in.frames = markers ? (uint64_t) f : 0; in.presents = (uint64_t) p; in.evaluations = (uint64_t) e; in.latencyFrames = (uint64_t) lf; c.Update(in);
        }
    }
    void Fg(const char* n, int x, double newFps, double newLatency) { in.generating = n != nullptr; in.provider = n ? n : ""; in.asked = x; mult = n ? x : 1; fps = newFps; latency = newLatency; c.Arm(); }
};
static const Cell* Get(Game& g, const char* n, int row) { for (auto& c : g.c.columns) if (c.provider == n) return &c.cells[row]; return nullptr; }
int main()
{
    {
        Game g; g.in.nowMs = 1; g.in.conditions = "a"; g.Run(2); Check(g.c.phase == Phase::Idle && !g.c.hasReference, "nothing without Start");
        g.c.Start(); g.Run(12); Check(!g.c.hasReference && g.c.phase == Phase::Measuring, "reference takes 13 s"); g.Run(2.5);
        Check(g.c.hasReference && std::fabs(g.c.reference.base.mean - 100) < .5 && std::fabs(g.c.reference.latency.mean - 20) < .2, "reference");
        g.Run(20); Check(g.c.stored == 1 && g.c.phase == Phase::Ready, "reference isn't repeated by itself"); g.c.Arm(); g.Run(14.5); Check(g.c.stored == 2 && g.c.hasClosing, "asked for again: measured again"); g.c.Arm(); g.Run(5); g.c.Disarm(); g.Run(20); Check(g.c.stored == 2 && g.c.phase == Phase::Ready, "interrupted: nothing kept");
        g.Fg("A", 2, 80, 26); g.Run(14.5); const Cell* a = Get(g, "A", 2); Check(a && a->measured && a->refusal == Refusal::None, "A x2");
        if (a) { auto b = ChangeOf(a->figures.base, g.c.reference.base), l = ChangeOf(a->figures.latency, g.c.reference.latency); Check(std::fabs(b.percent + 20) < 1 && std::fabs(l.percent - 30) < 1, "known cost 20 and latency 30"); Check(std::fabs(a->figures.finalFps - 160) < 1, "final"); }
        g.Fg("A", 4, 60, 30); g.Run(14.5); Check(Get(g, "A", 4)->measured && Get(g, "A", 2)->measured && !Get(g, "A", 3)->measured, "x4 beside x2, x3 empty");
        g.Fg("B", 2, 70, 28); g.Run(14.5); Check(g.c.columns.size() == 2, "two columns");
        g.Fg("C", 4, 70, 28); g.mult = 2; g.Run(14.5); Check(Get(g, "C", 2)->measured && !Get(g, "C", 4)->measured, "asked x4, gives x2: kept as x2");
        g.Fg("D", 3, 70, 28); g.mult = 2.5; g.Run(14.5); Check(Get(g, "D", 3)->refusal == Refusal::Multiplier, "no whole multiplier: refused");
        g.Fg("E", 2, 70, 28); g.evalScale = .9; g.Run(14.5); Check(Get(g, "E", 2)->refusal == Refusal::Counters, "counters disagree: refused"); g.evalScale = 1;
        g.Fg("F", 2, 70, 28); g.latencyShare = .5; g.Run(14.5); Check(Get(g, "F", 2)->refusal == Refusal::None && !Get(g, "F", 2)->figures.latency.valid, "half the latencies missing: no latency, cost kept"); g.latencyShare = 1;
        g.Fg("G", 2, 70, 28); g.in.live = false; g.Run(20); Check(!Get(g, "G", 2) && g.c.phase == Phase::NotLive, "not live: not measured"); g.in.live = true;
        g.Fg("H", 2, 70, 28); g.in.menuOpen = true; g.Run(20); Check(!Get(g, "H", 2) && g.c.phase == Phase::CloseMenu, "menu open: not measured"); g.in.menuOpen = false; g.Run(5); g.in.menuOpen = true; g.Run(1); g.in.menuOpen = false; g.Run(10); Check(!Get(g, "H", 2), "menu in the middle: starts over"); g.Run(4.5); Check(Get(g, "H", 2) != nullptr, "then measured");
        g.Fg(nullptr, 0, 95, 21); g.Run(14.5); Check(g.c.hasClosing && std::fabs(ChangeOf(g.c.closing.base, g.c.reference.base).percent + 5) < 1, "closing reference sees the scene change");
        g.in.conditions = ""; g.Run(5); Check(g.c.Running(), "conditions unknown: nothing happens"); g.in.conditions = "b"; g.Run(1); g.in.conditions = "a"; g.Run(1); Check(g.c.Running(), "a moment of others"); g.in.conditions = "b"; g.Run(3); Check(g.c.phase == Phase::Changed && g.c.hasReference, "changed conditions: stops, figures stay");
    }
    {
        Game g; g.in.nowMs = 1; g.c.Start(); g.Fg("A", 2, 80, 26); g.Run(20); Check(!g.c.hasReference && g.c.phase == Phase::NeedOff, "start with FG on: asks to turn it off");
        g.Fg(nullptr, 0, 100, 20); g.Run(14.5); Check(g.c.hasReference, "then the reference");
    }
    {
        Game g; g.in.nowMs = 1; g.markers = false; g.c.Start(); g.Run(14.5); g.Fg("A", 2, 80, 26); g.Run(14.5); const Cell* a = Get(g, "A", 2);
        Check(a && a->refusal == Refusal::None && std::fabs(a->figures.base.mean - 80) < .5, "without markers: presents and evaluations"); g.markers = true; g.Fg("B", 2, 80, 26); g.Run(14.5); Check(Get(g, "B", 2)->refusal == Refusal::Source, "another counter than the reference: refused");
    }
    {
        int covered = 0, same = 0; const int n = 200;
        for (int i = 0; i < n; i++)
        {
            Game g; g.r.seed(i); g.in.nowMs = 1; g.noise = .3; g.c.Start(); g.Run(14.5); g.Fg("A", 2, 90, 22); g.Run(14.5); g.Fg("B", 2, 100, 20); g.Run(14.5);
            const auto a = ChangeOf(Get(g, "A", 2)->figures.base, g.c.reference.base); covered += std::fabs(a.percent + 10) <= a.margin; same += ChangeOf(Get(g, "B", 2)->figures.base, g.c.reference.base).Same();
        }
        printf("margins: the true 10%% inside in %d of %d; equal ones called equal in %d\n", covered, n, same); Check(covered >= n * .90 && same >= n * .90, "margins hold");
    }
    { Change a { 50, 1, true }, b { 52, 1, true }, c { 54, 1, true }, d { 54, 6, true }, n; Check(!Leads(a, b) && Leads(a, c) && !Leads(a, d) && !Leads(a, n) && !Leads(c, a), "a winner needs 3 points and the margins"); }
    printf("%d ok, %d fail\n", ok, bad); return bad;
}
