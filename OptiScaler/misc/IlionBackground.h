#pragma once

#include <Windows.h>

#include <atomic>
#include <memory>
#include <mutex>
#include <thread>

// ILION: something the menu shows and that has to be looked for on the disk. The menu is drawn at the presents, and with
// frame generation the thread of the presents is the one that paces the generated frames: a search there takes frames
// away from the game. Only the first one is made where it is asked for (there is nothing to show before it); from then on
// what was found last is returned at once and it is looked for again on another thread, when it is older than its age.
template <typename T> class IlionBackground
{
  public:
    // find(...) is called on the other thread too: what it needs has to be copied into it
    template <typename Find> std::shared_ptr<const T> Get(ULONGLONG age, Find find)
    {
        std::unique_lock lock(_mutex);
        const auto now = GetTickCount64();

        if (!_value)
        {
            _value = std::make_shared<const T>(find());
            _at = now;
            return _value;
        }

        if (now - _at < age || _busy)
            return _value;

        _busy = true;
        auto last = _value;
        lock.unlock();

        try
        {
            std::thread(
                [this, find]
                {
                    std::shared_ptr<const T> found;
                    try
                    {
                        found = std::make_shared<const T>(find());
                    }
                    catch (...)
                    {
                    }

                    std::scoped_lock done(_mutex);
                    if (found)
                        _value = found;
                    _at = GetTickCount64();
                    _busy = false;
                })
                .detach();
        }
        catch (...)
        {
            std::scoped_lock done(_mutex);
            _at = now;
            _busy = false;
        }

        return last;
    }

  private:
    std::mutex _mutex;
    std::shared_ptr<const T> _value;
    ULONGLONG _at = 0;
    bool _busy = false;
};
