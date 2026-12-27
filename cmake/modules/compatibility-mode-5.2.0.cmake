# Optimisation flags of the `5.2.0` compatibility mode, returned by
# `tfel-config --compatibility-mode=5.2.0`. They are deduced from the current
# ones by undoing the changes introduced in Version 6.0 (see Issue #1512).
set(OPTIMISATION_FLAGS_5_2_0  "${OPTIMISATION_FLAGS}")
set(OPTIMISATION_FLAGS2_5_2_0 "${OPTIMISATION_FLAGS2}")

if(CMAKE_CXX_COMPILER_ID STREQUAL "NVHPC")
  string(REGEX REPLACE "-Kieee ?" ""
    OPTIMISATION_FLAGS_5_2_0 "${OPTIMISATION_FLAGS_5_2_0}")
  string(REGEX REPLACE "-Knoieee ?" ""
    OPTIMISATION_FLAGS2_5_2_0 "${OPTIMISATION_FLAGS2_5_2_0}")
  if(enable-fast-math)
    tfel_add_cxx_compiler_flag_if_available(OPTIMISATION_FLAGS_5_2_0  "ffinite-math-only")
  else(enable-fast-math)
    tfel_add_cxx_compiler_flag_if_available(OPTIMISATION_FLAGS2_5_2_0 "ffinite-math-only")
  endif(enable-fast-math)
endif(CMAKE_CXX_COMPILER_ID STREQUAL "NVHPC")

foreach(flags OPTIMISATION_FLAGS_5_2_0 OPTIMISATION_FLAGS2_5_2_0)
  string(REGEX REPLACE "-O3( |$)" "-O2\\1" ${flags} "${${flags}}")
  string(REGEX REPLACE "[-/]fno-finite-math-only ?" "" ${flags} "${${flags}}")
endforeach(flags OPTIMISATION_FLAGS_5_2_0 OPTIMISATION_FLAGS2_5_2_0)
