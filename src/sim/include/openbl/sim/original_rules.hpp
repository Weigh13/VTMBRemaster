#pragma once

// This fork plays by the original game's rules. Where OpenBL changes one on
// purpose (docs/SWITCH_ORIGINAL_RULES.md), the original's is taken while this
// is on; OpenBL's own tests turn it off.

namespace openbl::sim {

inline bool original_rules = true;

} // namespace openbl::sim
