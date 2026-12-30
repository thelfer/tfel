/*! 
 * \file  tfel-doc/include/TFEL/Utilities/LaTeXConvertion.hxx
 * \brief
 * \author Helfer Thomas
 * \brief 03 mai 2011
 * \copyright Copyright (C) 2006-present CEA, EDF R&D. All rights 
 * reserved. 
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef _LIB_TFEL_UTILITIES_LATEXCONVERTION_H_
#define _LIB_TFEL_UTILITIES_LATEXCONVERTION_H_ 

#include<string>

namespace tfel
{

  namespace utilities
  {

    struct LaTeXConvertion
    {
      
      static std::string
      capitalize(const std::string&);

    };

  } // end of namespace utilities

} // end of namespace tfel

#endif /* _LIB_TFEL_UTILITIES_LATEXCONVERTION_H */

