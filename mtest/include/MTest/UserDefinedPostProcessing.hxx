/*!
 * \file   UserDefinedPostProcessing.hxx
 * \brief
 * \author Thomas Helfer
 * \date 27/02/2018
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of theses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_MTEST_USERDEFINEDPOSTPROCESSING_HXX
#define LIB_MTEST_USERDEFINEDPOSTPROCESSING_HXX

#include <map>
#include <memory>
#include <vector>
#include <string>
#include <fstream>
#include <functional>
#include "TFEL/Math/Evaluator.hxx"
#include "MTest/Config.hxx"
#include "MTest/Types.hxx"

namespace mtest {

  // forward declaration
  struct Behaviour;
  // forward declaration
  struct CurrentState;

  //! \brief class handling a user defined postprocessing
  struct MTEST_VISIBILITY_EXPORT UserDefinedPostProcessing {
    /*!
     * \brief constructor
     * \param[in] b: behaviour
     * \param[in] e: evolution manager
     * \param[in] f: file name
     * \param[in] ps: list of postprocessings
     */
    UserDefinedPostProcessing(const Behaviour&,
                              const EvolutionManager&,
                              const std::string&,
                              const std::vector<std::string>&);
    /*!
     * \param[in] s: current material state
     * \param[in] t  : time
     * \param[in] dt : time increment
     */
    void exe(const CurrentState&, const real, const real);
    //! destructor
    ~UserDefinedPostProcessing();

   private:
    //! \brief manager of the externally defined functions used by the
    //! post-processings
    //! \note the evaluators hold weak references to this manager, which
    //! must therefore be stored here (see GH-1541)
    std::shared_ptr<tfel::math::parser::ExternalFunctionManager> manager;
    //! list of post-processings
    std::vector<std::shared_ptr<tfel::math::Evaluator>> postprocessings;
    //! list of function object used to retrieve values from the current state
    std::map<std::string, std::function<real(const CurrentState&)>> extractors;
    //! evolution manager
    const EvolutionManager& evm;
    //! output file
    std::ofstream out;
  };  // end of UserDefinedPostProcessing

}  // end of namespace mtest

#endif /* LIB_MTEST_USERDEFINEDPOSTPROCESSING_HXX */
