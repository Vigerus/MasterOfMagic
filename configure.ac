AC_INIT([ReMoM], [0.0.1], [], [remom],
        [https://github.com/jbalcomb/ReMoM])

AC_CONFIG_AUX_DIR([autotools])
AM_INIT_AUTOMAKE([foreign subdir-objects -Wall])

AC_PROG_CC
AC_PROG_RANLIB
AM_PROG_AR
PKG_PROG_PKG_CONFIG

# --------------------------------------------------------------------------
#  Options
# --------------------------------------------------------------------------

AC_ARG_ENABLE([static-sdl],
    AS_HELP_STRING([--enable-static-sdl], [Link SDL statically (no DLLs needed at runtime)]),
    [], [enable_static_sdl=no])

# Performance instrumentation -- the Autotools twin of the PERF_INSTRUMENT CMake option
# (doc/#AI_Plans/PRD-Performance-Management.md FR6).  Off by default: with it off the compiler
# strips every PERF_ZONE/PERF_CALL, so a shipped binary contains no zone-timing code.  Turning it
# on only compiles the hooks in; capture still requires REMOM_PERF=1 at runtime.
AC_ARG_ENABLE([perf-instrument],
    AS_HELP_STRING([--enable-perf-instrument], [Compile in PERF_ZONE/PERF_CALL performance zones (capture still needs REMOM_PERF=1 at runtime)]),
    [], [enable_perf_instrument=no])

AS_IF([test "x$enable_perf_instrument" = "xyes"],
    [AC_DEFINE([PERF_INSTRUMENT], [1], [Compile in performance-measurement zones])])

# --------------------------------------------------------------------------
#  SDL3: graphics, input and audio.  DeMoM is windowless and does not use it.
# --------------------------------------------------------------------------

PKG_CHECK_MODULES([SDL], [sdl3])
if test "x$enable_static_sdl" = "xyes"; then
    SDL_LIBS=$($PKG_CONFIG --static --libs sdl3)
fi

# --------------------------------------------------------------------------
#  Platform checks
# --------------------------------------------------------------------------

AC_CHECK_LIB([m], [floor], [LIBS="$LIBS -lm"])

# --------------------------------------------------------------------------
#  Output
# --------------------------------------------------------------------------

AC_CONFIG_FILES([Makefile])
AC_OUTPUT

# --------------------------------------------------------------------------
#  Summary
# --------------------------------------------------------------------------

echo ""
echo "  ReMoM $PACKAGE_VERSION"
echo ""
echo "  ReMoM backend:    SDL3"
echo "  DeMoM backend:    windowless (always)"
echo "  Static SDL:       $enable_static_sdl"
echo ""
echo "  CFLAGS:           $CFLAGS"
echo "  SDL_CFLAGS:       $SDL_CFLAGS"
echo "  SDL_LIBS:         $SDL_LIBS"
echo ""
