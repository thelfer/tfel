# a simple macro
macro(test_mfront test_arg)
  add_executable(mfront-${test_arg} EXCLUDE_FROM_ALL ${test_arg}.cxx)
  target_include_directories(mfront-${test_arg}
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}
    PRIVATE ${PROJECT_SOURCE_DIR}/docs/mfront/abaqus/)
  target_link_libraries(mfront-${test_arg}
    TFELMFront TFELMaterial TFELMath
    TFELSystem  TFELGlossary
    TFELUtilities TFELException TFELTests ${TFEL_DL_LIBRARY})
  add_test(NAME mfront-${test_arg} COMMAND mfront-${test_arg})
  add_dependencies(build-tests mfront-${test_arg})
  if((CMAKE_HOST_WIN32) AND (NOT MSYS))
    set_property(TEST mfront-${test_arg}
      PROPERTY DEPENDS "MFrontCastemBehaviours")
    set_property(TEST mfront-${test_arg}
      PROPERTY ENVIRONMENT "PATH=$<TARGET_FILE_DIR:TFELMFront>\;$<TARGET_FILE_DIR:MFrontLogStream>\;$<TARGET_FILE_DIR:TFELMaterial>\;$<TARGET_FILE_DIR:TFELNUMODIS>\;$<TARGET_FILE_DIR:TFELMathParser>\;$<TARGET_FILE_DIR:TFELGlossary>\;$<TARGET_FILE_DIR:TFELSystem>\;$<TARGET_FILE_DIR:TFELUtilities>\;$<TARGET_FILE_DIR:TFELException>\;$<TARGET_FILE_DIR:TFELTests>\;$<TARGET_FILE_DIR:TFELConfig>\;$<TARGET_FILE_DIR:TFELUnicodeSupport>\;$ENV{PATH}")
  endif((CMAKE_HOST_WIN32) AND (NOT MSYS))
endmacro(test_mfront)

macro(test_mfront2 test_arg)
  configure_file("${PROJECT_SOURCE_DIR}/mfront/tests/unit-tests/${test_arg}.cxx.in"
    "${PROJECT_BINARY_DIR}/mfront/tests/unit-tests/${test_arg}.cxx" @ONLY)
  add_executable(mfront-${test_arg} EXCLUDE_FROM_ALL
    "${PROJECT_BINARY_DIR}/mfront/tests/unit-tests/${test_arg}.cxx")
  add_test(NAME mfront-${test_arg} COMMAND mfront-${test_arg})
  add_dependencies(build-tests mfront-${test_arg})
  if((CMAKE_HOST_WIN32) AND (NOT MSYS))
    set_property(TEST mfront-${test_arg}
      PROPERTY DEPENDS "MFrontCastemBehaviours"
      PROPERTY ENVIRONMENT "PATH=$<TARGET_FILE_DIR:TFELMFront>\;$<TARGET_FILE_DIR:MFrontLogStream>\;$<TARGET_FILE_DIR:TFELMaterial>\;$<TARGET_FILE_DIR:TFELNUMODIS>\;$<TARGET_FILE_DIR:TFELMathParser>\;$<TARGET_FILE_DIR:TFELGlossary>\;$<TARGET_FILE_DIR:TFELSystem>\;$<TARGET_FILE_DIR:TFELUtilities>\;$<TARGET_FILE_DIR:TFELException>\;$<TARGET_FILE_DIR:TFELTests>\;$<TARGET_FILE_DIR:TFELConfig>\;$<TARGET_FILE_DIR:TFELUnicodeSupport>\;$ENV{PATH}")
  endif((CMAKE_HOST_WIN32) AND (NOT MSYS))
  target_link_libraries(mfront-${test_arg}
    TFELMFront TFELMaterial TFELMath
    TFELSystem  TFELGlossary
    TFELUtilities TFELException TFELTests)
endmacro(test_mfront2)

