/*!
 * \file   include/TFEL/Math/LU/TinyMatrixSolve.ixx
 *
 * \brief
 * \author Thomas Helfer
 * \date   02 Aug 2006
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_TFEL_MATH_TINYMATRIXSOLVE_IXX
#define LIB_TFEL_MATH_TINYMATRIXSOLVE_IXX

#include "TFEL/Raise.hxx"
#include "TFEL/Math/General/Abs.hxx"
#include "TFEL/Math/General/IEEE754.hxx"
#include "TFEL/Math/LU/LUDecomp.hxx"
#include "TFEL/Math/LU/TinyPermutation.hxx"

namespace tfel::math::internals {

  /*!
   * \return if a pivot, or a determinant, allows the resolution of a linear
   * system
   * \tparam use_exceptions: if true, only a null value is rejected. If false,
   * a value which is not finite is rejected as well
   * \param[in] v: value tested
   * \param[in] eps: value below which a pivot is considered null
   */
  template <bool use_exceptions, typename T>
  [[nodiscard]] TFEL_HOST_DEVICE constexpr bool isInvertible(
      const T v, const T eps) noexcept {
    if constexpr (!use_exceptions) {
      if (!ieee754::isfinite(v)) {
        return false;
      }
    }
    return !(tfel::math::abs(v) < eps);
  }  // end of isInvertible

  /*!
   * \return if the solution of a linear system is valid
   * \tparam use_exceptions: if true, the solution is not tested. If false, a
   * solution which is not finite is rejected
   * \param[in] x: values tested
   * \note after a backward substitution, only the first unknown has to be
   * tested, as it is computed from all the others
   */
  template <bool use_exceptions, typename... T>
  [[nodiscard]] TFEL_HOST_DEVICE constexpr bool isValidSolution(
      [[maybe_unused]] const T... x) noexcept {
    if constexpr (use_exceptions) {
      return true;
    } else {
      return (ieee754::isfinite(x) && ...);
    }
  }  // end of isValidSolution

}  // end of namespace tfel::math::internals

namespace tfel::math {

  template <unsigned short N,
            typename T,
            bool use_exceptions,
            bool perfom_runtime_checks>
  template <MatrixConcept FixedSizeMatrixType,
            VectorConcept FixedSizeVectorType>
  TFEL_HOST_DEVICE bool
  TinyMatrixSolveBase<N, T, use_exceptions, perfom_runtime_checks>::
      back_substitute(const FixedSizeMatrixType& m,
                      const TinyPermutation<N>& p,
                      FixedSizeVectorType& b,
                      const T eps) noexcept(!use_exceptions) {
    using size_type = index_type<tmatrix<N, N, T>>;
    if constexpr (perfom_runtime_checks) {
      if (m.getIndexingPolicy().size(0) != N) {
        return false;
      }
      if (m.getIndexingPolicy().size(1) != N) {
        return false;
      }
      if (b.getIndexingPolicy().size(0) != N) {
        return false;
      }
    }
    if (p.isIdentity()) {
      // the rows of the matrix have been left in place: the substitutions
      // are made in place
      for (size_type i = 0; i != N; ++i) {
        auto v = T(0);
        for (size_type j = 0; j != i; ++j) {
          v += m(i, j) * b(j);
        }
        if (!internals::isInvertible<use_exceptions>(m(i, i), eps)) {
          if constexpr (use_exceptions) {
            tfel::raise<LUNullPivot>();
          } else {
            return false;
          }
        }
        auto& bv = b(i);
        bv -= v;
        bv /= m(i, i);
      }
      for (size_type i = N - 1, pi = N - 2; i != 0; --i, --pi) {
        auto v = T(0);
        for (size_type j = i; j != N; ++j) {
          v += m(pi, j) * b(j);
        }
        b(pi) -= v;
      }
    } else {
      // the substitutions are made in place: the component `p(i)` of `b` holds
      // the i-th component of the solution, the rows are then reordered
      for (size_type i = 0; i != N; ++i) {
        const size_type pi = p(i);
        auto v = T(0);
        for (size_type j = 0; j != i; ++j) {
          const auto pj = p(j);
          v += m(pi, j) * b(pj);
        }
        if (!internals::isInvertible<use_exceptions>(m(pi, i), eps)) {
          if constexpr (use_exceptions) {
            tfel::raise<LUNullPivot>();
          } else {
            return false;
          }
        }
        auto& bv = b(pi);
        bv -= v;
        bv /= m(pi, i);
      }
      for (size_type i = N - 1, pi2 = N - 2; i != 0; --i, --pi2) {
        const size_type pi = p(pi2);
        auto v = T(0);
        for (size_type j = i; j != N; ++j) {
          const auto pj = p(j);
          v += m(pi, j) * b(pj);
        }
        b(pi) -= v;
      }
      for (size_type i = 0; i != N; ++i) {
        size_type j = p(i);
        while (j < i) {
          j = p(j);
        }
        const auto bv = b(i);
        b(i) = b(j);
        b(j) = bv;
      }
    }
    return internals::isValidSolution<use_exceptions>(b(0));
  }  // end of TinyMatrixSolve<N,T>::exe

