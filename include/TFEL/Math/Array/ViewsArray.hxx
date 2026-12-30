/*!
 * \file   include/TFEL/Math/Array/ViewsArray.hxx
 * \brief
 * \author Thomas Helfer
 * \date 19/05/2021
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_TFEL_MATH_VIEWSARRAY_HXX
#define LIB_TFEL_MATH_VIEWSARRAY_HXX

#include <array>
#include <cstddef>
#include <type_traits>
#include "TFEL/Math/Array/View.hxx"
#include "TFEL/Math/Array/FixedSizeIndexingPolicies.hxx"

namespace tfel::math::internals {

  /*!
   * \brief an helper structure using to define the type of views generate by
   * `ViewsArray`.
   * \tparam is_scalar: boolean stating if the mapped type is a scalar
   * \tparam MappedType: mapped type
   * \tparam ViewIndexingPolicyType: indexing policy used by the view
   * \tparam ViewsPolicyType: policy defining the type of the views
   */
  template <bool is_scalar,
            typename MappedType,
            typename ViewIndexingPolicyType,
            typename ViewsPolicyType>
  struct ViewsArrayBase {
    static_assert(!tfel::math::isScalar<MappedType>());
    //! \brief type of views
    using view_type =
        typename ViewsPolicyType::template view_type<MappedType,
                                                     ViewIndexingPolicyType>;
    //! \brief type of read-only views
    using const_view_type =
        typename ViewsPolicyType::template view_type<const MappedType,
                                                     ViewIndexingPolicyType>;
  };  // end of ViewsArrayBase

  /*!
   * \brief an helper structure using to define the type of views generate by
   * `ViewsArray`.
   * \tparam MappedType: mapped type
   * \tparam ViewIndexingPolicyType: indexing policy used by the view
   * \tparam ViewsPolicyType: policy defining the type of the views
   */
  template <typename MappedType,
            typename ViewIndexingPolicyType,
            typename ViewsPolicyType>
  struct ViewsArrayBase<true,
                        MappedType,
                        ViewIndexingPolicyType,
                        ViewsPolicyType> {
    static_assert(tfel::math::isScalar<MappedType>());
    //! \brief type of views
    using view_type = tfel::math::scalar_view<MappedType>;
    //! \brief type of read-only views
    using const_view_type = tfel::math::scalar_view<const MappedType>;
  };  // end of ViewsArrayBase

  /*!
   * \brief a metafunction returning the default indexing policy for the given
   * mapped type
   * \tparam is_scalar: boolean stating if the mapped type is a scalar
   * \tparam MappedType: mapped type
   */
  template <bool is_scalar, typename MappedType>
  struct ViewsArrayDefaultViewIndexingPolicy {
    static_assert(!tfel::math::isScalar<MappedType>());
    //! \brief default indexing type
    using type = typename MappedType::indexing_policy;
  };  // end of ViewsArrayDefaultViewIndexingPolicy

  /*!
   * \brief a metafunction returning the default indexing policy for the given
   * scalar mapped type
   * \tparam MappedType: mapped type
   */
  template <typename MappedType>
  struct ViewsArrayDefaultViewIndexingPolicy<true, MappedType> {
    static_assert(tfel::math::isScalar<MappedType>());
    //! \brief default indexing type
    using type = tfel::math::ScalarIndexingPolicy<unsigned int>;
  };  // end of ViewsArrayDefaultViewIndexingPolicy

}  // end of namespace tfel::math::internals

namespace tfel::math {

  //! \brief the numeric type used by the mapped type
  template <typename MappedType>
  using ViewsArrayNumericType = std::conditional_t<isScalar<MappedType>(),
                                                   std::remove_cv_t<MappedType>,
                                                   numeric_type<MappedType>>;

  /*!
   * \brief the type of the values stored in the memory area: the base type of
   * the numeric type for quantities, as for views (see `ViewStorageType`)
   */
  template <typename MappedType>
  using ViewsArrayStorageType =
      std::conditional_t<isQuantity<ViewsArrayNumericType<MappedType>>(),
                         base_type<ViewsArrayNumericType<MappedType>>,
                         ViewsArrayNumericType<MappedType>>;

  //! \brief the pointer type used to build the view
  template <typename MappedType>
  using ViewsArrayDataPointerType =
      std::conditional_t<std::is_const_v<MappedType>,
                         const ViewsArrayStorageType<MappedType>*,
                         ViewsArrayStorageType<MappedType>*>;

