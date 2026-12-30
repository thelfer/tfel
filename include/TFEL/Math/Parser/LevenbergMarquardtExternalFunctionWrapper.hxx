/*!
 * \file
 * include/TFEL/Math/LevenbergMarquardt/LevenbergMarquardtExternalFunctionWrapper.hxx
 * \brief
 * \author Thomas Helfer
 * \date 24/02/2010
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_LEVENBERGMARQUARDTEXTERNALFUNCTIONWRAPPER_HXX
#define LIB_LEVENBERGMARQUARDTEXTERNALFUNCTIONWRAPPER_HXX

#include <memory>
#include "TFEL/Config/TFELConfig.hxx"
#include "TFEL/Math/vector.hxx"
#include "TFEL/Math/Parser/ExternalFunction.hxx"

namespace tfel::math::parser {

  struct TFELMATHPARSER_VISIBILITY_EXPORT
      LevenbergMarquardtExternalFunctionWrapper {
    using size_type = tfel::math::vector<double>::size_type;
    using NumericType = double;

    LevenbergMarquardtExternalFunctionWrapper(
        std::shared_ptr<tfel::math::parser::ExternalFunction>,
        const size_type,
        const size_type);

    [[nodiscard]] size_type getNumberOfVariables() const;
    [[nodiscard]] size_type getNumberOfParameters() const;
    void operator()(double&,
                    tfel::math::vector<double>&,
                    const tfel::math::vector<double>&,
                    const tfel::math::vector<double>&);

   private:
    std::shared_ptr<tfel::math::parser::ExternalFunction> ev;
    tfel::math::vector<std::shared_ptr<tfel::math::parser::ExternalFunction>>
        dev;
    size_type nv;
    size_type np;
  };

}  // end of namespace tfel::math::parser

#endif /* LIB_LEVENBERGMARQUARDTEXTERNALFUNCTIONWRAPPER_HXX */