  template <unsigned short N,
            typename T,
            bool use_exceptions,
            bool perfom_runtime_checks>
  template <unsigned short M>
  TFEL_HOST_DEVICE bool
  TinyMatrixSolveBase<N, T, use_exceptions, perfom_runtime_checks>::
      back_substitute(const tmatrix<N, N, T>& m,
                      const TinyPermutation<N>& p,
                      tfel::math::tmatrix<N, M, T>& b,
                      const T eps) noexcept(!use_exceptions) {
    using size_type = typename MathObjectTraits<tmatrix<N, N, T>>::IndexType;
    if (p.isIdentity()) {
      // the rows of the matrix have been left in place: the substitutions
      // are made in place
      for (size_type i = 0; i != N; ++i) {
        auto v = tvector<M, T>(T(0));
        for (size_type j = 0; j != i; ++j) {
          for (size_type k = 0; k != M; ++k) {
            v(k) += m(i, j) * b(j, k);
          }
        }
        if (!internals::isInvertible<use_exceptions>(m(i, i), eps)) {
          if constexpr (use_exceptions) {
            tfel::raise<LUNullPivot>();
          } else {
            return false;
          }
        }
        for (size_type k = 0; k != M; ++k) {
          auto& bv = b(i, k);
          bv -= v(k);
          bv /= m(i, i);
        }
      }
      for (size_type i = N - 1, pi = N - 2; i != 0; --i, --pi) {
        auto v = tvector<M, T>(T(0));
        for (size_type j = i; j != N; ++j) {
          for (size_type k = 0; k != M; ++k) {
            v(k) += m(pi, j) * b(j, k);
          }
        }
        for (size_type k = 0; k != M; ++k) {
          b(pi, k) -= v(k);
        }
      }
    } else {
      // the substitutions are made in place: the row `p(i)` of `b` holds the
      // i-th component of the solution, the rows are then reordered
      for (size_type i = 0; i != N; ++i) {
        const size_type pi = p(i);
        auto v = tvector<M, T>(T(0));
        for (size_type j = 0; j != i; ++j) {
          const auto pj = p(j);
          for (size_type k = 0; k != M; ++k) {
            v(k) += m(pi, j) * b(pj, k);
          }
        }
        if (!internals::isInvertible<use_exceptions>(m(pi, i), eps)) {
          if constexpr (use_exceptions) {
            tfel::raise<LUNullPivot>();
          } else {
            return false;
          }
        }
        for (size_type k = 0; k != M; ++k) {
          auto& bv = b(pi, k);
          bv -= v(k);
          bv /= m(pi, i);
        }
      }
      for (size_type i = N - 1, pi2 = N - 2; i != 0; --i, --pi2) {
        const size_type pi = p(pi2);
        auto v = tvector<M, T>(T(0));
        for (size_type j = i; j != N; ++j) {
          const auto pj = p(j);
          for (size_type k = 0; k != M; ++k) {
            v(k) += m(pi, j) * b(pj, k);
          }
        }
        for (size_type k = 0; k != M; ++k) {
          b(pi, k) -= v(k);
        }
      }
      for (size_type i = 0; i != N; ++i) {
        size_type j = p(i);
        while (j < i) {
          j = p(j);
        }
        for (size_type k = 0; k != M; ++k) {
          const auto bv = b(i, k);
          b(i, k) = b(j, k);
          b(j, k) = bv;
        }
      }
    }
    for (size_type k = 0; k != M; ++k) {
      if (!internals::isValidSolution<use_exceptions>(b(0, k))) {
        return false;
      }
    }
    return true;
  }  // end of TinyMatrixSolve<N,T>::exe

