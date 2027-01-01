// FgClock: reloj de presentacion para frame generation. Codigo propio, sin dependencias.
//
// Cada cuadro se muestra en el instante que representa mas un retraso comun:  pantalla = contenido + retraso.
// Asi la separacion en pantalla copia la separacion del movimiento, tambien cuando el juego va irregular.
//
// El retraso sale de lo que tardan en estar listos los ultimos cuadros. Un tiron suelto NO lo sube: ese cuadro sale
// tarde y el reloj sigue en su sitio, de modo que la latencia no se queda alta despues. Solo si varios cuadros
// seguidos llegan tarde se acepta que la carga ha cambiado.
#pragma once
#include <algorithm>
#include <cstdint>

class FgClock
{
  public:
    static constexpr uint32_t MaxFrames = 8; // cuadros por cuadro real, el real incluido

    struct Tuning
    {
        uint32_t window = 48;        // cuadros reales que cuentan para el retraso
        double quantile = 0.97;      // parte de ellos que debe llegar a tiempo
        double marginMs = 0.30;      // holgura sobre ese valor
        double maxExtraMs = 2.0;     // lo mas que el retraso pasa de lo habitual (mediana)
        double slewDown = 0.01;      // cuanto baja por cuadro mostrado, en partes de su intervalo
        double slewUp = 0.10;        // cuanto sube
        uint32_t lateToAccept = 3;   // cuadros tarde seguidos para aceptar una carga nueva
        double resetMs = 150.0;      // hueco que se trata como corte
    };

    void Configure(int64_t ticksPerSecond, const Tuning& t) { _f = (double) ticksPerSecond / 1000.0; _t = t; Reset(); }
    void Configure(int64_t ticksPerSecond) { Configure(ticksPerSecond, Tuning {}); }
    void Reset() { _count = _next = _late = 0; _valid = false; }

    // previous/current: instante de contenido de los dos cuadros reales. ready: cuando estan listos los cuadros a
    // mostrar. positions: instante de cada uno en (0, 1], 1 = el real. targets: cuando mostrar cada uno.
    // Devuelve false tras un corte: mostrar solo el cuadro real, ya.
    bool Plan(int64_t previous, int64_t current, int64_t ready, const float* positions, uint32_t frames,
              int64_t* targets, double needFrom = -1.0)
    {
        const double interval = (double) (current - previous);

        if (frames == 0 || frames > MaxFrames || interval <= 0 || interval > _t.resetMs * _f)
        {
            Reset();
            return false;
        }

        // Lo tarde que llega se mide contra el reparto normal, no contra un instante ya movido: si no, un juego que va
        // siempre tarde pareceria puntual y el generado se quedaria pegado al real
        // needFrom (modo dinamico): el primer cuadro puede tocar en cualquier punto, se cuenta siempre desde el mismo
        const double need = (double) ready - ((double) previous + (needFrom >= 0.0 ? needFrom : interval / frames));
        const uint32_t window = std::clamp<uint32_t>(_t.window, 1, Capacity);

        _needs[_next] = need;
        _next = (_next + 1) % window;
        _count = std::min(_count + 1, window);

        if (!_valid)
        {
            _delay = need + _t.marginMs * _f;
            _valid = true;
        }

        _late = need > _delay ? _late + 1 : 0;

        // Varios tarde seguidos: carga nueva. La historia de antes ya no vale
        if (_late >= _t.lateToAccept)
        {
            double recent = need;

            for (uint32_t i = 1; i < _late && i < _count; i++)
                recent = std::max(recent, _needs[(_next + 2 * window - 1 - i) % window]);

            _needs[0] = recent;
            _next = 1 % window;
            _count = 1;
            _late = 0;
        }

        const double want = Wanted();
        const double share = interval / frames;

        for (uint32_t i = 0; i < frames; i++)
        {
            // El retraso se mueve poco a poco: el movimiento va un poco mas lento o rapido, sin salto
            _delay = std::clamp(want, _delay - share * _t.slewDown, _delay + share * _t.slewUp);

            double target = (double) previous + interval * positions[i] + _delay;

            // Un cuadro tarde sale en cuanto puede; los demas conservan un hueco minimo
            target = std::max(target, (double) ready);
            if (_last != 0)
                target = std::max(target, (double) _last + std::min(share * 0.25, _f));

            targets[i] = (int64_t) target;
            _last = targets[i];
        }

        return true;
    }

    // Para un generador que admite cualquier instante: si los cuadros van a estar listos tarde (tras un tiron), mueve los
    // generados al instante que toca cuando de verdad se podran mostrar. Llamar antes de generar, con ready previsto.
    void AdjustPositions(int64_t previous, int64_t current, int64_t ready, float* positions, uint32_t frames) const
    {
        const double interval = (double) (current - previous);

        if (!_valid || frames < 2 || interval <= 0 || interval > _t.resetMs * _f)
            return;

        const double first = ((double) ready - _delay - (double) previous) / interval;

        if (first <= positions[0])
            return;

        // El real sigue en 1; los generados se reparten desde el primer instante que llega a tiempo
        const double from = std::min(first, 1.0 - 0.1 / frames);

        for (uint32_t i = 0; i + 1 < frames; i++)
            positions[i] = (float) (from + (1.0 - from) * i / (frames - 1));
    }

    double DelayMs() const { return _valid ? _delay / _f : 0.0; }

  private:
    static constexpr uint32_t Capacity = 64;

    double Wanted() const
    {
        double s[Capacity];
        std::copy(_needs, _needs + _count, s);
        std::sort(s, s + _count);
        const double usual = s[_count / 2];
        const double most = s[std::min(_count - 1, (uint32_t) (_t.quantile * _count))];
        return std::min(most, usual + _t.maxExtraMs * _f) + _t.marginMs * _f;
    }

    Tuning _t;
    double _f = 1;
    double _needs[Capacity] {};
    uint32_t _count = 0, _next = 0, _late = 0;
    double _delay = 0;
    int64_t _last = 0;
    bool _valid = false;
};