  /*!
   * \brief policy of the `ViewsArray` class describing objects whose components
   * are stored contiguously
   */
  struct ContiguousViewsArrayPolicy {
    //! \brief type of the views
    template <typename MappedType, typename ViewIndexingPolicyType>
    using view_type = View<MappedType, ViewIndexingPolicyType>;
    //! \brief data describing the storage: pointer to the first component of
    //! the first object
    template <typename MappedType>
    using storage_type = ViewsArrayDataPointerType<MappedType>;
    /*!
     * \return the pointer to the first component of an object
     * \param[in] d: data describing the storage
     * \param[in] o: offset of the object
     */
    template <typename StorageType>
    TFEL_HOST_DEVICE static constexpr auto getPointer(
        const StorageType& d, const std::size_t o) noexcept {
      return d + o;
    }
    /*!
     * \return the view of an object
     * \tparam ViewType: type of the view
     * \param[in] d: data describing the storage
     * \param[in] o: offset of the object
     */
    template <typename ViewType, typename StorageType>
    TFEL_HOST_DEVICE static constexpr ViewType makeView(
        const StorageType& d, const std::size_t o) noexcept {
      return ViewType{d + o};
    }
  };  // end of struct ContiguousViewsArrayPolicy

  //! \brief return the minimal size required to a store the given object
  template <typename MappedType>
  constexpr auto getViewsArrayMinimalStride() {
    if constexpr (isScalar<MappedType>()) {
      return 1;
    } else {
      return getArrayPolicyMinimalDataSize<
          typename std::remove_cv_t<MappedType>::array_policy>();
    }
  }  // end of getViewsArrayMinimalStride