  template <unsigned short N,
            typename T,
            bool use_exceptions,
            bool perfom_runtime_checks>
  template <MatrixConcept FixedSizeMatrixType>
  TFEL_HOST_DEVICE bool
  TinyMatrixSolveBase<N, T, use_exceptions, perfom_runtime_checks>::decomp(
      FixedSizeMatrixType& m,
      TinyPermutation<N>& p,
      const T eps) noexcept(!use_exceptions) {
    if constexpr (perfom_runtime_checks) {
      if (m.getIndexingPolicy().size(0) != N) {
        return false;
      }
      if (m.getIndexingPolicy().size(1) != N) {
        return false;
      }
    }
    return LUDecomp<use_exceptions>::exe(m, p, eps).first;
  }  // end of TinyMatrixSolve<N,T>::exe

  template <unsigned short N,
            typename T,
            bool use_exceptions,
            bool perfom_runtime_checks>
  template <MatrixConcept FixedSizeMatrixType,
            VectorConcept FixedSizeVectorType>
  TFEL_HOST_DEVICE bool
  TinyMatrixSolve<N, T, use_exceptions, perfom_runtime_checks>::exe(
      FixedSizeMatrixType& m,
      FixedSizeVectorType& b,
      const T eps) noexcept(!use_exceptions) {
    if constexpr (perfom_runtime_checks) {
      if (m.getIndexingPolicy().size(0) != N) {
        return false;
      }
      if (m.getIndexingPolicy().size(1) != N) {
        return false;
      }
      if (b.getIndexingPolicy().size(0) != N) {
        return false;
      }
    }
    TinyPermutation<N> p;
    if (!TinyMatrixSolve<N, T, use_exceptions, perfom_runtime_checks>::decomp(
            m, p, eps)) {
      return false;
    }
    return TinyMatrixSolve<N, T, use_exceptions,
                           perfom_runtime_checks>::back_substitute(m, p, b,
                                                                   eps);
  }  // end of TinyMatrixSolve<N,T>::exe

  template <unsigned short N,
            typename T,
            bool use_exceptions,
            bool perfom_runtime_checks>
  template <unsigned short M>
  TFEL_HOST_DEVICE bool
  TinyMatrixSolve<N, T, use_exceptions, perfom_runtime_checks>::exe(
      tmatrix<N, N, T>& m,
      tmatrix<N, M, T>& b,
      const T eps) noexcept(!use_exceptions) {
    TinyPermutation<N> p;
    if (!TinyMatrixSolve<N, T, use_exceptions, perfom_runtime_checks>::decomp(
            m, p, eps)) {
      return false;
    }
    return TinyMatrixSolve<N, T, use_exceptions,
                           perfom_runtime_checks>::back_substitute(m, p, b,
                                                                   eps);
  }  // end of TinyMatrixSolve<N,T>::exe

  // Partial specialisation for 1*1 matrix
  template <typename T, bool use_exceptions, bool perfom_runtime_checks>
  template <MatrixConcept FixedSizeMatrixType,
            VectorConcept FixedSizeVectorType>
  TFEL_HOST_DEVICE bool
  TinyMatrixSolve<1u, T, use_exceptions, perfom_runtime_checks>::exe(
      const FixedSizeMatrixType& m,
      FixedSizeVectorType& b,
      const T eps) noexcept(!use_exceptions) {
    if constexpr (perfom_runtime_checks) {
      if (m.getIndexingPolicy().size(0) != 1u) {
        return false;
      }
      if (m.getIndexingPolicy().size(1) != 1u) {
        return false;
      }
      if (b.getIndexingPolicy().size(0) != 1u) {
        return false;
      }
    }
    if (!internals::isInvertible<use_exceptions>(m(0, 0), eps)) {
      if constexpr (use_exceptions) {
        tfel::raise<LUNullDeterminant>();
      } else {
        return false;
      }
    }
    b(0) /= m(0, 0);
    return internals::isValidSolution<use_exceptions>(b(0));
  }  // end of TinyMatrixSolve<2u,T>::exe

