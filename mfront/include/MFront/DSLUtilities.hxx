/*!
 * \file   MFront/DSLUtilities.hxx
 * \brief  This header declares a set of functions to read
 * information from an mfront file
 * \author Thomas Helfer
 * \date 23/04/2025
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of theses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_MFRONT_DSLUTILITIES_HXX
#define LIB_MFRONT_DSLUTILITIES_HXX

#include <string>
#include <vector>
#include <string_view>
#include "TFEL/Utilities/CxxTokenizer.hxx"
#include "TFEL/Utilities/Data.hxx"
#include "MFront/MFrontConfig.hxx"
#include "MFront/VariableBoundsDescription.hxx"

namespace mfront {

  /*!
   * \return true if the next tokens are '<safe>', false otherwise
   * \param[in,out] p  : current position in the stream
   * \param[in]     pe : end of the stream
   */
  MFRONT_VISIBILITY_EXPORT bool readSafeOptionTypeIfPresent(
      tfel::utilities::CxxTokenizer::const_iterator&,
      const tfel::utilities::CxxTokenizer::const_iterator);
  /*!
   * \brief read an object of type T from a stream created by the
   * CxxTokenizer class
   * \tparam T         : type to be read
   * \param[in,out] p  : current position in the stream
   * \param[in] pe     : end of the stream
   * \return the object read.
   * If this function succeed, p points past the last token treated.
   * If this function fails,   p shall be unchanged.
   */
  template <typename T>
  T read(tfel::utilities::CxxTokenizer::const_iterator&,
         const tfel::utilities::CxxTokenizer::const_iterator);
  /*!
   * \brief read a string from a stream created by the CxxTokenizer
   * class
   * \param[in,out] p  : current position in the stream
   * \param[in]     pe : end of the stream
   * \return the string read.
   * If this function succeed, p points past the last token treated.
   * If this function fails,   p is unchanged.
   */
  template <>
  MFRONT_VISIBILITY_EXPORT double read(
      tfel::utilities::CxxTokenizer::const_iterator&,
      const tfel::utilities::CxxTokenizer::const_iterator);
  /*!
   * \brief read a string from a stream created by the CxxTokenizer
   * class
   * \param[in,out] p  : current position in the stream
   * \param[in]     pe : end of the stream
   * \return the string read.
   * If this function succeed, p points past the last token treated.
   * If this function fails,   p is unchanged.
   */
  template <>
  MFRONT_VISIBILITY_EXPORT std::string read(
      tfel::utilities::CxxTokenizer::const_iterator&,
      const tfel::utilities::CxxTokenizer::const_iterator);
  /*!
   * \brief read a vector of strings from a stream created by the
   * CxxTokenizer class
   * \param[in,out] p  : current position in the stream
   * \param[in]     pe : end of the stream
   * \return the vector read.
   * If this function succeed, p points past the last token treated.
   * If this function fails,   p is unchanged.
   */
  template <>
  MFRONT_VISIBILITY_EXPORT std::vector<std::string> read(
      tfel::utilities::CxxTokenizer::const_iterator&,
      const tfel::utilities::CxxTokenizer::const_iterator);
  /*!
   * \brief read a data map from a stream created by the
   * CxxTokenizer class
   * \param[in,out] p  : current position in the stream
   * \param[in]     pe : end of the stream
   * \return the DataMap read.
   * If this function succeed, p points past the last token treated.
   * If this function fails,   p is unchanged.
   */
  template <>
  MFRONT_VISIBILITY_EXPORT tfel::utilities::DataMap read(
      tfel::utilities::CxxTokenizer::const_iterator&,
      const tfel::utilities::CxxTokenizer::const_iterator);
  /*!
   * \brief read an object of type T from a stream created by the
   * CxxTokenizer class
   * \tparam T         : type to be read
   * \tparam v         : value read
   * \param[in,out] p  : current position in the stream
   * \param[in]     pe : end of the stream
   * \return the object read.
   * If this function succeed, p points past the last token treated.
   * If this function fails,   p shall be unchanged.
   */
  template <typename T>
  void read(T&,
            tfel::utilities::CxxTokenizer::const_iterator&,
            const tfel::utilities::CxxTokenizer::const_iterator);
  /*!
   * \brief read the bounds associated to a variable
   * \param[in,out] p  : current position in the stream
   * \param[in]     pe : end of the stream
   * \return a tuple giving the variable name and the bounds
   */
  MFRONT_VISIBILITY_EXPORT
  std::pair<std::string, VariableBoundsDescription> readVariableBounds(
      tfel::utilities::CxxTokenizer::const_iterator& p,
      const tfel::utilities::CxxTokenizer::const_iterator pe);
  /*!
   * \return the constants which make an operation or a call to a function use
   * `double` (or `long double`) rather than `float`, such as `1.5` in `1.5 * x`
   * or `pow(x, 1.5)`.
   *
   * The constants which are only converted are ignored, such as the ones used
   * in `real(1.5)`, `real(2. / 3)`, `stress s = 1.5e6;` or `x = 1.5;`.
   *
   * \param[in] p: beginning of a code block
   * \param[in] pe: end of the code block
   */
  [[nodiscard]] MFRONT_VISIBILITY_EXPORT std::vector<tfel::utilities::Token>
  getDoublePrecisionConstants(
      const tfel::utilities::CxxTokenizer::const_iterator,
      const tfel::utilities::CxxTokenizer::const_iterator);
}  // namespace mfront

#include "MFront/DSLUtilities.ixx"

#endif /* LIB_MFRONT_DSLUTILITIES_HXX */
