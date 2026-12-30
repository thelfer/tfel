cmake_minimum_required(VERSION 3.20)
cmake_policy(SET CMP0022 NEW)
cmake_policy(SET CMP0054 NEW)
cmake_policy(SET CMP0074 NEW)
if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.30.0)
  cmake_policy(SET CMP0167 NEW)  
endif(CMAKE_VERSION VERSION_GREATER_EQUAL 3.30.0)
include(CheckPIESupported)
check_pie_supported()

set(TFEL_VERSION_FLAVOUR "" CACHE STRING
  "Append a flavour to the version number")
option(TFEL_APPEND_VERSION
  "append TFEL version number to all libraries, executables and directories" OFF)
option(unversioned-libraries
  "if enabled, the VERSION and SOVERSION properties of the libraries are not set, \
so that each library is a single file. This is used by the pip package" OFF)

option(BUILD_SHARED_LIBS  "enable shared libraries" ON)
if(NOT BUILD_SHARED_LIBS)
  set(CMAKE_POSITION_INDEPENDENT_CODE ON)
  # when BUILD_SHARED_LIBS=OFF then disable option enable-static
  set(enable-static OFF CACHE BOOL "enable additional static libraries" FORCE)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# tfel specific macros
include(cmake/modules/tfel.cmake)
# some variables for compatibility with autotools
include(cmake/modules/autotools.cmake)

#major and minor version
set(TFEL_DEVELOPMENT_VERSION ON)
tfel_project(5 2 "1")
set(PACKAGE_BUGREPORT "tfel-contact@cea.fr")

# load the list of rounding modes defined by the IEEE754 standard
include(cmake/modules/ieee754.cmake)

# check for the fenv package
option(enable-use-fenv "enable usage of the fenv package" ON)
if(enable-use-fenv)
include(CheckIncludeFiles)
check_include_files(fenv.h HAVE_FENV_H)
if(HAVE_FENV_H)
  tfel_add_c_cxx_definitions("HAVE_FENV")
endif(HAVE_FENV_H)
endif(enable-use-fenv)
  
option(enable-include-what-you-use
  "enable include-what-you-use diagnostics" OFF)
if(enable-include-what-you-use)
  find_program(TFEL_IWYU_PATH NAMES include-what-you-use iwyu)
  if(NOT TFEL_IWYU_PATH)
    message(FATAL_ERROR "could not find the program include-what-you-use")
  endif()
endif(enable-include-what-you-use)

find_package(Threads)

if(UNIX)
  if(NOT TFEL_DL_LIBRARY)
    # This is used in mtest tests files
    set(TFEL_LOCAL_LIBRARY_PREFIX "./")
    # Looking for libdl...
    if((${CMAKE_SYSTEM_NAME} MATCHES "Linux") OR
	(${CMAKE_SYSTEM_NAME} MATCHES "Darwin"))
      find_library(TFEL_DL_LIBRARY
	NAMES dl)
      if(NOT TFEL_DL_LIBRARY)
	MESSAGE(FATAL_ERROR "the libdl library not found. You may want to set the `TFEL_DL_LIBRARY` manually")
      endif(NOT TFEL_DL_LIBRARY)
    else((${CMAKE_SYSTEM_NAME} MATCHES "Linux") OR
	(${CMAKE_SYSTEM_NAME} MATCHES "Darwin"))
      set(TFEL_DL_LIBRARY "")
    endif((${CMAKE_SYSTEM_NAME} MATCHES "Linux") OR
      (${CMAKE_SYSTEM_NAME} MATCHES "Darwin"))
  endif(NOT TFEL_DL_LIBRARY)
else(UNIX)
  set(TFEL_LOCAL_LIBRARY_PREFIX "")
  set(TFEL_DL_LIBRARY "")
endif(UNIX)

# adding support for rpath on MacOs X
if(APPLE)
   set(CMAKE_MACOSX_RPATH ON)
   set(CMAKE_SKIP_BUILD_RPATH FALSE)
   set(CMAKE_BUILD_WITH_INSTALL_RPATH FALSE)
endif()

# rpath of the installed executables, libraries and python modules, so
# that they find the TFEL libraries and their dependencies (madnex,
# HDF5) without setting LD_LIBRARY_PATH. Values given by the user are
# kept. CMAKE_SKIP_INSTALL_RPATH disables it.
if(NOT DEFINED CMAKE_INSTALL_RPATH_USE_LINK_PATH)
   set(CMAKE_INSTALL_RPATH_USE_LINK_PATH TRUE)
endif()
list(FIND CMAKE_PLATFORM_IMPLICIT_LINK_DIRECTORIES "${CMAKE_INSTALL_PREFIX}/lib${LIB_SUFFIX}" isSystemDir)
if((NOT DEFINED CMAKE_INSTALL_RPATH) AND ("${isSystemDir}" STREQUAL "-1"))
   set(CMAKE_INSTALL_RPATH "${CMAKE_INSTALL_PREFIX}/lib${LIB_SUFFIX}")
endif()

