#pragma once
#include "pkkm/kingdom.hpp"
#include "pkkm/magic_armor_reference.hpp"

namespace pkkm {
// Dispatches persisted identities to immutable historical snapshots; unknown versions fail closed.
ArmorResolution resolve_frozen_armor(const std::string& identity, const SettlementMagicItemStock& stock,
                                     ArmorChoice choice, std::optional<int> roll);
}