macro(test_mfront3 test_arg)
  add_executable(mfront-${test_arg} EXCLUDE_FROM_ALL ${test_arg}.cxx)
  add_test(NAME mfront-${test_arg} COMMAND mfront-${test_arg})
  add_dependencies(build-tests mfront-${test_arg})
  if((CMAKE_HOST_WIN32) AND (NOT MSYS))
    set_property(TEST mfront-${test_arg}
      PROPERTY DEPENDS "MFrontCastemBehaviours"
      PROPERTY ENVIRONMENT "PATH=$<TARGET_FILE_DIR:TFELMFront>\;$<TARGET_FILE_DIR:MFrontLogStream>\;$<TARGET_FILE_DIR:TFELMaterial>\;$<TARGET_FILE_DIR:TFELNUMODIS>\;$<TARGET_FILE_DIR:TFELMathParser>\;$<TARGET_FILE_DIR:TFELGlossary>\;$<TARGET_FILE_DIR:TFELSystem>\;$<TARGET_FILE_DIR:TFELUtilities>\;$<TARGET_FILE_DIR:TFELException>\;$<TARGET_FILE_DIR:TFELTests>\;$<TARGET_FILE_DIR:TFELConfig>\;$<TARGET_FILE_DIR:TFELUnicodeSupport>\;$ENV{PATH}")
  endif((CMAKE_HOST_WIN32) AND (NOT MSYS))
  target_link_libraries(mfront-${test_arg}
    TFELMFront TFELMaterial TFELMath
    TFELSystem  TFELGlossary
    TFELUtilities TFELException TFELTests)
endmacro(test_mfront3)

test_mfront(DSLTest)
test_mfront(ComputeStiffnessTensorTest)
test_mfront2(DSLTest2)
test_mfront2(SwellingTest)
test_mfront(BehaviourDataTest)
test_mfront(SupportedTypesTest)
test_mfront(BehaviourDescriptionTest)
test_mfront(SlipSystemsTest)
test_mfront(BehaviourDescriptionBoundsHandlingTest)
test_mfront3(TargetsDescriptionTest)
test_mfront3(CompatibilityModeTest)
test_mfront3(StandardElasticityBrickTest)
test_mfront3(StandardElastoViscoPlasticityBrickTest)
test_mfront3(LocalDataStructureTest)

test_mfront(UMATTest)
test_mfront(VUMATTest_dp)
test_mfront(VUMATTest_sp)

test_mfront(OrthotropicAxesConventionTest)

# OpenRadioss interface generation smoke test (generation-only: no
# solver or Fortran compiler needed). Registered only when the
# interface is enabled. It is a shell script, so it is only registered
# where bash is available; like the other tests it must be reachable
# from the `check` target, which would otherwise build nothing for it.
# The script edits files with sed, using the GNU-only `sed -i` without a
# backup suffix and the one-line `i\` insertion, so it is only registered
# when a GNU sed is available (macOS ships BSD sed, which rejects both;
# the script itself carries a matching guard for manual runs).
if(HAVE_OPENRADIOSS)
  find_program(MFRONT_BASH_EXECUTABLE bash)
  find_program(MFRONT_SED_EXECUTABLE sed)
  if(MFRONT_BASH_EXECUTABLE AND MFRONT_SED_EXECUTABLE)
    execute_process(
      COMMAND "${MFRONT_SED_EXECUTABLE}" --version
      OUTPUT_VARIABLE MFRONT_SED_VERSION
      ERROR_QUIET
      OUTPUT_STRIP_TRAILING_WHITESPACE)
    if(MFRONT_SED_VERSION MATCHES "GNU sed")
      add_test(NAME mfront-openradioss-smoke
        COMMAND ${MFRONT_BASH_EXECUTABLE}
                ${CMAKE_CURRENT_SOURCE_DIR}/../openradioss/smoke.sh
                $<TARGET_FILE:mfront>
                ${PROJECT_SOURCE_DIR}/mfront/tests/behaviours)
      add_dependencies(check mfront)
    else()
      message(STATUS
        "mfront-openradioss-smoke not registered: '${MFRONT_SED_EXECUTABLE}' is not a GNU sed")
    endif()
  endif()
endif(HAVE_OPENRADIOSS)