#extraction git hash
if((NOT TFEL_GIT_HASH) AND (EXISTS "${PROJECT_SOURCE_DIR}/.git"))
execute_process(
  COMMAND git log -1 --format=%h
  WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
  OUTPUT_VARIABLE TFEL_GIT_HASH
  OUTPUT_STRIP_TRAILING_WHITESPACE)
message("Abbreviated commit hash: ${TFEL_GIT_HASH}")
endif((NOT TFEL_GIT_HASH) AND (EXISTS "${PROJECT_SOURCE_DIR}/.git"))
tfel_add_c_cxx_definitions("TFEL_CMAKE_GENERATOR=\"${CMAKE_GENERATOR}\"")

# testing
set(CTEST_CONFIGURATION_TYPE "${JOB_BUILD_CONFIGURATION}")
# (must be placed *before* any add_subdirectory, cmake bug ?)
option(enable-testing "enable tests" ON)
option(enable-mfront-quantity-tests "enable tests of behaviours using quantities (such tests fails on old compilers)" ON)
if(enable-testing)
  enable_testing()
  add_custom_target(build-tests)
  if(CMAKE_CONFIGURATION_TYPES)
    add_custom_target(check COMMAND
      ${CMAKE_CTEST_COMMAND} -T test -C $<CONFIGURATION>
      DEPENDS build-tests)
  else(CMAKE_CONFIGURATION_TYPES)
    add_custom_target(check COMMAND
      ${CMAKE_CTEST_COMMAND} -T test
      DEPENDS build-tests)
  endif(CMAKE_CONFIGURATION_TYPES)
endif()

# libFuzzer based tests. Such tests are neither built nor run by 'make check':
# the duration of a fuzzing analysis is a priori unlimited, so that dedicated
# targets are used to build and run them.
option(enable-libfuzzer-tests "enable libFuzzer based tests. Those tests are neither built nor run by 'make check': the 'build-cxxtokenzier-libfuzzer-tests' target builds them and the 'cxxtokenzier-libfuzzer-tests' target runs the analyses" OFF)

option(enable-cppcheck "analyse targets with cppcheck" OFF)
if(enable-cppcheck)
  message(STATUS "cppcheck support enabled")
  set(HAVE_CPPCHECK ON)
  include(cmake/modules/FindCppCheck.cmake)
  include(cmake/modules/CppCheckTargets.cmake)
endif(enable-cppcheck)

option(enable-vera++ "analyse targets with vera++" OFF)
if(enable-vera++)
  message(STATUS "vera++ support enabled")
  find_package(vera++)
  include(${VERA++_USE_FILE})
  if(NOT VERA_ROOT)
    message(FATAL_ERROR "VERA_ROOT is not defined")
  endif(NOT VERA_ROOT)
  add_vera_targets(*.h *.cpp
    RECURSE
    ROOT "${VERA_ROOT}/lib/vera++")
endif(enable-vera++)

# floatting point exceptions (TODO)

# portable-build
option(enable-portable-build "produce binary that can be shared between various machine (same architecture, same gcc version, different processors" OFF)

# madnex
option(enable-madnex "enable madnex file support in mfront (see https://github.com/thelfer/madnex)" OFF)
if(enable-madnex)
  find_package(Madnex REQUIRED)
  set(TFEL_HAVE_MADNEX ON)
endif(enable-madnex)

# ncurses (text user interface of tfel-check)
option(enable-ncurses-gui "enable the text user interface of tfel-check (requires the ncurses library)" OFF)
if(enable-ncurses-gui)
  find_package(Curses REQUIRED)
  set(TFEL_HAVE_NCURSES ON)
  message(STATUS "ncurses: found (${CURSES_LIBRARIES})")
else()
  message(STATUS "ncurses: disabled (the --tui option of tfel-check is a no-op)")
endif(enable-ncurses-gui)

# fortran (placed before compiler detection)
option(enable-fortran "enable fortran support" OFF)
if(enable-fortran)
  set(HAVE_FORTRAN ON)
  tfel_add_c_cxx_definitions("HAVE_FORTRAN=1")
  enable_language (Fortran)
  message(STATUS "fortran support enabled")
  set(enable-fortran-bindings ON)
else(enable-fortran)
  set(HAVE_FORTRAN OFF)
  message(STATUS "fortran support disabled")
  set(enable-fortran-bindings OFF)
endif(enable-fortran)

#compiler options
include(cmake/modules/compiler.cmake)
if(CMAKE_BUILD_TYPE STREQUAL "Coverage")
  include(cmake/modules/CodeCoverage.cmake)
  SETUP_TARGET_FOR_COVERAGE(coverage ctest coverage)
endif(CMAKE_BUILD_TYPE STREQUAL "Coverage")

#aster
option(enable-aster "build aster interface for mechanical behaviours" OFF)
if(enable-aster)
  message(STATUS "aster support enabled")
  set(HAVE_ASTER ON)
  tfel_add_c_cxx_definitions("HAVE_ASTER=1")
  include(cmake/modules/aster.cmake)
endif(enable-aster)

