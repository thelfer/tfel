/*
 * \file tfel-check/src/AbsoluteComparison.cxx
 *
 *  Created on: 27 mai 2013
 *      Author: rp238441
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include <cmath>
#include <cstddef>
#include <optional>
#include <vector>
#include <cstdlib>
#include "TFEL/Math/General/IEEE754.hxx"
#include "TFEL/Utilities/StringAlgorithms.hxx"
#include "TFEL/Check/AbsoluteComparison.hxx"

namespace tfel::check {

  AbsoluteComparison::AbsoluteComparison() { this->name = "absolute"; }

  AbsoluteComparison::~AbsoluteComparison() = default;

  void AbsoluteComparison::compare() {
    using namespace std;
    std::optional<std::size_t> errorLineNumber;
    unsigned int errorLinesCount = 0;
    float errorLinesPercent = 0.;
    double absoluteError;
    double maxAbsoluteError = 0.;
    this->msgLog += '\n';

    bool s = true;
    for (vector<double>::size_type idx = 0; idx != this->c1->getValues().size();
         ++idx) {
      absoluteError =
          std::abs(this->c1->getValues()[idx] - this->c2->getValues()[idx]);
      // a NaN is reported as the maximum error
      if ((!tfel::math::ieee754::isnan(maxAbsoluteError)) &&
          (tfel::math::ieee754::isnan(absoluteError) ||
           (maxAbsoluteError < absoluteError))) {
        maxAbsoluteError = absoluteError;
        errorLineNumber = idx;
      }
      // the NaN is tested explicitly, as -ffast-math assumes that the
      // comparisons never involve one
      if (tfel::math::ieee754::isnan(absoluteError) ||
          (absoluteError > this->prec)) {
        s = false;
        errorLinesCount++;
      }
    }

    if (!s) {
      this->msgLog += "*** ";
    }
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
      this->msgLog +=
          " failed (" + this->name + " check).\n    Maximum absolute error : ";
      this->msgLog += tfel::utilities::convert(maxAbsoluteError);
      this->msgLog +=
          this->getLocation(errorLineNumber) +
          "\n    Failed comparisons (for column) : " +
          std::to_string(errorLinesCount) + " / " +
          std::to_string(this->c1->getValues().size()) + " (" +
          tfel::utilities::convert(errorLinesPercent) +
          " %)\n    Threshold : abs = " + tfel::utilities::convert(this->prec) +
          "\n";
      this->success = false;
    } else {
      this->msgLog +=
          " succeed (" + this->name +
          " check).\n    Maximum absolute error : " +
          tfel::utilities::convert(maxAbsoluteError) +
          "\n    Threshold : abs = " + tfel::utilities::convert(this->prec) +
          "\n";
    }
  }

}  // end of namespace tfel::check
