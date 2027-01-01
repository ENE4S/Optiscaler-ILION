// DynamicPlan: salida a un periodo fijo con los cuadros reales libres. Codigo propio, sin dependencias.
//
// Cada intervalo entre dos cuadros reales se cubre con los instantes de una rejilla. Donde uno cae a menos de snap de
// un cuadro real se muestra el real; en los demas, un generado en ese instante exacto. Con un juego tan lento que harian
// falta de media mas de usual generados, reparte usual por igual (como un multiplicador fijo): suelto puede llegar a most.
#pragma once
#include <algorithm>
#include <cstdint>

// El instante de cada cuadro del juego. Tras un cuadro lento el juego se pone al dia con una rafaga (7, 6 y 31 ms) aunque
// la grafica los termine a ritmo regular. Un cuadro que llega antes de lo previsto se queda donde tocaba; uno tardio no se
// adelanta: un tiron de verdad se ve en su sitio.
struct ContentPace
{
    double average = 0, ahead = 0;
    int64_t last = 0;

    void Reset() { average = ahead = 0; last = 0; }

    // raw: cuando empezo el cuadro. most: lo mas que puede quedar por delante. reset: hueco que es un corte
    int64_t Next(int64_t raw, int64_t most, int64_t reset)
    {
        const double interval = (double) (raw - last);

        if (last == 0 || interval <= 0 || interval > (double) reset)
        {
            average = ahead = 0;
        }
        else
        {
            const double usual = average > 0 ? average : interval;
            // La variacion normal no se toca: solo cuenta como rafaga un cuadro mucho mas corto que lo habitual
            const double early = usual - interval;
            ahead = std::clamp((ahead + (early > 0 && early < usual * 0.3 ? 0.0 : early)) * 0.9, 0.0, (double) most);
            average = usual + (std::min(interval, 2 * usual) - usual) / 8;
        }

        last = raw;
        return raw + (int64_t) ahead;
    }
};

struct DynamicPlan
{
    static constexpr uint32_t Max = 8;

    int64_t phase = 0;       // del cuadro real anterior al siguiente instante de la rejilla
    float times[Max] {};     // de los generados, en (0, 1)
    uint32_t generated = 0;
    bool real = true;        // se muestra el real de este intervalo
    float realTime = 1.0f;   // donde va en la rejilla: 1 mas o menos snap
    double average = 0;      // de los intervalos
    bool even = false;       // reparto por igual, con histeresis
    int64_t unseen = 0;      // desde el ultimo real mostrado

    // Desde donde cuenta el reloj lo tarde que llega un cuadro: en la rejilla el primero puede caer junto al real anterior;
    // en el reparto por igual cae en su parte del intervalo, y contar desde antes solo sumaria retraso
    int64_t NeedFrom(int64_t interval, int64_t snap) const { return even && generated > 0 ? interval / (generated + 1) : snap; }

    // La rejilla se estira o encoge un poco, sin que se note, para que sus instantes caigan en los cuadros reales: asi se
    // ven mas y sin moverlos de su momento. Encoge menos: la salida no debe pasar de los hercios del monitor
#ifdef DYNAMICPLAN_TEST
    static inline double Stretch = 0.03, Shrink = 0.015, Patience = 8;
#else
    static constexpr double Stretch = 0.03, Shrink = 0.015, Patience = 8;
#endif

    static int64_t Snap(int64_t period, int64_t millisecond) { return std::min(period / 6, millisecond); }

    void Reset() { phase = 0; average = 0; even = false; generated = 0; real = true; realTime = 1.0f; unseen = 0; }

    void Next(int64_t interval, int64_t period, int64_t snap, uint32_t usual, uint32_t most)
    {
        generated = 0;
        real = false;
        realTime = 1.0f;

        if (interval <= 0 || period <= 0)
        {
            Reset();
            return;
        }

        if (phase <= 0 || phase > 2 * period)
            phase = period;

        most = std::min(most, Max);
        average = average > 0 ? average + ((double) std::min(interval, 4 * (int64_t) average) - average) / 16 : (double) interval;
        even = average > (usual + 1) * (double) period * (even ? 1.0 : 1.03);

        // Un tiron suelto tampoco se rellena entero
        if (even || interval > (int64_t) (most + 1) * period)
        {
            Even(interval > period ? usual : 0, period);
            return;
        }

        // Mucho tiempo sin ensenar un real: se acepta uno algo mas lejos de su hueco, hasta el triple y un tercio de hueco
        unseen += interval;
        const double waited = (double) unseen / (double) period - Patience;
        snap = std::max(snap, std::min(period / 3, (int64_t) ((double) snap * std::clamp(1.0 + waited / 8.0, 1.0, 3.0))));

        int64_t tick = phase;

        if (const int64_t steps = (interval - phase + period / 2) / period + 1; interval - phase > -period / 2)
        {
            const double off = (double) (interval - phase - (steps - 1) * period) / (double) steps;
            const auto shift = (int64_t) std::clamp(off, -Shrink * (double) period, Stretch * (double) period);
            tick += shift;
            period += shift;
        }

        for (; tick <= interval + snap; tick += period)
        {
            if (tick >= interval - snap)
            {
                real = true;
                unseen = 0;
                realTime = (float) ((double) tick / (double) interval);
                tick += period;
                break;
            }

            if (generated == most)
            {
                Even(most, period);
                return;
            }

            times[generated++] = (float) ((double) tick / (double) interval);
        }

        phase = tick - interval;
    }

    void Even(uint32_t count, int64_t period)
    {
        generated = count;

        for (uint32_t i = 0; i < count; i++)
            times[i] = (float) (i + 1) / (float) (count + 1);

        real = true;
        unseen = 0;
        phase = period;
    }
};
