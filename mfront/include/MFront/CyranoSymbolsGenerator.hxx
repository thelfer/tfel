/*!
 * \file   CyranoSymbolsGenerator.hxx
 * \brief
 * \author Thomas Helfer
 * \date 19/07/2018
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_MFRONT_CYRANOSYMBOLSGENERATOR_HXX
#define LIB_MFRONT_CYRANOSYMBOLSGENERATOR_HXX

#include "MFront/SymbolsGenerator.hxx"

namespace mfront {

  /*!
   * \brief this class provides some helper function for behaviours
   * interfaces based on the umat standard
   */
  struct MFRONT_VISIBILITY_EXPORT CyranoSymbolsGenerator
      : public SymbolsGenerator {
    //! \brief constructor
    CyranoSymbolsGenerator();
    //
    void writeSpecificSymbols(std::ostream&,
                              const BehaviourInterfaceBase&,
                              const BehaviourDescription&,
                              const FileDescription&,
                              const std::string&) const override;
    void writeAdditionalSymbols(std::ostream&,
                                const BehaviourInterfaceBase&,
                                const BehaviourDescription&,
                                const FileDescription&,
                                const std::string&,
                                const Hypothesis) const override;
    void writeBehaviourTypeSymbols(std::ostream&,
                                   const BehaviourInterfaceBase&,
                                   const BehaviourDescription&,
                                   const std::string&) const override;
    void writeBehaviourKinematicSymbols(std::ostream&,
                                        const BehaviourInterfaceBase&,
                                        const BehaviourDescription&,
                                        const std::string&) const override;
    [[nodiscard]] bool handleStrainMeasure() const override;
    //! \brief destructor
    ~CyranoSymbolsGenerator() override;
  };  // end of struct CyranoSymbolsGenerator

}  // end of namespace mfront

#endif /* LIB_MFRONT_CYRANOSYMBOLSGENERATOR_HXX */
