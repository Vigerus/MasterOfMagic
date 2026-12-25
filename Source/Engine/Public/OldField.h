// Deprecated. A field of an old table that belongs to a new module now: of s_WIZARD to Wizards, of s_UNIT to Units,
// of s_CITY, s_CITY_QUEUE and s_FORTRESS to Towns.
//
// The old code reads and writes it as before, but it is only a window: writing goes to the module at once, and OldGameBridge copies back what
// the module changes. It has the size of T, so saves stay the same. Goes away when the old code uses the modules.

#ifndef ENGINE_OLD_FIELD_H
#define ENGINE_OLD_FIELD_H

// In OldGameBridge. Tells the module, if the field is one of a wizard in _players.
void OnOldWizardChanged(const void * Field);
// The same for a unit in _UNITS, or a hero in _players
void OnOldUnitChanged(const void * Field);
// The same for a town in _CITIES, its queue in _city_queues, a fortress in _FORTRESSES, or the capital_race of a wizard in _players
void OnOldTownChanged(const void * Field);

// bSkipsSameValue: a value that is there already is not told again.
template<typename T, void (*OnChanged)(const void *), bool bSkipsSameValue = false>
class TOldField
{
public:
    TOldField() = default;
    TOldField(const TOldField & Other) = default;

    operator T() const { return Value; }

    TOldField & operator=(const TOldField & Other) { return *this = Other.Value; }

    template<typename TNumber>
    TOldField & operator=(TNumber NewValue)
    {
        const T Converted = static_cast<T>(NewValue);
        if constexpr(bSkipsSameValue)
        {
            if(Value == Converted)
            {
                return *this;
            }
        }
        Value = Converted;
        OnChanged(this);
        return *this;
    }

    template<typename TNumber> TOldField & operator+=(TNumber Amount) { return *this = Value + Amount; }
    template<typename TNumber> TOldField & operator-=(TNumber Amount) { return *this = Value - Amount; }
    template<typename TNumber> TOldField & operator*=(TNumber Factor) { return *this = Value * Factor; }
    template<typename TNumber> TOldField & operator/=(TNumber Divisor) { return *this = Value / Divisor; }

    template<typename TNumber> TOldField & operator|=(TNumber Bits) { return *this = Value | Bits; }
    template<typename TNumber> TOldField & operator&=(TNumber Bits) { return *this = Value & Bits; }
    template<typename TNumber> TOldField & operator^=(TNumber Bits) { return *this = Value ^ Bits; }

    T operator++(int) { const T Before = Value; *this = Value + 1; return Before; }
    T operator--(int) { const T Before = Value; *this = Value - 1; return Before; }

    // For the books and spells, as an array to read
    const T * AsArray() const { return &Value; }

    // Only for OldGameBridge
    void Refresh(T NewValue) { Value = NewValue; }

private:
    T Value;
};

template<typename T>
using TOldWizardField = TOldField<T, OnOldWizardChanged>;
template<typename T>
using TOldUnitField = TOldField<T, OnOldUnitChanged>;
// The old code writes towns very often, and mostly what is there already.
template<typename T>
using TOldTownField = TOldField<T, OnOldTownChanged, true>;

// A text of a unit or a town. Reading it is as with the array that it was.
template<int TSize, void (*OnChanged)(const void *)>
class TOldText
{
public:
    TOldText() = default;
    TOldText(const TOldText & Other) = default;

    TOldText & operator=(const TOldText & Other)
    {
        SetBytes(Other.Value);
        return *this;
    }

    operator const char *() const { return Value; }
    // For old functions that only print it but take no const. Never write through it.
    char * AsOldText() const { return const_cast<char *>(Value); }

    void Set(const char * Text)
    {
        Refresh(Text);
        OnChanged(this);
    }

    // All bytes, also those behind the end of the text
    void SetBytes(const char (&Bytes)[TSize])
    {
        for(int Index = 0; Index < TSize; Index++)
        {
            Value[Index] = Bytes[Index];
        }
        OnChanged(this);
    }

    // Only for OldGameBridge. What is behind the end of the text stays.
    void Refresh(const char * Text)
    {
        int Index = 0;
        for(; (Index < TSize - 1) && (Text[Index] != '\0'); Index++)
        {
            Value[Index] = Text[Index];
        }
        Value[Index] = '\0';
    }

private:
    char Value[TSize];
};

template<int TSize>
using TOldUnitText = TOldText<TSize, OnOldUnitChanged>;
template<int TSize>
using TOldTownText = TOldText<TSize, OnOldTownChanged>;

#endif // ENGINE_OLD_FIELD_H
