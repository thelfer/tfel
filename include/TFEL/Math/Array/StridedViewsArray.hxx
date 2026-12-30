/*!
 * \file   include/TFEL/Math/Array/StridedViewsArray.hxx
 * \brief
 * \author Tristan Chenaille
 * \date 15/01/2026
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_TFEL_MATH_STRIDEDVIEWSARRAY_HXX
#define LIB_TFEL_MATH_STRIDEDVIEWSARRAY_HXX

#include <cstddef>
#include <utility>
#include <type_traits>
#include "TFEL/Math/Array/ViewsArray.hxx"
#include "TFEL/Math/Array/StridedView.hxx"
#include "TFEL/Math/Array/FixedSizeIndexingPolicies.hxx"

namespace tfel::math {

  /*!
   * \brief policy of the `ViewsArray` class describing objects whose components
   * are separated by a constant stride
   */
  struct StridedViewsArrayPolicy {
    //! \brief type of the views
    template <typename MappedType, typename ViewIndexingPolicyType>
    using view_type = StridedView<MappedType, ViewIndexingPolicyType>;
    //! \brief data describing the storage: pointer to the first component of
    //! the first object and stride between two successive components of an
    //! object
    template <typename MappedType>
    using storage_type =
        std::pair<ViewsArrayDataPointerType<MappedType>, std::size_t>;
    /*!
     * \return the pointer to the first component of an object
     * \param[in] d: data describing the storage
     * \param[in] o: offset of the object
     */
    template <typename StorageType>
    TFEL_HOST_DEVICE static constexpr auto getPointer(
        const StorageType& d, const std::size_t o) noexcept {
      return d.first + o;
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
      return ViewType{d.first + o, d.second};
    }
  };  // end of struct StridedViewsArrayPolicy

  /*!
   * \brief an array of strided views
   * \tparam MappedType: mapped type
   * \tparam MemoryIndexingPolicyType: indexing policy used to access to the
   * underlying memory area.
   * \tparam ViewIndexingPolicyType: indexing policy used by the views
   */
  template <typename MappedType,
            typename MemoryIndexingPolicyType,
            typename ViewIndexingPolicyType = typename tfel::math::internals::
                ViewsArrayDefaultViewIndexingPolicy<isScalar<MappedType>(),
                                                    MappedType>::type>
  using StridedViewsArray = ViewsArray<MappedType,
                                       MemoryIndexingPolicyType,
                                       ViewIndexingPolicyType,
                                       StridedViewsArrayPolicy>;

  template <typename MappedType, typename SizeType, SizeType N>
  struct StridedViewsFixedSizeVectorIndexingPolicy
      : FixedSizeVectorIndexingPolicy<SizeType, N, 1> {
  };  // end of struct StridedViewsFixedSizeVectorIndexingPolicy

  template <typename MappedType, typename SizeType, SizeType N>
  using StridedViewsFixedSizeVector = StridedViewsArray<
      MappedType,
      StridedViewsFixedSizeVectorIndexingPolicy<MappedType, SizeType, N>>;

  /*!
   * \brief map a memory area to an array of objects stored component by
   * component (structure of arrays)
   * \tparam ArrayType: type describing the array of objects
   * \param[in] p: pointer to the first component of the first object
   * \param[in] s: stride between two successive components of an object, i.e.
   * the number of objects stored in the memory area, which may be greater than
   * the number of objects mapped.
   */
  template <FixedSizeArrayTypeDefininigArrayViewConcept ArrayType>
  TFEL_HOST_DEVICE constexpr auto map_array_strided(
      const ViewsArrayDataPointerType<
          std::conditional_t<std::is_const_v<ArrayType>,
                             const numeric_type<ArrayType>,
                             numeric_type<ArrayType>>> p,
      const std::size_t s) {
    using MappedType = std::conditional_t<std::is_const_v<ArrayType>,
                                          const numeric_type<ArrayType>,
                                          numeric_type<ArrayType>>;
    using IndexingPolicy = typename ArrayType::indexing_policy;
    using ViewsArrayType =
        StridedViewsFixedSizeVector<MappedType,
                                    typename IndexingPolicy::size_type,
                                    IndexingPolicy().size(0)>;
    return ViewsArrayType(typename ViewsArrayType::storage_type{p, s});
  }  // end of map_array_strided

  /*!
   * \brief overload for read-only components, returning an array of read-only
   * views
   */
  template <FixedSizeArrayTypeDefininigArrayViewConcept ArrayType>
  TFEL_HOST_DEVICE constexpr auto map_array_strided(
      const ViewsArrayDataPointerType<const numeric_type<ArrayType>> p,
      const std::size_t s) requires(!std::is_const_v<ArrayType>) {
    return map_array_strided<const ArrayType>(p, s);
  }  // end of map_array_strided

}  // end of namespace tfel::math

#endif /* LIB_TFEL_MATH_STRIDEDVIEWSARRAY_HXX */