  template <typename T, bool use_exceptions, bool perfom_runtime_checks>
  template <unsigned short M>
  TFEL_HOST_DEVICE bool
  TinyMatrixSolve<1u, T, use_exceptions, perfom_runtime_checks>::exe(
      const tmatrix<1u, 1u, T>& m,
      tmatrix<1u, M, T>& b,
      const T eps) noexcept(!use_exceptions) {
    if (!internals::isInvertible<use_exceptions>(m(0, 0), eps)) {
      if constexpr (use_exceptions) {
        tfel::raise<LUNullDeterminant>();
      } else {
        return false;
      }
    }
    b /= m(0, 0);
    for (unsigned short k = 0; k != M; ++k) {
      if (!internals::isValidSolution<use_exceptions>(b(0, k))) {
        return false;
      }
    }
    return true;
  }  // end of TinyMatrixSolve<2u,T>::exe

  // Partial specialisation for 2*2 matrix
  template <typename T, bool use_exceptions, bool perfom_runtime_checks>
  template <MatrixConcept FixedSizeMatrixType,
            VectorConcept FixedSizeVectorType>
  TFEL_HOST_DEVICE bool
  TinyMatrixSolve<2u, T, use_exceptions, perfom_runtime_checks>::exe(
      const FixedSizeMatrixType& m,
      FixedSizeVectorType& b,
      const T eps) noexcept(!use_exceptions) {
    if constexpr (perfom_runtime_checks) {
      if (m.getIndexingPolicy().size(0) != 2u) {
        return false;
      }
      if (m.getIndexingPolicy().size(1) != 2u) {
        return false;
      }
      if (b.getIndexingPolicy().size(0) != 2u) {
        return false;
      }
    }
    const auto det = m(0, 0) * m(1, 1) - m(0, 1) * m(1, 0);
    if (!internals::isInvertible<use_exceptions>(det, eps)) {
      if constexpr (use_exceptions) {
        tfel::raise<LUNullDeterminant>();
      } else {
        return false;
      }
    }
    const auto b0 = b(0);
    const auto b1 = b(1);
    b(0) = (m(1, 1) * b0 - m(0, 1) * b1) / det;
    b(1) = (-m(1, 0) * b0 + m(0, 0) * b1) / det;
    return internals::isValidSolution<use_exceptions>(b(0), b(1));
  }  // end of TinyMatrixSolve<2u,T>::exe

  template <typename T, bool use_exceptions, bool perfom_runtime_checks>
  template <unsigned short M>
  TFEL_HOST_DEVICE bool
  TinyMatrixSolve<2u, T, use_exceptions, perfom_runtime_checks>::exe(
      const tmatrix<2u, 2u, T>& m,
      tmatrix<2u, M, T>& b,
      const T eps) noexcept(!use_exceptions) {
    const auto det = m(0, 0) * m(1, 1) - m(0, 1) * m(1, 0);
    if (!internals::isInvertible<use_exceptions>(det, eps)) {
      if constexpr (use_exceptions) {
        tfel::raise<LUNullDeterminant>();
      } else {
        return false;
      }
    }
    for (unsigned short k = 0; k != M; ++k) {
      const auto b0 = b(0, k);
      const auto b1 = b(1, k);
      b(0, k) = (m(1, 1) * b0 - m(0, 1) * b1) / det;
      b(1, k) = (-m(1, 0) * b0 + m(0, 0) * b1) / det;
      if (!internals::isValidSolution<use_exceptions>(b(0, k), b(1, k))) {
        return false;
      }
    }
    return true;
  }  // end of TinyMatrixSolve<2u,T>::exe

