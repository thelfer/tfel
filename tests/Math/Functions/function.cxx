/*!
 * \file   tests/Math/Functions/function.cxx
 * 
 * \brief    
 * \author Helfer Thomas
 * \date   04 Jan 2007
 * \copyright Copyright (C) 2006-present CEA, EDF R&D. All rights 
 * reserved. 
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifdef NDEBUG
#undef NDEBUG
#endif /* NDEBUG */

#include<cmath>
#include<cassert>
#include<cstdlib>

#include"TFEL/Math/functions.hxx"
#include"TFEL/Utilities/Name.hxx"

int main(void)
{
  using namespace std;
  using namespace tfel::math;
  using namespace tfel::utilities;

  USING_TFEL_FUNCTIONS;
  
  assert(name(sin+cos)=="FunctionExpr<FunctionFunctionExpr<FctSin,FctCos,+>>");
  assert(name(exp[sin])==
	 "FunctionExpr<FunctionsCompositionExpr<FctExp,FctSin>>");
  assert(name(exp[sin+cos])==
	 "FunctionExpr<FunctionsCompositionExpr<FctExp,FunctionExpr<FunctionFunctionExpr<FctSin,FctCos,+>>>>");
  // Comparison with Octave results
  assert(abs((sin+cos)(3.4312)+ 1.2439)<1.e-4);
  assert(abs((-(sin+cos))(3.4312)-1.2439)<1.e-4);
  assert(abs((exp[sin])(3.4312)-0.75158)<1.e-4);
  assert(abs((exp[sin+cos])(3.4312)-0.28825)<1.e-4);
  return EXIT_SUCCESS;

}