#abaqus
option(enable-abaqus "build abaqus interface for mechanical behaviours" OFF)
if(enable-abaqus)
  message(STATUS "abaqus support enabled")
  set(HAVE_ABAQUS ON)
  tfel_add_c_cxx_definitions("HAVE_ABAQUS=1")
endif(enable-abaqus)

# LS-DYNA
option(enable-lsdyna "build lsdyna interface for mechanical behaviours" OFF)
if(enable-lsdyna)
  message(STATUS "lsdyna support enabled")
  set(HAVE_LSDYNA ON)
  tfel_add_c_cxx_definitions("HAVE_LSDYNA=1")
endif(enable-lsdyna)

#diana-fea
option(enable-diana-fea "build Diana FEA interface for mechanical behaviours" OFF)
if(enable-diana-fea)
  message(STATUS "Diana FEA support enabled")
  set(HAVE_DIANAFEA ON)
  tfel_add_c_cxx_definitions("HAVE_DIANAFEA=1")
endif(enable-diana-fea)

#calculix
option(enable-calculix "build CalculiX interface for mechanical behaviours" OFF)
if(enable-calculix)
  message(STATUS "CalculiX support enabled")
  set(HAVE_CALCULIX ON)
  tfel_add_c_cxx_definitions("HAVE_CALCULIX=1")
endif(enable-calculix)

#ansys
option(enable-ansys "build ansys interface for mechanical behaviours" OFF)
if(enable-ansys)
  message(STATUS "ansys support enabled")
  set(HAVE_ANSYS ON)
  tfel_add_c_cxx_definitions("HAVE_ANSYS=1")
endif(enable-ansys)

#zmat
option(enable-zmat "build zmat interface for mechanical behaviours" OFF)
if(enable-zmat)
  include(cmake/modules/zset.cmake)
  message(STATUS "zmat support enabled")
  set(HAVE_ZMAT ON)
  tfel_add_c_cxx_definitions("HAVE_ZMAT=1")
endif(enable-zmat)

#cyrano
include(cmake/modules/cyrano.cmake)
option(enable-cyrano "build cyrano interface for mechanical behaviours" OFF)
if(enable-cyrano)
  message(STATUS "cyrano support enabled")
  set(HAVE_CYRANO ON)
  tfel_add_c_cxx_definitions("HAVE_CYRANO=1")
endif(enable-cyrano)

#castem
include(cmake/modules/castem-unix-type.cmake)
option(local-castem-header    "use a local version of castem.h"  OFF)
option(enable-castem-pleiades "use a pleiades version of castem" OFF)
if(local-castem-header)
  tfel_add_c_cxx_definitions("LOCAL_CASTEM_HEADER=1")
  tfel_add_c_cxx_definitions("HAVE_CASTEM=1")
  set(HAVE_CASTEM ON)
  set(LOCAL_CASTEM_HEADER ON)
else(local-castem-header)
  include(cmake/modules/castem.cmake)
endif(local-castem-header)

# comsol
option(enable-comsol "build Comsol interface for mechanical behaviours" OFF)
if(enable-comsol)
  message(STATUS "Comsol support enabled")
  set(HAVE_COMSOL ON)
  tfel_add_c_cxx_definitions("HAVE_COMSOL=1")
endif(enable-comsol)

#gnuplot
include(FindGnuplot)
if(GNUPLOT_FOUND)
  set(HAVE_GNUPLOT ON)
  tfel_add_c_cxx_definitions("HAVE_GNUPLOT=1")
  tfel_add_c_cxx_definitions("GNUPLOT_PATH=\"${GNUPLOT_EXECUTABLE}\"")
  message(STATUS "found gnuplot")
  message(STATUS "gnuplot path ${GNUPLOT_EXECUTABLE}")
else(GNUPLOT_FOUND)
  set(HAVE_GNUPLOT OFF)
endif(GNUPLOT_FOUND)

#python
option(enable-python "enable python support" OFF)
option(enable-python-bindings "enable  python bindings support" OFF)
option(unversioned-python-module-names
"if enabled, do not reflect the version and flavour information. \
This option has no effect if the python bindings are not enabled and if none \
TFEL_APPEND_VERSION or TFEL_VERSION_FLAVOUR variables is set " OFF)
option(enable-numpy-support
  "enable numpy support. This option has no effect if python bindings are disabled" ON)
 
