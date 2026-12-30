/*!
 * \file  tmatrixIO.hxx
 * \brief
 * \author Thomas Helfer
 * \date 24/01/2015
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_TFEL_MATH_TMATRIXIO_HXX
#define LIB_TFEL_MATH_TMATRIXIO_HXX

#include <ostream>
#include "TFEL/Math/Array/View.hxx"
#include "TFEL/Math/Array/ScatteredView.hxx"
#include "TFEL/Math/Array/StridedView.hxx"
#include "TFEL/Math/tmatrix.hxx"

namespace tfel::math {

  template <unsigned short N, unsigned short M, typename T>
  std::ostream& operator<<(std::ostream&, const tmatrix<N, M, T>&);

  template <unsigned short N, unsigned short M, typename T>
  std::ostream& operator<<(std::ostream& os, const tmatrix<N, M, T>& m) {
    unsigned short i, j;
    os << "[";
    for (i = 0; i < N; ++i) {
      os << "[";
      for (j = 0; j < M; ++j) {
        os << m(i, j);
        if (j != M - 1) {
          os << ",";
        }
      }
      os << "]";
    }
    os << "]";
    return os;
  }

  template <unsigned short N, unsigned short M, typename T>
  std::ostream& operator<<(std::ostream& os, const View<tmatrix<N, M, T>>& m) {
    unsigned short i, j;
    os << "[";
    for (i = 0; i < N; ++i) {
      os << "[";
      for (j = 0; j < M; ++j) {
        os << m(i, j);
        if (j != M - 1) {
          os << ",";
        }
      }
      os << "]";
    }
    os << "]";
    return os;
  }

  template <unsigned short N, unsigned short M, typename T>
  std::ostream& operator<<(std::ostream& os,
                           const View<const tmatrix<N, M, T>>& m) {
    unsigned short i, j;
    os << "[";
    for (i = 0; i < N; ++i) {
      os << "[";
      for (j = 0; j < M; ++j) {
        os << m(i, j);
        if (j != M - 1) {
          os << ",";
        }
      }
      os << "]";
    }
    os << "]";
    return os;
  }

  template <unsigned short N, unsigned short M, typename T>
  std::ostream& operator<<(std::ostream& os,
                           const ScatteredView<tmatrix<N, M, T>>& m) {
    unsigned short i, j;
    os << "[";
    for (i = 0; i < N; ++i) {
      os << "[";
      for (j = 0; j < M; ++j) {
        os << m(i, j);
        if (j != M - 1) {
          os << ",";
        }
      }
      os << "]";
    }
    os << "]";
    return os;
  }

  template <unsigned short N, unsigned short M, typename T>
  std::ostream& operator<<(std::ostream& os,
                           const ScatteredView<const tmatrix<N, M, T>>& m) {
    unsigned short i, j;
    os << "[";
    for (i = 0; i < N; ++i) {
      os << "[";
      for (j = 0; j < M; ++j) {
        os << m(i, j);
        if (j != M - 1) {
          os << ",";
        }
      }
      os << "]";
    }
    os << "]";
    return os;
  }

  template <unsigned short N, unsigned short M, typename T>
  std::ostream& operator<<(std::ostream& os,
                           const StridedView<tmatrix<N, M, T>>& m) {
    unsigned short i, j;
    os << "[";
    for (i = 0; i < N; ++i) {
      os << "[";
      for (j = 0; j < M; ++j) {
        os << m(i, j);
        if (j != M - 1) {
          os << ",";
        }
      }
      os << "]";
    }
    os << "]";
    return os;
  }

  template <unsigned short N, unsigned short M, typename T>
  std::ostream& operator<<(std::ostream& os,
                           const StridedView<const tmatrix<N, M, T>>& m) {
    unsigned short i, j;
    os << "[";
    for (i = 0; i < N; ++i) {
      os << "[";
      for (j = 0; j < M; ++j) {
        os << m(i, j);
        if (j != M - 1) {
          os << ",";
        }
      }
      os << "]";
    }
    os << "]";
    return os;
  }

}  // end of namespace tfel::math

#endif /* LIB_TFEL_MATH_TMATRIXIO_HXX */
