// File: UnitConverter.h - helper functions to convert common cooking units
//  into a cannonical unit (ounces) so ingredient amounts from different recipes
//  can be combined consistently.

#pragma once
#include <string>

// File: UnitConverter.h - Helper functions to convert common cooking units
// into a canonical unit (ounces), so ingredient amounts from different recipes
// can be combined consistently.

#pragma once

#include <string>

// UnitType indicates what kind of measurement a unit represents.
// We only combine amounts when they share the same UnitType.
enum class UnitType
{
    VOLUME, // e.g., tsp, tbsp, cup, fl oz, ml, L (stored as fluid ounces internally)
    MASS,   // e.g., oz, lb, g, kg (stored as ounces internally)
    COUNT,  // e.g., whole items (not converted; used as-is)
    UNKNOWN // unit we do not recognize
};

// Given a unit string like "tsp" or "cup", returns the UnitType.
// If the unit is not recognized, returns UnitType::UNKNOWN.
UnitType GetUnitType(const std::string &unit);

// Converts (amount, unit) into a canonical value in ounces or fluid ounces,
// depending on UnitType.

// For VOLUME units, the canonical value is in fluid ounces.
// For MASS units, the canonical value is in ounces.
// For COUNT units, the canonical value is just the count.

// Returns true on success, with canonicalAmount and outType set.
// Returns false if the unit is not recognized or cannot be converted.
bool ConvertToCanonical(double amount,
                        const std::string &unit,
                        double &canonicalAmount,
                        UnitType &outType);

// Converts a canonical amount (in ounces or fluid ounces) back into the
// requested target unit string. The caller must pass the correct UnitType
// that the canonical amount represents.

// Returns true on success (sets convertedAmount).
// Returns false if the target unit is unknown or incompatible with type.
bool ConvertFromCanonical(double canonicalAmount,
                          UnitType type,
                          const std::string &targetUnit,
                          double &convertedAmount);