  // Partial specialisation for 3*3 matrix
  template <typename T, bool use_exceptions, bool perfom_runtime_checks>
  template <MatrixConcept FixedSizeMatrixType,
            VectorConcept FixedSizeVectorType>
  TFEL_HOST_DEVICE bool
  TinyMatrixSolve<3u, T, use_exceptions, perfom_runtime_checks>::exe(
      const FixedSizeMatrixType& m,
      FixedSizeVectorType& b,
      const T eps) noexcept(!use_exceptions) {
    if constexpr (perfom_runtime_checks) {
      if (m.getIndexingPolicy().size(0) != 3u) {
        return false;
      }
      if (m.getIndexingPolicy().size(1) != 3u) {
        return false;
      }
      if (b.getIndexingPolicy().size(0) != 3u) {
        return false;
      }
    }
    const auto det = m(0, 0) * (m(1, 1) * m(2, 2) - m(1, 2) * m(2, 1)) -
                     m(0, 1) * (m(1, 0) * m(2, 2) - m(1, 2) * m(2, 0)) +
                     m(0, 2) * (m(1, 0) * m(2, 1) - m(1, 1) * m(2, 0));
    if (!internals::isInvertible<use_exceptions>(det, eps)) {
      if constexpr (use_exceptions) {
        tfel::raise<LUNullDeterminant>();
      } else {
        return false;
      }
    }
    const auto b0 = b(0);
    const auto b1 = b(1);
    const auto b2 = b(2);
    b(0) = ((m(1, 1) * m(2, 2) - m(1, 2) * m(2, 1)) * b0 -
            (m(0, 1) * m(2, 2) - m(0, 2) * m(2, 1)) * b1 +
            (m(0, 1) * m(1, 2) - m(0, 2) * m(1, 1)) * b2) /
           det;
    b(1) = ((m(1, 2) * m(2, 0) - m(1, 0) * m(2, 2)) * b0 +
            (m(0, 0) * m(2, 2) - m(0, 2) * m(2, 0)) * b1 -
            (m(0, 0) * m(1, 2) - m(0, 2) * m(1, 0)) * b2) /
           det;
    b(2) = ((m(1, 0) * m(2, 1) - m(1, 1) * m(2, 0)) * b0 -
            (m(0, 0) * m(2, 1) - m(0, 1) * m(2, 0)) * b1 +
            (m(0, 0) * m(1, 1) - m(0, 1) * m(1, 0)) * b2) /
           det;
    return internals::isValidSolution<use_exceptions>(b(0), b(1), b(2));
  }  // end of TinyMatrixSolve<2u,T>::exe

  template <typename T, bool use_exceptions, bool perfom_runtime_checks>
  template <unsigned short M>
  TFEL_HOST_DEVICE bool
  TinyMatrixSolve<3u, T, use_exceptions, perfom_runtime_checks>::exe(
      const tmatrix<3u, 3u, T>& m,
      tmatrix<3u, M, T>& b,
      const T eps) noexcept(!use_exceptions) {
    const auto det = m(0, 0) * (m(1, 1) * m(2, 2) - m(1, 2) * m(2, 1)) -
                     m(0, 1) * (m(1, 0) * m(2, 2) - m(1, 2) * m(2, 0)) +
                     m(0, 2) * (m(1, 0) * m(2, 1) - m(1, 1) * m(2, 0));
    if (!internals::isInvertible<use_exceptions>(det, eps)) {
      if constexpr (use_exceptions) {
        tfel::raise<LUNullDeterminant>();
      } else {
        return false;
      }
    }
    for (unsigned short k = 0; k != M; ++k) {
      const auto b0 = b(0, k);
      const auto b1 = b(1, k);
      const auto b2 = b(2, k);
      b(0, k) = ((m(1, 1) * m(2, 2) - m(1, 2) * m(2, 1)) * b0 -
                 (m(0, 1) * m(2, 2) - m(0, 2) * m(2, 1)) * b1 +
                 (m(0, 1) * m(1, 2) - m(0, 2) * m(1, 1)) * b2) /
                det;
      b(1, k) = ((m(1, 2) * m(2, 0) - m(1, 0) * m(2, 2)) * b0 +
                 (m(0, 0) * m(2, 2) - m(0, 2) * m(2, 0)) * b1 -
                 (m(0, 0) * m(1, 2) - m(0, 2) * m(1, 0)) * b2) /
                det;
      b(2, k) = ((m(1, 0) * m(2, 1) - m(1, 1) * m(2, 0)) * b0 -
                 (m(0, 0) * m(2, 1) - m(0, 1) * m(2, 0)) * b1 +
                 (m(0, 0) * m(1, 1) - m(0, 1) * m(1, 0)) * b2) /
                det;
      if (!internals::isValidSolution<use_exceptions>(b(0, k), b(1, k),
                                                      b(2, k))) {
        return false;
      }
    }
    return true;
  }  // end of exe

}  // end of namespace tfel::math

#endif /* LIB_TFEL_MATH_TINYMATRIXSOLVE_IXX */
