macro(mfront_query_test args mfront_file file)
  if(NOT MFRONT_QUERY_TEST_ID)
    set(MFRONT_QUERY_TEST_ID 0)
  endif(NOT MFRONT_QUERY_TEST_ID)
  set(test "mfront-query-test-${MFRONT_QUERY_TEST_ID}")
  add_test(NAME ${test}
      COMMAND ${CMAKE_COMMAND}
      -D TEST_PROGRAM=$<TARGET_FILE:mfront-query>
      -D TEST_ARGS=${args}
      -D MFRONT_FILE=${PROJECT_SOURCE_DIR}/mfront/tests/behaviours/${mfront_file}
      -D TEST_OUTPUT=mfront-query-result-${MFRONT_QUERY_TEST_ID}.txt
      -D CROSSCOMPILING_EMULATOR=${CMAKE_CROSSCOMPILING_EMULATOR}
      -D REFERENCE_FILE=${CMAKE_CURRENT_SOURCE_DIR}/references/${file}
      -P ${CMAKE_CURRENT_SOURCE_DIR}/mfront-query.cmake )
  set_property(TEST ${test} PROPERTY DEPENDS "mfront-query")
  # The previous definition with generators, which does not work !!
  #
  #   add_test(mfront-query-test-${MFRONT_QUERY_TEST_ID}
  #     ${CMAKE_COMMAND}
  #     -D CONFIG=$<CONFIG>
  #     -D TEST_PROGRAM=${mfront_query}
  # # ${PROJECT_BINARY_DIR}/mfront-query/src/mfront-query${CMAKE_EXECUTABLE_SUFFIX}
  #     -D TEST_ARGS=${args}
  #     -D MFRONT_FILE=${PROJECT_SOURCE_DIR}/mfront/tests/behaviours/${mfront_file}
  #     -D TEST_OUTPUT=mfront-query-result-${MFRONT_QUERY_TEST_ID}.txt
  #     -D REFERENCE_FILE=${CMAKE_CURRENT_SOURCE_DIR}/references/${file}
  #     -P ${CMAKE_CURRENT_SOURCE_DIR}/mfront-query.cmake )
  MATH(EXPR MFRONT_QUERY_TEST_ID "${MFRONT_QUERY_TEST_ID}+1")
endmacro(mfront_query_test)

mfront_query_test("--material-properties"
  "Norton.mfront"
  "mfront-query-norton-material-properites.ref")
mfront_query_test("--slip-systems-by-index"
  "FiniteStrainSingleCrystal/FiniteStrainSingleCrystal.mfront"
  "mfront-query-finitestrainsinglecrystal.ref")
mfront_query_test(
  "--default-compatibility-mode=5.2.0\\\\;--attribute-value=compatibility_mode"
  "Norton.mfront"
  "mfront-query-default-compatibility-mode.ref")
# mfront_query_test("--state-variables" "Norton.mfront"
#   "mfront-query-norton-material-properites.ref")

# default values which depend on the compatibility mode, see Issue 1560
foreach(parameter "numerical_jacobian_epsilon" "jacobianComparisonCriterion")
  mfront_query_test(
    "--modelling-hypothesis=Tridimensional\\\\;--parameter-default-value=${parameter}"
    "unit-tests/ImplicitScheme1.mfront"
    "mfront-query-${parameter}.ref")
  mfront_query_test(
    "--modelling-hypothesis=Tridimensional\\\\;--parameter-default-value=${parameter}"
    "unit-tests/WarningTest21.mfront"
    "mfront-query-${parameter}-5.2.ref")
endforeach()
foreach(parameter "theta" "epsilon")
  foreach(file "WarningTest89" "WarningTest90")
    mfront_query_test(
      "--parameter-default-value=${parameter}"
      "unit-tests/${file}.mfront"
      "mfront-query-${parameter}.ref")
    mfront_query_test(
      "--default-compatibility-mode=5.2.0\\\\;--parameter-default-value=${parameter}"
      "unit-tests/${file}.mfront"
      "mfront-query-${parameter}-5.2.ref")
  endforeach()
endforeach()
