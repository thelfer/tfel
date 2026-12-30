/*!
 * \file   include/TFEL/TypeTraits/IsSafelyReinterpretCastableTo.hxx
 * \brief  This file implements the IsSafelyReinterpretCastableTo traits class.
 * \author Helfer Thomas
 * \date   26 Jul 2006
 * \copyright Copyright (C) 2006-present CEA, EDF R&D. All rights 
 * reserved. 
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef _LIB_TFEL_IS_SAFELY_REINTERPRET_CASTABLE_H_
#define _LIB_TFEL_IS_SAFELY_REINTERPRET_CASTABLE_H_ 

namespace tfel{

  namespace typetraits {

    /*!
     * \class IsSafelyReinterpretCastableTo
     * \brief Traits class which says if the expressions:
     *  - reinterpret_cast<B&>(a)
     *  - reinterpret_cast<B*>(p)
     *  - reinterpret_cast<const B&>(a)
     *  - reinterpret_cast<const B* const>(p)
     * shall be considered valid for all object a of type A and for
     * all object of type A*.
     *  
     * \param  A, first type
     * \param  B, second type
     * \return bool cond, true if the above expressions are valid,
     * false otherwise.
     *
     * \author Helfer Thomas
     * \date   28 jun 2006     
     */ 
    template<typename A,typename B>
    struct IsSafelyReinterpretCastableTo;

    /*!
     * Partial specialisation if the two types in argument are valid
     */
    template<typename T>
    struct IsSafelyReinterpretCastableTo<T,T>
    {
      /*!
       *  Result
       */
      static const bool cond = true; 
    }; // end of struct IsSafelyReinterpretCastableTo

  } //end of namespace typetraits

} // end of namespace tfel

#endif /* _LIB_TFEL_IS_SAFELY_REINTERPRET_CASTABLE_H */