  /*!
   * \brief a structure used to represent an array of views.
   * \tparam MappedType: mapped type
   * \tparam MemoryIndexingPolicyType: indexing policy used to access to the
   * underlying memory area.
   * \tparam ViewIndexingPolicyType: indexing policy used by the views
   * \tparam ViewsPolicyType: policy defining the type of the views, the data
   * describing the storage and how the views are built from those data
   */
  template <typename MappedType,
            typename MemoryIndexingPolicyType,
            typename ViewIndexingPolicyType = typename tfel::math::internals::
                ViewsArrayDefaultViewIndexingPolicy<isScalar<MappedType>(),
                                                    MappedType>::type,
            typename ViewsPolicyType = ContiguousViewsArrayPolicy>
  struct ViewsArray
      : MemoryIndexingPolicyType,
        tfel::math::internals::ViewsArrayBase<isScalar<MappedType>(),
                                              MappedType,
                                              ViewIndexingPolicyType,
                                              ViewsPolicyType> {
    //! \brief boolean stating if views to scalars are considered
    static constexpr bool is_scalar = isScalar<MappedType>();
    //! \brief type of the pointer to the underlying data
    using data_pointer_type = ViewsArrayDataPointerType<MappedType>;
    //! \brief type of the data describing the storage
    using storage_type =
        typename ViewsPolicyType::template storage_type<MappedType>;
    /*!
     * \brief constructor
     * \param[in] d: data describing the storage
     */
    explicit TFEL_HOST_DEVICE constexpr ViewsArray(
        const storage_type& d) noexcept
        : storage(d) {
      static_assert(MemoryIndexingPolicyType::hasFixedSizes, "invalid call");
    }
    /*!
     * \brief constructor from an indexing policy
     * \param[in] d: data describing the storage
     * \param[in] mp: indexing policy
     */
    explicit TFEL_HOST_DEVICE constexpr ViewsArray(
        const storage_type& d, const MemoryIndexingPolicyType& mp) noexcept
        : MemoryIndexingPolicyType(mp), storage(d) {
      static_assert(!MemoryIndexingPolicyType::hasFixedSizes, "invalid call");
    }
    /*!
     * \brief constructor from an indexing policy
     * \param[in] d: data describing the storage
     * \param[in] s: size used to initialize the memory' index policy
     */
    explicit TFEL_HOST_DEVICE constexpr ViewsArray(
        const storage_type& d,
        const typename MemoryIndexingPolicyType::size_type s) noexcept
        : MemoryIndexingPolicyType(s), storage(d) {
      static_assert(!MemoryIndexingPolicyType::hasFixedSizes, "invalid call");
      static_assert(MemoryIndexingPolicyType::arity == 1u, "invalid call");
    }
    /*!
     * \brief constructor from an indexing policy
     * \param[in] d: data describing the storage
     * \param[in] msizes: sizes used to initialize the memory' index policy
     */
    explicit TFEL_HOST_DEVICE constexpr ViewsArray(
        const storage_type& d,
        const std::array<typename MemoryIndexingPolicyType::size_type,
                         MemoryIndexingPolicyType::arity>& msizes) noexcept
        : MemoryIndexingPolicyType(msizes), storage(d) {
      static_assert(!MemoryIndexingPolicyType::hasFixedSizes, "invalid call");
    }
    //! \brief copy constructor
    constexpr ViewsArray(const ViewsArray&) noexcept = default;
    //! \brief move constructor
    constexpr ViewsArray(ViewsArray&&) noexcept = default;
    //! \brief a simple alias
    using ViewsArrayBase =
        tfel::math::internals::ViewsArrayBase<isScalar<MappedType>(),
                                              MappedType,
                                              ViewIndexingPolicyType,
                                              ViewsPolicyType>;
    //! \brief access operator
    TFEL_HOST_DEVICE constexpr typename ViewsArray::view_type operator[](
        const typename MemoryIndexingPolicyType::size_type i) noexcept {
      static_assert(MemoryIndexingPolicyType::arity == 1u, "invalid call");
      static_assert(ViewIndexingPolicyType::hasFixedSizes, "invalid call");
      return this->template makeView<typename ViewsArray::view_type>(
          this->getIndex(i));
    }
    //! \brief access operator
    TFEL_HOST_DEVICE constexpr typename ViewsArray::const_view_type operator[](
        const typename MemoryIndexingPolicyType::size_type i) const noexcept {
      static_assert(MemoryIndexingPolicyType::arity == 1u, "invalid call");
      static_assert(ViewIndexingPolicyType::hasFixedSizes, "invalid call");
      return this->template makeView<typename ViewsArray::const_view_type>(
          this->getIndex(i));
    }
    //! \brief access operator
    template <typename... Indices>
    TFEL_HOST_DEVICE constexpr typename ViewsArray::view_type operator()(
        const Indices... i) noexcept
        requires(ViewIndexingPolicyType::hasFixedSizes) {
      return this->template makeView<typename ViewsArray::view_type>(
          this->getIndex(i...));
    }
    //! \brief access operator
    template <typename... Indices>
    TFEL_HOST_DEVICE constexpr typename ViewsArray::const_view_type operator()(
        const Indices... i) const noexcept
        requires(ViewIndexingPolicyType::hasFixedSizes) {
      return this->template makeView<typename ViewsArray::const_view_type>(
          this->getIndex(i...));
    }
    //! \brief access operator
    constexpr auto operator()(
        const typename MemoryIndexingPolicyType::size_type i,
        const typename ViewIndexingPolicyType::size_type s) noexcept
        requires(!ViewIndexingPolicyType::hasFixedSizes) {
      static_assert(MemoryIndexingPolicyType::arity == 1u, "invalid call");
      static_assert(ViewIndexingPolicyType::arity == 1u, "invalid call");
      const auto p = ViewIndexingPolicyType{s};
      return
          typename ViewsArray::view_type{this->storage + this->getIndex(i), p};
    }
    //! \brief access operator
    constexpr auto operator()(
        const typename MemoryIndexingPolicyType::size_type i,
        const typename ViewIndexingPolicyType::size_type s) const noexcept
        requires(!ViewIndexingPolicyType::hasFixedSizes) {
      static_assert(MemoryIndexingPolicyType::arity == 1u, "invalid call");
      static_assert(ViewIndexingPolicyType::arity == 1u, "invalid call");
      const auto p = ViewIndexingPolicyType{s};
      return typename ViewsArray::const_view_type{
          this->storage + this->getIndex(i), p};
    }
    //! \brief access operator
    constexpr auto operator()(
        const typename MemoryIndexingPolicyType::size_type i,
        const std::array<typename ViewIndexingPolicyType::size_type,
                         ViewIndexingPolicyType::arity>& vsizes) noexcept
        requires(!ViewIndexingPolicyType::hasFixedSizes) {
      static_assert(MemoryIndexingPolicyType::arity == 1u, "invalid call");
      using view_type = typename ViewsArrayBase::view_type;
      const auto p = ViewIndexingPolicyType{vsizes};
      return view_type{this->storage + this->getIndex(i), p};
    }
    //! \brief access operator
    constexpr auto operator()(
        const typename MemoryIndexingPolicyType::size_type i,
        const std::array<typename ViewIndexingPolicyType::size_type,
                         ViewIndexingPolicyType::arity>& vsizes) const noexcept
        requires(!ViewIndexingPolicyType::hasFixedSizes) {
      static_assert(MemoryIndexingPolicyType::arity == 1u, "invalid call");
      using const_view_type = typename ViewsArrayBase::const_view_type;
      const auto p = ViewIndexingPolicyType{vsizes};
      return const_view_type{this->storage + this->getIndex(i), p};
    }
    //! \brief access operator
    constexpr auto operator()(
        const std::array<typename MemoryIndexingPolicyType::size_type,
                         MemoryIndexingPolicyType::arity>& indices,
        const typename ViewIndexingPolicyType::size_type s) noexcept
        requires(!ViewIndexingPolicyType::hasFixedSizes) {
      static_assert(ViewIndexingPolicyType::arity == 1u, "invalid call");
      using view_type = typename ViewsArrayBase::view_type;
      const auto p = ViewIndexingPolicyType{s};
      return view_type{this->storage + this->getIndex(indices), p};
    }
    //! \brief access operator
    constexpr auto operator()(
        const std::array<typename MemoryIndexingPolicyType::size_type,
                         MemoryIndexingPolicyType::arity>& indices,
        const typename ViewIndexingPolicyType::size_type s) const noexcept
        requires(!ViewIndexingPolicyType::hasFixedSizes) {
      static_assert(ViewIndexingPolicyType::arity == 1u, "invalid call");
      using const_view_type = typename ViewsArrayBase::const_view_type;
      const auto p = ViewIndexingPolicyType{s};
      return const_view_type{this->storage + this->getIndex(indices), p};
    }
    //! \brief access operator
    constexpr auto operator()(
        const std::array<typename MemoryIndexingPolicyType::size_type,
                         MemoryIndexingPolicyType::arity>& indices,
        const std::array<typename ViewIndexingPolicyType::size_type,
                         ViewIndexingPolicyType::arity>& vsizes) noexcept
        requires(!ViewIndexingPolicyType::hasFixedSizes) {
      using view_type = typename ViewsArrayBase::view_type;
      const auto p = ViewIndexingPolicyType{vsizes};
      return view_type{this->storage + this->getIndex(indices), p};
    }
    //! \brief access operator
    constexpr auto operator()(
        const std::array<typename MemoryIndexingPolicyType::size_type,
                         MemoryIndexingPolicyType::arity>& indices,
        const std::array<typename ViewIndexingPolicyType::size_type,
                         ViewIndexingPolicyType::arity>& vsizes) const noexcept
        requires(!ViewIndexingPolicyType::hasFixedSizes) {
      using const_view_type = typename ViewsArrayBase::const_view_type;
      const auto p = ViewIndexingPolicyType{vsizes};
      return const_view_type{this->storage + this->getIndex(indices), p};
    }
    // \brief multiplication by a scalar
    template <typename ValueType2>
    TFEL_HOST_DEVICE constexpr ViewsArray&
    operator*=(const ValueType2& s) noexcept requires(
        (isScalar<ValueType2>()) &&
        (isAssignableTo<BinaryOperationResult<MappedType, ValueType2, OpMult>,
                        MappedType>())) {
      static_assert(!std::is_const_v<MappedType>, "invalid call");
      this->applyToEachView([s](auto&& a) { a *= s; });
      return *this;
    }  // end of operator*=
    // \brief division by a scalar
    template <typename ValueType2>
    TFEL_HOST_DEVICE constexpr ViewsArray&
    operator/=(const ValueType2& s) noexcept requires(
        (isScalar<ValueType2>()) &&
        (isAssignableTo<BinaryOperationResult<MappedType, ValueType2, OpDiv>,
                        MappedType>())) {
      static_assert(!std::is_const_v<MappedType>, "invalid call");
      using base = base_type<numeric_type<MappedType>>;
      if constexpr (std::is_integral_v<base>) {
        // the reciprocal of an integer is zero in general
        this->applyToEachView([s](auto&& a) { a /= s; });
        return *this;
      } else {
        return this->operator*=(base{1} / s);
      }
    }  // end of operator/=
    //! \brief destructor
    ~ViewsArray() noexcept = default;

   private:
    /*!
     * \brief build a view
     * \tparam ViewType: type of the view
     * \param[in] o: offset of the object
     */
    template <typename ViewType>
    TFEL_HOST_DEVICE constexpr ViewType makeView(
        const std::size_t o) const noexcept {
      if constexpr (is_scalar) {
        return ViewType(*(ViewsPolicyType::getPointer(this->storage, o)));
      } else {
        return ViewsPolicyType::template makeView<ViewType>(this->storage, o);
      }
    }  // end of makeView
    /*!
     * \brief apply an operation to each view
     * \param[in] op: operation
     */
    template <typename Operation>
    TFEL_HOST_DEVICE constexpr void applyToEachView(
        const Operation& op) noexcept {
      const auto f = makeMultiIndicesUnaryOperatorFunctor(op, *this);
      auto g = [p = static_cast<MemoryIndexingPolicyType>(*this)](
                   const typename ViewsArray::size_type i) {
        return p.size(i);
      };
      if constexpr (MemoryIndexingPolicyType::unRollLoop) {
        IterateOverMultipleIndices<typename ViewsArray::size_type, 0,
                                   MemoryIndexingPolicyType::arity,
                                   true>::exe(f, g);
      } else {
        IterateOverMultipleIndices<typename ViewsArray::size_type, 0,
                                   MemoryIndexingPolicyType::arity,
                                   false>::exe(f, g);
      }
    }  // end of applyToEachView
    //! \brief data describing the memory area from which views are taken
    const storage_type storage;
  };  // end of struct ViewsArray

