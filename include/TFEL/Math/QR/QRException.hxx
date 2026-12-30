/*!
 * \file  include/TFEL/Math/QR/QRException.hxx
 * \brief
 * \author Thomas Helfer
 * \brief 12 avr 2009
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_TFEL_MATH_QREXCEPTION_HXX
#define LIB_TFEL_MATH_QREXCEPTION_HXX

#include "TFEL/Config/TFELConfig.hxx"
#include "TFEL/Math/MathException.hxx"

namespace tfel::math {

  /*!
   * Base class for the exception thrown by
   * the QRDecomp class
   */
  struct TFELMATH_VISIBILITY_EXPORT QRException : public MathRunTimeException {
    QRException();
    QRException(QRException&&) noexcept;
    QRException(const QRException&);
    //! destructor
    ~QRException() noexcept override;
  };  // end of struct QRException

  /*!
   * Base class for the exception thrown by
   * the QRDecomp class
   */
  struct TFELMATH_VISIBILITY_EXPORT QRUnmatchedSize final : public QRException {
    QRUnmatchedSize();
    QRUnmatchedSize(QRUnmatchedSize&&) noexcept;
    QRUnmatchedSize(const QRUnmatchedSize&);
    //! \return a string describing the error
    [[nodiscard]] const char* what() const noexcept final;
    //! \brief destructor
    ~QRUnmatchedSize() noexcept override;
  };  // end of struct QRException

  /*!
   * Base class for the exception thrown by
   * the QRDecomp class
   */
  struct TFELMATH_VISIBILITY_EXPORT QRInvalidMatrixSize final
      : public QRException {
    QRInvalidMatrixSize();
    QRInvalidMatrixSize(QRInvalidMatrixSize&&) noexcept;
    QRInvalidMatrixSize(const QRInvalidMatrixSize&);
    //! \return a string describing the error
    [[nodiscard]] const char* what() const noexcept final;
    //! \brief destructor
    ~QRInvalidMatrixSize() noexcept override;
  };  // end of struct QRException

  /*!
   * Base class for the exception thrown by
   * the QRDecomp class
   */
  struct TFELMATH_VISIBILITY_EXPORT QRNullPivot final : public QRException {
    QRNullPivot();
    QRNullPivot(QRNullPivot&&) noexcept;
    QRNullPivot(const QRNullPivot&);
    //! \return a string describing the error
    [[nodiscard]] const char* what() const noexcept final;
    //! \brief destructor
    ~QRNullPivot() noexcept override;
  };  // end of struct QRException

}  // end of namespace tfel::math

#endif /* LIB_TFEL_MATH_QREXCEPTION_HXX */
