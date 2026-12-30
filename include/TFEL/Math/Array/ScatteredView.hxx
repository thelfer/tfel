/*!
 * \file  include/TFEL/Math/Array/ScatteredView.hxx
 * \brief
 * \author Thomas Helfer
 * \date 24/12/2025
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_TFEL_MATH_ARRAY_SCATTEREDVIEW_HXX
#define LIB_TFEL_MATH_ARRAY_SCATTEREDVIEW_HXX

#include <span>
#include <array>
#include <utility>
#include <type_traits>
#include <initializer_list>
#include "TFEL/Metaprogramming/InvalidType.hxx"
#include "TFEL/TypeTraits/IsAssignableTo.hxx"
#include "TFEL/Math/Forward/qt.hxx"
#include "TFEL/Math/General/MathObjectTraits.hxx"
#include "TFEL/Math/General/ConceptRebind.hxx"
#include "TFEL/Math/ExpressionTemplates/Expr.hxx"
#include "TFEL/Math/Array/IndexingPolicies.hxx"
#include "TFEL/Math/Array/MultipleIndicesFunctors.hxx"
#include "TFEL/Math/Array/ConstFixedSizeArrayBase.hxx"
#include "TFEL/Math/Array/ConstRuntimeArrayBase.hxx"
#include "TFEL/Math/Array/View.hxx"

namespace tfel::math {

  //
  template <typename MathObjectType>
  concept MappableMutableMathObjectUsingScatteredViewConcept =
      MathObjectConcept<MathObjectType> &&
      MathObjectType::indexing_policy::hasFixedSizes;

  template <typename MathObjectType>
  concept MappableImmutableMathObjectUsingScatteredViewConcept =
      std::is_const_v<MathObjectType> &&
      MathObjectConcept<std::remove_cv_t<MathObjectType>> &&
      MathObjectType::indexing_policy::hasFixedSizes;

  template <typename MathObjectType>
  concept MappableMathObjectUsingScatteredViewConcept =
      MappableMutableMathObjectUsingScatteredViewConcept<MathObjectType> ||
      MappableImmutableMathObjectUsingScatteredViewConcept<MathObjectType>;

  /*!
   * \brief access policy storing one pointer per component of the mapped
   * object
   * \note the index returned by the indexing policy is the position of the
   * pointer, so that the indexing policy must be contiguous.
   */
  template <MappableMathObjectUsingScatteredViewConcept MappedType,
            typename IndexingPolicyType>
  struct ScatteredAccessPolicy {
    //
    static inline constexpr auto N = [] {
      typename MappedType::indexing_policy p;
      return p.size();
    }();
    //
    static_assert(getUnderlyingArrayMinimalSize<IndexingPolicyType>() == N,
                  "the indexing policy of a scattered view must be contiguous, "
                  "as one pointer is stored per component");
    //! \brief default constructor
    explicit TFEL_HOST_DEVICE constexpr ScatteredAccessPolicy(
        const std::array<ViewDataPointerType<MappedType>, N>& p) noexcept
        : ptrs([&p] {
            return [&p]<std::size_t... Is>(
                std::integer_sequence<std::size_t, Is...>) {
              return std::array<ViewDataPointerType<MappedType>, N>{p[Is]...};
            }
            (std::make_index_sequence<N>());
          }()) {}
    //! \brief default constructor
    explicit TFEL_HOST_DEVICE constexpr ScatteredAccessPolicy(
        const std::span<const ViewDataPointerType<MappedType>, N>& p) noexcept
        : ptrs([&p] {
            return [&p]<std::size_t... Is>(
                std::integer_sequence<std::size_t, Is...>) {
              return std::array<ViewDataPointerType<MappedType>, N>{p[Is]...};
            }
            (std::make_index_sequence<N>());
          }()) {}
    //! \brief copy constructor
    constexpr ScatteredAccessPolicy(const ScatteredAccessPolicy&) noexcept =
        default;
    //! \brief move constructor
    constexpr ScatteredAccessPolicy(ScatteredAccessPolicy&&) noexcept = default;

   protected:
    [[nodiscard]] TFEL_HOST_DEVICE constexpr auto& getValue(
        const typename IndexingPolicyType::size_type i) noexcept {
      return *(this->ptrs[i]);
    }
    [[nodiscard]] TFEL_HOST_DEVICE constexpr const auto& getValue(
        const typename IndexingPolicyType::size_type i) const noexcept {
      return *(this->ptrs[i]);
    }
    //! \brief pointer to the memory buffer
    std::array<ViewDataPointerType<MappedType>, N> ptrs;
  };

  // forward declaration
  template <MappableMathObjectUsingScatteredViewConcept MappedType,
            typename IndexingPolicyType,
            typename AccessPolicy>
  struct AccessPolicyBasedView;

  /*!
   * \brief base class of the views based on an access policy. It provides the
   * methods common to all arrays, as for the `View` class.
   * \note the compatibility layer with the standard library is not provided, as
   * the components of the mapped object are not stored contiguously
   */
  template <typename MappedType,
            typename IndexingPolicyType,
            typename AccessPolicy>
  using selectAccessPolicyBasedViewBase = std::conditional_t<
      std::is_const_v<MappedType>,
      ConstArrayCommonMethods<
          AccessPolicyBasedView<MappedType, IndexingPolicyType, AccessPolicy>,
          ViewArrayPolicy<numeric_type<MappedType>, IndexingPolicyType>>,
      MutableArrayCommonMethods<
          AccessPolicyBasedView<MappedType, IndexingPolicyType, AccessPolicy>,
          ViewArrayPolicy<numeric_type<MappedType>, IndexingPolicyType>>>;

  /*!
   * \brief view of an object whose components are not stored contiguously
   * \tparam MappedType: type of the object mapped
   * \tparam IndexingPolicyType: indexing policy used by the view
   * \tparam AccessPolicy: policy giving access to the component
   * associated with an index
   */
  template <MappableMathObjectUsingScatteredViewConcept MappedType,
            typename IndexingPolicyType,
            typename AccessPolicy>
  struct AccessPolicyBasedView
      : ConceptRebind<
            typename ComputeObjectTag<std::remove_cv_t<MappedType>>::type,
            AccessPolicyBasedView<std::remove_cv_t<MappedType>,
                                  IndexingPolicyType,
                                  AccessPolicy>>::type,
        AccessPolicy,
        IndexingPolicyType,
        selectAccessPolicyBasedViewBase<MappedType,
                                        IndexingPolicyType,
                                        AccessPolicy> {
    //! \brief base class providing the methods common to all arrays
    using CommonMethods = selectAccessPolicyBasedViewBase<MappedType,
                                                          IndexingPolicyType,
                                                          AccessPolicy>;
    //
    static_assert(
        checkIndexingPoliciesCompatiblity<typename MappedType::indexing_policy,
                                          IndexingPolicyType>(),
        "the indexing policy of the view is not compatible with the "
        "indexing policy of the mapped type");
    //
    static inline constexpr auto N = [] {
      IndexingPolicyType p;
      return p.size();
    }();
    //! \brief exposing the array policy
    using array_policy =
        ViewArrayPolicy<numeric_type<MappedType>, IndexingPolicyType>;
    //! \brief exposing the indexing policy
    using indexing_policy = IndexingPolicyType;
    //
    using size_type = typename IndexingPolicyType::size_type;
    //
    static constexpr bool is_const = std::is_const_v<MappedType>;
    //
    static constexpr auto hasFixedSizes = IndexingPolicyType::hasFixedSizes;
    //! \brief a simple alias
    using data_pointer_type = ViewDataPointerType<MappedType>;
    //! \brief a simple alias
    using const_data_pointer_type = ViewConstDataPointerType<MappedType>;
    //
    using AccessPolicy::AccessPolicy;
    //! \brief copy constructor
    constexpr AccessPolicyBasedView(const AccessPolicyBasedView&) noexcept =
        default;
    //! \brief move constructor
    constexpr AccessPolicyBasedView(AccessPolicyBasedView&&) noexcept = default;
    //! \return the current indexing policy
    constexpr const auto& getIndexingPolicy() const {
      return static_cast<const IndexingPolicyType&>(*this);
    }

    // exposing the access to the values, used by the base class
    using AccessPolicy::getValue;
    // exposing the access operators of the base class
    using CommonMethods::operator[];
    using CommonMethods::operator();

    //! \brief assignement operator
    TFEL_HOST_DEVICE constexpr AccessPolicyBasedView& operator=(
        const AccessPolicyBasedView& src) noexcept {
      static_assert(!is_const, "invalid constructor call");
      //       checkIndexingPoliciesRuntimeCompatiblity(this->getIndexingPolicy(),
      //                                                src.getIndexingPolicy());
      this->assign(src);
      return *this;
    }  // end of operator =

    /*!
     * \brief assign values from an initializer list
     * \param[in] values: values to be assigned
     * \note the assignement operators of the base class are not exposed by a
     * using declaration, as `v = {}` would then select the implicit assignement
     * operator of the base class, which has no effect.
     */
    template <typename ValueType>
    TFEL_HOST_DEVICE constexpr AccessPolicyBasedView& operator=(
        const std::initializer_list<ValueType>& values) noexcept
        requires((!is_const) &&
                 (isAssignableTo<ValueType, numeric_type<MappedType>>())) {
      return CommonMethods::operator=(values);
    }

    /*!
     * \brief assign values values from an other array
     * \param[in] src: array to be assigned
     */
    template <typename OtherArray>
    TFEL_HOST_DEVICE constexpr AccessPolicyBasedView&
    operator=(const OtherArray& src) requires(
        isAssignableTo<OtherArray, MappedType>()) {
      static_assert(!is_const, "invalid call");
      //             checkIndexingPoliciesRuntimeCompatiblity(this->getIndexingPolicy(),
      //              src.getIndexingPolicy());
      this->assign(src);
      return *this;
    }
    //
    template <typename OtherArray>
    TFEL_HOST_DEVICE constexpr AccessPolicyBasedView&
    operator+=(const OtherArray& src) requires(
        isAssignableTo<OtherArray, MappedType>()) {
      static_assert(!is_const, "invalid call");
      //            checkIndexingPoliciesRuntimeCompatiblity(this->getIndexingPolicy(),
      //                                                     src.getIndexingPolicy());
      this->addAndAssign(src);
      return *this;
    }
    //
    template <typename OtherArray>
    TFEL_HOST_DEVICE constexpr AccessPolicyBasedView&
    operator-=(const OtherArray& src) requires(
        isAssignableTo<OtherArray, MappedType>()) {
      static_assert(!is_const, "invalid call");
      //            checkIndexingPoliciesRuntimeCompatiblity(this->getIndexingPolicy(),
      //                                                     src.getIndexingPolicy());
      this->substractAndAssign(src);
      return *this;
    }
    //
    template <typename ValueType2>
    TFEL_HOST_DEVICE constexpr AccessPolicyBasedView&
    operator*=(const ValueType2& s) noexcept requires(
        isAssignableTo<
            BinaryOperationResult<ValueType2, numeric_type<MappedType>, OpMult>,
            numeric_type<MappedType>>()) {
      static_assert(!is_const, "invalid call");
      CommonMethods::multiplyByScalar(s);
      return *this;
    }  // end of operator*=
       //
    template <typename ValueType2>
    TFEL_HOST_DEVICE constexpr AccessPolicyBasedView&
    operator/=(const ValueType2& s) noexcept requires(
        isAssignableTo<
            BinaryOperationResult<numeric_type<MappedType>, ValueType2, OpDiv>,
            numeric_type<MappedType>>()) {
      static_assert(!is_const, "invalid call");
      using base = base_type<numeric_type<MappedType>>;
      if constexpr (std::is_integral_v<base>) {
        // the reciprocal of an integer is zero in general
        CommonMethods::divideByScalar(s);
      } else {
        CommonMethods::multiplyByScalar(base{1} / s);
      }
      return *this;
    }  // end of operator/=

    //! \brief destructor
    ~AccessPolicyBasedView() noexcept = default;

    /*!
     * \brief apply a multi-indices functor
     * \param[in] f: functor
     */
    template <typename FunctorType>
    TFEL_HOST_DEVICE constexpr void iterate(const FunctorType& f) const {
      const auto g = [](size_type i) constexpr {
        IndexingPolicyType p;
        return p.size(i);
      };
      if constexpr (IndexingPolicyType::unRollLoop) {
        IterateOverMultipleIndices<size_type, 0, IndexingPolicyType::arity,
                                   true>::exe(f, g);
      } else {
        IterateOverMultipleIndices<size_type, 0, IndexingPolicyType::arity,
                                   false>::exe(f, g);
      }
    }  // end of iterate
  };   // end of struct AccessPolicyBasedView

  //! \brief view storing one pointer per component of the mapped object
  template <MappableMathObjectUsingScatteredViewConcept MappedType,
            typename IndexingPolicyType = typename MappedType::indexing_policy>
  using ScatteredView = AccessPolicyBasedView<
      MappedType,
      IndexingPolicyType,
      ScatteredAccessPolicy<MappedType, IndexingPolicyType>>;

  template <MappableMutableMathObjectUsingScatteredViewConcept MappedType,
            typename IndexingPolicyType =
                typename std::remove_cv_t<MappedType>::indexing_policy>
  using ConstScatteredView =
      ScatteredView<const std::remove_cv_t<MappedType>, IndexingPolicyType>;

  /*!
   * \brief partial specialisation of the `MathObjectTraits` for const views
   * \tparam MappedType: mapped type
   */
  template <MappableMathObjectUsingScatteredViewConcept MappedType,
            typename IndexingPolicyType,
            typename AccessPolicy>
  struct MathObjectTraits<
      AccessPolicyBasedView<MappedType, IndexingPolicyType, AccessPolicy>>
      : public MathObjectTraits<std::remove_cv_t<MappedType>> {
  };  // end of struct MathObjectTraits

  /*!
   * \brief partial specialisation of the `ResultOfEvaluation` class for
   * views.
   * \tparam MappedType: mapped type
   */
  template <MappableMathObjectUsingScatteredViewConcept MappedType,
            typename IndexingPolicyType,
            typename AccessPolicy>
  struct ResultOfEvaluation<
      AccessPolicyBasedView<MappedType, IndexingPolicyType, AccessPolicy>> {
    //! \brief result of the metafunction
    using type = std::remove_cv_t<MappedType>;
  };  // end of struct ResultOfEvaluation

  /*!
   * \brief return a scattered view from a list of pointers
   * \tparam MappedType: object mapped
   * \param[in] ptrs: pointers to the components of the mapped object
   */
  template <MappableMutableMathObjectUsingScatteredViewConcept MappedType,
            typename IndexingPolicyType = typename MappedType::indexing_policy>
  TFEL_HOST_DEVICE constexpr ScatteredView<MappedType, IndexingPolicyType>
  map_scattered(std::span<const ViewDataPointerType<MappedType>,
                          indexing_policy_size<IndexingPolicyType>> ptrs)  //
      requires((!std::is_const_v<MappedType>)&&(
          std::remove_cv_t<MappedType>::hasFixedSizes)) {
    return ScatteredView<MappedType, IndexingPolicyType>{ptrs};
  }  // end of map_scattered

  /*!
   * \brief return an immutable scattered view from a list of pointers
   * \tparam MappedType: object mapped
   * \param[in] ptrs: pointers to the components of the mapped object
   */
  template <MappableImmutableMathObjectUsingScatteredViewConcept MappedType,
            typename IndexingPolicyType =
                typename std::remove_cv_t<MappedType>::indexing_policy>
  TFEL_HOST_DEVICE constexpr ScatteredView<MappedType, IndexingPolicyType>
  map_scattered(
      std::span<const ViewConstDataPointerType<std::remove_cv_t<MappedType>>,
                indexing_policy_size<IndexingPolicyType>> ptrs)  //
      requires((std::remove_cv_t<MappedType>::indexing_policy::hasFixedSizes)) {
    return ScatteredView<MappedType, IndexingPolicyType>{ptrs};
  }  // end of map_scattered

  /*!
   * \brief return a scattered view from a list of pointers
   * \tparam MappedType: object mapped
   * \param[in] ptrs: pointers to the components of the mapped object
   */
  template <MappableMutableMathObjectUsingScatteredViewConcept MappedType,
            typename IndexingPolicyType = typename MappedType::indexing_policy>
  TFEL_HOST_DEVICE constexpr ScatteredView<MappedType, IndexingPolicyType>
  map_scattered(std::array<ViewDataPointerType<MappedType>,
                           indexing_policy_size<IndexingPolicyType>>& ptrs)  //
      requires((!std::is_const_v<MappedType>)&&(
          std::remove_cv_t<MappedType>::hasFixedSizes)) {
    return ScatteredView<MappedType, IndexingPolicyType>{ptrs};
  }  // end of map_scattered

  /*!
   * \brief return an immutable scattered view from a list of pointers
   * \tparam MappedType: object mapped
   * \param[in] ptrs: pointers to the components of the mapped object
   */
  template <MappableImmutableMathObjectUsingScatteredViewConcept MappedType,
            typename IndexingPolicyType =
                typename std::remove_cv_t<MappedType>::indexing_policy>
  TFEL_HOST_DEVICE constexpr ScatteredView<MappedType, IndexingPolicyType>
  map_scattered(
      const std::array<ViewConstDataPointerType<std::remove_cv_t<MappedType>>,
                       indexing_policy_size<IndexingPolicyType>>& ptrs)  //
      requires((std::remove_cv_t<MappedType>::indexing_policy::hasFixedSizes)) {
    return ScatteredView<MappedType, IndexingPolicyType>{ptrs};
  }  // end of map_scattered

  /*!
   * \brief return an immutable scattered view from a list of pointers to
   * read-only components
   * \tparam MappedType: object mapped
   * \param[in] ptrs: pointers to the components of the mapped object
   */
  template <MappableMutableMathObjectUsingScatteredViewConcept MappedType,
            typename IndexingPolicyType = typename MappedType::indexing_policy>
  TFEL_HOST_DEVICE constexpr ScatteredView<const MappedType, IndexingPolicyType>
  map_scattered(
      const std::array<ViewConstDataPointerType<MappedType>,
                       indexing_policy_size<IndexingPolicyType>>& ptrs)  //
      requires((!std::is_const_v<MappedType>)&&(MappedType::hasFixedSizes)) {
    return map_scattered<const MappedType, IndexingPolicyType>(ptrs);
  }  // end of map_scattered

  /*!
   * \brief return an immutable scattered view from a list of pointers to
   * read-only components
   * \tparam MappedType: object mapped
   * \param[in] ptrs: pointers to the components of the mapped object
   * \note the type of the pointers is deduced, so that this overload is not
   * considered for pointers to mutable components
   */
  template <MappableMutableMathObjectUsingScatteredViewConcept MappedType,
            typename IndexingPolicyType = typename MappedType::indexing_policy,
            typename PointerType>
  TFEL_HOST_DEVICE constexpr ScatteredView<const MappedType, IndexingPolicyType>
  map_scattered(
      std::span<PointerType, indexing_policy_size<IndexingPolicyType>> ptrs)  //
      requires((!std::is_const_v<MappedType>)&&(MappedType::hasFixedSizes) &&
               (std::is_same_v<std::remove_cv_t<PointerType>,
                               ViewConstDataPointerType<MappedType>>)) {
    return map_scattered<const MappedType, IndexingPolicyType>(
        std::span<const ViewConstDataPointerType<MappedType>,
                  indexing_policy_size<IndexingPolicyType>>{ptrs});
  }  // end of map_scattered

  /*!
   * \brief return a scattered view from a list of pointers
   * \tparam MappedType: object mapped
   * \param[in] ptrs: pointers to the components of the mapped object
   * \deprecated use `map_scattered`
   */
  template <MappableMutableMathObjectUsingScatteredViewConcept MappedType,
            typename IndexingPolicyType = typename MappedType::indexing_policy>
  [[deprecated("use map_scattered")]] TFEL_HOST_DEVICE constexpr ScatteredView<
      MappedType,
      IndexingPolicyType>
  map(std::span<const ViewDataPointerType<MappedType>,
                indexing_policy_size<IndexingPolicyType>> ptrs)  //
      requires((!std::is_const_v<MappedType>)&&(
          std::remove_cv_t<MappedType>::hasFixedSizes)) {
    return map_scattered<MappedType, IndexingPolicyType>(ptrs);
  }  // end of map

  /*!
   * \brief return an immutable scattered view from a list of pointers
   * \tparam MappedType: object mapped
   * \param[in] ptrs: pointers to the components of the mapped object
   * \deprecated use `map_scattered`
   */
  template <MappableImmutableMathObjectUsingScatteredViewConcept MappedType,
            typename IndexingPolicyType =
                typename std::remove_cv_t<MappedType>::indexing_policy>
  [[deprecated("use map_scattered")]] TFEL_HOST_DEVICE constexpr ScatteredView<
      MappedType,
      IndexingPolicyType>
  map(std::span<const ViewConstDataPointerType<std::remove_cv_t<MappedType>>,
                indexing_policy_size<IndexingPolicyType>> ptrs)  //
      requires((std::remove_cv_t<MappedType>::indexing_policy::hasFixedSizes)) {
    return map_scattered<MappedType, IndexingPolicyType>(ptrs);
  }  // end of map

  /*!
   * \brief return a scattered view from a list of pointers
   * \tparam MappedType: object mapped
   * \param[in] ptrs: pointers to the components of the mapped object
   * \deprecated use `map_scattered`
   */
  template <MappableMutableMathObjectUsingScatteredViewConcept MappedType,
            typename IndexingPolicyType = typename MappedType::indexing_policy>
  [[deprecated("use map_scattered")]] TFEL_HOST_DEVICE constexpr ScatteredView<
      MappedType,
      IndexingPolicyType>
  map(std::array<ViewDataPointerType<MappedType>,
                 indexing_policy_size<IndexingPolicyType>>& ptrs)  //
      requires((!std::is_const_v<MappedType>)&&(
          std::remove_cv_t<MappedType>::hasFixedSizes)) {
    return map_scattered<MappedType, IndexingPolicyType>(ptrs);
  }  // end of map

  /*!
   * \brief return an immutable scattered view from a list of pointers
   * \tparam MappedType: object mapped
   * \param[in] ptrs: pointers to the components of the mapped object
   * \deprecated use `map_scattered`
   */
  template <MappableImmutableMathObjectUsingScatteredViewConcept MappedType,
            typename IndexingPolicyType =
                typename std::remove_cv_t<MappedType>::indexing_policy>
  [[deprecated("use map_scattered")]] TFEL_HOST_DEVICE constexpr ScatteredView<
      MappedType,
      IndexingPolicyType>
  map(const std::array<ViewConstDataPointerType<std::remove_cv_t<MappedType>>,
                       indexing_policy_size<IndexingPolicyType>>& ptrs)  //
      requires((std::remove_cv_t<MappedType>::indexing_policy::hasFixedSizes)) {
    return map_scattered<MappedType, IndexingPolicyType>(ptrs);
  }  // end of map

  /*!
   * \brief former name of `ScatteredView`
   * \deprecated use `ScatteredView`
   */
  template <MappableMathObjectUsingScatteredViewConcept MappedType,
            typename IndexingPolicyType = typename MappedType::indexing_policy>
  using CoalescedView [[deprecated("use ScatteredView")]] =
      ScatteredView<MappedType, IndexingPolicyType>;

  /*!
   * \brief former name of `ConstScatteredView`
   * \deprecated use `ConstScatteredView`
   */
  template <MappableMutableMathObjectUsingScatteredViewConcept MappedType,
            typename IndexingPolicyType =
                typename std::remove_cv_t<MappedType>::indexing_policy>
  using ConstCoalescedView [[deprecated("use ConstScatteredView")]] =
      ConstScatteredView<MappedType, IndexingPolicyType>;

  // The former names of the concepts are not marked with the `[[deprecated]]`
  // attribute, which gcc 12, clang 17, nvcc 13.0 and nvc++ 25.11 reject on the
  // definition of a concept.

  //! \deprecated use `MappableMutableMathObjectUsingScatteredViewConcept`
  template <typename MathObjectType>
  concept MappableMutableMathObjectUsingCoalescedViewConcept =
      MappableMutableMathObjectUsingScatteredViewConcept<MathObjectType>;

  //! \deprecated use `MappableImmutableMathObjectUsingScatteredViewConcept`
  template <typename MathObjectType>
  concept MappableImmutableMathObjectUsingCoalescedViewConcept =
      MappableImmutableMathObjectUsingScatteredViewConcept<MathObjectType>;

  //! \deprecated use `MappableMathObjectUsingScatteredViewConcept`
  template <typename MathObjectType>
  concept MappableMathObjectUsingCoalescedViewConcept =
      MappableMathObjectUsingScatteredViewConcept<MathObjectType>;

}  // end of namespace tfel::math

