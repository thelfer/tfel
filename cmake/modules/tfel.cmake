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
    set(export_install_path "share/tfel-${TFEL_SUFFIX}/cmake")
  else(TFEL_APPEND_SUFFIX)
    set(export_install_path "share/tfel/cmake")
  endif(TFEL_APPEND_SUFFIX)
  install(FILES "${PROJECT_BINARY_DIR}/tfel-config-version.cmake"
    DESTINATION "${export_install_path}"
    COMPONENT core)

  if(TFEL_APPEND_SUFFIX)
    set(TFEL_DATAROOTDIR "share/tfel-${TFEL_SUFFIX}")
  else(TFEL_APPEND_SUFFIX)
    set(TFEL_DATAROOTDIR "share/tfel")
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
  if(TFEL_APPEND_SUFFIX)  
    install(FILES ${dir}/${file}
      DESTINATION "include/TFEL-${TFEL_SUFFIX}/${dir}"
      COMPONENT core)
  else(TFEL_APPEND_SUFFIX)
    install(FILES ${dir}/${file}
      DESTINATION "include/${dir}"
      COMPONENT core)
  endif(TFEL_APPEND_SUFFIX)
endfunction(install_header)

function(install_mfront_header dir file)
  if(TFEL_APPEND_SUFFIX)
    install(FILES ${dir}/${file}
      DESTINATION "include/TFEL-${TFEL_SUFFIX}/${dir}"
      COMPONENT mfront)
  else(TFEL_APPEND_SUFFIX)
    install(FILES ${dir}/${file}
      DESTINATION "include/${dir}"
      COMPONENT mfront)
  endif(TFEL_APPEND_SUFFIX)
endfunction(install_mfront_header)

function(install_mtest_header dir file)
  if(TFEL_APPEND_SUFFIX)
    install(FILES ${dir}/${file}
      DESTINATION "include/TFEL-${TFEL_SUFFIX}/${dir}"
      COMPONENT mtest)
  else(TFEL_APPEND_SUFFIX)
    install(FILES ${dir}/${file}
      DESTINATION "include/${dir}"
      COMPONENT mtest)
  endif(TFEL_APPEND_SUFFIX)
endfunction(install_mtest_header)

function(install_mfm_header dir file)
  if(TFEL_APPEND_SUFFIX)
    install(FILES ${dir}/${file}
      DESTINATION "include/TFEL-${TFEL_SUFFIX}/${dir}"
      COMPONENT mfm)
  else(TFEL_APPEND_SUFFIX)
    install(FILES ${dir}/${file}
      DESTINATION "include/${dir}"
      COMPONENT mfm)
  endif(TFEL_APPEND_SUFFIX)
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

# function used to search additional C++ compilers, if needed
function(define_tfel_cxx_compiler compiler)
 if(compiler STREQUAL "g++")
   if(NOT TFEL_GXX_COMPILER)
     if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        set(TFEL_GXX_COMPILER "${CMAKE_CXX_COMPILER}")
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
        set(TFEL_CLANGXX_COMPILER "${CMAKE_CXX_COMPILER}")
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
        set(TFEL_ICPX_COMPILER "${CMAKE_CXX_COMPILER}")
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
        set(TFEL_NVHPC_COMPILER "${CMAKE_CXX_COMPILER}")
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
    "stlpar-parunseq-nvhpc-gpu"