if(enable-python OR enable-python-bindings)
  set(_tfel_python_components Interpreter)
  # The python library is only used by MFront's python interface. It is
  # optional as it is not always available (for instance in the
  # manylinux images used to build the pip package)
  list(APPEND _tfel_python_components Development.Module)
  set(_tfel_python_optional_components OPTIONAL_COMPONENTS Development.Embed)
  if(enable-numpy-support)
    list(APPEND _tfel_python_components NumPy)
  endif(enable-numpy-support)
  find_package(Python REQUIRED COMPONENTS ${_tfel_python_components}
               ${_tfel_python_optional_components})
  set(HAVE_PYTHON ON)
  tfel_add_c_cxx_definitions("HAVE_PYTHON=1")
  # paths of python, only defined for PythonMaterialPropertyInterface.cxx (see
  # mfront/src/CMakeLists.txt), so that the version of python does not change
  # the compilation of the other sources
  set(TFEL_PYTHON_DEFINITIONS "TFEL_PYTHON_INCLUDES=\"-I${Python_INCLUDE_DIRS}\"")
  if(Python_LIBRARIES)
    get_filename_component(PYTHON_LIBRARY_PATH ${Python_LIBRARIES} PATH)
    get_filename_component(PYTHON_LIBRARY_FULL ${Python_LIBRARIES} NAME)
    string(REGEX REPLACE "lib(.+)\\.(.+)$" "\\1" PYTHON_LIBRARY ${PYTHON_LIBRARY_FULL})
    list(APPEND TFEL_PYTHON_DEFINITIONS
      "TFEL_PYTHON_LIBRARY_PATH=\"${PYTHON_LIBRARY_PATH}\""
      "TFEL_PYTHON_LIBRARY=\"${PYTHON_LIBRARY}\"")
    if(MSVC)
      list(APPEND TFEL_PYTHON_DEFINITIONS "TFEL_PYTHON_LIBS=\"${PYTHON_LIBRARY_PATH}\${PYTHON_LIBRARY}\"")
    else(MSVC)
      list(APPEND TFEL_PYTHON_DEFINITIONS "TFEL_PYTHON_LIBS=\"-L${PYTHON_LIBRARY_PATH} -l${PYTHON_LIBRARY}\"")
    endif(MSVC)
  endif(Python_LIBRARIES)
  message(STATUS "found python          ${Python_VERSION}")
  message(STATUS "python include path   ${Python_INCLUDE_DIRS}")
  message(STATUS "python libraries path ${PYTHON_LIBRARY_PATH}")
  message(STATUS "python library        ${PYTHON_LIBRARY}")
  message(STATUS "python interpreter    ${Python_EXECUTABLE}")
  if(NOT TFEL_PYTHON_SITE_PACKAGES_DIR)
    # The python interpreter of MinGW environments, such as the ones
    # provided by MSYS2, follows the Unix directory layout.
    if(WIN32 AND NOT MINGW)
      set(TFEL_PYTHON_SITE_PACKAGES_DIR "bin/python${Python_VERSION_MAJOR}.${Python_VERSION_MINOR}/site-packages")
    else(WIN32 AND NOT MINGW)
      set(TFEL_PYTHON_SITE_PACKAGES_DIR "lib${LIB_SUFFIX}/python${Python_VERSION_MAJOR}.${Python_VERSION_MINOR}/site-packages")
    endif(WIN32 AND NOT MINGW)
  endif(NOT TFEL_PYTHON_SITE_PACKAGES_DIR)
  if(enable-numpy-support)
    message(STATUS "Numpy version         ${Python_NumPy_VERSION}")
    message(STATUS "Numpy header path     ${Python_NumPy_INCLUDE_DIRS}")
  endif(enable-numpy-support)
endif(enable-python OR enable-python-bindings)

#some checks
if(enable-python)
  if(NOT HAVE_PYTHON)
    message(FATAL_ERROR "python not found. python is mandatory for python suppot.")
  endif(NOT HAVE_PYTHON)
endif(enable-python)

#python bindings
if(enable-python-bindings)
  include(cmake/modules/tfel-python-modules.cmake)
  if(NOT HAVE_PYTHON)
    message(FATAL_ERROR "python not found. python is mandatory for python bindings.")
  endif(NOT HAVE_PYTHON)
  find_package(pybind11 CONFIG REQUIRED)
  list(APPEND CPACK_COMPONENTS_ALL python_bindings)
  set(CPACK_COMPONENT_PYTHON_BINDINGS_DESCRIPTION 
    "Contains the python bindings for TFEL, MFront and MTest")
  set(CPACK_COMPONENT_PYTHON_BINDINGS_DEPENDS  core mfront mtest)
  tfel_add_c_cxx_definitions("TFEL_PYTHON_BINDINGS")
  option(enable-pybind11-stubgen "generates stubs for python extensions" ON)
  if(enable-pybind11-stubgen)
    # The modules are imported to generate their stubs: pybind11-stubgen shall
    # be available for the python interpreter they are built for.
    execute_process(COMMAND "${Python_EXECUTABLE}" -c "import pybind11_stubgen"
      RESULT_VARIABLE pybind11_stubgen_import_status
      OUTPUT_QUIET ERROR_QUIET)
    if(pybind11_stubgen_import_status EQUAL 0)
      set(pybind11_stubgen ON)
      message(STATUS "Found pybind11-stubgen for ${Python_EXECUTABLE}")
    endif()
  endif()
endif(enable-python-bindings)

