/*!
 * \file   include/TFEL/Math/Composite/CompositeConcept.hxx
 * \brief  
 * 
 * \author Helfer Thomas
 * \date   09 mar 2007
 * \copyright Copyright (C) 2006-present CEA, EDF R&D. All rights 
 * reserved. 
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef _LIB_TFEL_COMPOSITECONCEPT_HXX_
#define _LIB_TFEL_COMPOSITECONCEPT_HXX_ 

#include"TFEL/Metaprogramming/StaticAssert.hxx"
#include"TFEL/Metaprogramming/IsSubClassOf.hxx"
#include"TFEL/Metaprogramming/TypeList.hxx"
#include"TFEL/Metaprogramming/EnableIf.hxx"
#include"TFEL/TypeTraits/IsTemporary.hxx"

#include"TFEL/Math/Forward/CompositeConcept.hxx"

namespace tfel{

  namespace math{

    template<typename C>
    struct CompositeTraits
    {
      typedef tfel::meta::TLE Items;
    };

    /*!
     * \class CompositeTag
     * \brief Helper class to characterise composite objects.
     */ 
    struct CompositeTag
    {
      
      /*!
       * \brief  Return the name of the class.
       * \param  void.
       * \return std::string, the name of the class.
       * \see    Name.
       */
      static 
      const std::string
      getName(void);

    }; // end of struct CompositeTag

    template<unsigned short N,
	     typename Items>
    struct IsComponentIndexValid
    {
      static const bool cond = (N<tfel::meta::TLSize<Items>::value);
    };

    template<typename C>
    struct CompositeConcept
    {
      static const bool isTemporary = tfel::typetraits::IsTemporary<C>::cond;
      typedef CompositeTag ConceptTag;
      typedef typename CompositeTraits<C>::Items Items;
      TFEL_STATIC_ASSERT((tfel::meta::IsSubClassOf<Items,tfel::meta::TL>::cond));

      template<unsigned short N>
      class ConstValueType
      {
	typedef typename CompositeTraits<C>::Items Items;
	typedef typename tfel::meta::TLFindNthElt<Items,N>::type NthElt;
      public:
	typedef typename tfel::meta::IF<isTemporary,const NthElt,const NthElt&>::type type;
      };

      template<unsigned short N>
      typename tfel::meta::EnableIf<
	N<tfel::meta::TLSize<Items>::value,
	  typename ConstValueType<N>::type
      >::type
      getComponent(void) const
      {
	return static_cast<const C&>(*this)->template getComponent<N>();
      }

    };

    template<typename T>
    struct CompositeType
    {
      typedef T type;
    };

  } // end of namespace math

} // end of namespace tfel  

#include"TFEL/Math/Composite/CompositeConceptOperations.ixx"

#endif /* _LIB_TFEL_COMPOSITECONCEPT_HXX */