#    "stlpar-parunseq-acpp-generic"
    "sycl-default-icpx"
    "sycl-default-acpp"
    "sycl-gpu-acpp"
    "arcane")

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
# accelerator mode is read in its configuration header. With CUDA, the
# generated libraries are compiled by the CUDA compiler that built Arccore
# (`TFEL_ARCANE_CUDA_COMPILER`: clang or nvcc); with HIP, by
# hipcc, as with the `hip-hipcc` configuration, on the HIP platform of
# Arccore (`HIP_PLATFORM`): hipcc calls clang on the AMD platform and nvcc
# on the NVIDIA platform; with SYCL, by the SYCL compiler that built Arccore
# (`TFEL_ARCANE_SYCL_COMPILER`: AdaptiveCpp or the compiler of oneAPI), with
# the flags of the SYCL sources of Arccore (`TFEL_ARCANE_SYCL_FLAGS`). Those
# settings of Arccore are read in its configuration file. If this file does
# not give the HIP platform, the platform is deduced from the HIP compiler
# of Arccore. If it does not give the SYCL compiler and its flags (they are
# added by the PR #2874 of Arcane), AdaptiveCpp or the compiler of oneAPI is
# searched and no flag is added. With CUDA and HIP, the code is compiled for
# the GPU architectures given by `TFEL_ARCANE_GPU_ARCHITECTURES`: `native`
# (the GPU of the machine) by default, to be given on a machine without GPU
# (for instance `sm_90` or `gfx90a`).