namespace tfel::typetraits {

  /*!
   * \brief generic partial specialisation for a view.
   * \tparam MathObject: object used to create the view to be assigned.
   * \tparam MathObject2: math object that will be assigned.
   */
  template <tfel::math::MappableMathObjectUsingScatteredViewConcept MathObject,
            typename IndexingPolicyType,
            typename AccessPolicy,
            typename MathObject2>
  struct IsAssignableTo<tfel::math::AccessPolicyBasedView<MathObject,
                                                          IndexingPolicyType,
                                                          AccessPolicy>,
                        MathObject2> {
    //! \brief result
    static constexpr bool cond =
        isAssignableTo<std::remove_cv_t<MathObject>, MathObject2>();
  };  // end of struct IsAssignableTo

  /*!
   * \brief generic partial specialisation for a view.
   * \tparam MathObject: object to be assigned.
   * \tparam MathObject2: math object used to create the view that will be
   * assigned.
   */
  template <typename MathObject,
            tfel::math::MappableMathObjectUsingScatteredViewConcept MathObject2,
            typename IndexingPolicyType2,
            typename AccessPolicy2>
  struct IsAssignableTo<MathObject,
                        tfel::math::AccessPolicyBasedView<MathObject2,
                                                          IndexingPolicyType2,
                                                          AccessPolicy2>> {
    //!
    static constexpr bool is_const = std::is_const_v<MathObject2>;
    //! \brief result
    static constexpr bool cond =
        (!is_const) &&
        isAssignableTo<MathObject, std::remove_cv_t<MathObject2>>();
  };  // end of struct IsAssignableTo

