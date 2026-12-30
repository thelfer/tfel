/*!
 * \file   include/TFEL/Tests/TestResult.hxx
 * \author Thomas Helfer
 * \date 10/04/2010
 * \brief
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_TFEL_TESTS_TESTRESULT_HXX
#define LIB_TFEL_TESTS_TESTRESULT_HXX 1

#include <iosfwd>
#include <string>
#include <vector>
#include <string_view>
#include "TFEL/Config/TFELConfig.hxx"

namespace tfel::tests {

  //! \brief structure describing the result of a test or a test suite
  struct TFELTESTS_VISIBILITY_EXPORT TestResult {
    //! \brief a simple alias
    using const_iterator = std::vector<TestResult>::const_iterator;
    //! \brief default onstructor
    TestResult();
    /*!
     * \brief constructor
     * \param[in] b: tells if the test is a success
     */
    explicit TestResult(const bool);
    /*!
     * \brief constructor
     * \param[in] b: tells if the test is a success
     * \param[in] c: description of the test
     * \param[in] e: description of why the test failed
     */
    TestResult(const bool,
               const std::string_view,
               const std::string_view = std::string_view{});
    //! copy constructor
    TestResult(const TestResult&);
    //! copy constructor
    TestResult(TestResult&&) noexcept;
    //! assignement operator
    TestResult& operator=(TestResult&&) noexcept;
    //! assignement operator
    TestResult& operator=(const TestResult&);
    //! \brief report success
    [[nodiscard]] bool success() const;
    //! \return a description of the test
    [[nodiscard]] const std::string& getDescription() const;
    //! \return a description of why the test fails
    [[nodiscard]] const std::string& getFailureDescription() const;
    /*!
     *  \return a read-only (constant) iterator that points to the
     *  first element in the vector.
     */
    [[nodiscard]] const_iterator begin() const;
    /*!
     *  \return an iterator that points one past
     *  the last element in the vector
     */
    [[nodiscard]] const_iterator end() const;
    /*!
     * \brief This is a typical stack operation. The function
     * creates an element at the end of the vector and assigns the
     * given data to it.
     * Due to the nature of a vector this operation can be
     * done in constant time if the vector has preallocated space
     * available.
     * \param[in] r : result to be appended
     */
    void append(const TestResult&);
    /*!
     * \brief set test duration
     * \param[in] d test duration
     */
    void setTestDuration(const double);
    //! \return the test duration
    [[nodiscard]] double duration() const;
    //! \brief destructor
    ~TestResult();

   private:
    //! \brief registred tests
    std::vector<TestResult> results;
    //! \brief details
    std::string description;
    //! \brief reason why the test failed (if any)
    std::string failure_description;
    //! \brief test duration
    double test_duration = 0.;
    //! \brief success of the test
    bool status = true;
  };  // end of struct

  TFELTESTS_VISIBILITY_EXPORT std::ostream& operator<<(std::ostream&,
                                                       const TestResult&);

}  // end of namespace tfel::tests

#endif /* LIB_TFEL_TESTS_TESTRESULT_HXX */
