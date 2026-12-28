#ifndef BLIB_LOGGING_ASSERT_HPP
#define BLIB_LOGGING_ASSERT_HPP

#include <BLIB/Logging/Logger.hpp>
#include <cstdlib>

#ifdef BLIB_DEBUG
    #define BL_ASSERT(condition, message)                                           \
        do {                                                                        \
            if (!(condition)) {                                                     \
                BL_LOG_CRITICAL << "Assertion failed: " #condition ": " << message; \
                std::abort();                                                       \
            }                                                                       \
        } while (false)
#else
    #define BL_ASSERT(condition, message)
#endif

#endif
