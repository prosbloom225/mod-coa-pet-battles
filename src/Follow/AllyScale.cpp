#include "Follow/AllyScale.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace CoAPetBattles::Ally
{
    namespace
    {
        constexpr std::array<double, 4> QualityFactors { 0.55, 0.60, 0.65, 0.70 };
        constexpr double MaxLevel = 25;
    }

    double Curve(AllySettings const& s, double itemLevel)
    {
        return std::pow(s.growth, (itemLevel - s.anchorItemLevel) / s.growthStep);
    }

    double PetDps(AllySettings const& s, double itemLevel)
    {
        return s.dpsAtAnchor * Curve(s, itemLevel);
    }

    double HealPerPoint(AllySettings const& s, double itemLevel)
    {
        return s.healPointAtAnchor * Curve(s, itemLevel);
    }

    double PetFactor(double level, double quality)
    {
        double const clampedLevel = std::clamp(level, 1.0, MaxLevel);
        size_t const index = size_t(std::clamp(quality, 1.0, double(QualityFactors.size()))) - 1;
        double const best = QualityFactors.back() * MaxLevel;
        return 0.5 + 0.5 * (QualityFactors[index] * clampedLevel) / best;
    }

    double AverageItemLevel(std::vector<std::optional<EquippedItem>> const& slots)
    {
        if (slots.empty())
            return 0;
        double total = 0;
        for (std::optional<EquippedItem> const& slot : slots)
            if (slot)
                total += slot->heirloom ? 1 : slot->itemLevel;
        return total / double(slots.size());
    }
}