option(enable-java "enable java support" OFF)
if(enable-java)
  find_package(Java)
  if(NOT Java_JAVA_EXECUTABLE)
    message(FATAL_ERROR "java not found. java is mandatory for java suppot.")
  endif(NOT Java_JAVA_EXECUTABLE)
  if(NOT Java_JAVAC_EXECUTABLE)
    message(FATAL_ERROR "javac not found. javac is mandatory for java suppot.")
  endif(NOT Java_JAVAC_EXECUTABLE)
  find_package(JNI)
  if(NOT JNI_FOUND)
    message(FATAL_ERROR "Java native interface not found. Java native interface is mandatory for java suppot.")
  endif(NOT JNI_FOUND)
  message(STATUS "java  path       : ${Java_JAVA_EXECUTABLE}")
  message(STATUS "javac path       : ${Java_JAVAC_EXECUTABLE}")
  message(STATUS "jni include path : ${JNI_INCLUDE_DIRS}")
  set(HAVE_JAVA ON)
  tfel_add_c_cxx_definitions("HAVE_JAVA=1")
  foreach(jni_include ${JNI_INCLUDE_DIRS})
    set(JNI_INCLUDES_FLAGS "${JNI_INCLUDES_FLAGS} -I${jni_include}")
  endforeach(jni_include ${JNI_INCLUDE_DIRS})
  tfel_add_c_cxx_definitions("TFEL_JAVA_INCLUDES=\"${JNI_INCLUDES_FLAGS}\"")
endif(enable-java)

# Add support for Tiny Device-callable Linear Solver library
#
# - https://trsxvz.github.io/TDLS/index.html
# - https://github.com/trsxvz/TDLS

option(enable-tdls "enable TDLS support" OFF)
if(enable-tdls)
  find_package(tdls REQUIRED)
  option(enable-tdls-as-default-linear-system-solver-in-mfront
         "use TDLS as the default linear system solver in MFront" OFF)
endif(enable-tdls)

# cadna
include(cmake/modules/cadna.cmake)

# Cross-compiling for `Windows` using `wine` to run the tests: a `wine`
# launcher is generated so that the shared libraries of the build tree are
# found by the programs run through `wine`, as the environment files
# (`env.bat`, ...) generated for native `Windows` builds do.
# This launcher is used as `CMAKE_CROSSCOMPILING_EMULATOR`, which `add_test`
# honours, and as `mfront_launcher` by the macros generating sources with
# `mfront` at build time since `add_custom_command` does not honour
# `CMAKE_CROSSCOMPILING_EMULATOR`. It is defined before the subdirectories are
# processed so that all of them can use it.
if(CMAKE_CROSSCOMPILING AND MINGW)
  # searching `wine` in the host environment, as stated by
  # `CMAKE_FIND_ROOT_PATH_MODE_PROGRAM` in the tool chain files
  find_program(WINE NAMES wine)
  find_program(WINEBOOT NAMES wineboot)
endif(CMAKE_CROSSCOMPILING AND MINGW)
if(CMAKE_CROSSCOMPILING AND MINGW AND WINE)
  set(TFEL_WINE_BUILD_DIR "${PROJECT_BINARY_DIR}")
  set(TFEL_WINE_PREFIX_DIR "${PROJECT_BINARY_DIR}/wine-prefix")
  # directories of the runtime of the cross compiler: the `dll`s are not
  # installed next to the drivers, so the compilers are asked where those
  # libraries are. `-print-file-name` echoes the library name back when the
  # library is not found, which is why the answer is only retained when it is an
  # absolute path. The version of the runtime libraries is part of their name,
  # which depends on the compiler, so several candidates are tried. The `C++`
  # compiler knows about the libraries of the other front ends, so asking the
  # compilers that are enabled is enough
  set(TFEL_WINE_RUNTIME_LIBS libstdc++-6.dll libgcc_s_seh-1.dll
    libgcc_s_sjlj-1.dll libwinpthread-1.dll libgfortran-3.dll libgfortran-5.dll
    libquadmath-0.dll)
  set(TFEL_WINE_RUNTIME_COMPILERS "${CMAKE_CXX_COMPILER}")
  if(CMAKE_Fortran_COMPILER)
    list(APPEND TFEL_WINE_RUNTIME_COMPILERS "${CMAKE_Fortran_COMPILER}")
  endif(CMAKE_Fortran_COMPILER)
  set(TFEL_WINE_RUNTIME_DIRS)
  foreach(runtime_compiler ${TFEL_WINE_RUNTIME_COMPILERS})
    foreach(runtime_lib ${TFEL_WINE_RUNTIME_LIBS})
      execute_process(COMMAND ${runtime_compiler} -print-file-name=${runtime_lib}
        OUTPUT_VARIABLE runtime_lib_path
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET)
      if(IS_ABSOLUTE "${runtime_lib_path}")
        # `REALPATH` is used because the answer may contain `..`
        get_filename_component(runtime_lib_dir "${runtime_lib_path}" REALPATH)
        get_filename_component(runtime_lib_dir "${runtime_lib_dir}" DIRECTORY)
        list(APPEND TFEL_WINE_RUNTIME_DIRS ${runtime_lib_dir})
      endif(IS_ABSOLUTE "${runtime_lib_path}")
    endforeach(runtime_lib)
  endforeach(runtime_compiler)
  list(REMOVE_DUPLICATES TFEL_WINE_RUNTIME_DIRS)
  list(JOIN TFEL_WINE_RUNTIME_DIRS " " TFEL_WINE_RUNTIME_DIRS)
  if(NOT WINEBOOT)
    # the launcher falls back to searching `wineboot` itself
    set(WINEBOOT wineboot)
  endif(NOT WINEBOOT)
  configure_file(cmake/wine-launcher.sh.in
    ${PROJECT_BINARY_DIR}/wine-launcher.sh @ONLY)
  file(CHMOD ${PROJECT_BINARY_DIR}/wine-launcher.sh
    PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE
                GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE)
  set(mfront_launcher "${PROJECT_BINARY_DIR}/wine-launcher.sh")
  set(CMAKE_CROSSCOMPILING_EMULATOR "${PROJECT_BINARY_DIR}/wine-launcher.sh")
  message(STATUS "wine found: the tests of the cross-compiled build can be run")
