#ifndef CORE_DELEGATE_H
#define CORE_DELEGATE_H

#include <cstddef>
#include <functional>
#include <memory>
#include <utility>
#include <vector>

// Keeps a listener in a TDelegate. The listener is removed when the handle is destroyed or reset.
// The delegate may be destroyed first.
class [[nodiscard]] FDelegateHandle
{
public:
    FDelegateHandle() = default;
    explicit FDelegateHandle(std::function<void()> InRemove) : Remove(std::move(InRemove)) {}
    FDelegateHandle(FDelegateHandle && Other) noexcept : Remove(std::exchange(Other.Remove, nullptr)) {}
    FDelegateHandle & operator=(FDelegateHandle && Other) noexcept
    {
        if(this != &Other)
        {
            Reset();
            Remove = std::exchange(Other.Remove, nullptr);
        }
        return *this;
    }
    FDelegateHandle(const FDelegateHandle &) = delete;
    FDelegateHandle & operator=(const FDelegateHandle &) = delete;
    ~FDelegateHandle() { Reset(); }

    void Reset()
    {
        if(Remove)
        {
            std::exchange(Remove, nullptr)();
        }
    }

private:
    std::function<void()> Remove;
};


// Tells any number of listeners that something has happened. For questions there are interfaces, see IPlayerDecisions.
//     TDelegate<const FLairCleared &> LairCleared;
//     FDelegateHandle Handle = LairCleared.Add([this](const FLairCleared & Event) { ... });
// Listeners are called in the order they were added. While a broadcast is running, a listener may be removed (also by itself),
// and one that is added is called from the next broadcast on.
template<typename... TArguments>
class TDelegate
{
public:
    using FListener = std::function<void(TArguments...)>;

    TDelegate() = default;
    TDelegate(const TDelegate &) = delete;
    TDelegate & operator=(const TDelegate &) = delete;

    FDelegateHandle Add(FListener Listener)
    {
        auto Entry = std::make_shared<FEntry>(FEntry{std::move(Listener), false});
        Entries->push_back(Entry);

        return FDelegateHandle([WeakEntries = std::weak_ptr<FEntries>(Entries), WeakEntry = std::weak_ptr<FEntry>(Entry)]
        {
            const std::shared_ptr<FEntry> Removed = WeakEntry.lock();
            const std::shared_ptr<FEntries> Owner = WeakEntries.lock();
            if(Removed && Owner)
            {
                Removed->bIsRemoved = true;
                std::erase(*Owner, Removed);
            }
        });
    }

    void Broadcast(TArguments... Arguments) const
    {
        const FEntries Current = *Entries;
        for(const std::shared_ptr<FEntry> & Entry : Current)
        {
            if(!Entry->bIsRemoved)
            {
                Entry->Listener(Arguments...);
            }
        }
    }

    size_t GetListenerCount() const { return Entries->size(); }

private:
    struct FEntry
    {
        FListener Listener;
        bool bIsRemoved = false;
    };
    using FEntries = std::vector<std::shared_ptr<FEntry>>;

    std::shared_ptr<FEntries> Entries = std::make_shared<FEntries>();
};

#endif // CORE_DELEGATE_H