# value of a variable of the configuration file of Arccore, which is not
# included (see above). The value is empty if the variable is not defined.
function(tfel_get_arccore_configuration_variable variable name)
  set(_value)
  if(EXISTS "${_arccore_configuration_file}")
    file(STRINGS "${_arccore_configuration_file}" _lines
         REGEX "^set\\(${name} \"[^\"]*\"")
    foreach(_line IN LISTS _lines)
      string(REGEX REPLACE "^set\\(${name} \"([^\"]*)\".*$" "\\1"
             _value "${_line}")
    endforeach()
  endif()
  set(${variable} "${_value}" PARENT_SCOPE)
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
  if(NOT TFEL_ARCCORE_ACCELERATOR MATCHES "^(CUDA|HIP|SYCL)$")
    message(FATAL_ERROR "the 'arcane' configuration requires Arccore built "
            "with CUDA, HIP or SYCL")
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
  # version of Arccore, read in its version header. Arcane 4.1.16 to 4.2.4.0
  # provide Arccore 2.8.0: older versions are refused here, and the features
  # required by the backend are checked below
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
  if(TFEL_ARCCORE_VERSION VERSION_LESS "2.8.0")
    message(FATAL_ERROR "the 'arcane' configuration requires Arcane 4.2.4.0 "
            "or later, found Arccore ${TFEL_ARCCORE_VERSION}")
  endif()
  # `RunQueue::deviceId()` (PR #2859 of Arcane) and the atomic operations of
  # the accelerators on `unsigned long long` (PR #2861) are required. They
  # are provided since Arcane 4.2.4.0, whose Arccore is still numbered 2.8.0,
  # and an Arccore installed alone gives no version of Arcane: their
  # declarations are looked for in the headers of Arccore
  file(STRINGS
       "${TFEL_ARCCORE_INCLUDE_DIR}/arccore/common/accelerator/RunQueue.h"
       _arccore_device_id REGEX "DeviceId deviceId\\(\\) const")
  file(STRINGS "${TFEL_ARCCORE_INCLUDE_DIR}/arccore/accelerator/Atomic.h"
       _arccore_atomic REGEX "std::same_as<T, unsigned long long>")
  if((NOT _arccore_device_id) OR (NOT _arccore_atomic))
    message(FATAL_ERROR "the 'arcane' configuration requires an Arccore "
            "providing RunQueue::deviceId() and the atomic operations of the "
            "accelerators on unsigned long long (Arcane 4.2.4.0 or later)")
  endif()
  # with HIP, `Atomic.h` must include the declarations of the atomic
  # functions of HIP before using them (PR #2871 of Arcane, merged after
  # Arcane 4.2.4.0): otherwise, the generated sources do not compile
  if(TFEL_ARCCORE_ACCELERATOR STREQUAL "HIP")
    file(STRINGS "${TFEL_ARCCORE_INCLUDE_DIR}/arccore/accelerator/Atomic.h"
         _arccore_atomic_includes
         REGEX "^#include .*/(AcceleratorUtils|CommonCudaHipAtomicImpl)\\.h")
    if(_arccore_atomic_includes)
      list(GET _arccore_atomic_includes 0 _arccore_first_atomic_include)
      if(_arccore_first_atomic_include MATCHES "CommonCudaHipAtomicImpl")
        message(FATAL_ERROR "the 'arcane' configuration with HIP requires an "
                "Arccore whose Atomic.h includes the declarations of the "
                "atomic functions of HIP before using them (PR #2871 of "
                "Arcane)")
      endif()
    endif()
  endif()
  message(STATUS "Arccore version: ${TFEL_ARCCORE_VERSION} "
          "(${TFEL_ARCCORE_ACCELERATOR})")
  set(TFEL_ARCANE_GPU_ARCHITECTURES "native" CACHE STRING
      "GPU architectures of the 'arcane' configuration with CUDA or HIP")
  if(TFEL_ARCCORE_ACCELERATOR STREQUAL "CUDA")
    set(TFEL_REQUIRES_CUDA ON)
    # the generated libraries are compiled by the CUDA compiler that built
    # Arccore, as the codes built on Arccore by default
    if(NOT TFEL_ARCANE_CUDA_COMPILER)
      tfel_get_arccore_configuration_variable(_arccore_cuda_compiler
                                              ARCCORE_CUDA_COMPILER_HINT)
      if(NOT _arccore_cuda_compiler)
        message(FATAL_ERROR "the CUDA compiler that built Arccore is not "
                "given by '${_arccore_configuration_file}': the CUDA "
                "compiler of the 'arcane' configuration must be given by "
                "the TFEL_ARCANE_CUDA_COMPILER variable")
      endif()
      set(TFEL_ARCANE_CUDA_COMPILER "${_arccore_cuda_compiler}" CACHE FILEPATH
          "CUDA compiler of the 'arcane' configuration (clang or nvcc)")
    endif()
    # the CUDA compilers supported by cmake are nvcc and clang
    get_filename_component(_arcane_cuda_compiler_name
                           "${TFEL_ARCANE_CUDA_COMPILER}" NAME)
    if(_arcane_cuda_compiler_name STREQUAL "nvcc")
      set(_arcane_cuda_nvcc ON)
    elseif(_arcane_cuda_compiler_name MATCHES "clang")
      set(_arcane_cuda_nvcc OFF)
    else()
      message(FATAL_ERROR "unsupported CUDA compiler "
              "'${TFEL_ARCANE_CUDA_COMPILER}' for the 'arcane' "
              "configuration. Supported compilers are clang and nvcc")
    endif()
    message(STATUS "TFEL_ARCANE_CUDA_COMPILER: ${TFEL_ARCANE_CUDA_COMPILER}")
  elseif(TFEL_ARCCORE_ACCELERATOR STREQUAL "HIP")
    # hipcc and the flags of hipcc are the ones of the `hip-hipcc`
    # configuration. The HIP platform is the one of Arccore, given by its
    # HIP compiler if Arccore does not give its platform (nvcc on the NVIDIA
    # platform, clang on the AMD platform).
    set(TFEL_REQUIRES_HIP ON)
    tfel_get_arccore_configuration_variable(_arccore_hip_platform
                                            ARCCORE_HIP_PLATFORM_HINT)
    if(NOT _arccore_hip_platform)
      tfel_get_arccore_configuration_variable(_arccore_hip_compiler
                                              ARCCORE_HIP_COMPILER_HINT)
      if(_arccore_hip_compiler)
        get_filename_component(_arccore_hip_compiler_name
                               "${_arccore_hip_compiler}" NAME)
        if(_arccore_hip_compiler_name STREQUAL "nvcc")
          set(_arccore_hip_platform "nvidia")
        else()
          set(_arccore_hip_platform "amd")
        endif()
      endif()
    endif()
    if(_arccore_hip_platform)
      # platform requested by the user, as below
      if(HIP_PLATFORM)
        set(_requested_hip_platform "${HIP_PLATFORM}")
      elseif(DEFINED ENV{HIP_PLATFORM})
        set(_requested_hip_platform "$ENV{HIP_PLATFORM}")
      else()
        set(_requested_hip_platform)
      endif()
      if(NOT _requested_hip_platform)
        set(HIP_PLATFORM "${_arccore_hip_platform}" CACHE STRING
            "HIP platform ('amd' or 'nvidia')")
      elseif(NOT _requested_hip_platform STREQUAL _arccore_hip_platform)
        message(FATAL_ERROR "HIP_PLATFORM ('${_requested_hip_platform}') is "
                "not the HIP platform of Arccore "
                "('${_arccore_hip_platform}'), required by the 'arcane' "
                "configuration")
      endif()
    endif()
  else()
    # the generated libraries are compiled by the SYCL compiler that built
    # Arccore, with the flags of its SYCL sources
    if(NOT TFEL_ARCANE_SYCL_COMPILER)
      tfel_get_arccore_configuration_variable(_arccore_sycl_compiler
                                              ARCCORE_SYCL_COMPILER_HINT)
      if(_arccore_sycl_compiler)
        set(TFEL_ARCANE_SYCL_COMPILER "${_arccore_sycl_compiler}" CACHE
            FILEPATH "SYCL compiler of the 'arcane' configuration")
      else()
        find_program(TFEL_ARCANE_SYCL_COMPILER NAMES "acpp" "icpx" REQUIRED)
      endif()
    endif()
    if(NOT DEFINED TFEL_ARCANE_SYCL_FLAGS)
      tfel_get_arccore_configuration_variable(_arccore_sycl_flags
                                              ARCCORE_SYCL_FLAGS_HINT)
      set(TFEL_ARCANE_SYCL_FLAGS "${_arccore_sycl_flags}" CACHE STRING
          "flags of the SYCL sources of the 'arcane' configuration")
    endif()
    message(STATUS "TFEL_ARCANE_SYCL_COMPILER: ${TFEL_ARCANE_SYCL_COMPILER}")
    message(STATUS "TFEL_ARCANE_SYCL_FLAGS: ${TFEL_ARCANE_SYCL_FLAGS}")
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

