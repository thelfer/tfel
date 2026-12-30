/*!
 * \file   include/TFEL/Math/Composite/CompositeScalarExpr.hxx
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

#ifndef _LIB_TFEL_COMPOSITESCALAREXPR_HXX_
#define _LIB_TFEL_COMPOSITESCALAREXPR_HXX_ 

#include"TFEL/Metaprogramming/StaticAssert.hxx"
#include"TFEL/Metaprogramming/Implements.hxx"
#include"TFEL/Metaprogramming/TypeList.hxx"

namespace tfel{

  namespace math{

    namespace internals{
      
      template<typename ItemsA,typename B,typename Op>
      class CompositeScalarItems;

      template<typename B,typename Op>
      class CompositeScalarItems<tfel::meta::TLE,B,Op>
      {
      public:
	typedef tfel::meta::TLE type;
      };

      template<typename ItemsA,typename B,typename Op>
      class CompositeScalarItems
      {
	typedef typename ComputeBinaryResult<typename ItemsA::Current,
					     B,
					     Op>::Handle Handle;
	typedef typename CompositeScalarItems<typename ItemsA::Next,
					      B,
					      Op>::type Next;
      public:
	typedef tfel::meta::TLNode<Handle,Next> type;
      };

    } // end of namespace internals

    template<typename A,typename B,typename Op>
    class CompositeScalarExpr
    {
      TFEL_STATIC_ASSERT((tfel::meta::Implements<A,CompositeConcept>::cond));
      TFEL_STATIC_ASSERT((tfel::typetraits::IsScalar<B>::cond));

      typedef typename A::Items ItemsA;
      static const unsigned int ItemsASize = tfel::meta::TLSize<ItemsA>::value;
      
      static const bool IsATemporary = tfel::typetraits::IsTemporary<A>::cond;

      typename tfel::meta::IF<IsATemporary,const A,const A&>::type a;
      const B b;

      CompositeScalarExpr();

    public:

      typedef typename 
      tfel::math::internals::CompositeScalarItems<ItemsA,B,Op>::type Items;

    protected:

      typedef const A first_arg;
      typedef const B second_arg;

      TFEL_MATH_INLINE
      CompositeScalarExpr(const A& l, const B& r)
	: a(l), b(r)
      {}

      template<unsigned short N>
      TFEL_MATH_INLINE2
      const typename tfel::meta::EnableIf<
	(N<tfel::meta::TLSize<Items>::value),
	  typename tfel::meta::TLFindNthElt<Items,N>::type
      >::type
      getComponent(void) const
      {
	return Op::apply(a.template getComponent<N>(),b);
      }

    }; // end of CompositeScalarExpr

  } // end of namespace math

} // end of namespace tfel  
  

#endif /* _LIB_TFEL_COMPOSITESCALAREXPR_HXX */