endif(CMAKE_CROSSCOMPILING AND MINGW AND WINE)
if(CMAKE_CROSSCOMPILING AND MINGW AND (NOT WINE))
  message(STATUS
    "wine was not found: the tests of the cross-compiled build cannot be run")
endif(CMAKE_CROSSCOMPILING AND MINGW AND (NOT WINE))

# sub directories
add_subdirectory(include) 
add_subdirectory(src)
add_subdirectory(bindings)

add_subdirectory(tfel-config)
add_subdirectory(tfel-unicode-filt)
if(UNIX AND (NOT CYGWIN) AND (NOT MSYS))
  add_subdirectory(tfel-doc)
  add_subdirectory(tfel-check)
endif(UNIX AND (NOT CYGWIN) AND (NOT MSYS))

add_subdirectory(mfront)
add_subdirectory(mfront-query)
add_subdirectory(mfm)
add_subdirectory(mfront-doc)
add_subdirectory(mtest)
if(enable-testing)
  add_subdirectory(tests)
endif()
add_subdirectory(mfm-test-generator)
if(enable-libfuzzer-tests)
  add_subdirectory(additional-tests/fuzzing/CxxTokenizer)
endif(enable-libfuzzer-tests)
add_subdirectory(env)

# Generation of the stubs of the python modules using pybind11-stubgen.
# This call is placed at the end of the file as it requires that all the
# python modules and all the TFEL libraries have been declared.
if(enable-python-bindings)
  generate_python_stubs()
endif(enable-python-bindings)

#documentations
add_custom_target(doc)

# add a target to generate API documentation with Doxygen
option(enable-doxygen-doc "enable generation of the Doxygen documentation" OFF)
if(enable-doxygen-doc)
  find_package(Doxygen)
  if(DOXYGEN_FOUND)
    configure_file(${CMAKE_CURRENT_SOURCE_DIR}/Doxyfile.in
      ${CMAKE_CURRENT_BINARY_DIR}/Doxyfile)
    add_custom_target(doc-html
      ${DOXYGEN_EXECUTABLE} ${CMAKE_CURRENT_BINARY_DIR}/Doxyfile
      WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
      COMMENT "Generating API documentation with Doxygen" VERBATIM)
    add_dependencies(doc doc-html)
    list(APPEND CPACK_COMPONENTS_ALL doxygen)
    set(CPACK_COMPONENT_DOXYGEN_DESCRIPTION
      "Contains the TFEL doxygen documentation")
    set(GENERATE_DOXYGEN ON)
  else(DOXYGEN_FOUND)
    message(FATAL_ERROR "doxygen is required")
  endif(DOXYGEN_FOUND)
else(enable-doxygen-doc)
  message(STATUS "doxygen documentation is not enabled")
endif(enable-doxygen-doc)

# Looking for LaTeX
option(enable-reference-doc "enable generation of the reference documentation" OFF)
if(enable-reference-doc)
  include(cmake/modules/latex.cmake)
endif(enable-reference-doc)

option(enable-website "enable generation of the website" ON)
if((enable-website) OR (enable-reference-doc))
  # Looking for pandoc (http://johnmacfarlane.net/pandoc)
  include(cmake/modules/pandoc.cmake)
endif((enable-website) OR (enable-reference-doc))

if(enable-reference-doc)
  if(HAVE_PANDOC OR HAVE_LATEX)
    list(APPEND CPACK_COMPONENTS_ALL docs)
    set(CPACK_COMPONENT_DOCS_DESCRIPTION
      "Contains the documentation related to TFEL, MFront an MTest")
  endif(HAVE_PANDOC OR HAVE_LATEX)
  set(GENERATE_REFERENCE_DOC ON)
else(enable-reference-doc)
  message(STATUS "Generation of the reference documentation disabled")
endif(enable-reference-doc)

if(enable-website)
  if(HAVE_PANDOC)
    list(APPEND CPACK_COMPONENTS_ALL website)
    set(CPACK_COMPONENT_WEBSITE_DESCRIPTION
      "Contains the TFEL web site")
    set(GENERATE_WEBSITE ON)
  endif(HAVE_PANDOC)
