/*!
 * \file   include/TFEL/FSAlgorithm/for_each.hxx
 * \brief  This file implements the for_each class.
 * \author Thomas Helfer
 * \date 30/06/2006
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_TFEL_FSALGORITHM_FOR_EACH_HXX
#define LIB_TFEL_FSALGORITHM_FOR_EACH_HXX

#include "TFEL/Config/TFELConfig.hxx"

namespace tfel::fsalgo {

  /*!
   * \class for_each
   * \brief For_each applies the function object f to each element
   * in the range [first, first+N); f's return value, if any, is
   * ignored. Applications are performed in forward order, i.e. from
   * first to last. The function object is passed by reference: its
   * state after the last application is available to the caller.
   * \tparam N: number of elements to which f will be applied
   *
   * This documentation is mostly inspired from:
   * http://www.sgi.com/tech/stl/for_each.html
   *
   * \see for_each.cxx for some elementary tests.
   *
   * \author Thomas Helfer
   * \date 30/06/2006
   */
  template <unsigned int N>
  struct for_each {
    /*!
     * \tparam InputIterator: input iterator
     * \tparam UnaryFunction: unary function which is applied to the elements
     * \param[in] p: iterator to the first element
     * \param[in,out] f: function applied to each element
     *
     * \pre
     * - InputIterator is a model of Input Iterator
     * - UnaryFunction is a model of Unary Function
     * - UnaryFunction does not apply any non-constant operation through its
     * argument.
     * - InputIterator's value type is convertible to UnaryFunction's argument
     * type.
     *
     * \author Thomas Helfer
     * \date 30/06/2006
     */
    template <typename InputIterator, typename UnaryFunction>
    static void exe(InputIterator p, UnaryFunction& f) {
      if constexpr (N >= 1) {
        f(*p);
        for_each<N - 1>::exe(++p, f);
      } else {
        static_cast<void>(p);
        static_cast<void>(f);
      }
    }
  };

}  // end of namespace tfel::fsalgo

#endif /* LIB_TFEL_FSALGORITHM_FOR_EACH_HXX */
