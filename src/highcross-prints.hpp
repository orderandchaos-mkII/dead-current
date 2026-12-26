#pragma once

// Store the municipal print run in the wall texture array. Shared by
// the host packer and the native and web clients.
namespace dc::hcPrints {
// Sixteen large architectural stencils share the final RGB layer.
constexpr int count=145;
constexpr int works=91;
constexpr int edge=384;
static_assert(20+count+works<=256, "Limit for ES3 texture arrays");
}
