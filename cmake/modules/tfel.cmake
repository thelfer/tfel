include(CMakePackageConfigHelpers)

# function add the given definition to the C and C++ preprocessor
function(tfel_add_c_cxx_definitions define)
  add_compile_definitions("$<$<COMPILE_LANGUAGE:C,CXX>:${define}>")
endfunction(tfel_add_c_cxx_definitions)

macro(tfel_project tfel_version_major tfel_version_minor tfel_version_patch)
  set(VERSION "${tfel_version_major}.${tfel_version_minor}.${tfel_version_patch}")
  project("tfel"
           HOMEPAGE_URL "https://thelfer.github.io/tfel/web/index.html"
           LANGUAGES C CXX
           VERSION "${VERSION}")
  set(PACKAGE_NAME "tfel")

  if(TFEL_APPEND_VERSION OR TFEL_VERSION_FLAVOUR)
    set(TFEL_APPEND_SUFFIX ON)
    tfel_add_c_cxx_definitions("TFEL_APPEND_SUFFIX")
  endif(TFEL_APPEND_VERSION OR TFEL_VERSION_FLAVOUR)

  set(TFEL_WEBSITE "http://thelfer.github.io/tfel/web/index.html")
  # the version number.
  set(TFEL_VERSION_MAJOR "${tfel_version_major}")
  set(TFEL_VERSION_MINOR "${tfel_version_minor}")
  set(TFEL_VERSION_PATCH "${tfel_version_patch}")

  set(TFEL_VERSION "${VERSION}")
  if(TFEL_DEVELOPMENT_VERSION)
    set(TFEL_VERSION "${VERSION}-dev")
  endif(TFEL_DEVELOPMENT_VERSION)

  if(TFEL_VERSION_FLAVOUR)
    set(TFEL_VERSION "${TFEL_VERSION}-${TFEL_VERSION_FLAVOUR}")
  else(TFEL_VERSION_FLAVOUR)
  endif(TFEL_VERSION_FLAVOUR)
  tfel_add_c_cxx_definitions("VERSION=\"${TFEL_VERSION}\"")
  
  if(TFEL_APPEND_VERSION)
    set(TFEL_SUFFIX "${TFEL_VERSION}")
    tfel_add_c_cxx_definitions("TFEL_SUFFIX=\"${TFEL_SUFFIX}\"")
  else(TFEL_APPEND_VERSION)
    if(TFEL_VERSION_FLAVOUR)
      set(TFEL_SUFFIX "${TFEL_VERSION_FLAVOUR}")
      tfel_add_c_cxx_definitions("TFEL_SUFFIX=\"${TFEL_SUFFIX}\"")
    endif(TFEL_VERSION_FLAVOUR)
  endif(TFEL_APPEND_VERSION)
  
  if(LIB_SUFFIX)
    tfel_add_c_cxx_definitions("LIB_SUFFIX=\"${LIB_SUFFIX}\"")
  endif(LIB_SUFFIX)

  write_basic_package_version_file(
    "${PROJECT_BINARY_DIR}/tfel-config-version.cmake"
    VERSION "${VERSION}"
    COMPATIBILITY SameMinorVersion)

  if(TFEL_APPEND_SUFFIX)
    set(TFEL_DATAROOTDIR "share/tfel-${TFEL_SUFFIX}")
    set(TFEL_INCLUDEDIR "include/TFEL-${TFEL_SUFFIX}")
  else(TFEL_APPEND_SUFFIX)
    set(TFEL_DATAROOTDIR "share/tfel")
    set(TFEL_INCLUDEDIR "include")
  endif(TFEL_APPEND_SUFFIX)

endmacro(tfel_project)

set(CPACK_COMPONENTS_ALL core mfront mtest mfm)

set(CPACK_COMPONENT_CORE_DESCRIPTION 
  "Contains all the core libraries developped within TFEL")
set(CPACK_COMPONENT_MFRONT_DESCRIPTION
  "Contains the MFront code generator and the associated libraries")
set(CPACK_COMPONENT_MTEST_DESCRIPTION
  "Contains the MTest tool")

set(CPACK_COMPONENT_MFRONT_DEPENDS core)
set(CPACK_COMPONENT_MTEST_DEPENDS  core mfront)

function(install_header dir file)
  install(FILES ${dir}/${file}
    DESTINATION "${TFEL_INCLUDEDIR}/${dir}"
    COMPONENT core)
endfunction(install_header)

function(install_mfront_header dir file)
  install(FILES ${dir}/${file}
    DESTINATION "${TFEL_INCLUDEDIR}/${dir}"
    COMPONENT mfront)
endfunction(install_mfront_header)

function(install_mtest_header dir file)
  install(FILES ${dir}/${file}
    DESTINATION "${TFEL_INCLUDEDIR}/${dir}"
    COMPONENT mtest)
endfunction(install_mtest_header)

function(install_mfm_header dir file)
  install(FILES ${dir}/${file}
    DESTINATION "${TFEL_INCLUDEDIR}/${dir}"
    COMPONENT mfm)
endfunction(install_mfm_header)

function(install_data dir file)
  if(TFEL_APPEND_SUFFIX)
    install(FILES ${file}
      DESTINATION "share/tfel-${TFEL_SUFFIX}/${dir}"
      COMPONENT core)
  else(TFEL_APPEND_SUFFIX)
    install(FILES ${file}
      DESTINATION "share/tfel/${dir}"
      COMPONENT core)
  endif(TFEL_APPEND_SUFFIX)
endfunction(install_data)

function(install_mfront_data dir file)
  if(TFEL_APPEND_SUFFIX)
    install(FILES ${file}
      DESTINATION "share/doc/mfront-${TFEL_SUFFIX}/${dir}"
      COMPONENT mfront)
  else(TFEL_APPEND_SUFFIX)
    install(FILES ${file}
      DESTINATION "share/doc/mfront/${dir}"
      COMPONENT mfront)
  endif(TFEL_APPEND_SUFFIX)
endfunction(install_mfront_data)

function(install_gallery dir file)
  install_mfront_data("gallery/${dir}" "${file}")
  if(TFEL_APPEND_SUFFIX)
    install(FILES ${file}
      DESTINATION "share/doc/tfel-${TFEL_SUFFIX}/web/gallery/${dir}"
      COMPONENT website)
  else(TFEL_APPEND_SUFFIX)
    install(FILES ${file}
      DESTINATION "share/doc/tfel/web/gallery/${dir}"
      COMPONENT website)
  endif(TFEL_APPEND_SUFFIX)
endfunction(install_gallery)

function(tfel_library_internal name component)
  if(${ARGC} LESS 2)
    message(FATAL_ERROR "tfel_library_internal : no source specified")
  endif(${ARGC} LESS 2)
  add_library(${name} ${ARGN})
  add_library(tfel::${name} ALIAS ${name})
  # the installed headers require C++20
  target_compile_features(${name} PUBLIC cxx_std_20)
  # reference to the library, used by generate_python_stubs to know the
  # directories containing the dynamic link libraries of the build tree
  set_property(GLOBAL APPEND PROPERTY TFEL_LIBRARIES "${name}")
  if(TFEL_APPEND_SUFFIX)
    set(export_install_path "share/tfel-${TFEL_SUFFIX}/cmake")
  else(TFEL_APPEND_SUFFIX)
    set(export_install_path "share/tfel/cmake")
  endif(TFEL_APPEND_SUFFIX)
  if(TFEL_APPEND_SUFFIX)
    set_target_properties(${name} PROPERTIES OUTPUT_NAME "${name}-${TFEL_SUFFIX}")
  endif(TFEL_APPEND_SUFFIX)
  if(NOT unversioned-libraries)
    set_target_properties(${name}
      PROPERTIES VERSION ${TFEL_VERSION} SOVERSION ${TFEL_VERSION})
  endif(NOT unversioned-libraries)
  if(enable-include-what-you-use)
    set_property(TARGET ${name}
      PROPERTY CXX_INCLUDE_WHAT_YOU_USE ${TFEL_IWYU_PATH})
  endif(enable-include-what-you-use)
  if(WIN32)
    install(TARGETS ${name} EXPORT ${name} 
      DESTINATION bin
      COMPONENT ${component})
  else(WIN32)
    install(TARGETS ${name} EXPORT ${name}
      DESTINATION lib${LIB_SUFFIX}
      COMPONENT ${component})
  endif(WIN32)
  install(EXPORT ${name} DESTINATION ${export_install_path}
          EXPORT_LINK_INTERFACE_LIBRARIES
          NAMESPACE tfel:: FILE ${name}Targets.cmake
          COMPONENT ${component})
  if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${name}Config.cmake.in)
    set(_package_config_file ${CMAKE_CURRENT_SOURCE_DIR}/${name}Config.cmake.in)
  else()
    set(_package_config_file ${CMAKE_CURRENT_BINARY_DIR}/${name}Config.cmake.in)
    file(WRITE ${_package_config_file}
         "@PACKAGE_INIT@\n"
         "\n"
         "include(\"\${CMAKE_CURRENT_LIST_DIR}/${name}Targets.cmake\")")
  endif()
  # generate the config file that includes the exports
  configure_package_config_file(${_package_config_file}
                                "${CMAKE_CURRENT_BINARY_DIR}/${name}Config.cmake"
                                INSTALL_DESTINATION ${export_install_path}
                                NO_SET_AND_CHECK_MACRO
                                NO_CHECK_REQUIRED_COMPONENTS_MACRO)
  install(FILES "${CMAKE_CURRENT_BINARY_DIR}/${name}Config.cmake"
          DESTINATION ${export_install_path}
          COMPONENT ${component})
  install(FILES "${PROJECT_BINARY_DIR}/tfel-config-version.cmake"
          DESTINATION ${export_install_path}
          RENAME ${name}ConfigVersion.cmake
          COMPONENT ${component})
  if(enable-static)
    add_library(${name}-static STATIC ${ARGN})
    add_library(tfel::${name}-static ALIAS ${name}-static)
    target_compile_features(${name}-static PUBLIC cxx_std_20)
    if(TFEL_APPEND_SUFFIX)
      set_target_properties(${name}-static PROPERTIES OUTPUT_NAME "${name}-${TFEL_SUFFIX}")
    else(TFEL_APPEND_SUFFIX)
      set_target_properties(${name}-static PROPERTIES OUTPUT_NAME "${name}")
    endif(TFEL_APPEND_SUFFIX)
    # Now the library target "${name}-static" will be named "${name}.lib"
    # with MS tools.
    # This conflicts with the "${name}.lib" import library corresponding
    # to "${name}.dll",
    # so we add a "lib" prefix (which is default on other platforms
    # anyway):
    set_target_properties(${name}-static PROPERTIES PREFIX "lib")
    # Help CMake 2.6.x and lower (not necessary for 2.8 and above, but
    # doesn't hurt):
    set_target_properties(${name}        PROPERTIES CLEAN_DIRECT_OUTPUT 1)
    set_target_properties(${name}-static PROPERTIES CLEAN_DIRECT_OUTPUT 1)
    set_target_properties(${name}-static PROPERTIES COMPILE_FLAGS "-D${name}_EXPORTS -DTFEL_STATIC_BUILD")
    if(WIN32)
      install(TARGETS ${name}-static EXPORT ${name}-static DESTINATION bin
        COMPONENT ${component})
    else(WIN32)
      install(TARGETS ${name}-static EXPORT ${name}-static DESTINATION lib${LIB_SUFFIX}
        COMPONENT ${component})
    endif(WIN32)
    install(EXPORT ${name}-static DESTINATION ${export_install_path}
            NAMESPACE tfel:: FILE ${name}StaticTargets.cmake
            EXPORT_LINK_INTERFACE_LIBRARIES
            COMPONENT ${component})
    if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${name}StaticConfig.cmake.in)
      set(_package_config_file ${CMAKE_CURRENT_SOURCE_DIR}/${name}StaticConfig.cmake.in)
    else()
      set(_package_config_file ${CMAKE_CURRENT_BINARY_DIR}/${name}Config.cmake.in)
      file(WRITE ${_package_config_file}
           "@PACKAGE_INIT@\n"
           "\n"
          "include(\"\${CMAKE_CURRENT_LIST_DIR}/${name}StaticTargets.cmake\")")
    endif()
    # generate the config file that includes the exports
    configure_package_config_file(${_package_config_file}
                                  "${CMAKE_CURRENT_BINARY_DIR}/${name}StaticConfig.cmake"
                                  INSTALL_DESTINATION ${export_install_path}
                                  NO_SET_AND_CHECK_MACRO
                                  NO_CHECK_REQUIRED_COMPONENTS_MACRO)
    install(FILES "${CMAKE_CURRENT_BINARY_DIR}/${name}StaticConfig.cmake"
            DESTINATION ${export_install_path}
            COMPONENT ${component})
    install(FILES "${PROJECT_BINARY_DIR}/tfel-config-version.cmake"
            DESTINATION ${export_install_path}
            RENAME ${name}StaticConfigVersion.cmake
            COMPONENT ${component})
    target_compile_options (${name}-static PRIVATE "${TFEL_CXX_FLAGS}")
  endif(enable-static)
endfunction(tfel_library_internal)

function(tfel_library name)
  tfel_library_internal(${name} core ${ARGN})
endfunction(tfel_library)

function(mfront_library name)
  tfel_library_internal(${name} mfront ${ARGN})
endfunction(mfront_library)

function(mtest_library name)
  tfel_library_internal(${name} mtest ${ARGN})
endfunction(mtest_library)