else(enable-website)
  message(STATUS "Generation of the TFEL website disabled")
endif(enable-website)

# docs is always included because of the documentation txt files of
# mfront and mtest (--help-command option of mfront and mtest)
add_subdirectory(docs)

## environment under msys
if(CMAKE_HOST_WIN32 OR CYGWIN OR MSYS)
  if(MSYS)
     string(REGEX REPLACE "(.*):(.*)" "/\\1\\2"
             TFEL_BINARY_DIR "${PROJECT_BINARY_DIR}")
  else(MSYS)
     set(TFEL_BINARY_DIR "${PROJECT_BINARY_DIR}")
  endif(MSYS)	      
  cmake_path(NATIVE_PATH TFEL_BINARY_DIR NORMALIZE TFEL_BINARY_DIR_NATIVE_PATH)  
  if(CMAKE_CONFIGURATION_TYPES)
    foreach(conf ${CMAKE_CONFIGURATION_TYPES})
      set(TFEL_CONF_DIR "/${conf}")
      configure_file(env-win32.sh.in env-${conf}.sh @ONLY)
      configure_file(env-win32.bat.in env-${conf}.bat @ONLY)
      configure_file(env-win32.ps1.in env-${conf}.ps1 @ONLY)
    endforeach(conf ${CMAKE_CONFIGURATION_TYPES})
  else(CMAKE_CONFIGURATION_TYPES)
    set(TFEL_CONF_DIR "")
    configure_file(env-win32.sh.in  env.sh  @ONLY)
    configure_file(env-win32.bat.in env.bat @ONLY)
    configure_file(env-win32.ps1.in env.ps1 @ONLY)
  endif(CMAKE_CONFIGURATION_TYPES)
endif(CMAKE_HOST_WIN32 OR CYGWIN OR MSYS)

## Packaging
option(install-system-libraries "install system libraries" OFF)

if(install-system-libraries)
  macro(add_to_system_runtime_libs fn)
    if(EXISTS ${fn})
      message(STATUS "adding '${fn}' to system runtime libraries")
      LIST(APPEND CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS ${fn})
    endif(EXISTS ${fn})
  endmacro(add_to_system_runtime_libs)
      
  if( MINGW )
    message(STATUS "Installing system-libraries: MinGW DLLs." )
    get_filename_component(Mingw_Path ${CMAKE_CXX_COMPILER} PATH)
    file(GLOB libgcc  "${Mingw_Path}/libgcc_s*")
    add_to_system_runtime_libs("${libgcc}")
    add_to_system_runtime_libs("${Mingw_Path}/libstdc++-6.dll")
  endif( MINGW )

  if(MSVC)
    if(enable-python-bindings)
      if(Boost_PYTHON_LIBRARY_DEBUG)
	string(REPLACE ".lib" ".dll"
	       Boost_PYTHON_DLL_DEBUG
	       "${Boost_PYTHON_LIBRARY_DEBUG}")
        add_to_system_runtime_libs("${Boost_PYTHON_DLL_DEBUG}")
      endif(Boost_PYTHON_LIBRARY_DEBUG)
      if(Boost_PYTHON_LIBRARY_RELEASE)
	string(REPLACE ".lib" ".dll"
	       Boost_PYTHON_DLL_RELEASE
	       "${Boost_PYTHON_LIBRARY_RELEASE}")
        add_to_system_runtime_libs("${Boost_PYTHON_DLL_RELEASE}")
      endif(Boost_PYTHON_LIBRARY_RELEASE)
    endif(enable-python-bindings)
  endif(MSVC)

  message(STATUS "runtime libraries : ${CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS}")
  include(InstallRequiredSystemLibraries)

  # Actually install it when make install is called.
  if( CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS )
    list(APPEND CPACK_COMPONENTS_ALL system)
    set(CPACK_COMPONENT_SYSTEM_DESCRIPTION
      "build system dependencies (e.g. libstdc++ with MingGW)")
    set(CPACK_COMPONENT_CORE_DEPENDS  system)
    foreach(file ${CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS})
      install(PROGRAMS ${file} DESTINATION bin COMPONENT system)
    endforeach(file)
  endif( CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS )

endif(install-system-libraries)

# install tfel-modules-common.cmake

configure_file(${PROJECT_SOURCE_DIR}/cmake/modules/tfel-modules-common.cmake.in
               ${PROJECT_BINARY_DIR}/cmake/modules/tfel-modules-common.cmake
               @ONLY)

if(TFEL_APPEND_SUFFIX)
  install(FILES ${PROJECT_BINARY_DIR}/cmake/modules/tfel-modules-common.cmake
          DESTINATION "share/tfel-${TFEL_SUFFIX}/cmake"
          COMPONENT core)
else(TFEL_APPEND_SUFFIX)
  install(FILES ${PROJECT_BINARY_DIR}/cmake/modules/tfel-modules-common.cmake
          DESTINATION "share/tfel/cmake"
          COMPONENT core)
endif(TFEL_APPEND_SUFFIX)

