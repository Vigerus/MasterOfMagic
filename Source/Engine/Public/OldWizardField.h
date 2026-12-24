// Deprecated. A field of s_WIZARD that belongs to the module Wizards now.
//
// The old code reads and writes it as before, but it is only a window: writing goes to the module at once, and OldGameBridge copies back what
// the module changes. It has the size of T, so saves stay the same. Goes away when the old code uses IWizards.

#ifndef ENGINE_OLD_WIZARD_FIELD_H
#define ENGINE_OLD_WIZARD_FIELD_H

// In OldGameBridge. Tells the module, if the field is one of a wizard in _players.
void OnOldWizardChanged(const void * Field);

template<typename T>
class TOldWizardField
{
public:
    TOldWizardField() = default;
    TOldWizardField(const TOldWizardField & Other) = default;

    operator T() const { return Value; }

    TOldWizardField & operator=(const TOldWizardField & Other) { return *this = Other.Value; }

    template<typename TNumber>
    TOldWizardField & operator=(TNumber NewValue)
    {
        Value = static_cast<T>(NewValue);
        OnOldWizardChanged(this);
        return *this;
    }

    template<typename TNumber> TOldWizardField & operator+=(TNumber Amount) { return *this = Value + Amount; }
    template<typename TNumber> TOldWizardField & operator-=(TNumber Amount) { return *this = Value - Amount; }
    template<typename TNumber> TOldWizardField & operator*=(TNumber Factor) { return *this = Value * Factor; }
    template<typename TNumber> TOldWizardField & operator/=(TNumber Divisor) { return *this = Value / Divisor; }

    T operator++(int) { const T Before = Value; *this = Value + 1; return Before; }
    T operator--(int) { const T Before = Value; *this = Value - 1; return Before; }

    // For the books and spells, as an array to read
    const T * AsArray() const { return &Value; }

    // Only for OldGameBridge
    void Refresh(T NewValue) { Value = NewValue; }

private:
    T Value;
};

#endif // ENGINE_OLD_WIZARD_FIELD_H
