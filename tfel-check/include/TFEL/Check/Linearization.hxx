/*!
 * \file Linearization.hxx
 *
 *  Created on: 13 mai 2013
 *      Author: rp238441
 *
 *  \class Linearization
 *  \brief Class that makes that stores values for a linear interpolation
 *
 *  Class that makes that stores values for a linear interpolation based on
 * TFEL's MLPITestEvolution \copyright Copyright (C) 2006-present CEA, EDF R&D.
 * All rights reserved. This project is publicly released under either the GNU
 * GPL Licence with linking exception or the CECILL-A licence. A copy of thoses
 * licences are delivered with the sources of TFEL. CEA or EDF may also
 * distribute this project under specific licensing conditions.
 */

#ifndef LIB_TFELCHECK_LINEARIZATION_HXX
#define LIB_TFELCHECK_LINEARIZATION_HXX

#include <map>
#include <vector>
#include "TFEL/Check/TFELCheckConfig.hxx"

namespace tfel::check {

  struct TFELCHECK_VISIBILITY_EXPORT Linearization {
    //! \brief constructor
    Linearization();
    //! \brief move constructor
    Linearization(Linearization&&) noexcept;
    //! \brief copy constructor
    Linearization(const Linearization&);
    //! \brief move assignement
    Linearization& operator=(Linearization&&) noexcept;
    //! \brief copy assignement
    Linearization& operator=(const Linearization&);
    /*!
     * \param[in] times
     * \param[in] values
     */
    Linearization(const std::vector<double>&, const std::vector<double>&);
    //! \brief destructor
    ~Linearization();
    //! \return the value at time in parameter
    [[nodiscard]] double operator()(const double x) const;
    //! \return true if the evolution is constant
    [[nodiscard]] bool isConstant() const;

   private:
    std::map<double, double> values; /*< the times and values */
  };

}  // end of namespace tfel::check

#endif /* LIB_TFELCHECK_LINEARIZATION_HXX */