# install licences
if(TFEL_APPEND_SUFFIX)
  install (FILES LICENCE-GNU-GPL
    DESTINATION "share/doc/tfel-${TFEL_SUFFIX}"
    COMPONENT core)
  install (FILES LICENCE-CECILL-A-EN
    DESTINATION "share/doc/tfel-${TFEL_SUFFIX}"
    COMPONENT core)
  install (FILES docs/licences/LICENCE-CECILL-A-FR
    DESTINATION "share/doc/tfel-${TFEL_SUFFIX}"
    COMPONENT core)
  install (FILES docs/licences/LICENCE-GNU-GPL-LINKING-EXCEPTION
    DESTINATION "share/doc/tfel-${TFEL_SUFFIX}"
    COMPONENT core)
else(TFEL_APPEND_SUFFIX)
  install (FILES LICENCE-GNU-GPL DESTINATION "share/doc/tfel"
    COMPONENT core)
  install (FILES LICENCE-CECILL-A-EN DESTINATION "share/doc/tfel"
    COMPONENT core)
  install (FILES docs/licences/LICENCE-CECILL-A-FR DESTINATION "share/doc/tfel"
    COMPONENT core)
  install (FILES docs/licences/LICENCE-GNU-GPL-LINKING-EXCEPTION
    DESTINATION "share/doc/tfel"
    COMPONENT core)
endif(TFEL_APPEND_SUFFIX)

# install test-suite
install(DIRECTORY test-suite
  DESTINATION ${TFEL_DATAROOTDIR}
  COMPONENT code
  PATTERN ".svn" EXCLUDE)
list(APPEND CPACK_COMPONENTS_ALL code)
set(CPACK_COMPONENT_CODE_DESCRIPTION
  "Contains the test suite of TFEL")

set(CPACK_PACKAGE_VERSION   "${TFEL_VERSION}")
set(CPACK_PACKAGE_FILE_NAME "${CMAKE_PROJECT_NAME}-${CPACK_PACKAGE_VERSION}")
set(CPACK_PACKAGE_INSTALL_DIRECTORY   "${CPACK_PACKAGE_VERSION}")
set(CPACK_PACKAGE_NAME                "${PACKAGE_NAME}")
set(CPACK_PACKAGE_CONTACT             "${PACKAGE_BUGREPORT}")
set(CPACK_PACKAGE_VERSION_PATCH       "${TFEL_VERSION_PATCH}")
set(CPACK_PACKAGE_VERSION_MAJOR       "${TFEL_VERSION_MAJOR}")
set(CPACK_PACKAGE_VERSION_MINOR       "${TFEL_VERSION_MINOR}")
set(CPACK_PACKAGE_VENDOR              "CEA_EDF")
#set(CPACK_SOURCE_IGNORE_FILES         "build;/\.git/;.*~")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "TFEL is a numerical library.")
set(CPACK_PACKAGE_DESCRIPTION_FILE "${PROJECT_SOURCE_DIR}/README.md")
set(CPACK_RESOURCE_FILE_LICENSE "${PROJECT_SOURCE_DIR}/LICENCE-GNU-GPL")

# rpm packaging
set(CPACK_RPM_COMPONENT_INSTALL ON)
set(CPACK_RPM_PACKAGE_LICENSE "GPL/CECILL-A")

# debian packaging
set(CPACK_DEB_COMPONENT_INSTALL ON)
set(CPACK_DEBIAN_PACKAGE_MAINTAINER   "Helfer Thomas ${PACKAGE_BUGREPORT}")
set(CPACK_DEBIAN_PACKAGE_SECTION      "Science")
set(CPACK_DEBIAN_PACKAGE_HOMEPAGE     "${TFEL_WEBSITE}")

#NSIS
set(CPACK_NSIS_MODIFY_PATH ON)
set(CPACK_NSIS_MUI_ICON       "${PROJECT_SOURCE_DIR}/docs/mfront.ico")
set(CPACK_NSIS_MUI_UNIICON    "${PROJECT_SOURCE_DIR}/docs/mfront.ico")
set(CPACK_NSIS_URL_INFO_ABOUT "${TFEL_WEBSITE}")
set(CPACK_NSIS_HELP_LINK "${TFEL_WEBSITE}")
set(CPACK_NSIS_CONTACT "${PACKAGE_BUGREPORT}")
set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)
set(CPACK_NSIS_INSTALL_ROOT "C:")
set(CPACK_NSIS_EXTRA_INSTALL_COMMANDS "
      SetRegView  64
      WriteRegStr HKCR 'TFELHOME-${TFEL_VERSION}' '' '$INSTDIR'")
set(CPACK_NSIS_EXTRA_UNINSTALL_COMMANDS "
      SetRegView  64
      DeleteRegKey HKCR 'TFELHOME-${TFEL_VERSION}'")

set(CPACK_BUNDLE_NAME "TFEL/MFront")

# source packaging
set(CPACK_VERBATIM_VARIABLES YES)
if(NOT CPACK_SOURCE_GENERATOR)
  set(CPACK_SOURCE_GENERATOR "TGZ")
endif()

# packaging
include(CPack)
