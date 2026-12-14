#include <cstddef>

// PlatformLab/NanoLog's Log.cc references GeneratedFunctions::numLogIds in an
// error-reporting fprintf even when built in C++17 mode (without PREPROCESSOR_NANOLOG).
namespace GeneratedFunctions {
size_t numLogIds = 0;
} // namespace GeneratedFunctions
