add_subdirectory(interfaces)

set(mfront_tests_SOURCES
  B4C_ConcentrationModel
  SiC_IrradiationSwellingModel_GoFaster
  UO2_Shrinkage_RAPHAEL2008
  Zircaloy4_AxialGrowth_BISON2014
  NickelAlloyPK33_ThermalExpansion_MechAlloy33
  FastNeutronFluence
  NeutronFluence)

macro(mfront_model)
  if(${ARGC} LESS 1)
    message(FATAL_ERROR "mfront_model: no source specified")
  endif(${ARGC} LESS 1)
  set(mfront_executable "$<TARGET_FILE:mfront>")
  if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(mfront_flags "--debug")
  else(CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(mfront_flags "")
  endif(CMAKE_BUILD_TYPE STREQUAL "Debug")
  foreach(source ${ARGN})
    set(mfront_source "${PROJECT_SOURCE_DIR}/mfront/tests/models/${source}.mfront")
    if((CMAKE_HOST_WIN32) AND (NOT MSYS))
      # `cmake -E env` is used instead of chained `set PATH=…;%PATH%`
      # commands (which require `cmd.exe` and may exceed its command line
      # length limit, in particular with the `Ninja` generator)
      # See https://github.com/thelfer/tfel/issues/1464
      add_custom_command(
	OUTPUT  "${CMAKE_CURRENT_BINARY_DIR}/include/MFront/${source}.hxx"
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
	ARGS    "${mfront_flags}" "--interface=mfront" "${mfront_source}"
	DEPENDS mfront
	DEPENDS "${mfront_source}"
	COMMENT "treating mfront source ${source}.mfront")
    else((CMAKE_HOST_WIN32) AND (NOT MSYS))
      add_custom_command(
	OUTPUT  "${CMAKE_CURRENT_BINARY_DIR}/include/MFront/${source}.hxx"
	COMMAND ${mfront_launcher} "${mfront_executable}"
	ARGS    "${mfront_flags}" "--interface=mfront" "${mfront_source}"
	DEPENDS mfront
	DEPENDS "${mfront_source}"
	COMMENT "treating mfront source ${source}.mfront")
      file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/generation-test)
      if(CMAKE_VERSION AND (${CMAKE_VERSION} GREATER "2.8.2"))
	add_test(NAME mfront-${source}-${interface}
	  COMMAND ${mfront_launcher} ${mfront_executable}
	  ${mfront_flags}
	  --interface=mfront ${mfront_source}
	  WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/generation-test")
      endif(CMAKE_VERSION AND (${CMAKE_VERSION} GREATER "2.8.2"))
    endif((CMAKE_HOST_WIN32) AND (NOT MSYS))
    set_source_files_properties("${CMAKE_CURRENT_BINARY_DIR}/include/MFront/${source}.hxx"
      PROPERTIES HEADER_FILE_ONLY TRUE)
  endforeach(source)
endmacro(mfront_model)

mfront_model(${mfront_tests_SOURCES})

# a simple macro
macro(tests_model test_arg)
  add_executable(${test_arg} EXCLUDE_FROM_ALL ${test_arg}.cxx)
  add_test(NAME ${test_arg} COMMAND ${test_arg})
  add_dependencies(build-tests ${test_arg})
  if((CMAKE_HOST_WIN32) AND (NOT MSYS))
    set_property(TEST ${test_arg}
      PROPERTY ENVIRONMENT "PATH=$<TARGET_FILE_DIR:TFELMaterial>\;$<TARGET_FILE_DIR:TFELNUMODIS>\;$<TARGET_FILE_DIR:TFELMath>\;$<TARGET_FILE_DIR:TFELUtilities>\;$<TARGET_FILE_DIR:TFELException>\;$<TARGET_FILE_DIR:TFELTests>\;$ENV{PATH}")
  endif((CMAKE_HOST_WIN32) AND (NOT MSYS))
  target_include_directories(${test_arg}
    PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/include")
  target_link_libraries(${test_arg}
    TFELMaterial TFELMath TFELTests)
endmacro(tests_model)

tests_model(test_model)
set_source_files_properties(test_model.cxx
  PROPERTIES OBJECT_DEPENDS
  "${CMAKE_CURRENT_BINARY_DIR}/include/MFront/B4C_ConcentrationModel.hxx;${CMAKE_CURRENT_BINARY_DIR}/include/MFront/SiC_IrradiationSwellingModel_GoFaster.hxx;${CMAKE_CURRENT_BINARY_DIR}/include/MFront/UO2_Shrinkage_RAPHAEL2008.hxx;${CMAKE_CURRENT_BINARY_DIR}/include/MFront/FastNeutronFluence.hxx;${CMAKE_CURRENT_BINARY_DIR}/include/MFront/NeutronFluence.hxx")

## Testing the generic model interface

mfront_model_check_library(MFrontGenericModels generic
  ${mfront_tests_SOURCES}
  ModelParametersFile)

## Testing the initialization of the parameters of a model from a file

# file read by the `ModelParametersFile` model in the current directory
configure_file("${CMAKE_CURRENT_SOURCE_DIR}/ModelParametersFile-parameters.txt"
  ModelParametersFile-parameters.txt COPYONLY)
add_test(NAME generic-model-parameters-file_mtest
  COMMAND mtest --verbose=level0 --xml-output=true --result-file-output=false
  --@library@="$<TARGET_FILE:MFrontGenericModels>"
  --xml-output-file=generic-model-parameters-file_mtest.xml
  "${CMAKE_CURRENT_SOURCE_DIR}/model-parameters-file.mtest")
if((CMAKE_HOST_WIN32) AND (NOT MSYS))
  set_property(TEST generic-model-parameters-file_mtest
    PROPERTY DEPENDS MFrontGenericModels mtest
    PROPERTY ENVIRONMENT "PATH=$<TARGET_FILE_DIR:TFELMTest>\;$<TARGET_FILE_DIR:TFELMFront>\;$<TARGET_FILE_DIR:MFrontLogStream>\;$<TARGET_FILE_DIR:TFELMaterial>\;$<TARGET_FILE_DIR:TFELNUMODIS>\;$<TARGET_FILE_DIR:TFELMathParser>\;$<TARGET_FILE_DIR:TFELGlossary>\;$<TARGET_FILE_DIR:TFELSystem>\;$<TARGET_FILE_DIR:TFELUtilities>\;$<TARGET_FILE_DIR:TFELException>\;$<TARGET_FILE_DIR:TFELTests>\;$<TARGET_FILE_DIR:TFELConfig>\;$<TARGET_FILE_DIR:TFELUnicodeSupport>\;$ENV{PATH}")
else((CMAKE_HOST_WIN32) AND (NOT MSYS))
  set_property(TEST generic-model-parameters-file_mtest
    PROPERTY DEPENDS MFrontGenericModels mtest)
endif((CMAKE_HOST_WIN32) AND (NOT MSYS))

## Models using the numeric type given by the `@NumericType` keyword

# this library is used by the `generic-NumericTypeTest` test
mfront_model_check_library(MFrontNumericTypeModels generic
  NumericTypeModelTest_Double
  NumericTypeModelTest_Float
  NumericTypeModelTest_LongDouble)
