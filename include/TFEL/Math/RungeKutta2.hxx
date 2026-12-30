/*!
 * \file   include/TFEL/Math/RungeKutta2.hxx
 * 
 * \brief    
 * \author Helfer Thomas
 * \date   01 Sep 2006
 * \copyright Copyright (C) 2006-present CEA, EDF R&D. All rights 
 * reserved. 
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef _LIB_TFEL_RUNGEKUTTA2_H_
#define _LIB_TFEL_RUNGEKUTTA2_H_ 

namespace tfel{
  
  namespace math{

    template<unsigned int N,typename T,typename Func>
    class RungeKutta2;

  } // end of namespace math

} // end of namespace tfel

#include"TFEL/Math/RungeKutta/RungeKutta2.ixx"

#endif /* _LIB_TFEL_RUNGEKUTTA2_H */

