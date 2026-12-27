if(WIN32)
  tfel_add_cxx_compiler_flag_if_available(VISIBILITY_FLAGS "EHsc")
endif(WIN32)

tfel_add_cxx_compiler_flag_if_available(COMPILER_WARNINGS  "Weverything")
tfel_add_cxx_compiler_flag_if_available(COMPILER_WARNINGS  "Wno-c++98-compat-pedantic")
tfel_add_cxx_compiler_flag_if_available(COMPILER_WARNINGS  "Wno-padded")
tfel_add_cxx_compiler_flag_if_available(COMPILER_WARNINGS  "Wno-documentation")
tfel_add_cxx_compiler_flag_if_available(COMPILER_WARNINGS  "Wno-documentation-unknown-command")
tfel_add_cxx_compiler_flag_if_available(COMPILER_WARNINGS  "Wno-exit-time-destructors")
tfel_add_cxx_compiler_flag_if_available(COMPILER_WARNINGS  "Wno-global-constructors")
tfel_add_cxx_compiler_flag_if_available(COMPILER_WARNINGS  "Wno-missing-braces")
tfel_add_cxx_compiler_flag_if_available(COMPILER_WARNINGS  "Wno-unsafe-buffer-usage")
tfel_add_cxx_compiler_flag_if_available(COMPILER_WARNINGS  "Wrange-loop-analysis")
tfel_add_cxx_compiler_flag_if_available(COMPILER_WARNINGS  "Wmove")
tfel_add_cxx_compiler_flag_if_available(COMPILER_WARNINGS  "Winfinite-recursion")
tfel_add_cxx_compiler_flag_if_available(COMPILER_WARNINGS  "Wno-return-std-move-in-c++11")
if(enable-developer-warnings)
  tfel_add_cxx_compiler_flag_if_available(COMPILER_WARNINGS "Wno-missing-variable-declarations")
else(enable-developer-warnings)
  tfel_add_cxx_compiler_flag_if_available(COMPILER_WARNINGS "Wno-missing-variable-declarations")
  tfel_add_cxx_compiler_flag_if_available(COMPILER_WARNINGS "Wno-unnecessary-virtual-specifier")
  tfel_add_cxx_compiler_flag_if_available(COMPILER_WARNINGS "Wno-nrvo")
endif(enable-developer-warnings)
tfel_add_cxx_compiler_flag_if_available(COMPILER_WARNINGS  "Wcomma")
tfel_add_cxx_compiler_flag_if_available(COMPILER_WARNINGS  "Wmicrosoft")
tfel_add_cxx_compiler_flag_if_available(COMPILER_WARNINGS  "Wno-inconsistent-missing-destructor-override")
tfel_add_cxx_compiler_flag_if_available2(COMPILER_WARNINGS "Wno-c++98-compat" "Wno_c__98_compat_AVAILABLE")
include(cmake/modules/common-compiler-flags.cmake)

tfel_add_cxx_compiler_flag_if_available(OPTIMISATION_FLAGS_MARCH "march=native")
if(enable-fast-math)
  # `-fno-finite-math-only` follows `-ffast-math` on the command line (each
  # flag is prepended). Without it, clang and icpx remove the checks of
  # `tfel::math::ieee754` and the NaN returned on error (issue #1454).
  tfel_add_cxx_compiler_flag_if_available(OPTIMISATION_FLAGS  "fno-finite-math-only")
  tfel_add_cxx_compiler_flag_if_available(OPTIMISATION_FLAGS  "ffast-math")
else(enable-fast-math)
  # no effect with clang, whose default floating-point model is strict.
  # icpx (IntelLLVM) enables by default a fast floating-point model, which
  # also flushes the subnormal numbers to zero.
  tfel_add_cxx_compiler_flag_if_available(OPTIMISATION_FLAGS  "fno-fast-math")
  tfel_add_cxx_compiler_flag_if_available(OPTIMISATION_FLAGS2 "fno-finite-math-only")
  tfel_add_cxx_compiler_flag_if_available(OPTIMISATION_FLAGS2 "ffast-math")
endif(enable-fast-math)

if(NOT WIN32)
tfel_add_cxx_compiler_flag_if_available(VISIBILITY_FLAGS "fvisibility=hidden")
tfel_add_cxx_compiler_flag_if_available(VISIBILITY_FLAGS "fvisibility-inlines-hidden")
# tfel_add_cxx_compiler_flag_if_available(COMPILER_CXXFLAGS "MD")
endif(NOT WIN32)

set(OPTIMISATION_FLAGS "-DTFEL_NO_RUNTIME_CHECK_BOUNDS ${OPTIMISATION_FLAGS}")

if((NOT CMAKE_BUILD_TYPE) OR (CMAKE_BUILD_TYPE STREQUAL "Release"))
  if(MSVC AND (NOT CMAKE_CXX_COMPILER_ID STREQUAL "IntelLLVM"))
    # `clang-cl` ignores `-O3`
    set(OPTIMISATION_FLAGS "-O2 -DNDEBUG ${OPTIMISATION_FLAGS}")
  else(MSVC AND (NOT CMAKE_CXX_COMPILER_ID STREQUAL "IntelLLVM"))
    set(OPTIMISATION_FLAGS "-O3 -DNDEBUG ${OPTIMISATION_FLAGS}")
  endif(MSVC AND (NOT CMAKE_CXX_COMPILER_ID STREQUAL "IntelLLVM"))
endif((NOT CMAKE_BUILD_TYPE) OR (CMAKE_BUILD_TYPE STREQUAL "Release"))

