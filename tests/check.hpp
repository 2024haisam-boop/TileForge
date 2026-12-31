#pragma once

// Minimal test helpers. Unlike assert(), these still run in Release builds.

#include <cstdio>
#include <cstdlib>

#define CHECK(condition)                                                        \
  do {                                                                          \
    if (!(condition)) {                                                         \
      std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__,     \
                   #condition);                                                 \
      std::exit(1);                                                             \
    }                                                                           \
  } while (false)

#define CHECK_THROWS(expression, exception_type)                                \
  do {                                                                          \
    bool caught = false;                                                        \
    try {                                                                       \
      (void)(expression);                                                       \
    } catch (const exception_type&) {                                           \
      caught = true;                                                            \
    }                                                                           \
    if (!caught) {                                                              \
      std::fprintf(stderr, "%s:%d: expected %s from: %s\n", __FILE__, __LINE__, \
                   #exception_type, #expression);                               \
      std::exit(1);                                                             \
    }                                                                           \
  } while (false)
