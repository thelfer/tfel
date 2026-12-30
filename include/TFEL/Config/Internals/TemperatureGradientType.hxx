/*!
 * \file   TemperatureGradientType.hxx
 * \brief
 * \author Thomas Helfer
 * \date   13/02/2019
 * \copyright Copyright (C) 2006-present CEA, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_TFEL_CONFIG_INTERNALS_TEMPERATUREGRADIENTTYPE_HXX
#define LIB_TFEL_CONFIG_INTERNALS_TEMPERATUREGRADIENTTYPE_HXX

#include "TFEL/Math/tvector.hxx"
#include "TFEL/Math/Forward/qt.hxx"
#include "TFEL/Math/Quantity/Unit.hxx"

namespace tfel {

  namespace config {

    namespace internals {

      template <unsigned short N, typename T, bool use_qt>
      struct TemperatureGradientType {
        typedef tfel::math::
            tvector<N, tfel::math::qt<tfel::math::TemperatureGradient, T>>
                type;
      };  // end of struct TemperatureGradientVectorType

      template <unsigned short N, typename T>
      struct TemperatureGradientType<N, T, false> {
        typedef tfel::math::tvector<N, T> type;
      };  // end of struct TemperatureGradientVectorType

    }  // end of namespace internals

  }  // end of namespace config

}  // end of namespace tfel

#endif /* LIB_TFEL_CONFIG_INTERNALS_TEMPERATUREGRADIENTTYPE_HXX */
