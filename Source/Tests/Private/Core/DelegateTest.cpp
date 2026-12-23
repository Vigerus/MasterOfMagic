#include <memory>
#include <optional>
#include <vector>

#include <gtest/gtest.h>

#include "Delegate.h"

TEST(TDelegate, CallsEveryListenerInOrder)
{
    TDelegate<int> Delegate;
    std::vector<int> Calls;
    const FDelegateHandle First = Delegate.Add([&](int Value) { Calls.push_back(Value); });
    const FDelegateHandle Second = Delegate.Add([&](int Value) { Calls.push_back(Value * 10); });
    Delegate.Broadcast(3);
    EXPECT_EQ(Calls, (std::vector<int>{3, 30}));
}


TEST(TDelegate, RemovesAListenerWithItsHandle)
{
    TDelegate<> Delegate;
    int Calls = 0;
    {
        const FDelegateHandle Handle = Delegate.Add([&] { Calls++; });
        Delegate.Broadcast();
    }
    Delegate.Broadcast();
    EXPECT_EQ(Calls, 1);
    EXPECT_EQ(Delegate.GetListenerCount(), 0u);

    FDelegateHandle Handle = Delegate.Add([&] { Calls++; });
    FDelegateHandle Moved = std::move(Handle);
    Delegate.Broadcast();
    EXPECT_EQ(Calls, 2);
    Moved = FDelegateHandle();
    Delegate.Broadcast();
    EXPECT_EQ(Calls, 2);
}


TEST(TDelegate, MayBeDestroyedBeforeItsHandles)
{
    std::optional<TDelegate<>> Delegate(std::in_place);
    FDelegateHandle Handle = Delegate->Add([] {});
    Delegate.reset();
    Handle.Reset();
}


TEST(TDelegate, ListenersMayChangeDuringABroadcast)
{
    TDelegate<> Delegate;
    int SelfCalls = 0;
    int OtherCalls = 0;
    int AddedCalls = 0;
    FDelegateHandle Added;
    FDelegateHandle Self;
    FDelegateHandle Other;
    Self = Delegate.Add([&]
    {
        SelfCalls++;
        Self.Reset();
        Other.Reset();
        Added = Delegate.Add([&] { AddedCalls++; });
    });
    Other = Delegate.Add([&] { OtherCalls++; });

    Delegate.Broadcast();
    EXPECT_EQ(SelfCalls, 1);
    EXPECT_EQ(OtherCalls, 0);
    EXPECT_EQ(AddedCalls, 0);

    Delegate.Broadcast();
    EXPECT_EQ(SelfCalls, 1);
    EXPECT_EQ(AddedCalls, 1);
}