if(TFEL_REQUIRES_CUDA)
  find_package(CUDAToolkit REQUIRED)
  if(NOT CMAKE_CUDA_COMPILER)
   set(CMAKE_CUDA_COMPILER "${CUDAToolkit_NVCC_EXECUTABLE}")
  endif()
  message(STATUS "nvcc compiler: ${CUDAToolkit_NVCC_EXECUTABLE}")
  set(TFEL_NVCC_COMPILER "${CUDAToolkit_NVCC_EXECUTABLE}")
  add_tfel_substitution(TFEL_NVCC_COMPILER "${TFEL_NVCC_COMPILER}")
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
endif()

if(TFEL_REQUIRES_HIP)
  find_package(hip REQUIRED)
  set(TFEL_HIP_INCLUDES "${HIP_INCLUDE_DIR}")
  add_tfel_substitution(TFEL_HIP_INCLUDE_DIR "${TFEL_HIP_INCLUDES}")
  # The headers of HIP are given with `-I`, not `-isystem`: when HIP is
  # installed in `/usr`, `-isystem /usr/include` would place `/usr/include`
  # before the headers of the C++ standard library and break their
  # `#include_next` directives.
  if(HIP_PLATFORM STREQUAL "nvidia")
    # hipcc does not give the headers of HIP to nvcc
    if(NOT "${HIP_INCLUDE_DIR}" IN_LIST CMAKE_CXX_IMPLICIT_INCLUDE_DIRECTORIES)
      string(APPEND TFEL_HIPCC_FLAGS " -I${HIP_INCLUDE_DIR}")
    endif()
  endif()
  add_tfel_substitution(TFEL_HIPCC_FLAGS "${TFEL_HIPCC_FLAGS}")
endif(TFEL_REQUIRES_HIP)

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
endif(_tfel-enable-generic-parallel-stlpar-parunseq-nvhpc-gpu-configuration)

