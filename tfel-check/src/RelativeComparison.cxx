/*!
 * \file tfel-check/src/RelativeComparison.cxx
 *  Created on: 28 mai 2013
 *      Author: rp238441
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include <algorithm>
#include <vector>
#include <cstdlib>
#include <cmath>
#include <cstddef>
#include <optional>
#include <limits>
#include "TFEL/Math/General/IEEE754.hxx"
#include "TFEL/Utilities/StringAlgorithms.hxx"
#include "TFEL/Check/RelativeComparison.hxx"

namespace tfel::check {

  RelativeComparison::RelativeComparison() { this->name = "relative"; }

  RelativeComparison::~RelativeComparison() = default;

  void RelativeComparison::compare() {
    using namespace std;
    constexpr const double eps = 100. * numeric_limits<double>::min();
    std::optional<std::size_t> errorLineNumber;
    unsigned int errorLinesCount = 0;
    float errorLinesPercent = 0.;
    double relativeError;
    double maxRelativeError = 0.;
    this->msgLog += '\n';

    bool s = true;
    for (vector<double>::size_type index = 0;
         index != this->c1->getValues().size(); ++index) {
      relativeError = std::abs(this->c1->getValues()[index] -
                               this->c2->getValues()[index]) /
                      (min(abs(this->c1->getValues()[index]),
                           abs(this->c2->getValues()[index])) +
                       eps);
      // a NaN is reported as the maximum error
      if ((!tfel::math::ieee754::isnan(maxRelativeError)) &&
          (tfel::math::ieee754::isnan(relativeError) ||
           (maxRelativeError < relativeError))) {
        maxRelativeError = relativeError;
        errorLineNumber = index;
      }
      // the NaN is tested explicitly, as -ffast-math assumes that the
      // comparisons never involve one
      if (tfel::math::ieee754::isnan(relativeError) ||
          (relativeError > this->prec)) {
        errorLinesCount++;
        s = false;
      }
    }

    if (!s) this->msgLog += "*** ";
    this->msgLog += "comparison of files " + this->c1->getFilename() + " and " +
                    this->c2->getFilename() + " using column ";

    this->msgLog += "'" + this->c1->getName() + "'";

    this->msgLog += ", with interpolation " + this->interpolationType;
    if (this->interpolationIsConform) {
      this->msgLog += " using column ";
      this->msgLog += this->ci->getName();
    }
    if (!s) {
      errorLinesPercent = (static_cast<double>(errorLinesCount) /
                           static_cast<double>(this->c1->getValues().size())) *
                          100.0;
      this->msgLog.append(" failed (" + this->name +
                          " check).\n    Maximum relative error : ");
      this->msgLog.append(tfel::utilities::convert(maxRelativeError));
      this->msgLog +=
          this->getLocation(errorLineNumber) +
          "\n    Failed comparisons (for column) : " +
          std::to_string(errorLinesCount) + " / " +
          std::to_string(this->c1->getValues().size()) + " (" +
          tfel::utilities::convert(errorLinesPercent) +
          " %)\n    Threshold : rel = " + tfel::utilities::convert(this->prec) +
          "\n";
      this->success = false;
    } else {
      this->msgLog +=
          " succeed (" + this->name +
          " check).\n    Maximum relative error : " +
          tfel::utilities::convert(maxRelativeError) +
          "\n    Threshold : rel = " + tfel::utilities::convert(this->prec) +
          "\n";
    }
  }

}  // end of namespace tfel::check
