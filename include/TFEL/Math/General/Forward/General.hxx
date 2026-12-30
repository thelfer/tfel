/*! 
 * \file  include/TFEL/Math/General/Forward/General.hxx
 * \brief
 * \author Helfer Thomas
 * \brief 12 janv. 2012
 * \copyright Copyright (C) 2006-present CEA, EDF R&D. All rights 
 * reserved. 
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef _LIB_TFEL_MATH_GENERAL_FORWARD_GENERAL_H_
#define _LIB_TFEL_MATH_GENERAL_FORWARD_GENERAL_H_ 

namespace tfel
{

  namespace math
  {

    template<typename A>
    class NegObjectRandomAccessConstIterator;						    

    template<typename A,typename Fct>
    class FctObjectRandomAccessConstIterator;						    

    template<typename A,
	     typename B,
	     typename Op>
    class ScalarObjectRandomAccessConstIterator;

    template<typename A,
	     typename B,
	     typename Op>
    class ObjectScalarRandomAccessConstIterator;

    template<typename A,typename B,typename Op>
    class ObjectObjectRandomAccessConstIterator;

  } // end of namespace math
  
} // end of namespace tfel


#endif /* _LIB_TFEL_MATH_GENERAL_FORWARD_GENERAL_H */