if((_tfel-enable-generic-parallel-stlpar-parunseq-icpx-configuration) OR
   (_tfel-enable-generic-parallel-sycl-default-icpx-configuration))
  define_tfel_cxx_compiler("icpx")
endif()

if((_tfel-enable-generic-parallel-stlpar-parunseq-acpp-generic-configuration) OR
   (_tfel-enable-generic-parallel-sycl-default-acpp-configuration) OR
   (_tfel-enable-generic-parallel-sycl-gpu-acpp-configuration))
  define_tfel_cxx_compiler("acpp")
endif()

if(_tfel-enable-generic-parallel-arcane-configuration)
  # the generated sources are C++ sources, as the ones of the `sycl` and
  # `stlpar` backends. They are compiled by the CUDA compiler of Arccore
  # (clang, with the CUDA of the `cuda-clang` configuration, or nvcc), and
  # the libraries linked with the shared libraries of Arccore and with the
  # shared CUDA runtime, as Arccore; or by hipcc, which calls clang on the
  # AMD platform (HIP sources, `-x hip`) and links the HIP runtime, and nvcc
  # on the NVIDIA platform (flags of the `hip-hipcc` configuration), where
  # the libraries are linked with the shared CUDA runtime; or by the SYCL
  # compiler of Arccore, with the flags of its SYCL sources, which links the
  # SYCL runtime. The code of the material properties is also executed on
  # the host by the `Thread` and `Sequential` queues: with clang (CUDA, and
  # HIP on the AMD platform), the device functions are excluded from the
  # overloads in the compilation for the host, so that an unqualified call
  # to a function of the standard library (`using namespace std`) is
  # resolved as by a C++ compiler. The compilation for the device keeps the
  # default resolution: otherwise, the constant expressions of `<format>`
  # would select deleted functions. The headers of Arccore are system
  # headers: their deprecation warnings are ignored. The run paths are given
  # with `-Xlinker`, which is understood by all those compilers, including
  # nvcc, which does not understand `-Wl`.
  get_filename_component(_arccore_library_directory
                         "${TFEL_ARCCORE_ACCELERATOR_LIBRARY}" DIRECTORY)
  set(_arcane_nvcc OFF)
  if(TFEL_ARCCORE_ACCELERATOR STREQUAL "CUDA")
    set(TFEL_ARCANE_CXX_COMPILER "${TFEL_ARCANE_CUDA_COMPILER}")
    if(_arcane_cuda_nvcc)
      # the libraries are linked with the shared CUDA runtime of the toolkit
      # found by cmake, which shall be the one of this compiler
      if(IS_ABSOLUTE "${TFEL_ARCANE_CUDA_COMPILER}")
        file(REAL_PATH "${TFEL_ARCANE_CUDA_COMPILER}" _arcane_nvcc_path)
        file(REAL_PATH "${CUDAToolkit_NVCC_EXECUTABLE}" _cuda_toolkit_nvcc_path)
        if(NOT _arcane_nvcc_path STREQUAL _cuda_toolkit_nvcc_path)
          message(WARNING "the CUDA compiler of the 'arcane' configuration "
                  "('${TFEL_ARCANE_CUDA_COMPILER}') is not the one of the "
                  "CUDA toolkit found by cmake "
                  "('${CUDAToolkit_NVCC_EXECUTABLE}'): this toolkit may be "
                  "selected by the CUDAToolkit_ROOT variable")
        endif()
      endif()
      set(_arcane_nvcc ON)
      # flags of nvcc, as the ones of the `hip-hipcc` configuration on the
      # NVIDIA platform
      set(_arcane_flags "-x" "cu" "-Xcompiler" "-fPIC"
          "--expt-relaxed-constexpr" "-diag-suppress" "20012")
    else()
      set(_arcane_flags "-x" "cuda" "--cuda-compile-host-device"
          "--cuda-path=${TFEL_CLANG_CUDA_PATH}")
      foreach(_arcane_architecture IN LISTS TFEL_ARCANE_GPU_ARCHITECTURES)
        list(APPEND _arcane_flags "--cuda-gpu-arch=${_arcane_architecture}")
      endforeach()
      set(_arcane_runtime_flags
          "-L${_tfel_clang_cuda_library_dir}"
          "-Xlinker" "-rpath" "-Xlinker" "${_tfel_clang_cuda_library_dir}"
          "-lcudart")
    endif()
  elseif(TFEL_ARCCORE_ACCELERATOR STREQUAL "HIP")
    set(TFEL_ARCANE_CXX_COMPILER "${TFEL_HIPCC_COMPILER}")
    if(HIP_PLATFORM STREQUAL "nvidia")
      # the HIP kernels of Arccore must be compiled by a CUDA compiler (PR
      # #2869 of Arcane, merged after Arcane 4.2.4.0)
      file(STRINGS "${TFEL_ARCCORE_INCLUDE_DIR}/arccore/base/ArccoreGlobal.h"
           _arccore_hip_nvidia REGEX "ARCCORE_HAS_HIP.*__CUDACC__")
      if(NOT _arccore_hip_nvidia)
        message(FATAL_ERROR "the 'arcane' configuration with HIP on the "
                "NVIDIA platform requires an Arccore compiling its HIP "
                "kernels with a CUDA compiler (PR #2869 of Arcane)")
      endif()
      set(_arcane_nvcc ON)
      separate_arguments(_arcane_flags UNIX_COMMAND "${TFEL_HIPCC_FLAGS}")
    else()
      set(_arcane_flags "-x" "hip")
      foreach(_arcane_architecture IN LISTS TFEL_ARCANE_GPU_ARCHITECTURES)
        list(APPEND _arcane_flags "--offload-arch=${_arcane_architecture}")
      endforeach()
      set(_arcane_runtime_flags)
    endif()
  else()
    set(TFEL_ARCANE_CXX_COMPILER "${TFEL_ARCANE_SYCL_COMPILER}")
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
  endif()
  if(_arcane_nvcc)
    # nvcc, called directly (CUDA) or by hipcc (HIP on the NVIDIA platform):
    # the kernels of Arccore take lambdas as template arguments
    list(APPEND _arcane_flags "--extended-lambda")
    foreach(_arcane_architecture IN LISTS TFEL_ARCANE_GPU_ARCHITECTURES)
      if(_arcane_architecture MATCHES "^sm_([0-9]+)$")
        list(APPEND _arcane_flags "-gencode"
             "arch=compute_${CMAKE_MATCH_1},code=sm_${CMAKE_MATCH_1}")
      else()
        list(APPEND _arcane_flags "-arch=${_arcane_architecture}")
      endif()
    endforeach()
    # nvcc links the static CUDA runtime by default
    set(_arcane_runtime_flags
        "--cudart" "shared"
        "-Xlinker" "-rpath" "-Xlinker" "${CUDAToolkit_LIBRARY_DIR}")
  endif()
  # the flags of nvcc already give `-fPIC` to the C++ compiler it calls
  if(NOT _arcane_nvcc)
    if(NOT TFEL_ARCCORE_ACCELERATOR STREQUAL "SYCL")
      list(APPEND _arcane_flags
           "-Xarch_host" "-fgpu-exclude-wrong-side-overloads")
    endif()
    list(APPEND _arcane_flags "-fPIC")
  endif()
  # a standard system directory is not given (`-isystem /usr/include` would
  # break the `#include_next` directives of the standard library, see HIP)
  if(NOT "${TFEL_ARCCORE_INCLUDE_DIR}" IN_LIST
     CMAKE_CXX_IMPLICIT_INCLUDE_DIRECTORIES)
    list(APPEND _arcane_flags "-isystem" "${TFEL_ARCCORE_INCLUDE_DIR}")
  endif()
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
  message(STATUS "Arcane flags: ${TFEL_ARCANE_CXX_FLAGS}")
  message(STATUS "Arcane linker flags: ${TFEL_ARCANE_LINKER_FLAGS}")
endif()
