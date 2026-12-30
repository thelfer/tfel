/*!
 * \file   src/Math/ArrayTag.cxx
 * 
 * \brief    
 * \author Helfer Thomas
 * \date   09 Mar 2007
 * \copyright Copyright (C) 2006-present CEA, EDF R&D. All rights 
 * reserved. 
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include<string>
#include"TFEL/Math/Array/ArrayConcept.hxx"

namespace tfel{

  namespace math{

    std::string 
    ArrayTag::getName(void)
    {
      return std::string("ArrayTag");
    } // end of getName()
    
  } // end of namespace math

} // end of namespace tfel
