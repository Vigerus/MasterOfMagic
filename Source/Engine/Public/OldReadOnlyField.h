// Deprecated. A field of an old table that belongs to a new module now. The old code reads it as before; only OldGameBridge, loading and
// starting a game write it, with Refresh(). It has the size of T, so saves stay the same.

#ifndef ENGINE_OLD_READ_ONLY_FIELD_H
#define ENGINE_OLD_READ_ONLY_FIELD_H

template<typename T>
class TOldReadOnlyField
{
public:
    operator T() const { return Value; }

    void Refresh(T NewValue) { Value = NewValue; }

private:
    T Value;
};

#endif // ENGINE_OLD_READ_ONLY_FIELD_H