# generating the sources of an `mfront` test. `mfront_launcher` is defined by
# the top-level `CMakeLists.txt`: `add_custom_command` does not honour
# `CMAKE_CROSSCOMPILING_EMULATOR`, so the emulator has to be given explicitly to
# run `mfront` when it is a binary of the target platform. It is empty otherwise
macro(add_mfront_behaviour_generated_source lib interface dir intrinsic_source file)
  set(mfront_file "${PROJECT_SOURCE_DIR}/mfront/tests/${dir}/${file}.mfront")
  set(iprefix "")
  set(isuffix "")
  if("${interface}" STREQUAL "generic")
    set(isuffix "-generic")
  elseif("${interface}" STREQUAL "castem")
    set(iprefix "umat")
  elseif("${interface}" STREQUAL "castem21")
    set(iprefix "umat")
  elseif("${interface}" STREQUAL "dianafea")
    set(iprefix "DianaFEA")
  else ("${interface}" STREQUAL "generic")
    set(iprefix "${interface}")
  endif("${interface}" STREQUAL "generic")
  set(mfront_executable "$<TARGET_FILE:mfront>")
  if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(mfront_flags "--debug")
  else(CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(mfront_flags "")
  endif(CMAKE_BUILD_TYPE STREQUAL "Debug")
  set(output_files)
  list(APPEND output_files  "src/${iprefix}${file}${isuffix}.cxx")
  if(${intrinsic_source} STREQUAL "ON")
    list(APPEND output_files  "src/${file}.cxx")
  endif(${intrinsic_source} STREQUAL "ON")
  if((CMAKE_HOST_WIN32) AND (NOT MSYS))
    # `cmake -E env` is used instead of chained `set PATH=…;%PATH%`
    # commands (which require `cmd.exe` and may exceed its command line
    # length limit, in particular with the `Ninja` generator)
    # See https://github.com/thelfer/tfel/issues/1464
    add_custom_command(
      OUTPUT  ${output_files}
      COMMAND "${CMAKE_COMMAND}" -E env
      ARGS "PATH=\
$<TARGET_FILE_DIR:TFELMFront>;\
$<TARGET_FILE_DIR:MFrontLogStream>;\
$<TARGET_FILE_DIR:TFELMaterial>;\
$<TARGET_FILE_DIR:TFELNUMODIS>;\
$<TARGET_FILE_DIR:TFELMathParser>;\
$<TARGET_FILE_DIR:TFELGlossary>;\
$<TARGET_FILE_DIR:TFELSystem>;\
$<TARGET_FILE_DIR:TFELUtilities>;\
$<TARGET_FILE_DIR:TFELException>;\
$<TARGET_FILE_DIR:TFELConfig>;\
$<TARGET_FILE_DIR:TFELUnicodeSupport>;\
$ENV{PATH}"
      ARGS "${mfront_executable}"
      ARGS    "--search-path=${PROJECT_SOURCE_DIR}/mfront/tests/${dir}"
      ARGS    "--search-path=${PROJECT_SOURCE_DIR}/mfront/tests/models"
      ARGS    "--search-path=${PROJECT_SOURCE_DIR}/mfront/tests/behaviours"
      ARGS    "--search-path=${PROJECT_SOURCE_DIR}/mfront/tests/properties"
      ARGS    "${mfront_flags}" "--interface=${interface}" "${mfront_file}"
      DEPENDS mfront
      DEPENDS "${mfront_file}"
      COMMENT "treating mfront source ${file}.mfront")
    else((CMAKE_HOST_WIN32) AND (NOT MSYS))
      add_custom_command(
    	OUTPUT  ${output_files}
	COMMAND ${mfront_launcher} "${mfront_executable}"
        ARGS    "--search-path=${PROJECT_SOURCE_DIR}/mfront/tests/${dir}"
	ARGS    "--search-path=${PROJECT_SOURCE_DIR}/mfront/tests/models"
	ARGS    "--search-path=${PROJECT_SOURCE_DIR}/mfront/tests/behaviours"
	ARGS    "--search-path=${PROJECT_SOURCE_DIR}/mfront/tests/properties"
	ARGS    "${mfront_flags}" "--interface=${interface}" "${mfront_file}"
	DEPENDS mfront
	DEPENDS "${mfront_file}"
	COMMENT "treating mfront source ${file}.mfront")
      file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/generation-test)
      if(CMAKE_VERSION AND (${CMAKE_VERSION} GREATER "2.8.2"))
	add_test(NAME mfront-${file}-${interface}
	  COMMAND ${mfront_launcher} ${mfront_executable}
	  --search-path=${PROJECT_SOURCE_DIR}/mfront/tests/${dir}
	  --search-path=${PROJECT_SOURCE_DIR}/mfront/tests/models
	  --search-path=${PROJECT_SOURCE_DIR}/mfront/tests/behaviours
	  --search-path=${PROJECT_SOURCE_DIR}/mfront/tests/properties
	  ${mfront_flags}
	  --interface=${interface} ${mfront_file}
	  WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/generation-test")
      endif(CMAKE_VERSION AND (${CMAKE_VERSION} GREATER "2.8.2"))
    endif((CMAKE_HOST_WIN32) AND (NOT MSYS))
  set(${lib}_SOURCES "src/${iprefix}${file}${isuffix}.cxx" ${${lib}_SOURCES})
  if(${intrinsic_source} STREQUAL "ON")
    set(${lib}_SOURCES "src/${file}.cxx" ${${lib}_SOURCES})
  endif(${intrinsic_source} STREQUAL "ON")
endmacro(add_mfront_behaviour_generated_source)

macro(mfront_dependencies lib)
  if(${ARGC} LESS 1)
    message(FATAL_ERROR "mfront_dependencies : no source specified")
  endif(${ARGC} LESS 1)
  foreach(source ${ARGN})
    set(mfront_executable "$<TARGET_FILE:mfront>")
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
      set(mfront_flags "--debug")
    else(CMAKE_BUILD_TYPE STREQUAL "Debug")
      set(mfront_flags "")
    endif(CMAKE_BUILD_TYPE STREQUAL "Debug")
    if((CMAKE_HOST_WIN32) AND (NOT MSYS))
      # `cmake -E env` is used instead of chained `set PATH=…;%PATH%`
      # commands (which require `cmd.exe` and may exceed its command line
      # length limit, in particular with the `Ninja` generator)
      # See https://github.com/thelfer/tfel/issues/1464
      add_custom_command(
	OUTPUT  "src/${source}-mfront.cxx"
	COMMAND "${CMAKE_COMMAND}" -E env
	ARGS "PATH=\
$<TARGET_FILE_DIR:TFELMFront>;\
$<TARGET_FILE_DIR:MFrontLogStream>;\
$<TARGET_FILE_DIR:TFELMaterial>;\
$<TARGET_FILE_DIR:TFELNUMODIS>;\
$<TARGET_FILE_DIR:TFELMathParser>;\
$<TARGET_FILE_DIR:TFELGlossary>;\
$<TARGET_FILE_DIR:TFELSystem>;\
$<TARGET_FILE_DIR:TFELUtilities>;\
$<TARGET_FILE_DIR:TFELException>;\
$<TARGET_FILE_DIR:TFELConfig>;\
$<TARGET_FILE_DIR:TFELUnicodeSupport>;\
$ENV{PATH}"
	ARGS "${mfront_executable}"
	ARGS    "${mfront_flags}" "--interface=mfront" "${PROJECT_SOURCE_DIR}/mfront/tests/properties/${source}.mfront"
	DEPENDS mfront
	DEPENDS "${PROJECT_SOURCE_DIR}/mfront/tests/properties/${source}.mfront"
	COMMENT "treating mfront source ${source}.mfront")
    else((CMAKE_HOST_WIN32) AND (NOT MSYS))
      add_custom_command(
	OUTPUT  "src/${source}-mfront.cxx"
	COMMAND ${mfront_launcher} "${mfront_executable}"
	ARGS    "${mfront_flags}" "--interface=mfront" "${PROJECT_SOURCE_DIR}/mfront/tests/properties/${source}.mfront"
	DEPENDS mfront
	DEPENDS "${PROJECT_SOURCE_DIR}/mfront/tests/properties/${source}.mfront"
	COMMENT "treating mfront source ${source}.mfront")
      # add_test(NAME mfront-${source}-mfront COMMAND
      # 	COMMAND "${mfront_executable}"
      # 	"${mfront_flags}" "--interface=mfront" "${PROJECT_SOURCE_DIR}/mfront/tests/properties/${source}.mfront"
      # 	WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/generation-test")
    endif((CMAKE_HOST_WIN32) AND (NOT MSYS))
    set(${lib}_ADDITIONAL_SOURCES "src/${source}-mfront.cxx" ${${lib}_ADDITIONAL_SOURCES})
  endforeach(source)
endmacro(mfront_dependencies)

function(mfront_check_library_base lib interface directory intrinsic_sources)
  if(${ARGC} LESS 1)
    message(FATAL_ERROR "mfront_library : no source specified")
  endif(${ARGC} LESS 1)
  foreach(source ${ARGN})
    add_mfront_behaviour_generated_source(${lib} ${interface} ${directory}
                                          ${intrinsic_sources} ${source})
  endforeach(source)
  add_library(${lib} MODULE EXCLUDE_FROM_ALL
    ${${lib}_SOURCES}
    ${${lib}_ADDITIONAL_SOURCES})
  set_target_properties(${lib} PROPERTIES
      COMPILE_FLAGS "-DMFRONT_COMPILING")
  target_include_directories(${lib}
    PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/include")
  target_link_libraries(${lib}
    PRIVATE MFrontProfiling
    PRIVATE TFELMaterial
    PRIVATE TFELMath
    PRIVATE TFELUtilities
    PRIVATE TFELException)
  add_dependencies(build-tests ${lib})
endfunction(mfront_check_library_base)

function(mfront_behaviour_check_library lib interface)
  mfront_check_library_base(${lib} ${interface} "behaviours" ON ${ARGN})
endfunction(mfront_behaviour_check_library)

function(mfront_behaviour_brick_check_library lib dir interface)
  mfront_check_library_base(${lib} ${interface} "behaviours/${dir}" ON ${ARGN})
endfunction(mfront_behaviour_brick_check_library)

function(mfront_model_check_library lib interface)
  mfront_check_library_base(${lib} ${interface} "models" OFF ${ARGN})
endfunction(mfront_model_check_library)

# list of components automatically declared in tfel-check
set(tfel-check-components)
# list of substitutions automatically declared in tfel-check
# the keys are stored in the TFEL_SUBSTITUTIONS_KEYS global property and
# the value associated with a key in the TFEL_SUBSTITUTION_<key> global
# property, so that the value may contain any character
# the substitutions are stored in global properties, not in the cache, so
# that only the ones of the current configuration are kept
function(add_tfel_substitution key value)
  get_property(_keys GLOBAL PROPERTY TFEL_SUBSTITUTIONS_KEYS)
  if(key IN_LIST _keys)
    get_property(_value GLOBAL PROPERTY TFEL_SUBSTITUTION_${key})
    if(NOT "${_value}" STREQUAL "${value}")
      message(FATAL_ERROR "a tfel substitution with key '${key}' is already defined")
    endif()
  else()
    set_property(GLOBAL APPEND PROPERTY TFEL_SUBSTITUTIONS_KEYS "${key}")
    set_property(GLOBAL PROPERTY TFEL_SUBSTITUTION_${key} "${value}")
  endif()
endfunction()
add_tfel_substitution(TFEL_CXX_STANDARD "${CMAKE_CXX_STANDARD}")

# path of the C++ compiler of TFEL recorded by the configurations of the
# generic-parallel interface which use it: by default, the one used to
# build TFEL. Another path to this compiler must be given if this one
# only works in the build environment, as with the compiler wrappers of
# Spack.
if(NOT TFEL_CXX_COMPILER)
  set(TFEL_CXX_COMPILER "${CMAKE_CXX_COMPILER}")
endif()

# function used to search additional C++ compilers, if needed
function(define_tfel_cxx_compiler compiler)
 if(compiler STREQUAL "g++")
   if(NOT TFEL_GXX_COMPILER)
     if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        set(TFEL_GXX_COMPILER "${TFEL_CXX_COMPILER}")
     else()
        find_program(TFEL_GXX_COMPILER NAMES "g++" REQUIRED)
     endif()
   endif()
   # the substitution is also defined if the compiler is given by the user
   set(TFEL_GXX_COMPILER "${TFEL_GXX_COMPILER}" PARENT_SCOPE)
   add_tfel_substitution(TFEL_GXX_COMPILER "${TFEL_GXX_COMPILER}")
   message(STATUS "TFEL_GXX_COMPILER: ${TFEL_GXX_COMPILER}")
 elseif(compiler STREQUAL "clang++")
   if(NOT TFEL_CLANGXX_COMPILER)
     if((CMAKE_CXX_COMPILER_ID STREQUAL "Clang") OR
        (CMAKE_CXX_COMPILER_ID STREQUAL "AppleClang"))
        set(TFEL_CLANGXX_COMPILER "${TFEL_CXX_COMPILER}")
     else()
        find_program(TFEL_CLANGXX_COMPILER NAMES "clang++" REQUIRED)
     endif()
   endif()
   # the substitution is also defined if the compiler is given by the user
   set(TFEL_CLANGXX_COMPILER "${TFEL_CLANGXX_COMPILER}" PARENT_SCOPE)
   add_tfel_substitution(TFEL_CLANGXX_COMPILER "${TFEL_CLANGXX_COMPILER}")
   message(STATUS "TFEL_CLANGXX_COMPILER: ${TFEL_CLANGXX_COMPILER}")
 elseif(compiler STREQUAL "icpx")
   if(NOT TFEL_ICPX_COMPILER)
     if(CMAKE_CXX_COMPILER_ID STREQUAL "IntelLLVM")
        set(TFEL_ICPX_COMPILER "${TFEL_CXX_COMPILER}")
     else()
        find_program(TFEL_ICPX_COMPILER NAMES "icpx" REQUIRED)
     endif()
   endif()
   # the substitution is also defined if the compiler is given by the user
   set(TFEL_ICPX_COMPILER "${TFEL_ICPX_COMPILER}" PARENT_SCOPE)
   add_tfel_substitution(TFEL_ICPX_COMPILER "${TFEL_ICPX_COMPILER}")
   message(STATUS "TFEL_ICPX_COMPILER: ${TFEL_ICPX_COMPILER}")
 elseif(compiler STREQUAL "acpp")
   if(NOT TFEL_ACPP_COMPILER)
     find_program(TFEL_ACPP_COMPILER NAMES "acpp" REQUIRED)
   endif()
   # the substitution is also defined if the compiler is given by the user
   set(TFEL_ACPP_COMPILER "${TFEL_ACPP_COMPILER}" PARENT_SCOPE)
   add_tfel_substitution(TFEL_ACPP_COMPILER "${TFEL_ACPP_COMPILER}")
   message(STATUS "TFEL_ACPP_COMPILER: ${TFEL_ACPP_COMPILER}")
 elseif(compiler STREQUAL "nvhpc")
   if(NOT TFEL_NVHPC_COMPILER)
     if(CMAKE_CXX_COMPILER_ID STREQUAL "NVHPC")
        set(TFEL_NVHPC_COMPILER "${TFEL_CXX_COMPILER}")
     else()
        find_program(TFEL_NVHPC_COMPILER NAMES "nvc++" REQUIRED)
     endif()
   endif()
   # the substitution is also defined if the compiler is given by the user
   set(TFEL_NVHPC_COMPILER "${TFEL_NVHPC_COMPILER}" PARENT_SCOPE)
   add_tfel_substitution(TFEL_NVHPC_COMPILER "${TFEL_NVHPC_COMPILER}")
   message(STATUS "TFEL_NVHPC_COMPILER: ${TFEL_NVHPC_COMPILER}")
 else()
   message(FATAL_ERROR "unsupported C++ compiler '${compiler}'. "
           "Supported compilers are 'g++', 'clang++', 'icpx', 'acpp', 'nvhpc'")
 endif()
endfunction(define_tfel_cxx_compiler)

####
# Support of tests related to the generic-parallel interface
####

set(_tfel-generic-parallel_supported_configurations
    "cuda-nvcc" "cuda-clang" "hip-hipcc" "hip-clang"
    "stlpar-parunseq-gcc"
    "stlpar-parunseq-clang"
    "stlpar-parunseq-icpx"
    "stlpar-parunseq-icpx-sycl"
    "stlpar-parunseq-nvhpc-gpu"
    "stlpar-parunseq-hipstdpar"
    "stlpar-parunseq-acpp-generic"
    "sycl-default-icpx"
    "sycl-default-acpp"
    "sycl-gpu-acpp"
    "arcane"
    "kokkos")

foreach(conf ${generic-parallel-configurations})
  if(NOT "${conf}" IN_LIST _tfel-generic-parallel_supported_configurations)
    message(FATAL_ERROR "unsupported configuration '${conf}' for the tests of the generic-parallel interface. "
            "Supported configuration are '${_tfel-generic-parallel_supported_configurations}'")
  endif()
  set(_tfel-enable-generic-parallel-${conf}-configuration ON)
  if(NOT ${conf} STREQUAL "hip-clang")
    list(APPEND tfel-check-components
         "mfront::material_property::generic-parallel_interface::supported_configuration::${conf}")
  endif()
endforeach()

# Execution of the tests of the generic-parallel interface on the GPUs. When
# it is enabled, the tests which evaluate material properties on the GPUs
# are run. When it is disabled, only their compilation is tested, as on the
# machines without GPU, such as the ones of the continuous integration. It
# is enabled by default. Its state is reported to tfel-check through the
# `tfel::material_environment::gpu_runner` and `tfel::material_environment::no_gpu_runner` components, which the tests of the
# configurations that require a GPU declare exclusively: the tests which
# evaluate the material properties on the GPUs require `tfel::material_environment::gpu_runner`, and the
# tests which only compile them require `tfel::material_environment::no_gpu_runner`. Since the two tests
# of a configuration are never run simultaneously, they can share the same
# directory.
option(enable-tests-execution-on-gpus
       "enable the execution of the tests of the generic-parallel interface on the GPUs" ON)
if(enable-tests-execution-on-gpus)
  list(APPEND tfel-check-components "tfel::material_environment::gpu_runner")
else()
  list(APPEND tfel-check-components "tfel::material_environment::no_gpu_runner")
endif()

set(TFEL_REQUIRES_CUDA OFF)
set(TFEL_REQUIRES_HIP OFF)

if(_tfel-enable-generic-parallel-cuda-nvcc-configuration OR
   _tfel-enable-generic-parallel-cuda-clang-configuration)
  set(TFEL_REQUIRES_CUDA ON)
endif()

if(_tfel-enable-generic-parallel-hip-hipcc-configuration OR
   _tfel-enable-generic-parallel-hip-clang-configuration)
  set(TFEL_REQUIRES_HIP ON)
endif()

# Arccore, the core component of the Arcane framework, for the `arcane`
# configuration. Arccore is not found by `find_package`, since its
# configuration file enables the CUDA language in the calling project: its
# headers and its libraries are searched in `Arccore_ROOT`, and its
# accelerator mode is read in its configuration header. The generated
# libraries are compiled as the codes built on Arccore are by default, with
# the settings that Arccore gives them in its configuration file: with CUDA,
# by the CUDA compiler that built Arccore (`TFEL_ARCANE_CUDA_COMPILER`:
# clang or nvcc); with HIP, by the HIP compiler that built Arccore
# (`TFEL_ARCANE_HIP_COMPILER`: clang on the AMD platform, nvcc on the NVIDIA
# platform), on the HIP platform of Arccore and with the installation of HIP
# used to build Arccore; with SYCL, by the SYCL compiler that built Arccore
# (`TFEL_ARCANE_SYCL_COMPILER`: AdaptiveCpp or the compiler of oneAPI), with
# the flags of the SYCL sources of Arccore (`TFEL_ARCANE_SYCL_FLAGS`). With
# nvcc (CUDA, and HIP on the NVIDIA platform), the CUDA toolkit is the one
# of this compiler; with clang, by default, the one used to build Arccore.
# With CUDA and HIP, the code is compiled for the GPU
# architectures given by `TFEL_ARCANE_GPU_ARCHITECTURES`, in the format of
# the `CMAKE_CUDA_ARCHITECTURES` and `CMAKE_HIP_ARCHITECTURES` variables of
# cmake (for instance `90`, or `gfx90a` on the AMD platform): by default,
# the architectures used to build Arccore. If Arccore is built without
# accelerator, its queues are the `Thread` and `Sequential` queues of the
# host, and it gives no compiler to the codes built on it, which use their
# own: the generated libraries are compiled by the C++ compiler of TFEL,
# unless another one is given (`TFEL_ARCANE_HOST_COMPILER`).

# value of a variable of the configuration file of Arccore, which is not
# included (see above), quoted or not. The value is empty if the variable
# is not defined.
function(tfel_get_arccore_configuration_variable variable name)
  set(_value)
  if(EXISTS "${_arccore_configuration_file}")
    file(STRINGS "${_arccore_configuration_file}" _lines
         REGEX "^set\\(${name} (\"[^\"]*\"|[^ \")]+)")
    foreach(_line IN LISTS _lines)
      string(REGEX REPLACE "^set\\(${name} (\"[^\"]*\"|[^ \")]+).*$" "\\1"
             _value "${_line}")
      string(REGEX REPLACE "^\"(.*)\"$" "\\1" _value "${_value}")
    endforeach()
  endif()
  set(${variable} "${_value}" PARENT_SCOPE)
endfunction()

# compiler of the `arcane` configuration: the one that built Arccore, given
# by the variable `hint` of the configuration file of Arccore, unless the
# user gives another one
function(tfel_define_arcane_compiler variable hint description)
  if(NOT ${variable})
    tfel_get_arccore_configuration_variable(_arccore_compiler ${hint})
    if(NOT _arccore_compiler)
      message(FATAL_ERROR "the compiler that built Arccore is not given by "
              "'${_arccore_configuration_file}' (${hint}): the compiler of "
              "the 'arcane' configuration must be given by the ${variable} "
              "variable")
    endif()
    set(${variable} "${_arccore_compiler}" CACHE FILEPATH "${description}")
  endif()
  message(STATUS "${variable}: ${${variable}}")
endfunction()

if(_tfel-enable-generic-parallel-arcane-configuration)
  find_path(TFEL_ARCCORE_INCLUDE_DIR NAMES arccore/arccore_config.h
            HINTS "${Arccore_ROOT}" "$ENV{Arccore_ROOT}"
            PATH_SUFFIXES include REQUIRED)
  find_library(TFEL_ARCCORE_ACCELERATOR_LIBRARY NAMES arccore_accelerator
               HINTS "${Arccore_ROOT}" "$ENV{Arccore_ROOT}"
               PATH_SUFFIXES lib lib64 REQUIRED)
  file(STRINGS "${TFEL_ARCCORE_INCLUDE_DIR}/arccore/arccore_config.h"
       _arccore_accelerator REGEX "^#define ARCCORE_HAS_(CUDA|HIP|SYCL) *$")
  string(REGEX REPLACE "#define ARCCORE_HAS_([A-Z]+) *" "\\1"
         TFEL_ARCCORE_ACCELERATOR "${_arccore_accelerator}")
  # the accelerator mode is empty if Arccore is built without accelerator
  if(TFEL_ARCCORE_ACCELERATOR AND
     (NOT TFEL_ARCCORE_ACCELERATOR MATCHES "^(CUDA|HIP|SYCL)$"))
    message(FATAL_ERROR "unsupported accelerator mode of Arccore "
            "'${TFEL_ARCCORE_ACCELERATOR}' for the 'arcane' configuration")
  endif()
  # the generated libraries and the calling code share the same instance of
  # Arccore (runtimes and allocators registered in global variables)
  if(NOT TFEL_ARCCORE_ACCELERATOR_LIBRARY MATCHES "\\.(so|dylib)$")
    message(FATAL_ERROR "the 'arcane' configuration requires Arccore built "
            "as shared libraries")
  endif()
  get_filename_component(_arccore_configuration_file
                         "${TFEL_ARCCORE_ACCELERATOR_LIBRARY}" DIRECTORY)
  string(APPEND _arccore_configuration_file
         "/cmake/Arccore/ArccoreConfig.cmake")
  # version of Arccore, read in its version header. Arcane 4.2.5.0, which
  # provides Arccore 2.9.0, is required: it provides `RunQueue::deviceId()`,
  # the atomic operations of the accelerators on `unsigned long long`, HIP
  # on the NVIDIA platform, SYCL with AdaptiveCpp, and the settings of its
  # build read below in its configuration file
  set(_arccore_version_header "${TFEL_ARCCORE_INCLUDE_DIR}/arccore_version.h")
  if(NOT EXISTS "${_arccore_version_header}")
    message(FATAL_ERROR "the version header of Arccore "
            "'${_arccore_version_header}' is missing")
  endif()
  file(STRINGS "${_arccore_version_header}" _arccore_version_lines
       REGEX "^#define ARCCORE_VERSION_(MAJOR|MINOR|RELEASE) +[0-9]+")
  set(TFEL_ARCCORE_VERSION "")
  foreach(_arccore_component MAJOR MINOR RELEASE)
    string(REGEX MATCH "ARCCORE_VERSION_${_arccore_component} +([0-9]+)"
           _arccore_match "${_arccore_version_lines}")
    if(NOT _arccore_match)
      message(FATAL_ERROR "unable to read the version of Arccore in "
              "'${_arccore_version_header}'")
    endif()
    list(APPEND TFEL_ARCCORE_VERSION "${CMAKE_MATCH_1}")
  endforeach()
  list(JOIN TFEL_ARCCORE_VERSION "." TFEL_ARCCORE_VERSION)
  if(TFEL_ARCCORE_VERSION VERSION_LESS "2.9.0")
    message(FATAL_ERROR "the 'arcane' configuration requires Arcane 4.2.5.0 "
            "or later (Arccore 2.9.0 or later), found Arccore "
            "${TFEL_ARCCORE_VERSION}")
  endif()
  if(TFEL_ARCCORE_ACCELERATOR)
    message(STATUS "Arccore version: ${TFEL_ARCCORE_VERSION} "
            "(${TFEL_ARCCORE_ACCELERATOR})")
  else()
    message(STATUS "Arccore version: ${TFEL_ARCCORE_VERSION} "
            "(no accelerator)")
  endif()
  # nvcc, if it is the compiler of the `arcane` configuration
  set(_arcane_nvcc_compiler)
  if(TFEL_ARCCORE_ACCELERATOR STREQUAL "CUDA")
    set(TFEL_REQUIRES_CUDA ON)
    tfel_define_arcane_compiler(TFEL_ARCANE_CUDA_COMPILER
      ARCCORE_CUDA_COMPILER_HINT
      "CUDA compiler of the 'arcane' configuration (clang or nvcc)")
    # the CUDA compilers supported by cmake are nvcc and clang
    get_filename_component(_arcane_cuda_compiler_name
                           "${TFEL_ARCANE_CUDA_COMPILER}" NAME)
    if(_arcane_cuda_compiler_name STREQUAL "nvcc")
      set(_arcane_nvcc_compiler "${TFEL_ARCANE_CUDA_COMPILER}")
    elseif(NOT _arcane_cuda_compiler_name MATCHES "clang")
      message(FATAL_ERROR "unsupported CUDA compiler "
              "'${TFEL_ARCANE_CUDA_COMPILER}' for the 'arcane' "
              "configuration. Supported compilers are clang and nvcc")
    endif()
  elseif(TFEL_ARCCORE_ACCELERATOR STREQUAL "HIP")
    tfel_define_arcane_compiler(TFEL_ARCANE_HIP_COMPILER
      ARCCORE_HIP_COMPILER_HINT
      "HIP compiler of the 'arcane' configuration (clang or nvcc)")
    # The HIP compilers supported by cmake are clang, on the AMD platform,
    # and nvcc, on the NVIDIA platform. The platform is not given by an
    # Arccore built by a version of cmake older than 3.28: such a version
    # only knows the AMD platform.
    tfel_get_arccore_configuration_variable(_arcane_hip_platform
                                            ARCCORE_HIP_PLATFORM_HINT)
    if(NOT _arcane_hip_platform)
      set(_arcane_hip_platform "amd")
    endif()
    if(_arcane_hip_platform STREQUAL "nvidia")
      set(TFEL_REQUIRES_CUDA ON)
      set(_arcane_nvcc_compiler "${TFEL_ARCANE_HIP_COMPILER}")
    elseif(NOT _arcane_hip_platform STREQUAL "amd")
      message(FATAL_ERROR "unsupported HIP platform of Arccore "
              "'${_arcane_hip_platform}' for the 'arcane' configuration. "
              "Supported platforms are 'amd' and 'nvidia'")
    endif()
    # `HIP_PLATFORM` selects the platform of the HIP package, and the one of
    # the `hip-hipcc` and `hip-clang` configurations (see below): another
    # platform than the one of Arccore may not be requested
    if(HIP_PLATFORM)
      set(_requested_hip_platform "${HIP_PLATFORM}")
    elseif(DEFINED ENV{HIP_PLATFORM})
      set(_requested_hip_platform "$ENV{HIP_PLATFORM}")
    else()
      set(_requested_hip_platform)
    endif()
    if(NOT _requested_hip_platform)
      set(HIP_PLATFORM "${_arcane_hip_platform}")
    elseif(NOT _requested_hip_platform STREQUAL _arcane_hip_platform)
      message(FATAL_ERROR "HIP_PLATFORM ('${_requested_hip_platform}') is "
              "not the HIP platform of Arccore "
              "('${_arcane_hip_platform}'), required by the 'arcane' "
              "configuration")
    endif()
    # HIP package of the installation of HIP used to build Arccore, whose
    # cmake files are in `<prefix>/lib/cmake/hip`. It is searched, with its
    # dependencies, in this prefix, after the ones given by the user, as
    # Arccore does for the codes built on it.
    tfel_get_arccore_configuration_variable(_arccore_hip_directory
                                            ARCCORE_HIP_DIR_HINT)
    set(_tfel_cmake_prefix_path "${CMAKE_PREFIX_PATH}")
    if(_arccore_hip_directory)
      cmake_path(GET _arccore_hip_directory PARENT_PATH _arccore_hip_prefix)
      cmake_path(GET _arccore_hip_prefix PARENT_PATH _arccore_hip_prefix)
      cmake_path(GET _arccore_hip_prefix PARENT_PATH _arccore_hip_prefix)
      list(APPEND CMAKE_PREFIX_PATH "${_arccore_hip_prefix}")
    endif()
    find_package(hip REQUIRED)
    set(CMAKE_PREFIX_PATH "${_tfel_cmake_prefix_path}")
    set(_arcane_hip_include_directory "${HIP_INCLUDE_DIR}")
    set(_arcane_hip_path "${HIP_PACKAGE_PREFIX_DIR}")
  elseif(TFEL_ARCCORE_ACCELERATOR STREQUAL "SYCL")
    tfel_define_arcane_compiler(TFEL_ARCANE_SYCL_COMPILER
      ARCCORE_SYCL_COMPILER_HINT
      "SYCL compiler of the 'arcane' configuration")
    # flags of the SYCL sources of Arccore
    if(NOT DEFINED TFEL_ARCANE_SYCL_FLAGS)
      tfel_get_arccore_configuration_variable(_arccore_sycl_flags
                                              ARCCORE_SYCL_FLAGS_HINT)
      set(TFEL_ARCANE_SYCL_FLAGS "${_arccore_sycl_flags}" CACHE STRING
          "flags of the SYCL sources of the 'arcane' configuration")
    endif()
    message(STATUS "TFEL_ARCANE_SYCL_FLAGS: ${TFEL_ARCANE_SYCL_FLAGS}")
  else()
    # Arccore gives no compiler to the codes built on it without
    # accelerator, which use their own: the C++ compiler of TFEL, unless
    # the user gives another one
    if(NOT TFEL_ARCANE_HOST_COMPILER)
      set(TFEL_ARCANE_HOST_COMPILER "${TFEL_CXX_COMPILER}")
    endif()
    message(STATUS "TFEL_ARCANE_HOST_COMPILER: ${TFEL_ARCANE_HOST_COMPILER}")
  endif()
  if(TFEL_ARCCORE_ACCELERATOR MATCHES "^(CUDA|HIP)$")
    # Arccore gives the architectures it is built for as the default ones
    # of the codes built on it (`ARCCORE_DEFAULT_CUDA_ARCHITECTURES` or
    # `ARCCORE_DEFAULT_HIP_ARCHITECTURES`). If it gives none, the default is
    # the GPU of the machine.
    tfel_get_arccore_configuration_variable(_arcane_gpu_architectures
      ARCCORE_DEFAULT_${TFEL_ARCCORE_ACCELERATOR}_ARCHITECTURES)
    if(NOT _arcane_gpu_architectures)
      set(_arcane_gpu_architectures "native")
    endif()
    set(TFEL_ARCANE_GPU_ARCHITECTURES "${_arcane_gpu_architectures}" CACHE
        STRING
        "GPU architectures of the 'arcane' configuration with CUDA or HIP")
    message(STATUS
            "TFEL_ARCANE_GPU_ARCHITECTURES: ${TFEL_ARCANE_GPU_ARCHITECTURES}")
  endif()
  # The CUDA toolkit is by default the one of Arccore, as for the codes
  # built on it: the one of nvcc, which cmake deduces from the compiler (a
  # toolkit requested by the user shall be the same, see below), or, with
  # clang, the one that Arccore gives, unless the user gives another one.
  set(_arcane_cuda_toolkit)
  if(_arcane_nvcc_compiler)
    if(IS_ABSOLUTE "${_arcane_nvcc_compiler}")
      cmake_path(GET _arcane_nvcc_compiler PARENT_PATH _arcane_cuda_toolkit)
      cmake_path(GET _arcane_cuda_toolkit PARENT_PATH _arcane_cuda_toolkit)
    endif()
  elseif(TFEL_ARCCORE_ACCELERATOR STREQUAL "CUDA")
    tfel_get_arccore_configuration_variable(_arcane_cuda_toolkit
                                            ARCCORE_CUDA_TOOLKIT_ROOT_HINT)
  endif()
  if(_arcane_cuda_toolkit AND (NOT CUDAToolkit_ROOT) AND
     (NOT DEFINED ENV{CUDAToolkit_ROOT}))
    set(CUDAToolkit_ROOT "${_arcane_cuda_toolkit}")
  endif()
endif()

if(TFEL_REQUIRES_HIP)
 if(NOT TFEL_HIPCC_COMPILER)
   find_program(TFEL_HIPCC_COMPILER NAMES "hipcc" REQUIRED)
 endif(NOT TFEL_HIPCC_COMPILER)
 # the substitution is also defined if the compiler is given by the user
 add_tfel_substitution(TFEL_HIPCC_COMPILER "${TFEL_HIPCC_COMPILER}")
 if(NOT HIP_PLATFORM)
   if(NOT DEFINED ENV{HIP_PLATFORM})
     message(FATAL_ERROR "HIP_PLATFORM is not defined")
   endif()
   # cached, so that a reconfiguration does not depend on the environment
   set(HIP_PLATFORM "$ENV{HIP_PLATFORM}" CACHE STRING
       "HIP platform ('amd' or 'nvidia')")
 endif(NOT HIP_PLATFORM)
 if(HIP_PLATFORM STREQUAL "nvidia")
   set(TFEL_REQUIRES_CUDA ON)
   # hipcc calls nvcc
   set(TFEL_HIPCC_FLAGS
       "-x cu --compiler-options=-fPIC --expt-relaxed-constexpr -diag-suppress 20012")
   if("hip-clang" IN_LIST generic-parallel-configurations)
    list(APPEND tfel-check-components
         "mfront::material_property::generic-parallel_interface::supported_configuration::hip-clang-nvidia-platform")
   endif("hip-clang" IN_LIST generic-parallel-configurations)
 elseif(HIP_PLATFORM STREQUAL "amd")
   # hipcc calls clang
   set(TFEL_HIPCC_FLAGS "-fPIC")
   if("hip-clang" IN_LIST generic-parallel-configurations)
     message(WARNING "the 'hip-clang' configuration only targets the NVIDIA "
             "platform: on the AMD platform, it installs no configuration "
             "file and declares no test (use 'hip-hipcc')")
   endif("hip-clang" IN_LIST generic-parallel-configurations)
 else()
   message(FATAL_ERROR "unsupported value of HIP_PLATFORM. Expected 'amd' or 'nvidia', got '${HIP_PLATFORM}'")
 endif()
endif(TFEL_REQUIRES_HIP)

# host compiler of nvcc for the language `language` (`CUDA` or `HIP`),
# stored in `variable`. It is given by `CMAKE_<language>_HOST_COMPILER`
# or, by default, by the `<language>HOSTCXX` environment variable, as for
# the `HIP` language of `cmake` (its `CUDA` language prefers
# `CUDAHOSTCXX`). When it is given by this environment variable, its path
# is cached in `CMAKE_<language>_HOST_COMPILER`. An empty environment
# variable is ignored. A compiler given by its name is searched for in
# `PATH`, and `cmake` stops if the compiler is not found. Without a host
# compiler, `variable` is empty: nvcc then uses its default one when the
# generated sources are compiled.
function(tfel_get_nvcc_host_compiler variable language)
  set(_cache_variable "CMAKE_${language}_HOST_COMPILER")
  set(_environment_variable "${language}HOSTCXX")
  set(_host_compiler "${${_cache_variable}}")
  if(NOT _host_compiler)
    set(_host_compiler "$ENV{${_environment_variable}}")
  endif()
  set(_host_compiler_path)
  if(_host_compiler)
    get_filename_component(_host_compiler_path "${_host_compiler}" PROGRAM)
    if(NOT EXISTS "${_host_compiler_path}")
      message(FATAL_ERROR "could not find the host compiler of nvcc "
              "('${_host_compiler}', given by ${_cache_variable} or by the "
              "${_environment_variable} environment variable)")
    endif()
    if(NOT ${_cache_variable})
      # `FORCE` replaces an empty value given to `cmake`
      set(${_cache_variable} "${_host_compiler_path}" CACHE FILEPATH
          "host compiler of nvcc" FORCE)
    endif()
  endif()
  set(${variable} "${_host_compiler_path}" PARENT_SCOPE)
endfunction()

# error reported for a GPU architecture given by the variable `name` of
# `cmake`, in the format of `CMAKE_CUDA_ARCHITECTURES`: `special` gives the
# special values supported by the compiler, and `suffixes` the suffixes of
# a number that it supports
function(tfel_unsupported_gpu_architecture name architecture compiler
         special suffixes)
  message(FATAL_ERROR "unsupported GPU architecture '${architecture}' in "
          "${name}. Supported values with ${compiler} are ${special} alone, "
          "and '<number>[a|f]${suffixes}' (for instance '90', '90a' or "
          "'90-real')")
endfunction()

# flags of nvcc for the GPU architectures given by the variable `name` of
# `cmake`, in the format of `CMAKE_CUDA_ARCHITECTURES`, stored in
# `variable`. They are translated as cmake does: an architecture gives the
# code of the device and the intermediate code, unless only one is
# requested (`-real` or `-virtual`). Its number may end with the suffix of
# the specific features of an architecture (`90a`) or of a family (`100f`).
# As for cmake, the special values (`native`, `all`, `all-major`) are only
# accepted alone.
function(tfel_get_nvcc_architecture_flags variable name)
  set(_flags)
  list(LENGTH ${name} _number_of_architectures)
  foreach(_architecture IN LISTS ${name})
    if((_architecture MATCHES "^(native|all|all-major)$") AND
       (_number_of_architectures EQUAL 1))
      list(APPEND _flags "-arch=${_architecture}")
    elseif(_architecture MATCHES "^([0-9]+[af]?)(-real|-virtual)?$")
      if(NOT "${CMAKE_MATCH_2}" STREQUAL "-virtual")
        list(APPEND _flags "-gencode"
             "arch=compute_${CMAKE_MATCH_1},code=sm_${CMAKE_MATCH_1}")
      endif()
      if(NOT "${CMAKE_MATCH_2}" STREQUAL "-real")
        list(APPEND _flags "-gencode"
             "arch=compute_${CMAKE_MATCH_1},code=compute_${CMAKE_MATCH_1}")
      endif()
    else()
      tfel_unsupported_gpu_architecture("${name}" "${_architecture}" "nvcc"
        "'native', 'all' or 'all-major'" "[-real|-virtual]")
    endif()
  endforeach()
  set(${variable} "${_flags}" PARENT_SCOPE)
endfunction()

# flags of clang for the GPU architectures of CUDA given by the variable
# `name` of `cmake`, as for `tfel_get_nvcc_architecture_flags`. The
# intermediate code is requested explicitly: clang 20 does not include it
# by default. clang always generates the code of the device (no
# `-virtual`).
function(tfel_get_clang_cuda_architecture_flags variable name)
  set(_flags)
  list(LENGTH ${name} _number_of_architectures)
  foreach(_architecture IN LISTS ${name})
    if((_architecture STREQUAL "native") AND
       (_number_of_architectures EQUAL 1))
      list(APPEND _flags "--cuda-gpu-arch=native")
    elseif(_architecture MATCHES "^([0-9]+[af]?)(-real)?$")
      list(APPEND _flags "--cuda-gpu-arch=sm_${CMAKE_MATCH_1}")
      if("${CMAKE_MATCH_2}" STREQUAL "-real")
        list(APPEND _flags "--no-cuda-include-ptx=sm_${CMAKE_MATCH_1}")
      else()
        list(APPEND _flags "--cuda-include-ptx=sm_${CMAKE_MATCH_1}")
      endif()
    else()
      tfel_unsupported_gpu_architecture("${name}" "${_architecture}" "clang"
        "'native'" "[-real]")
    endif()
  endforeach()
  set(${variable} "${_flags}" PARENT_SCOPE)
endfunction()

# flag of nvc++ for the GPU architectures given by the variable `name` of
# `cmake`, as for `tfel_get_nvcc_architecture_flags`. The libraries linked
# by nvc++ only contain the code of the devices: `-virtual` is not
# supported. nvc++ does not support the specific features either: `90a`
# and `100f` give the code of `90` and `100`, which runs on the same
# devices.
function(tfel_get_nvhpc_architecture_flags variable name)
  set(_architectures)
  list(LENGTH ${name} _number_of_architectures)
  foreach(_architecture IN LISTS ${name})
    if((_architecture MATCHES "^(native|all|all-major)$") AND
       (_number_of_architectures EQUAL 1))
      list(APPEND _architectures "cc${_architecture}")
    elseif(_architecture MATCHES "^([0-9]+)[af]?(-real)?$")
      list(APPEND _architectures "cc${CMAKE_MATCH_1}")
    else()
      tfel_unsupported_gpu_architecture("${name}" "${_architecture}" "nvc++"
        "'native', 'all' or 'all-major'" "[-real]")
    endif()
  endforeach()
  list(JOIN _architectures "," _architectures)
  set(${variable} "-gpu=${_architectures}" PARENT_SCOPE)
endfunction()

# as for the CUDA language of cmake, the GPU architectures given by
# `CMAKE_CUDA_ARCHITECTURES` are by default the ones of the `CUDAARCHS`
# environment variable
if((TFEL_REQUIRES_CUDA OR
    _tfel-enable-generic-parallel-stlpar-parunseq-nvhpc-gpu-configuration) AND
   (NOT "$ENV{CUDAARCHS}" STREQUAL ""))
  set(CMAKE_CUDA_ARCHITECTURES "$ENV{CUDAARCHS}" CACHE STRING
      "CUDA architectures")
endif()

if(TFEL_REQUIRES_CUDA)
  find_package(CUDAToolkit REQUIRED)
  if(NOT CMAKE_CUDA_COMPILER)
   set(CMAKE_CUDA_COMPILER "${CUDAToolkit_NVCC_EXECUTABLE}")
  endif()
  message(STATUS "nvcc compiler: ${CUDAToolkit_NVCC_EXECUTABLE}")
  set(TFEL_NVCC_COMPILER "${CUDAToolkit_NVCC_EXECUTABLE}")
  add_tfel_substitution(TFEL_NVCC_COMPILER "${TFEL_NVCC_COMPILER}")
  # host compiler of nvcc, given with `-ccbin` by the `cuda-nvcc`
  # configuration and by the `hip-hipcc` configuration on the NVIDIA
  # platform, whose hipcc gives the generated sources to nvcc as CUDA
  # sources. The `arcane` configuration reads the host compiler of the
  # language of the accelerator of Arccore (`CUDA` or `HIP`).
  set(TFEL_NVCC_FLAGS "")
  if((_tfel-enable-generic-parallel-cuda-nvcc-configuration) OR
     ((_tfel-enable-generic-parallel-hip-hipcc-configuration) AND
      (HIP_PLATFORM STREQUAL "nvidia")))
    tfel_get_nvcc_host_compiler(_tfel_nvcc_host_compiler CUDA)
    if(_tfel_nvcc_host_compiler)
      set(TFEL_NVCC_FLAGS "-ccbin ${_tfel_nvcc_host_compiler}")
    endif()
    # GPU architectures: by default, the ones chosen by nvcc
    if(CMAKE_CUDA_ARCHITECTURES)
      tfel_get_nvcc_architecture_flags(_tfel_nvcc_architecture_flags
                                       CMAKE_CUDA_ARCHITECTURES)
      string(JOIN " " TFEL_NVCC_FLAGS ${TFEL_NVCC_FLAGS}
             ${_tfel_nvcc_architecture_flags})
    endif()
  endif()
  add_tfel_substitution(TFEL_NVCC_FLAGS "${TFEL_NVCC_FLAGS}")
  if(CUDAToolkit_LIBRARY_ROOT)
    set(TFEL_CUDA_PATH "${CUDAToolkit_LIBRARY_ROOT}")
  else(CUDAToolkit_LIBRARY_ROOT)
    cmake_path(GET CUDAToolkit_BIN_DIR PARENT_PATH TFEL_CUDA_PATH)
  endif(CUDAToolkit_LIBRARY_ROOT)  
  add_tfel_substitution(TFEL_CUDA_PATH "${TFEL_CUDA_PATH}")
  add_tfel_substitution(TFEL_CUDA_LIBRARY_DIR "${CUDAToolkit_LIBRARY_DIR}")
  # CUDA used by clang (`cuda-clang` and `hip-clang` configurations): clang
  # only supports the versions of CUDA released before it, so that another
  # CUDA than the one of nvcc may be required.
  set(TFEL_CLANG_CUDA_PATH "${TFEL_CUDA_PATH}" CACHE PATH
      "CUDA used by clang in the cuda-clang and hip-clang configurations")
  if(TFEL_CLANG_CUDA_PATH STREQUAL TFEL_CUDA_PATH)
    set(_tfel_clang_cuda_library_dir "${CUDAToolkit_LIBRARY_DIR}")
  else()
    set(_tfel_clang_cuda_library_dir "${TFEL_CLANG_CUDA_PATH}/lib64")
  endif()
  add_tfel_substitution(TFEL_CLANG_CUDA_PATH "${TFEL_CLANG_CUDA_PATH}")
  add_tfel_substitution(TFEL_CLANG_CUDA_LIBRARY_DIR
                        "${_tfel_clang_cuda_library_dir}")
  # GPU architectures of the `cuda-clang` configuration, and of the
  # `hip-clang` configuration on the NVIDIA platform: by default, the ones
  # of the GPUs of the machine
  set(TFEL_CLANG_CUDA_FLAGS "")
  if((_tfel-enable-generic-parallel-cuda-clang-configuration) OR
     ((_tfel-enable-generic-parallel-hip-clang-configuration) AND
      (HIP_PLATFORM STREQUAL "nvidia")))
    set(TFEL_CLANG_CUDA_FLAGS "--cuda-gpu-arch=native")
    if(CMAKE_CUDA_ARCHITECTURES)
      tfel_get_clang_cuda_architecture_flags(_tfel_clang_cuda_flags
                                             CMAKE_CUDA_ARCHITECTURES)
      list(JOIN _tfel_clang_cuda_flags " " TFEL_CLANG_CUDA_FLAGS)
    endif()
  endif()
  add_tfel_substitution(TFEL_CLANG_CUDA_FLAGS "${TFEL_CLANG_CUDA_FLAGS}")
endif()

# values of variables of `cmake` for a C++ compiler: its identifier
# (`CMAKE_CXX_COMPILER_ID`), its implicit include and link directories
# (`CMAKE_CXX_IMPLICIT_INCLUDE_DIRECTORIES` and
# `CMAKE_CXX_IMPLICIT_LINK_DIRECTORIES`) and, if `openmp` is true, its OpenMP
# flags and the include directories and libraries of its OpenMP runtime
# (`OpenMP_CXX_FLAGS`, `OpenMP_CXX_INCLUDE_DIRS` and `OpenMP_CXX_LIBRARIES`),
# given by the `FindOpenMP` module. The value of a variable is stored in the
# variable `<prefix>_<variable>`.
# The implicit directories are read without the `CPATH`, `CPLUS_INCLUDE_PATH`,
# `LIBRARY_PATH`, `CXXFLAGS` and `LDFLAGS` environment variables: the flags
# are also used outside of the environment of `cmake`. The OpenMP runtime is
# searched in this environment: by the project of TFEL for its compiler, by
# another project for another compiler.
function(tfel_get_compiler_variables prefix compiler openmp)
  set(_command "${compiler}")
  # mandatory arguments of the compiler of TFEL (`CXX="ccache g++"`)
  if((compiler STREQUAL CMAKE_CXX_COMPILER) AND CMAKE_CXX_COMPILER_ARG1)
    separate_arguments(_arguments NATIVE_COMMAND "${CMAKE_CXX_COMPILER_ARG1}")
    list(APPEND _command ${_arguments})
  elseif(NOT EXISTS "${compiler}")
    # launcher or arguments given with another compiler (`ccache g++`)
    separate_arguments(_command NATIVE_COMMAND "${compiler}")
  endif()
  set(_variables CMAKE_CXX_COMPILER_ID CMAKE_CXX_IMPLICIT_INCLUDE_DIRECTORIES
      CMAKE_CXX_IMPLICIT_LINK_DIRECTORIES)
  tfel_read_compiler_variables(
    "${prefix}" "${_command}" OFF "${_variables}"
    "${CMAKE_COMMAND}" -E env --unset=CPATH --unset=CPLUS_INCLUDE_PATH
    --unset=LIBRARY_PATH --unset=CXXFLAGS --unset=LDFLAGS)
  if(openmp)
    set(_openmp_variables OpenMP_CXX_FLAGS OpenMP_CXX_INCLUDE_DIRS
        OpenMP_CXX_LIBRARIES)
    list(APPEND _variables ${_openmp_variables})
    tfel_get_compiler_real_path(_compiler_path "${compiler}")
    tfel_get_compiler_real_path(_tfel_compiler_path "${CMAKE_CXX_COMPILER}")
    if(_compiler_path STREQUAL _tfel_compiler_path)
      find_package(OpenMP REQUIRED COMPONENTS CXX)
      foreach(_variable IN LISTS _openmp_variables)
        set(${prefix}_${_variable} "${${_variable}}")
      endforeach()
    else()
      tfel_read_compiler_variables("${prefix}" "${_command}" ON
                                   "${_openmp_variables}")
    endif()
  endif()
  foreach(_variable IN LISTS _variables)
    set(${prefix}_${_variable} "${${prefix}_${_variable}}" PARENT_SCOPE)
  endforeach()
endfunction()

# values of the variables `variables` of `cmake`, read in a project
# configured for a C++ compiler, given with its mandatory arguments, after the
# search of OpenMP if `openmp` is true. The value of a variable is stored in
# the variable `<prefix>_<variable>`. The configuration of this project is
# launched by the remaining arguments, if any. The OpenMP runtime of some
# compilers, as the `clang++` compiler of Apple, is a library searched in the
# locations given to `cmake` (`OpenMP_ROOT` and `CMAKE_PREFIX_PATH`), which
# are given to this project.
function(tfel_read_compiler_variables prefix compiler openmp variables)
  set(_directory "${CMAKE_BINARY_DIR}/CMakeFiles/tfel-compiler-variables")
  file(REMOVE_RECURSE "${_directory}")
  set(_locations)
  # minimum version of TFEL: `CMAKE_MINIMUM_REQUIRED_VERSION` may be lowered
  # by the configuration file of a package (3.3 for `hip` on Ubuntu)
  set(_project "cmake_minimum_required(VERSION 3.20)\n")
  string(APPEND _project "project(tfel-compiler-variables CXX)\n")
  if(openmp)
    string(APPEND _project "find_package(OpenMP REQUIRED COMPONENTS CXX)\n")
    foreach(_variable OpenMP_ROOT CMAKE_PREFIX_PATH)
      if(DEFINED ${_variable})
        string(REPLACE ";" "\\;" _value "${${_variable}}")
        list(APPEND _locations "-D${_variable}=${_value}")
      endif()
    endforeach()
  endif()
  foreach(_variable IN LISTS variables)
    string(APPEND _project "file(WRITE \"\${CMAKE_BINARY_DIR}/${_variable}\" "
           "\"\${${_variable}}\")\n")
  endforeach()
  file(WRITE "${_directory}/CMakeLists.txt" "${_project}")
  # no toolchain file: one given by the environment would replace the compiler
  execute_process(
    COMMAND ${ARGN} "${CMAKE_COMMAND}" -G "${CMAKE_GENERATOR}"
            "-DCMAKE_MAKE_PROGRAM=${CMAKE_MAKE_PROGRAM}"
            "-DCMAKE_CXX_COMPILER=${compiler}" -DCMAKE_TOOLCHAIN_FILE=
            ${_locations} -S "${_directory}" -B "${_directory}/build"
    RESULT_VARIABLE _result OUTPUT_VARIABLE _output ERROR_VARIABLE _output)
  if(NOT _result EQUAL 0)
    set(_reason)
    if(ARGN)
      # project launched without the environment variables
      string(CONCAT _reason " (run without the flags and the toolchain file "
             "of TFEL and without the CPATH, CPLUS_INCLUDE_PATH, LIBRARY_PATH, "
             "CXXFLAGS and LDFLAGS environment variables)")
    endif()
    list(JOIN compiler " " _command)
    message(FATAL_ERROR "the variables of cmake are not found for the "
            "compiler '${_command}'${_reason}:\n${_output}")
  endif()
  foreach(_variable IN LISTS variables)
    file(READ "${_directory}/build/${_variable}" _value)
    set(${prefix}_${_variable} "${_value}" PARENT_SCOPE)
  endforeach()
endfunction()

# real path of a compiler, in the variable `variable`. On macOS, a compiler
# of `/usr/bin` launches the compiler that `xcrun` gives, which `cmake`
# selected in its place before its version 4.0: both paths give the same
# compiler.
function(tfel_get_compiler_real_path variable compiler)
  # a compiler may be given by its name, which is searched for in `PATH`
  get_filename_component(compiler "${compiler}" PROGRAM)
  if(CMAKE_HOST_APPLE AND (compiler MATCHES "^/usr/bin/(.+)$"))
    execute_process(COMMAND xcrun --find "${CMAKE_MATCH_1}"
                    OUTPUT_VARIABLE _path OUTPUT_STRIP_TRAILING_WHITESPACE
                    ERROR_QUIET)
    if(EXISTS "${_path}")
      set(compiler "${_path}")
    endif()
  endif()
  file(REAL_PATH "${compiler}" _path)
  set(${variable} "${_path}" PARENT_SCOPE)
endfunction()

# arguments of a command line, in the variable `variable`: an argument
# holding a blank is quoted, so that the shell reads it as one argument
function(tfel_join_command_line_arguments variable)
  set(_arguments)
  foreach(_argument IN LISTS ARGN)
    if(_argument MATCHES "[ \t]")
      set(_argument "'${_argument}'")
    endif()
    list(APPEND _arguments "${_argument}")
  endforeach()
  list(JOIN _arguments " " _command_line)
  set(${variable} "${_command_line}" PARENT_SCOPE)
endfunction()

# include directories given as additional arguments, without the implicit
# ones of the compiler, as `cmake` does
function(tfel_get_include_directories variable implicit_include_directories)
  set(_implicit_include_directories)
  foreach(_directory IN LISTS implicit_include_directories)
    file(REAL_PATH "${_directory}" _directory)
    list(APPEND _implicit_include_directories "${_directory}")
  endforeach()
  set(_include_directories)
  foreach(_directory IN LISTS ARGN)
    get_filename_component(_directory "${_directory}" ABSOLUTE)
    file(REAL_PATH "${_directory}" _real_directory)
    if(NOT _real_directory IN_LIST _implicit_include_directories)
      list(APPEND _include_directories "${_directory}")
    endif()
  endforeach()
  list(REMOVE_DUPLICATES _include_directories)
  set(${variable} "${_include_directories}" PARENT_SCOPE)
endfunction()

# append to `variable` the flags of include directories, given as system
# directories (see `tfel_get_include_directories`)
function(tfel_append_include_directories_flags variable
         implicit_include_directories)
  tfel_get_include_directories(_include_directories
    "${implicit_include_directories}" ${ARGN})
  foreach(_directory IN LISTS _include_directories)
    list(APPEND ${variable} "-isystem" "${_directory}")
  endforeach()
  set(${variable} "${${variable}}" PARENT_SCOPE)
endfunction()

# append to `variable` the linker flags of the libraries linked by imported
# targets of `package` (paths, names or linker flags):
# - a library is linked by its path, as `cmake` does: a library of the same
#   name in another directory is then not used. The path is given with `-Wl,`:
#   with `-xhip`, the compiler would read it as a source
# - this path is the one of the link without version number, if any: an
#   update of the package may remove the file holding the full version
# - the implicit link directories of the compiler are not given as run paths
# - on macOS, `mfront` already adds the library directory of TFEL to the run
#   path, which can't hold a directory twice
function(tfel_append_libraries_linker_flags variable package
         implicit_link_directories)
  set(_skipped_run_path_directories ${implicit_link_directories})
  if(APPLE)
    list(APPEND _skipped_run_path_directories
         "${CMAKE_INSTALL_PREFIX}/lib${LIB_SUFFIX}")
  endif()
  foreach(_library IN LISTS ARGN)
    if(_library MATCHES "^-")
      list(APPEND ${variable} "${_library}")
    elseif(_library MATCHES "::")
      message(FATAL_ERROR "the target '${_library}', linked by ${package}, "
              "is not found")
    elseif(IS_ABSOLUTE "${_library}")
      string(REGEX REPLACE "(\\.so)\\.[0-9][^/]*$" "\\1" _library_link
                           "${_library}")
      string(REGEX REPLACE "(\\.[0-9]+)+(\\.dylib)$" "\\2" _library_link
                           "${_library_link}")
      if(EXISTS "${_library_link}")
        file(REAL_PATH "${_library}" _library_real_path)
        file(REAL_PATH "${_library_link}" _library_link_real_path)
        if(_library_link_real_path STREQUAL _library_real_path)
          set(_library "${_library_link}")
        endif()
      endif()
      get_filename_component(_library_directory "${_library}" DIRECTORY)
      set(_library_run_path "-Wl,-rpath,${_library_directory}")
      if((NOT _library_run_path IN_LIST ${variable}) AND
         (NOT _library_directory IN_LIST _skipped_run_path_directories))
        list(APPEND ${variable} "${_library_run_path}")
      endif()
      list(APPEND ${variable} "-Wl,${_library}")
    else()
      list(APPEND ${variable} "-l${_library}")
    endif()
  endforeach()
  set(${variable} "${${variable}}" PARENT_SCOPE)
endfunction()

# directory of the HIP runtime, in the variable `variable`
function(tfel_get_hip_library_directory variable)
  get_target_property(_library hip::amdhip64 LOCATION_RELEASE)
  get_filename_component(_directory "${_library}" DIRECTORY)
  set(${variable} "${_directory}" PARENT_SCOPE)
endfunction()

if(TFEL_REQUIRES_HIP)
  find_package(hip REQUIRED)
  set(TFEL_HIP_INCLUDES "${HIP_INCLUDE_DIR}")
  add_tfel_substitution(TFEL_HIP_INCLUDE_DIR "${TFEL_HIP_INCLUDES}")
  # The include directory of HIP is not given if it is a default one of the
  # compiler: `-isystem /usr/include` would place `/usr/include` before the
  # headers of the C++ standard library and break their `#include_next`
  # directives.
  tfel_get_compiler_variables(_hip "${TFEL_CXX_COMPILER}" OFF)
  if(HIP_PLATFORM STREQUAL "nvidia")
    # hipcc does not give the headers of HIP to nvcc with `-x cu`
    tfel_get_include_directories(_hip_include_directories
      "${_hip_CMAKE_CXX_IMPLICIT_INCLUDE_DIRECTORIES}" "${HIP_INCLUDE_DIR}")
    foreach(_hip_include_directory IN LISTS _hip_include_directories)
      string(APPEND TFEL_HIPCC_FLAGS " -I${_hip_include_directory}")
    endforeach()
    # flags of nvcc, which hipcc calls (see `TFEL_NVCC_FLAGS`), appended to
    # the compiler, for the compilation and for the link: the flags of
    # `TFEL_HIPCC_FLAGS` (`-x cu`) can't be given to the link
    set(TFEL_HIPCC_NVCC_FLAGS "${TFEL_NVCC_FLAGS}")
    # run path of the CUDA runtime linked by hipcc (`-Xlinker`: nvcc, which
    # hipcc calls, does not understand `-Wl`)
    tfel_join_command_line_arguments(TFEL_HIPCC_LINKER_FLAGS
      "-Xlinker" "-rpath" "-Xlinker" "${CUDAToolkit_LIBRARY_DIR}")
  else()
    set(TFEL_HIPCC_NVCC_FLAGS "")
    # clang, which hipcc calls, searches the include directory of HIP after
    # the default ones, where another HIP may be installed (packages of
    # Ubuntu), and ignores `-I` for it: it is given as a system directory
    set(_hip_flags)
    tfel_append_include_directories_flags(_hip_flags
      "${_hip_CMAKE_CXX_IMPLICIT_INCLUDE_DIRECTORIES}" "${HIP_INCLUDE_DIR}")
    # GPU architectures: by default, the ones chosen by hipcc
    if(CMAKE_HIP_ARCHITECTURES)
      foreach(_hip_architecture IN LISTS CMAKE_HIP_ARCHITECTURES)
        list(APPEND _hip_flags "--offload-arch=${_hip_architecture}")
      endforeach()
    endif()
    if(_hip_flags)
      tfel_join_command_line_arguments(_hip_flags ${_hip_flags})
      string(APPEND TFEL_HIPCC_FLAGS " ${_hip_flags}")
    endif()
    # directory of the HIP runtime linked by hipcc, which may search the
    # default link directories first and may not give the run path
    tfel_get_hip_library_directory(_hip_library_directory)
    tfel_join_command_line_arguments(TFEL_HIPCC_LINKER_FLAGS
      "-L${_hip_library_directory}"
      "-Xlinker" "-rpath" "-Xlinker" "${_hip_library_directory}")
  endif()
  add_tfel_substitution(TFEL_HIPCC_FLAGS "${TFEL_HIPCC_FLAGS}")
  add_tfel_substitution(TFEL_HIPCC_NVCC_FLAGS "${TFEL_HIPCC_NVCC_FLAGS}")
  add_tfel_substitution(TFEL_HIPCC_LINKER_FLAGS "${TFEL_HIPCC_LINKER_FLAGS}")
endif(TFEL_REQUIRES_HIP)

# Parallel algorithms offloaded to an AMD GPU by the `clang++` compiler of
# ROCm (`--hipstdpar`). The algorithms are implemented by rocThrust and
# rocPRIM, which may not be installed in the prefix of HIP (Spack).
if(_tfel-enable-generic-parallel-stlpar-parunseq-hipstdpar-configuration)
  if((NOT HIP_PLATFORM) AND (DEFINED ENV{HIP_PLATFORM}))
    set(HIP_PLATFORM "$ENV{HIP_PLATFORM}")
  endif()
  if(NOT HIP_PLATFORM)
    set(HIP_PLATFORM "amd")
  elseif(NOT HIP_PLATFORM STREQUAL "amd")
    message(FATAL_ERROR "the 'stlpar-parunseq-hipstdpar' configuration only "
            "supports the AMD platform (HIP_PLATFORM is '${HIP_PLATFORM}')")
  endif()
  find_package(hip REQUIRED)
  find_package(rocthrust REQUIRED)
  set(_hipstdpar_library_directory
      "${rocthrust_INCLUDE_DIR}/thrust/system/hip/hipstdpar")
  if(NOT EXISTS "${_hipstdpar_library_directory}/hipstdpar_lib.hpp")
    message(FATAL_ERROR "the 'stlpar-parunseq-hipstdpar' configuration "
            "requires a version of rocThrust which implements the parallel "
            "algorithms ('hipstdpar_lib.hpp' is not found in "
            "'${_hipstdpar_library_directory}')")
  endif()
  # the `clang++` compiler found in `PATH` may not be the one of ROCm, which
  # is also named `amdclang++`
  if(NOT TFEL_HIPSTDPAR_COMPILER)
    find_program(TFEL_HIPSTDPAR_COMPILER NAMES "clang++"
                 PATHS "${HIP_PACKAGE_PREFIX_DIR}/lib/llvm/bin"
                       "${HIP_CLANG_ROOT}/bin" NO_DEFAULT_PATH)
    find_program(TFEL_HIPSTDPAR_COMPILER NAMES "amdclang++" REQUIRED)
  endif()
  # GPU architectures: by default, the ones of the GPUs of the machine
  set(_hipstdpar_architectures "native")
  if(CMAKE_HIP_ARCHITECTURES)
    set(_hipstdpar_architectures ${CMAKE_HIP_ARCHITECTURES})
  endif()
  # The host and device codes are selected when each source is compiled
  # (`-fno-offload-lto`): this selection is by default performed by the
  # linker since ROCm 10.1, which fails with the generated libraries.
  # `--hipstdpar-interpose-alloc` is not given: the libraries allocate none
  # of the data, and those built with this option by ROCm 6 crash when the
  # runtime of ROCm is initialized.
  set(_hipstdpar_flags "--hipstdpar" "-fno-offload-lto")
  foreach(_hipstdpar_architecture IN LISTS _hipstdpar_architectures)
    list(APPEND _hipstdpar_flags "--offload-arch=${_hipstdpar_architecture}")
  endforeach()
  # prefix of HIP, as for the `arcane` configuration
  if(HIP_PACKAGE_PREFIX_DIR)
    list(APPEND _hipstdpar_flags "--hip-path=${HIP_PACKAGE_PREFIX_DIR}")
  endif()
  tfel_get_hip_library_directory(_hip_library_directory)
  tfel_join_command_line_arguments(TFEL_HIPSTDPAR_LINKER_FLAGS
    ${_hipstdpar_flags} "-L${_hip_library_directory}"
    "-Wl,-rpath,${_hip_library_directory}")
  # the include directory of HIP is given as a system directory, as for the
  # `hip-hipcc` configuration
  list(APPEND _hipstdpar_flags
       "--hipstdpar-path=${_hipstdpar_library_directory}"
       "--hipstdpar-thrust-path=${rocthrust_INCLUDE_DIR}"
       "--hipstdpar-prim-path=${rocprim_INCLUDE_DIR}")
  tfel_get_compiler_variables(_hipstdpar "${TFEL_HIPSTDPAR_COMPILER}" OFF)
  tfel_append_include_directories_flags(_hipstdpar_flags
    "${_hipstdpar_CMAKE_CXX_IMPLICIT_INCLUDE_DIRECTORIES}"
    "${HIP_INCLUDE_DIR}")
  tfel_join_command_line_arguments(TFEL_HIPSTDPAR_CXX_FLAGS
                                   ${_hipstdpar_flags})
  add_tfel_substitution(TFEL_HIPSTDPAR_COMPILER "${TFEL_HIPSTDPAR_COMPILER}")
  add_tfel_substitution(TFEL_HIPSTDPAR_CXX_FLAGS
                        "${TFEL_HIPSTDPAR_CXX_FLAGS}")
  add_tfel_substitution(TFEL_HIPSTDPAR_LINKER_FLAGS
                        "${TFEL_HIPSTDPAR_LINKER_FLAGS}")
  message(STATUS "TFEL_HIPSTDPAR_COMPILER: ${TFEL_HIPSTDPAR_COMPILER}")
  message(STATUS "TFEL_HIPSTDPAR_CXX_FLAGS: ${TFEL_HIPSTDPAR_CXX_FLAGS}")
  message(STATUS
          "TFEL_HIPSTDPAR_LINKER_FLAGS: ${TFEL_HIPSTDPAR_LINKER_FLAGS}")
endif()

if((_tfel-enable-generic-parallel-cuda-clang-configuration) OR
   (_tfel-enable-generic-parallel-hip-clang-configuration) OR
   (_tfel-enable-generic-parallel-stlpar-parunseq-clang-configuration))
  define_tfel_cxx_compiler("clang++")
endif()

if(_tfel-enable-generic-parallel-stlpar-parunseq-gcc-configuration)
  define_tfel_cxx_compiler("g++")
endif(_tfel-enable-generic-parallel-stlpar-parunseq-gcc-configuration)

if(_tfel-enable-generic-parallel-stlpar-parunseq-nvhpc-gpu-configuration)
  define_tfel_cxx_compiler("nvhpc")
  # GPU architectures, given to the compiler and to the linker, which
  # links the code of the devices. Without architectures, nvc++ uses its
  # default ones.
  set(TFEL_NVHPC_FLAGS "")
  if(CMAKE_CUDA_ARCHITECTURES)
    tfel_get_nvhpc_architecture_flags(TFEL_NVHPC_FLAGS
                                      CMAKE_CUDA_ARCHITECTURES)
  endif()
  add_tfel_substitution(TFEL_NVHPC_FLAGS "${TFEL_NVHPC_FLAGS}")
endif(_tfel-enable-generic-parallel-stlpar-parunseq-nvhpc-gpu-configuration)

if((_tfel-enable-generic-parallel-stlpar-parunseq-icpx-configuration) OR
   (_tfel-enable-generic-parallel-stlpar-parunseq-icpx-sycl-configuration) OR
   (_tfel-enable-generic-parallel-sycl-default-icpx-configuration))
  define_tfel_cxx_compiler("icpx")
endif()

# oneDPL, which offloads the parallel algorithms with `icpx -fsycl`. Its
# headers are not found by `find_package`: its configuration file disables
# SYCL if the compiler of TFEL does not support it.
if(_tfel-enable-generic-parallel-stlpar-parunseq-icpx-sycl-configuration)
  find_path(TFEL_ONEDPL_INCLUDE_DIR NAMES oneapi/dpl/execution
            PATHS "${oneDPL_ROOT}" "$ENV{oneDPL_ROOT}" "$ENV{DPL_ROOT}"
            PATH_SUFFIXES include NO_DEFAULT_PATH)
  find_path(TFEL_ONEDPL_INCLUDE_DIR NAMES oneapi/dpl/execution REQUIRED)
  tfel_get_compiler_variables(_onedpl "${TFEL_ICPX_COMPILER}" OFF)
  set(_onedpl_flags)
  tfel_append_include_directories_flags(_onedpl_flags
    "${_onedpl_CMAKE_CXX_IMPLICIT_INCLUDE_DIRECTORIES}"
    "${TFEL_ONEDPL_INCLUDE_DIR}")
  tfel_join_command_line_arguments(TFEL_ONEDPL_CXX_FLAGS ${_onedpl_flags})
  add_tfel_substitution(TFEL_ONEDPL_CXX_FLAGS "${TFEL_ONEDPL_CXX_FLAGS}")
  message(STATUS "TFEL_ONEDPL_CXX_FLAGS: ${TFEL_ONEDPL_CXX_FLAGS}")
endif()

if((_tfel-enable-generic-parallel-stlpar-parunseq-acpp-generic-configuration) OR
   (_tfel-enable-generic-parallel-sycl-default-acpp-configuration) OR
   (_tfel-enable-generic-parallel-sycl-gpu-acpp-configuration))
  define_tfel_cxx_compiler("acpp")
endif()

if(_tfel-enable-generic-parallel-arcane-configuration)
  # The generated sources are C++ sources, as the ones of the `sycl` and
  # `stlpar` backends. They are compiled by the compiler that built Arccore,
  # and the libraries are linked with the shared libraries of Arccore and
  # with the runtime of its accelerator, as Arccore: by nvcc (CUDA, and HIP
  # on the NVIDIA platform), with the flags of the `cuda-nvcc` configuration
  # and the shared CUDA runtime; by clang, as CUDA sources (`-x cuda`, with
  # the CUDA of the `cuda-clang` configuration) or, on the AMD platform, as
  # HIP sources (`-x hip`) linked with the HIP runtime (`--hip-link`), as
  # the HIP package states for the device code; or by the SYCL compiler,
  # with the flags of the SYCL sources of Arccore, which links the SYCL
  # runtime. Without accelerator, they are compiled as C++ sources by a C++
  # compiler. The architectures are given in the format of cmake. The code
  # of the material properties is also executed on the host by the `Thread`
  # and `Sequential` queues: with clang (CUDA, and HIP on the AMD platform),
  # the device functions are excluded from the overloads in the compilation
  # for the host, so that an unqualified call to a function of the standard
  # library (`using namespace std`) is resolved as by a C++ compiler. The
  # compilation for the device keeps the default resolution: otherwise, the
  # constant expressions of `<format>` would select deleted functions. The
  # headers of Arccore and of HIP are system headers: their deprecation
  # warnings are ignored. The run paths are given with `-Xlinker`, which is
  # understood by all those compilers, including nvcc, which does not
  # understand `-Wl`.
  get_filename_component(_arccore_library_directory
                         "${TFEL_ARCCORE_ACCELERATOR_LIBRARY}" DIRECTORY)
  set(_arcane_include_directories "${TFEL_ARCCORE_INCLUDE_DIR}")
  if(TFEL_ARCCORE_ACCELERATOR STREQUAL "CUDA")
    set(TFEL_ARCANE_CXX_COMPILER "${TFEL_ARCANE_CUDA_COMPILER}")
  elseif(TFEL_ARCCORE_ACCELERATOR STREQUAL "HIP")
    set(TFEL_ARCANE_CXX_COMPILER "${TFEL_ARCANE_HIP_COMPILER}")
    list(APPEND _arcane_include_directories
         "${_arcane_hip_include_directory}")
  elseif(TFEL_ARCCORE_ACCELERATOR STREQUAL "SYCL")
    set(TFEL_ARCANE_CXX_COMPILER "${TFEL_ARCANE_SYCL_COMPILER}")
  else()
    set(TFEL_ARCANE_CXX_COMPILER "${TFEL_ARCANE_HOST_COMPILER}")
  endif()
  if(_arcane_nvcc_compiler)
    if(IS_ABSOLUTE "${_arcane_nvcc_compiler}")
      file(REAL_PATH "${_arcane_nvcc_compiler}" _arcane_nvcc_path)
      file(REAL_PATH "${CUDAToolkit_NVCC_EXECUTABLE}" _cuda_toolkit_nvcc_path)
      if(NOT _arcane_nvcc_path STREQUAL _cuda_toolkit_nvcc_path)
        message(FATAL_ERROR "the CUDA toolkit found by cmake (compiler "
                "'${CUDAToolkit_NVCC_EXECUTABLE}') is not the one of the "
                "compiler of the 'arcane' configuration "
                "('${_arcane_nvcc_compiler}')")
      endif()
    endif()
    # the kernels of Arccore take lambdas as template arguments
    set(_arcane_flags "-x" "cu" "-Xcompiler" "-fPIC"
        "--expt-relaxed-constexpr" "-diag-suppress" "20012"
        "--extended-lambda")
    if(TFEL_ARCANE_GPU_ARCHITECTURES)
      tfel_get_nvcc_architecture_flags(_arcane_architecture_flags
                                       TFEL_ARCANE_GPU_ARCHITECTURES)
      list(APPEND _arcane_flags ${_arcane_architecture_flags})
    endif()
    # nvcc links the static CUDA runtime by default. When it links, it
    # compiles nothing, but warns if its default architecture is deprecated.
    set(_arcane_runtime_flags
        "--cudart" "shared"
        "-Xlinker" "-rpath" "-Xlinker" "${CUDAToolkit_LIBRARY_DIR}"
        "-Wno-deprecated-gpu-targets")
    # host compiler of nvcc for the language of the accelerator of Arccore
    # (`CUDA` or `HIP`), as for the codes built on Arccore, given for the
    # compilation and for the link: nvcc, the C++ compiler of this
    # configuration, links all its libraries
    tfel_get_nvcc_host_compiler(_arcane_nvcc_host_compiler
                                "${TFEL_ARCCORE_ACCELERATOR}")
    if(_arcane_nvcc_host_compiler)
      list(APPEND _arcane_flags "-ccbin" "${_arcane_nvcc_host_compiler}")
      list(APPEND _arcane_runtime_flags
           "-ccbin" "${_arcane_nvcc_host_compiler}")
    endif()
  elseif(TFEL_ARCCORE_ACCELERATOR STREQUAL "CUDA")
    set(_arcane_flags "-x" "cuda" "--cuda-compile-host-device"
        "--cuda-path=${TFEL_CLANG_CUDA_PATH}")
    set(_arcane_architecture_flags "--cuda-gpu-arch=native")
    if(TFEL_ARCANE_GPU_ARCHITECTURES)
      tfel_get_clang_cuda_architecture_flags(_arcane_architecture_flags
                                             TFEL_ARCANE_GPU_ARCHITECTURES)
    endif()
    list(APPEND _arcane_flags ${_arcane_architecture_flags})
    set(_arcane_runtime_flags
        "-L${_tfel_clang_cuda_library_dir}"
        "-Xlinker" "-rpath" "-Xlinker" "${_tfel_clang_cuda_library_dir}"
        "-lcudart")
  elseif(TFEL_ARCCORE_ACCELERATOR STREQUAL "HIP")
    set(_arcane_flags "-x" "hip")
    set(_arcane_architectures "native")
    if(TFEL_ARCANE_GPU_ARCHITECTURES)
      set(_arcane_architectures ${TFEL_ARCANE_GPU_ARCHITECTURES})
    endif()
    foreach(_arcane_architecture IN LISTS _arcane_architectures)
      list(APPEND _arcane_flags "--offload-arch=${_arcane_architecture}")
    endforeach()
    set(_arcane_runtime_flags "--hip-link")
    # without `--hip-path`, clang may use another installation of HIP, or
    # find none if ROCm is installed in several prefixes (Spack). Old
    # versions of HIP do not define this prefix
    if(_arcane_hip_path)
      list(APPEND _arcane_flags "--hip-path=${_arcane_hip_path}")
      list(APPEND _arcane_runtime_flags "--hip-path=${_arcane_hip_path}")
    endif()
    # directory of the HIP runtime, as for the `hip-hipcc` configuration
    tfel_get_hip_library_directory(_hip_library_directory)
    list(APPEND _arcane_runtime_flags "-L${_hip_library_directory}"
         "-Xlinker" "-rpath" "-Xlinker" "${_hip_library_directory}")
  elseif(TFEL_ARCCORE_ACCELERATOR STREQUAL "SYCL")
    # the flags of the SYCL sources are given to the compiler and to the
    # linker, as Arccore does
    set(_arcane_flags ${TFEL_ARCANE_SYCL_FLAGS})
    set(_arcane_runtime_flags ${TFEL_ARCANE_SYCL_FLAGS})
    get_filename_component(_arcane_sycl_compiler_name
                           "${TFEL_ARCANE_SYCL_COMPILER}" NAME)
    if((_arcane_sycl_compiler_name STREQUAL "icpx") AND
       (NOT "-fsycl" IN_LIST _arcane_flags))
      list(APPEND _arcane_flags "-fsycl")
      list(APPEND _arcane_runtime_flags "-fsycl")
    endif()
  else()
    set(_arcane_flags)
    set(_arcane_runtime_flags)
  endif()
  # the flags of nvcc already give `-fPIC` to the C++ compiler it calls
  if(NOT _arcane_nvcc_compiler)
    if(TFEL_ARCCORE_ACCELERATOR MATCHES "^(CUDA|HIP)$")
      list(APPEND _arcane_flags
           "-Xarch_host" "-fgpu-exclude-wrong-side-overloads")
    endif()
    list(APPEND _arcane_flags "-fPIC")
  endif()
  # `-isystem /usr/include` would break the `#include_next` directives of the
  # standard library (see HIP)
  tfel_get_compiler_variables(_arcane "${TFEL_CXX_COMPILER}" OFF)
  tfel_append_include_directories_flags(_arcane_flags
    "${_arcane_CMAKE_CXX_IMPLICIT_INCLUDE_DIRECTORIES}"
    ${_arcane_include_directories})
  set(_arcane_linker_flags
      "-L${_arccore_library_directory}"
      "-Xlinker" "-rpath" "-Xlinker" "${_arccore_library_directory}"
      "-larccore_accelerator" "-larccore_concurrency" "-larccore_common"
      "-larccore_trace" "-larccore_base" ${_arcane_runtime_flags})
  list(JOIN _arcane_flags " " TFEL_ARCANE_CXX_FLAGS)
  list(JOIN _arcane_linker_flags " " TFEL_ARCANE_LINKER_FLAGS)
  add_tfel_substitution(TFEL_ARCANE_CXX_COMPILER "${TFEL_ARCANE_CXX_COMPILER}")
  add_tfel_substitution(TFEL_ARCANE_CXX_FLAGS "${TFEL_ARCANE_CXX_FLAGS}")
  add_tfel_substitution(TFEL_ARCANE_LINKER_FLAGS "${TFEL_ARCANE_LINKER_FLAGS}")
  # threads of the `Thread` queues of the tests: several threads require
  # an Arccore built with TBB, which Arccore states after Arcane 4.2.5.0
  tfel_get_arccore_configuration_variable(_arccore_tbb ARCCORE_ENABLE_TBB)
  if(_arccore_tbb)
    add_tfel_substitution(TFEL_ARCANE_TEST_THREADS 4)
  else()
    add_tfel_substitution(TFEL_ARCANE_TEST_THREADS 1)
  endif()
  message(STATUS "Arcane flags: ${TFEL_ARCANE_CXX_FLAGS}")
  message(STATUS "Arcane linker flags: ${TFEL_ARCANE_LINKER_FLAGS}")
endif()

# values of properties of imported targets for a C++ code, in the variable
# given: the values given for the C++ language, alone or among other
# languages, are kept. The values given by other generator expressions,
# which depend on the target using them or on its configuration, are
# removed, as are the libraries linked for the link only
# (`$<LINK_ONLY:...>`). Each value is then one argument of a command line:
# an option given with the `SHELL:` prefix, which holds several arguments,
# is split as the shell does.
function(tfel_evaluate_generator_expressions variable)
  set(_values "${${variable}}")
  # a generator expression may hold several values separated by semicolons
  set(_languages "([A-Za-z]+,)*CXX(,[A-Za-z]+)*")
  string(REGEX REPLACE
         "\\$<\\$<(COMPILE|LINK)_LANGUAGE:${_languages}>:([^<>]*)>" "\\4"
         _values "${_values}")
  set(_previous_values)
  while(NOT "${_values}" STREQUAL "${_previous_values}")
    set(_previous_values "${_values}")
    string(REGEX REPLACE "\\$<[^<>]*>" "" _values "${_values}")
  endwhile()
  set(_arguments)
  foreach(_value IN LISTS _values)
    if(_value MATCHES "^SHELL:(.*)$")
      separate_arguments(_value UNIX_COMMAND "${CMAKE_MATCH_1}")
    endif()
    list(APPEND _arguments ${_value})
  endforeach()
  set(${variable} "${_arguments}" PARENT_SCOPE)
endfunction()

# usage requirements of an imported target, as `cmake` gives them to a C++
# code using this target: compile options, compile definitions, include
# directories and link options of this target and of the targets it links,
# and libraries linked by them (files of the imported libraries, and items
# which are not targets). They are stored in the variables
# `<prefix>_COMPILE_OPTIONS`, `<prefix>_COMPILE_DEFINITIONS`,
# `<prefix>_INCLUDE_DIRECTORIES`, `<prefix>_LINK_OPTIONS` and
# `<prefix>_LINK_LIBRARIES`. The targets given as additional arguments, and
# the ones only linked by them, are not visited.
function(tfel_get_usage_requirements prefix target)
  set(_properties COMPILE_OPTIONS COMPILE_DEFINITIONS INCLUDE_DIRECTORIES
      LINK_OPTIONS)
  set(_visited ${ARGN})
  set(_targets "${target}")
  set(_LINK_LIBRARIES)
  list(LENGTH _targets _size)
  while(_size GREATER 0)
    list(POP_FRONT _targets _target)
    list(APPEND _visited "${_target}")
    foreach(_property IN LISTS _properties)
      get_target_property(_values "${_target}" INTERFACE_${_property})
      if(_values)
        list(APPEND _${_property} ${_values})
      endif()
    endforeach()
    get_target_property(_type "${_target}" TYPE)
    if((NOT _type STREQUAL "INTERFACE_LIBRARY") AND
       (NOT _target STREQUAL target))
      get_target_property(_location "${_target}" LOCATION)
      list(APPEND _LINK_LIBRARIES "${_location}")
    endif()
    get_target_property(_libraries "${_target}" INTERFACE_LINK_LIBRARIES)
    if(_libraries)
      tfel_evaluate_generator_expressions(_libraries)
      foreach(_library IN LISTS _libraries)
        if(NOT TARGET "${_library}")
          list(APPEND _LINK_LIBRARIES "${_library}")
        elseif(NOT "${_library}" IN_LIST _visited)
          list(APPEND _targets "${_library}")
        endif()
      endforeach()
      list(REMOVE_DUPLICATES _targets)
    endif()
    list(LENGTH _targets _size)
  endwhile()
  foreach(_property IN LISTS _properties)
    tfel_evaluate_generator_expressions(_${_property})
    set(${prefix}_${_property} "${_${_property}}" PARENT_SCOPE)
  endforeach()
  list(REMOVE_DUPLICATES _LINK_LIBRARIES)
  set(${prefix}_LINK_LIBRARIES "${_LINK_LIBRARIES}" PARENT_SCOPE)
endfunction()

if(_tfel-enable-generic-parallel-kokkos-configuration)
  # the generated sources are C++ sources, as the ones of the `arcane`
  # backend. They are compiled as a code using Kokkos is: by the compiler
  # of Kokkos, with the usage requirements of its imported target. Kokkos
  # must be a shared library: the calling code and the generated libraries
  # share the same instance of Kokkos. The sources of TFEL do not use
  # Kokkos: the `separable_compilation` component prevents Kokkos from
  # redirecting their compilation to its compiler. Kokkos built without
  # the extensions of the C++ language disables them for the codes using
  # it: they are declared disabled while Kokkos is searched, so that the
  # choice of TFEL is kept.
  if(DEFINED CMAKE_CXX_EXTENSIONS)
    set(_tfel_cxx_extensions "${CMAKE_CXX_EXTENSIONS}")
  endif()
  set(CMAKE_CXX_EXTENSIONS OFF)
  find_package(Kokkos REQUIRED COMPONENTS separable_compilation)
  if(DEFINED _tfel_cxx_extensions)
    set(CMAKE_CXX_EXTENSIONS "${_tfel_cxx_extensions}")
  else()
    unset(CMAKE_CXX_EXTENSIONS)
  endif()
  # the version is checked here: given to `find_package`, it would let
  # `cmake` silently select another installation of Kokkos
  if(Kokkos_VERSION VERSION_LESS "5.0")
    message(FATAL_ERROR "the 'kokkos' configuration requires Kokkos 5.0 or "
            "later (Kokkos ${Kokkos_VERSION} found in '${Kokkos_DIR}')")
  endif()
  get_target_property(_kokkos_library_type Kokkos::kokkoscore TYPE)
  if(NOT _kokkos_library_type STREQUAL "SHARED_LIBRARY")
    message(FATAL_ERROR "the 'kokkos' configuration requires Kokkos built "
            "as a shared library (BUILD_SHARED_LIBS=ON)")
  endif()
  # Kokkos built with `CUDA` or `HIP` as a language of `cmake` leaves the
  # choice of the compiler of this language to the project using it, and
  # does not give it
  if(Kokkos_ENABLE_COMPILE_AS_CMAKE_LANGUAGE)
    message(FATAL_ERROR "the 'kokkos' configuration does not support Kokkos "
            "built with Kokkos_ENABLE_COMPILE_AS_CMAKE_LANGUAGE=ON")
  endif()
  # The supported builds of Kokkos are the ones of Kokkos 5.3: the backends
  # and the options that Kokkos has removed between its versions 5.0 and
  # 5.3 are refused, whatever the version of Kokkos. Its OpenACC and
  # NextSilicon backends are also refused (see
  # `MFront/GenericParallel/Kokkos.hxx`).
  foreach(_feature OPENMPTARGET IMPL_VIEW_LEGACY DEPRECATED_CODE_4 OPENACC
          NEXTSILICON)
    if(Kokkos_ENABLE_${_feature})
      message(FATAL_ERROR "the 'kokkos' configuration does not support Kokkos "
              "built with Kokkos_ENABLE_${_feature}=ON")
    endif()
  endforeach()
  # usage requirements of Kokkos and of the libraries it links, for instance
  # the HIP runtime or an external `mdspan`. The `OpenMP` and `CUDA`
  # runtimes are handled below.
  tfel_get_usage_requirements(_kokkos Kokkos::kokkoscore
                              OpenMP::OpenMP_CXX Kokkos::CUDA)
  get_target_property(_kokkos_library Kokkos::kokkoscore LOCATION)
  set(_kokkos_flags ${_kokkos_COMPILE_OPTIONS})
  set(_kokkos_linker_flags ${_kokkos_LINK_OPTIONS})
  list(REMOVE_DUPLICATES _kokkos_COMPILE_DEFINITIONS)
  foreach(_definition IN LISTS _kokkos_COMPILE_DEFINITIONS)
    list(APPEND _kokkos_flags "-D${_definition}")
  endforeach()
  # compiler of the generated sources and compiler of their host code: the
  # compiler of Kokkos. If Kokkos is built by `nvcc` (which Kokkos
  # identifies as `NVIDIA`), they are the `nvcc_wrapper` installed with
  # Kokkos, to which Kokkos redirects the codes using it, and the compiler
  # of TFEL: the compiler of Kokkos is then a wrapper, or the compiler of
  # its host code, whose commands Kokkos redirected to its wrapper.
  set(_kokkos_compiler "${Kokkos_CXX_COMPILER}")
  set(_kokkos_host_compiler "${Kokkos_CXX_COMPILER}")
  set(_kokkos_compiler_searched OFF)
  if(Kokkos_CXX_COMPILER_ID STREQUAL "NVIDIA")
    # Kokkos installs its configuration files in a subdirectory of its
    # library directory, which has one or two levels (`lib`, `lib64` or
    # `lib/<architecture>`)
    foreach(_prefix "${Kokkos_DIR}/../../.." "${Kokkos_DIR}/../../../..")
      if((NOT Kokkos_NVCC_WRAPPER) AND (EXISTS "${_prefix}/bin/nvcc_wrapper"))
        get_filename_component(Kokkos_NVCC_WRAPPER
          "${_prefix}/bin/nvcc_wrapper" ABSOLUTE)
      endif()
    endforeach()
    if(NOT EXISTS "${Kokkos_NVCC_WRAPPER}")
      message(FATAL_ERROR "the 'nvcc_wrapper' compiler of Kokkos is not "
              "found (Kokkos_NVCC_WRAPPER='${Kokkos_NVCC_WRAPPER}', "
              "Kokkos_DIR='${Kokkos_DIR}'): its path can be given by "
              "'Kokkos_NVCC_WRAPPER'")
    endif()
    set(_kokkos_compiler "${Kokkos_NVCC_WRAPPER}")
    set(_kokkos_host_compiler "${TFEL_CXX_COMPILER}")
    list(APPEND _kokkos_flags "-ccbin" "${TFEL_CXX_COMPILER}")
    list(APPEND _kokkos_linker_flags "-ccbin" "${TFEL_CXX_COMPILER}")
    # The device code of TFEL calls constexpr functions, which `nvcc` only
    # allows with this flag, as for the `cuda-nvcc` configuration. Kokkos
    # only gives it if it is built with `Kokkos_ENABLE_CUDA_CONSTEXPR`,
    # which is not its default with `nvcc_wrapper`.
    if(NOT "-expt-relaxed-constexpr" IN_LIST _kokkos_flags)
      list(APPEND _kokkos_flags "-expt-relaxed-constexpr")
    endif()
  elseif(NOT EXISTS "${Kokkos_CXX_COMPILER}")
    # Kokkos may give the path of a compiler which does not exist: Kokkos
    # built on another machine, or installed by Homebrew, whose formula
    # removes the directory of its compiler wrappers from this path. The
    # compiler is then searched by its name, unless its path is given.
    if(NOT Kokkos_CXX_COMPILER_PATH)
      get_filename_component(_kokkos_compiler_name
                             "${Kokkos_CXX_COMPILER}" NAME)
      find_program(Kokkos_CXX_COMPILER_PATH NAMES "${_kokkos_compiler_name}"
                   DOC "compiler of Kokkos, if its path does not exist")
      set(_kokkos_compiler_searched ON)
    endif()
    if(NOT EXISTS "${Kokkos_CXX_COMPILER_PATH}")
      message(FATAL_ERROR "the compiler of Kokkos is not found "
              "(Kokkos_CXX_COMPILER='${Kokkos_CXX_COMPILER}', "
              "Kokkos_CXX_COMPILER_PATH='${Kokkos_CXX_COMPILER_PATH}'): its "
              "path can be given by 'Kokkos_CXX_COMPILER_PATH'")
    endif()
    set(_kokkos_compiler "${Kokkos_CXX_COMPILER_PATH}")
    set(_kokkos_host_compiler "${Kokkos_CXX_COMPILER_PATH}")
  endif()
  # the implicit directories and the OpenMP runtime are the ones of the
  # compiler of the host code, which may not be the compiler of TFEL
  tfel_get_compiler_variables(_kokkos "${_kokkos_host_compiler}"
                              "${Kokkos_ENABLE_OPENMP}")
  # a compiler found by its name must be of the kind of the one that built
  # Kokkos: another one may not use the same OpenMP runtime. It is not kept
  # in the cache, where it would stand for a path given by the user.
  if(_kokkos_compiler_searched AND
     (NOT _kokkos_CMAKE_CXX_COMPILER_ID STREQUAL Kokkos_CXX_COMPILER_ID))
    unset(Kokkos_CXX_COMPILER_PATH CACHE)
    message(FATAL_ERROR "the compiler found for Kokkos ('${_kokkos_compiler}', "
            "${_kokkos_CMAKE_CXX_COMPILER_ID}) is not of the kind of the one "
            "that built it (${Kokkos_CXX_COMPILER_ID}): its path can be given "
            "by 'Kokkos_CXX_COMPILER_PATH'")
  endif()
  if(Kokkos_ENABLE_OPENMP)
    # as the `OpenMP::OpenMP_CXX` target of `cmake` does, the OpenMP flags,
    # which may hold several arguments, are split as the shell does, and the
    # include directories and the libraries of the OpenMP runtime are given:
    # the flags of the `clang++` compiler of Apple (`-Xclang -fopenmp`)
    # neither find its header nor link it. The flags are also given to the
    # linker, as some compilers require.
    separate_arguments(_kokkos_openmp_flags UNIX_COMMAND
                       "${_kokkos_OpenMP_CXX_FLAGS}")
    list(APPEND _kokkos_flags ${_kokkos_openmp_flags})
    list(APPEND _kokkos_linker_flags ${_kokkos_openmp_flags})
    list(APPEND _kokkos_INCLUDE_DIRECTORIES ${_kokkos_OpenMP_CXX_INCLUDE_DIRS})
    list(APPEND _kokkos_LINK_LIBRARIES ${_kokkos_OpenMP_CXX_LIBRARIES})
  endif()
  # include directories of Kokkos, of the libraries it links and of the
  # OpenMP runtime, as system directories
  tfel_append_include_directories_flags(_kokkos_flags
    "${_kokkos_CMAKE_CXX_IMPLICIT_INCLUDE_DIRECTORIES}"
    ${_kokkos_INCLUDE_DIRECTORIES})
  if(Kokkos_ENABLE_CUDA)
    # The CUDA toolkit is the one used to build Kokkos: its configuration
    # file gives it to cmake, unless `CUDAToolkit_ROOT` is defined or
    # another configuration has already found a toolkit. Another toolkit
    # is an error. Kokkos gives the version of its `nvcc` compiler, or the
    # toolkit of its `clang++` compiler (`--cuda-path` flag).
    set(_kokkos_cuda_toolkit)
    if(Kokkos_CXX_COMPILER_ID STREQUAL "NVIDIA")
      string(REGEX MATCH "^[0-9]+\\.[0-9]+" _kokkos_cuda_version
             "${Kokkos_CXX_COMPILER_VERSION}")
      if(NOT "${CUDAToolkit_VERSION_MAJOR}.${CUDAToolkit_VERSION_MINOR}"
         VERSION_EQUAL "${_kokkos_cuda_version}")
        set(_kokkos_cuda_toolkit "version ${Kokkos_CXX_COMPILER_VERSION}")
      endif()
    else()
      foreach(_flag IN LISTS _kokkos_flags)
        if(_flag MATCHES "^--cuda-path=(.+)$")
          set(_kokkos_cuda_path "${CMAKE_MATCH_1}")
          file(REAL_PATH "${_kokkos_cuda_path}" _kokkos_cuda_real_path)
          file(REAL_PATH "${CUDAToolkit_BIN_DIR}/.." _cuda_toolkit_real_path)
          if(NOT _kokkos_cuda_real_path STREQUAL _cuda_toolkit_real_path)
            set(_kokkos_cuda_toolkit "'${_kokkos_cuda_path}'")
          endif()
        endif()
      endforeach()
    endif()
    if(_kokkos_cuda_toolkit)
      message(FATAL_ERROR "the CUDA toolkit found by cmake (version "
              "${CUDAToolkit_VERSION}, '${CUDAToolkit_LIBRARY_DIR}') is not "
              "the one used to build Kokkos (${_kokkos_cuda_toolkit})")
    endif()
    # Kokkos uses the shared CUDA runtime: the generated libraries and the
    # calling code must use the same one. `nvcc` links the static one by
    # default, and `clang++` links none.
    if(Kokkos_CXX_COMPILER_ID STREQUAL "NVIDIA")
      list(APPEND _kokkos_linker_flags "-cudart" "shared")
    endif()
    list(APPEND _kokkos_linker_flags
         "-L${CUDAToolkit_LIBRARY_DIR}" "-Wl,-rpath,${CUDAToolkit_LIBRARY_DIR}")
    if(NOT Kokkos_CXX_COMPILER_ID STREQUAL "NVIDIA")
      list(APPEND _kokkos_linker_flags "-lcudart")
    endif()
  endif()
  # library of Kokkos and libraries it links, for instance the ones of the
  # HIP runtime
  tfel_append_libraries_linker_flags(_kokkos_linker_flags Kokkos
    "${_kokkos_CMAKE_CXX_IMPLICIT_LINK_DIRECTORIES}"
    ${_kokkos_library} ${_kokkos_LINK_LIBRARIES})
  if(Kokkos_ENABLE_HIP AND (TARGET hip::amdhip64))
    # directory of the HIP runtime, as for the `hip-hipcc` configuration. The
    # run path is given even if it is an implicit link directory of the
    # compiler, as it is for hipcc
    tfel_get_hip_library_directory(_hip_library_directory)
    set(_kokkos_hip_run_path "-Wl,-rpath,${_hip_library_directory}")
    list(APPEND _kokkos_linker_flags "-L${_hip_library_directory}")
    if(NOT _kokkos_hip_run_path IN_LIST _kokkos_linker_flags)
      list(APPEND _kokkos_linker_flags "${_kokkos_hip_run_path}")
    endif()
  endif()
  list(APPEND _kokkos_flags "-fPIC")
  tfel_join_command_line_arguments(TFEL_KOKKOS_CXX_FLAGS ${_kokkos_flags})
  tfel_join_command_line_arguments(TFEL_KOKKOS_LINKER_FLAGS
                                   ${_kokkos_linker_flags})
  add_tfel_substitution(TFEL_KOKKOS_CXX_COMPILER "${_kokkos_compiler}")
  add_tfel_substitution(TFEL_KOKKOS_CXX_FLAGS "${TFEL_KOKKOS_CXX_FLAGS}")
  add_tfel_substitution(TFEL_KOKKOS_LINKER_FLAGS "${TFEL_KOKKOS_LINKER_FLAGS}")
  message(STATUS "Kokkos compiler: ${_kokkos_compiler}")
  message(STATUS "Kokkos flags: ${TFEL_KOKKOS_CXX_FLAGS}")
  message(STATUS "Kokkos linker flags: ${TFEL_KOKKOS_LINKER_FLAGS}")
endif()

# TBB, used by the parallel algorithms of `libstdc++`, which silently runs
# them sequentially if the headers of TBB are not found. The flags are
# computed for each compiler (`GXX`, `CLANGXX`, `ICPX`, `HIPSTDPAR` and
# `ACPP`), which may not be the one of TFEL, since they depend on its implicit
# directories. The last two compilers, and `icpx -fsycl`, offload the
# algorithms, but still include the headers of `libstdc++`.
set(_tbb_compilers)
if(_tfel-enable-generic-parallel-stlpar-parunseq-gcc-configuration)
  list(APPEND _tbb_compilers GXX)
endif()
if(_tfel-enable-generic-parallel-stlpar-parunseq-clang-configuration)
  list(APPEND _tbb_compilers CLANGXX)
endif()
if((_tfel-enable-generic-parallel-stlpar-parunseq-icpx-configuration) OR
   (_tfel-enable-generic-parallel-stlpar-parunseq-icpx-sycl-configuration))
  list(APPEND _tbb_compilers ICPX)
endif()
if(_tfel-enable-generic-parallel-stlpar-parunseq-hipstdpar-configuration)
  list(APPEND _tbb_compilers HIPSTDPAR)
endif()
if(_tfel-enable-generic-parallel-stlpar-parunseq-acpp-generic-configuration)
  list(APPEND _tbb_compilers ACPP)
endif()
if(_tbb_compilers)
  # the find module of another package (HPX) may not define `TBB::tbb`
  find_package(TBB CONFIG REQUIRED COMPONENTS tbb)
  # each generated library would hold its own copy of a static TBB
  get_target_property(_tbb_library_type TBB::tbb TYPE)
  if(NOT _tbb_library_type STREQUAL "SHARED_LIBRARY")
    message(FATAL_ERROR "the 'stlpar' configurations require the TBB::tbb "
            "target to be a shared library, except "
            "'stlpar-parunseq-nvhpc-gpu' (TBB found in '${TBB_DIR}', "
            "target of type ${_tbb_library_type})")
  endif()
  tfel_get_usage_requirements(_tbb TBB::tbb)
  # library used by `cmake` for the `Release` build configuration
  get_target_property(_tbb_library TBB::tbb LOCATION_RELEASE)
  list(REMOVE_DUPLICATES _tbb_COMPILE_DEFINITIONS)
  foreach(_tbb_compiler IN LISTS _tbb_compilers)
    tfel_get_compiler_variables(_tbb "${TFEL_${_tbb_compiler}_COMPILER}" OFF)
    set(_tbb_flags ${_tbb_COMPILE_OPTIONS})
    foreach(_definition IN LISTS _tbb_COMPILE_DEFINITIONS)
      list(APPEND _tbb_flags "-D${_definition}")
    endforeach()
    tfel_append_include_directories_flags(_tbb_flags
      "${_tbb_CMAKE_CXX_IMPLICIT_INCLUDE_DIRECTORIES}"
      ${_tbb_INCLUDE_DIRECTORIES})
    set(_tbb_linker_flags ${_tbb_LINK_OPTIONS})
    tfel_append_libraries_linker_flags(_tbb_linker_flags TBB
      "${_tbb_CMAKE_CXX_IMPLICIT_LINK_DIRECTORIES}"
      ${_tbb_library} ${_tbb_LINK_LIBRARIES})
    set(_tbb_key "TFEL_TBB_${_tbb_compiler}")
    tfel_join_command_line_arguments(${_tbb_key}_CXX_FLAGS ${_tbb_flags})
    tfel_join_command_line_arguments(${_tbb_key}_LINKER_FLAGS
                                     ${_tbb_linker_flags})
    add_tfel_substitution(${_tbb_key}_CXX_FLAGS "${${_tbb_key}_CXX_FLAGS}")
    add_tfel_substitution(${_tbb_key}_LINKER_FLAGS
                          "${${_tbb_key}_LINKER_FLAGS}")
    message(STATUS "${_tbb_key}_CXX_FLAGS: ${${_tbb_key}_CXX_FLAGS}")
    message(STATUS "${_tbb_key}_LINKER_FLAGS: ${${_tbb_key}_LINKER_FLAGS}")
  endforeach()
endif()
