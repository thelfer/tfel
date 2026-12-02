if(NOT CMAKE_BUILD_TYPE STREQUAL "Debug")
  set(OPTIMISATION_FLAGS "-O3 -DNDEBUG ${OPTIMISATION_FLAGS}")
endif(NOT CMAKE_BUILD_TYPE STREQUAL "Debug")
set(OPTIMISATION_FLAGS "-DTFEL_NO_RUNTIME_CHECK_BOUNDS ${OPTIMISATION_FLAGS}")

if((NOT CMAKE_BUILD_TYPE) OR (CMAKE_BUILD_TYPE STREQUAL "Release"))
  tfel_add_cxx_compiler_flag_if_available(OPTIMISATION_FLAGS_MARCH "fast")
endif((NOT CMAKE_BUILD_TYPE) OR (CMAKE_BUILD_TYPE STREQUAL "Release"))

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
  add_definitions("-g")
endif(CMAKE_BUILD_TYPE STREQUAL "Debug")

if(enable-fast-math)
  tfel_add_cxx_compiler_flag_if_available(OPTIMISATION_FLAGS  "ffinite-math-only")
else(enable-fast-math)
  # without this flag, `nvc++` calls mathematical functions which are only
  # accurate when rounding to nearest
  tfel_add_cxx_compiler_flag_if_available(OPTIMISATION_FLAGS  "Kieee")
  tfel_add_cxx_compiler_flag_if_available(OPTIMISATION_FLAGS2 "ffinite-math-only")
  tfel_add_cxx_compiler_flag_if_available(OPTIMISATION_FLAGS2 "Knoieee")
endif(enable-fast-math)
