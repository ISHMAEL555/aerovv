// Phase 0 placeholder: proves CMake, GoogleTest and CTest are wired together.
// Remove in Phase 5 when the first requirement-based unit tests exist; the trace
// matrix (Phase 8) rejects any test without a requirement.

#include <gtest/gtest.h>

// Verifies: none (Phase 0 build smoke test)
TEST(Placeholder, TC_000_Normal_build_smoke)
{
    EXPECT_EQ(1 + 1, 2);
}
