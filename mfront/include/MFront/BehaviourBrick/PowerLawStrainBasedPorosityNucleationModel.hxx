/*!
 * \file
 * include/MFront/BehaviourBrick/PowerLawStrainBasedPorosityNucleationModel.hxx
 * \brief
 * \author Thomas Helfer
 * \date 05/04/2020
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_MFRONT_BEHAVIOURBRICK_POWERLAWSTRAINBASEDPOROSITYNUCLEATIONMODEL_HXX
#define LIB_MFRONT_BEHAVIOURBRICK_POWERLAWSTRAINBASEDPOROSITYNUCLEATIONMODEL_HXX

#include "MFront/BehaviourBrick/StrainBasedPorosityNucleationModelBase.hxx"

namespace mfront::bbrick {

  /*!
   * \brief strain version of the power law nucleation model
   */
  struct PowerLawStrainBasedPorosityNucleationModel final
      : StrainBasedPorosityNucleationModelBase {
    //! \brief destructor
    ~PowerLawStrainBasedPorosityNucleationModel() override;

   protected:
    [[nodiscard]] std::string getModelName() const override;
    [[nodiscard]] bool requiresLimitOnNucleationPorosity() const override;
    [[nodiscard]] std::vector<MaterialCoefficientDescription>
    getMaterialCoefficientDescriptions() const override;
  };  // end of struct PowerLawStrainBasedPorosityNucleationModel

}  // end of namespace mfront::bbrick

#endif /* LIB_MFRONT_BEHAVIOURBRICK_POWERLAWSTRAINBASEDPOROSITYNUCLEATIONMODEL_HXX \
        */
