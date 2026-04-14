/*
 * platform.h -- Platform and compiler abstractions.
 */

#ifndef PLATFORM_H
#define PLATFORM_H

#if defined(__STDC_VERSION__)
    #if __STDC_VERSION__ < 202310L
        #error "This project requires C23 or later (-std=c23)"
    #endif
#else
    #error "Cannot determine C standard. Use -std=c23 or later."
#endif

#ifdef _WIN32
    #include <windows.h>
    static inline void platform_init(void)
    {
        SetConsoleOutputCP(CP_UTF8);
        SetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE),
                       ENABLE_PROCESSED_OUTPUT | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }
#else
    static inline void platform_init(void) { /* nothing required */ }
#endif

#endif