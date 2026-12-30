/*!
 * \file   include/TFEL/Math/Array/ScatteredViewsArray.hxx
 * \brief  This file introduces the `ScatteredViewsArray` class
 * \author Tristan Chenaille
 * \date   17/12/2026
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_TFEL_MATH_SCATTEREDVIEWSARRAY_HXX
#define LIB_TFEL_MATH_SCATTEREDVIEWSARRAY_HXX

#include <array>
#include <cstddef>
#include <type_traits>
#include "TFEL/Math/Array/ViewsArray.hxx"
#include "TFEL/Math/Array/ScatteredView.hxx"
#include "TFEL/Math/Array/FixedSizeIndexingPolicies.hxx"

namespace tfel::math {

  //! \return the number of components of the given type (one for scalars)
  template <typename MappedType>
  constexpr std::size_t getViewsArrayNumberOfComponents() {
    if constexpr (isScalar<MappedType>()) {
      return 1;
    } else {
      return getArrayPolicySize<
          typename std::remove_cv_t<MappedType>::array_policy>();
    }
  }  // end of getViewsArrayNumberOfComponents

  /*!
   * \brief policy of the `ViewsArray` class describing objects for which each
   * component is stored in its own memory area
   */
  struct ScatteredViewsArrayPolicy {
    //! \brief type of the views
    template <typename MappedType, typename ViewIndexingPolicyType>
    using view_type = ScatteredView<MappedType, ViewIndexingPolicyType>;
    //! \brief data describing the storage: pointers to the components of the
    //! first object
    template <typename MappedType>
    using storage_type =
        std::array<ViewsArrayDataPointerType<MappedType>,
                   getViewsArrayNumberOfComponents<MappedType>()>;
    /*!
     * \return the pointer to the first component of an object
     * \param[in] d: data describing the storage
     * \param[in] o: offset of the object
     */
    template <typename StorageType>
    TFEL_HOST_DEVICE static constexpr auto getPointer(
        const StorageType& d, const std::size_t o) noexcept {
      return d[0] + o;
    }
    /*!
     * \return the view of an object
     * \tparam ViewType: type of the view
     * \param[in] d: data describing the storage
     * \param[in] o: offset of the object
     */
    template <typename ViewType, typename PointerType, std::size_t N>
    TFEL_HOST_DEVICE static constexpr ViewType makeView(
        const std::array<PointerType, N>& d, const std::size_t o) noexcept {
      auto ptrs = std::array<typename ViewType::data_pointer_type, N>{};
      for (std::size_t i = 0; i != N; ++i) {
        ptrs[i] = d[i] + o;
      }
      return ViewType{ptrs};
    }
  };  // end of struct ScatteredViewsArrayPolicy

  /*!
   * \brief an array of scattered views
   * \tparam MappedType: mapped type
   * \tparam MemoryIndexingPolicyType: indexing policy used to access to the
   * memory area associated with each component.
   * \tparam ViewIndexingPolicyType: indexing policy used by the views
   */
  template <typename MappedType,
            typename MemoryIndexingPolicyType,
            typename ViewIndexingPolicyType = typename tfel::math::internals::
                ViewsArrayDefaultViewIndexingPolicy<isScalar<MappedType>(),
                                                    MappedType>::type>
  using ScatteredViewsArray = ViewsArray<MappedType,
                                         MemoryIndexingPolicyType,
                                         ViewIndexingPolicyType,
                                         ScatteredViewsArrayPolicy>;

  template <typename MappedType, typename SizeType, SizeType N>
  using ScatteredViewsFixedSizeVector =
      ScatteredViewsArray<MappedType,
                          FixedSizeVectorIndexingPolicy<SizeType, N, 1>>;

  /*!
   * \brief map memory areas, one per component, to an array of objects
   * \tparam ArrayType: type describing the array of objects
   * \param[in] ptrs: pointers to the components of the first object. The
   * component `c` of the object `i` is located at `ptrs[c] + i`.
   */
  template <FixedSizeArrayTypeDefininigArrayViewConcept ArrayType>
  TFEL_HOST_DEVICE constexpr auto map_array_scattered(
      const std::array<
          ViewsArrayDataPointerType<
              std::conditional_t<std::is_const_v<ArrayType>,
                                 const numeric_type<ArrayType>,
                                 numeric_type<ArrayType>>>,
          getViewsArrayNumberOfComponents<numeric_type<ArrayType>>()>& ptrs) {
    using MappedType = std::conditional_t<std::is_const_v<ArrayType>,
                                          const numeric_type<ArrayType>,
                                          numeric_type<ArrayType>>;
    using IndexingPolicy = typename ArrayType::indexing_policy;
    return ScatteredViewsFixedSizeVector<MappedType,
                                         typename IndexingPolicy::size_type,
                                         IndexingPolicy().size(0)>(ptrs);
  }  // end of map_array_scattered

  /*!
   * \brief map memory areas, one per component, to an array of immutable
   * objects \tparam ArrayType: type describing the array of objects \param[in]
   * ptrs: pointers to the components of the first object
   */
  template <FixedSizeArrayTypeDefininigArrayViewConcept ArrayType>
  TFEL_HOST_DEVICE constexpr auto map_array_scattered(
      const std::array<
          ViewsArrayDataPointerType<numeric_type<ArrayType>>,
          getViewsArrayNumberOfComponents<numeric_type<ArrayType>>()>&
          ptrs) requires(std::is_const_v<ArrayType>) {
    constexpr auto N =
        getViewsArrayNumberOfComponents<numeric_type<ArrayType>>();
    auto cptrs =
        std::array<ViewsArrayDataPointerType<const numeric_type<ArrayType>>,
                   N>{};
    for (std::size_t i = 0; i != N; ++i) {
      cptrs[i] = ptrs[i];
    }
    return map_array_scattered<ArrayType>(cptrs);
  }  // end of map_array_scattered

  /*!
   * \brief overload for read-only components, returning an array of read-only
   * views
   */
  template <FixedSizeArrayTypeDefininigArrayViewConcept ArrayType>
  TFEL_HOST_DEVICE constexpr auto map_array_scattered(
      const std::array<
          ViewsArrayDataPointerType<const numeric_type<ArrayType>>,
          getViewsArrayNumberOfComponents<numeric_type<ArrayType>>()>&
          ptrs) requires(!std::is_const_v<ArrayType>) {
    return map_array_scattered<const ArrayType>(ptrs);
  }  // end of map_array_scattered

}  // end of namespace tfel::math

#endif /* LIB_TFEL_MATH_SCATTEREDVIEWSARRAY_HXX */