  /*!
   * \brief generic partial specialisation for a view.
   * \tparam MathObject: object to be assigned.
   * \tparam MathObject2: math object used to create the view that will be
   * assigned.
   */
  template <tfel::math::MappableMathObjectUsingScatteredViewConcept MathObject,
            typename IndexingPolicyType,
            typename AccessPolicy,
            tfel::math::MappableMathObjectUsingScatteredViewConcept MathObject2,
            typename IndexingPolicyType2,
            typename AccessPolicy2>
  struct IsAssignableTo<tfel::math::AccessPolicyBasedView<MathObject,
                                                          IndexingPolicyType,
                                                          AccessPolicy>,
                        tfel::math::AccessPolicyBasedView<MathObject2,
                                                          IndexingPolicyType2,
                                                          AccessPolicy2>> {
    //!
    static constexpr bool is_const = std::is_const_v<MathObject2>;
    //! \brief result
    static constexpr bool cond =
        ((!is_const) &&
         (tfel::math::checkIndexingPoliciesCompatiblity<
             IndexingPolicyType,
             IndexingPolicyType2>()) &&
         (isAssignableTo<MathObject, std::remove_cv_t<MathObject2>>()));
  };  // end of struct IsAssignableTo

  //! \brief specialisation of IsAssignableTo
  template <typename EvaluationResult,
            typename Operation,
            tfel::math::MappableMathObjectUsingScatteredViewConcept MathObject,
            typename IndexingPolicyType,
            typename AccessPolicy>
  struct IsAssignableTo<tfel::math::Expr<EvaluationResult, Operation>,
                        tfel::math::AccessPolicyBasedView<MathObject,
                                                          IndexingPolicyType,
                                                          AccessPolicy>> {
    //!
    static constexpr bool is_const = std::is_const_v<MathObject>;
    //! \brief result
    static constexpr bool cond =
        (!is_const) &&
        isAssignableTo<EvaluationResult, std::remove_cv_t<MathObject>>();
  };  // end of struct IsAssignableTo

}  // end of namespace tfel::typetraits

#endif /* LIB_TFEL_MATH_ARRAY_SCATTEREDVIEW_HXX */
