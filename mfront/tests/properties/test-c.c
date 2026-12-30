/*! 
 * \file   test-c
 * \author Helfer Thomas
 * \date 16/01/2010
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of theses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifdef NDEBUG
#undef NDEBUG
#endif /* NDEBUG */

#include<math.h>
#include<stdio.h>
#include<stdlib.h>
#include<assert.h>

#include"ErrnoHandlingCheck.hxx"
#include"PoissonRatioTest.hxx"
#include"NumericTypeTest_Float.hxx"
#include"NumericTypeTest_LongDouble.hxx"
#include"VanadiumAlloy_YoungModulus_SRMA.hxx"
#include"VanadiumAlloy_PoissonRatio_SRMA.hxx"
#include"VanadiumAlloy_ThermalExpansion_SRMA.hxx"
#include"VanadiumAlloy_ThermalConductivity_SRMA.hxx"
#include"VanadiumAlloy_SpecificHeat_SRMA.hxx"

int main(void){
  // check if material properties are correctly evaluated
  const double T = 900.;
  const double y = 127.8e9 * (1.-7.825e-5*(T-293.15));
  const double n = 0.3272  * (1.-3.056e-5*(T-293.15));
  assert(fabs(VanadiumAlloy_YoungModulus_SRMA(900.)-y)<1.e-14*y);
  assert(fabs(VanadiumAlloy_PoissonRatio_SRMA(900.)-n)<1.e-14*n);
  // material property without input, exported by the library
  assert(fabs(PoissonRatioTest()-0.39991)<1.e-14);
  // material properties using the numeric type given by the `@NumericType`
  // keyword
  // (1/300+sqrt(300))/2+exp(-300/1024)+1/3
  const double z = 9.74129949209778;
  float (*pf)(float) = NumericTypeTest_Float;
  long double (*pld)(long double) = NumericTypeTest_LongDouble;
  assert(fabs(pf(300)-z)<1.e-6*z);
  assert(fabs((double)(pld(300))-z)<1.e-14*z);
  // check for errno value
  assert(isnan(ErrnoHandlingCheck(2)));
  assert(!isnan(ErrnoHandlingCheck(0)));
  assert(isnan(ErrnoHandlingCheck(-2)));
  return EXIT_SUCCESS;
}