  template <typename MappedType,
            typename SizeType,
            SizeType N,
            SizeType Stride = getViewsArrayMinimalStride<MappedType>()>
  struct ViewsFixedSizeVectorIndexingPolicy
      : FixedSizeVectorIndexingPolicy<SizeType, N, Stride> {
    static_assert(Stride >= getViewsArrayMinimalStride<MappedType>(),
                  "invalid stride");
  };  // end of struct ViewsFixedSizeVectorIndexingPolicy

  template <typename MappedType,
            typename SizeType,
            SizeType N,
            SizeType Stride = getViewsArrayMinimalStride<MappedType>()>
  using ViewsFixedSizeVector = ViewsArray<
      MappedType,
      ViewsFixedSizeVectorIndexingPolicy<MappedType, SizeType, N, Stride>>;

  template <typename ArrayType>
  concept FixedSizeArrayTypeDefininigArrayViewConcept =
      ((ArrayType::indexing_policy::hasFixedSizes) &&
       (ArrayType::indexing_policy::arity == 1u));

  template <FixedSizeArrayTypeDefininigArrayViewConcept ArrayType>
  using StandardFixedSizeViewsArray = std::conditional_t<
      std::is_const_v<ArrayType>,
      ViewsFixedSizeVector<const numeric_type<ArrayType>,
                           typename ArrayType::indexing_policy::size_type,
                           typename ArrayType::indexing_policy().size(0)>,
      ViewsFixedSizeVector<numeric_type<ArrayType>,
                           typename ArrayType::indexing_policy::size_type,
                           typename ArrayType::indexing_policy().size(0)>>;

  template <FixedSizeArrayTypeDefininigArrayViewConcept ArrayType>
  TFEL_HOST_DEVICE constexpr auto map_array(
      const ViewsArrayDataPointerType<
          std::conditional_t<std::is_const_v<ArrayType>,
                             const numeric_type<ArrayType>,
                             numeric_type<ArrayType>>> p) {
    return StandardFixedSizeViewsArray<ArrayType>{p};
  }  // end of map_array

  /*!
   * \brief overload for read-only components, returning an array of read-only
   * views
   */
  template <FixedSizeArrayTypeDefininigArrayViewConcept ArrayType>
  TFEL_HOST_DEVICE constexpr auto map_array(
      const ViewsArrayDataPointerType<const numeric_type<ArrayType>>
          p) requires(!std::is_const_v<ArrayType>) {
    return map_array<const ArrayType>(p);
  }  // end of map_array

}  // end of namespace tfel::math

#endif /* LIB_TFEL_MATH_VIEWSARRAY_HXX */