option(enable-glibcxx-debug "use the debug version of the C++ standard as implemented by the glib C++ library" OFF)
if(enable-glibcxx-debug)
  if(CMAKE_CXX_COMPILER_ID STREQUAL "IntelLLVM")
     set(TFEL_CMAKE_CXX_FLAGS_DEBUG "-g -D_GLIBCXX_DEBUG -Rno-debug-disables-optimization" CACHE STRING
      "Flags used by the C++ compiler during debug builds."
      FORCE)
  else(CMAKE_CXX_COMPILER_ID STREQUAL "IntelLLVM")
     set(TFEL_CMAKE_CXX_FLAGS_DEBUG "-g -D_GLIBCXX_DEBUG" CACHE STRING
      "Flags used by the C++ compiler during debug builds."
      FORCE)
  endif(CMAKE_CXX_COMPILER_ID STREQUAL "IntelLLVM")
else(enable-glibcxx-debug)
  if(CMAKE_CXX_COMPILER_ID STREQUAL "IntelLLVM")
    set(TFEL_CMAKE_CXX_FLAGS_DEBUG "-g -Rno-debug-disables-optimization" CACHE STRING
        "Flags used by the C++ compiler during debug builds."
        FORCE)
  else(CMAKE_CXX_COMPILER_ID STREQUAL "IntelLLVM")
    set(TFEL_CMAKE_CXX_FLAGS_DEBUG "-g" CACHE STRING
        "Flags used by the C++ compiler during debug builds."
        FORCE)
  endif(CMAKE_CXX_COMPILER_ID STREQUAL "IntelLLVM")
endif(enable-glibcxx-debug)

if(HAVE_FORTRAN)
  # we associate clang with the gnu fortran compiler
  if (("${CMAKE_Fortran_COMPILER_ID}" STREQUAL "LLVMFlang") OR
      ("${CMAKE_Fortran_COMPILER_ID}" STREQUAL "Flang"))
    set(LLVM_FORTRAN_COMPILER ON)
  elseif("${CMAKE_Fortran_COMPILER_ID}" STREQUAL "IntelLLVM")
    set(INTEL_FORTRAN_COMPILER ON)
  else()
    include(cmake/modules/gnu-fortran-compiler.cmake)
  endif()
endif(HAVE_FORTRAN)

option(enable-libcxx "use LLVM C++ Standard library" OFF)
if(enable-libcxx)
  tfel_add_cxx_compiler_flag_if_available(COMPILER_CXXFLAGS "stdlib=libc++")
endif(enable-libcxx)

# sanitizers, handled by cmake/modules/sanitizers.cmake
# note: other sanitizers are made available by the clang documentation: the
# sanitizers declared below are the sanitizers supported by the versions of
# clang tested by the continuous integration.
# - cfi and shadow-call-stack require the link time optimization to be
#   fully effective
# - memory and safe-stack require all the linked code to be instrumented
include(cmake/modules/sanitizers.cmake)
tfel_declare_sanitizer(address)
tfel_declare_sanitizer(thread)
tfel_declare_sanitizer(leak)
tfel_declare_sanitizer(memory fsanitize=memory fsanitize-memory-track-origins=2)
tfel_declare_sanitizer(cfi fsanitize=cfi flto)
tfel_declare_sanitizer(cfi-icall fsanitize=cfi-icall flto)
tfel_declare_sanitizer(safe-stack)
tfel_declare_sanitizer(shadow-call-stack)
tfel_declare_sanitizer(dataflow)
tfel_declare_sanitizer(hwaddress)
tfel_declare_sanitizer(undefined)
tfel_declare_sanitizer(float-divide-by-zero)
tfel_declare_sanitizer(float-cast-overflow)
tfel_declare_sanitizer(signed-integer-overflow)
tfel_declare_sanitizer(unsigned-integer-overflow)
tfel_declare_sanitizer(integer)
tfel_declare_sanitizer(bounds)
tfel_declare_sanitizer(alignment)
tfel_declare_sanitizer(object-size)
tfel_declare_sanitizer(null)
tfel_declare_sanitizer(return)
tfel_declare_sanitizer(bool)
tfel_declare_sanitizer(enum)
tfel_declare_sanitizer(shift)
tfel_declare_sanitizer(shift-base)
tfel_declare_sanitizer(shift-exponent)
tfel_declare_sanitizer(vptr)
# sanitizers requiring the address sanitizer and the link time optimization
tfel_declare_sanitizer(pointer-compare fsanitize=pointer-compare fsanitize=address flto)
tfel_declare_sanitizer(pointer-subtract fsanitize=pointer-subtract fsanitize=address flto)
# sanitizers which are not supported by the current version of clang: the
# dedicated options are still defined (and ignored) so that the same
# options can be used whatever the version of clang is
tfel_declare_unavailable_sanitizer(bounds-strict)
tfel_declare_unavailable_sanitizer(vpt)
# hardening flags, which can be combined with the sanitizers above
tfel_declare_sanitizer(address-use-after-scope fsanitize-address-use-after-scope)
tfel_declare_sanitizer(fstack-check fstack-check)
tfel_declare_sanitizer(fstack-protector-all fstack-protector-all)
tfel_declare_sanitizer(fno-omit-frame-pointer fno-omit-frame-pointer)
tfel_setup_sanitize_options()

option(enable-libcxx-hardening-mode "enable LLVM C++ Standard library hardening mode" OFF)

if(enable-libcxx-hardening-mode)
  add_definitions("-D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_DEBUG")
endif(enable-libcxx-hardening-mode)
