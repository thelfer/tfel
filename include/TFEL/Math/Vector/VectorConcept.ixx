/*!
 * \file   include/TFEL/Math/Vector/VectorConcept.ixx
 * \author Helfer Thomas
 * \copyright Copyright (C) 2006-present CEA, EDF R&D. All rights 
 * reserved. 
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef _VECTOR_CONCEPT_IMPL_
#define _VECTOR_CONCEPT_IMPL_ 1

namespace tfel{

  namespace math{
    
    template<class T>
    typename VectorConcept<T>::ValueType
    VectorConcept<T>::operator()(const typename VectorTraits<T>::IndexType i) const
    {
      return static_cast<const T&>(*this).operator()(i);
    } // end of VectorConcept<T>::operator()

    template<class T>
    typename VectorConcept<T>::ValueType
    VectorConcept<T>::operator[](const typename VectorTraits<T>::IndexType i) const
    {
      return static_cast<const T&>(*this).operator()(i);
    } // end of VectorConcept<T>::operator()
    
  } // end of namespace math

} // end of namespace tfel

#endif /* _VECTOR_CONCEPT_IMPL_ */
