/*!
 * \file   tests/Math/parser13.cxx
 * \brief  checks that an evaluator does not prevent the destruction of
 * its external function manager and that using it afterwards raises an
 * error (see GH-1541)
 * \author Thomas Helfer
 * \date   17/12/2026
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences is
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifdef NDEBUG
#undef NDEBUG
#endif /* NDEBUG */

#include <cmath>
#include <cassert>
#include <cstdlib>
#include <memory>
#include <stdexcept>
#include "TFEL/Math/Evaluator.hxx"

/* coverity [UNCAUGHT_EXCEPT]*/
int main() {
  using namespace std;
  using namespace tfel::math;
  using namespace tfel::math::parser;
  const auto var = vector<string>(1, "x");
  shared_ptr<ExternalFunctionManager> manager;
  shared_ptr<ExternalFunction> f;
  {
    manager = make_shared<ExternalFunctionManager>();
    manager->operator[]("a") = make_shared<Evaluator>("2.", manager);
    f = make_shared<Evaluator>(var, "a*x", manager);
    f->setVariableValue(0, 3.);
    assert(abs(f->getValue() - 6.) < 1.e-12);
    // the manager owns the functions and the evaluators hold weak
    // references to it, so the manager can be destroyed even if
    // evaluators registered in it are still alive
    manager.reset();
  }
  // evaluating a function which depends on the destroyed manager must
  // raise an error
  const auto raised = [f] {
    try {
      f->getValue();
      return false;
    } catch (const exception&) {
      return true;
    }
  }();
  assert(raised);
  return EXIT_SUCCESS;
}