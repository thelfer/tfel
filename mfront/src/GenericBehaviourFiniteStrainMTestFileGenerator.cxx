/*!
 * \file   mfront/src/GenericBehaviourFiniteStrainMTestFileGenerator.cxx
 * \brief
 * \author Thomas Helfer
 * \brief  10 juil. 2013
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include <cmath>
#include <ostream>
#include <stdexcept>
#include <algorithm>
#include "TFEL/Raise.hxx"
#include "TFEL/Math/General/MathConstants.hxx"
#include "MFront/GenericBehaviourFiniteStrainMTestFileGenerator.hxx"

namespace mfront {

  GenericBehaviourFiniteStrainMTestFileGenerator::
      GenericBehaviourFiniteStrainMTestFileGenerator(const char* const l,
                                                     const char* const b)
      : library(l), behaviour(b) {
    std::fill(this->F0, this->F0 + 9, 0.);
    std::fill(this->F1, this->F1 + 9, 0.);
    std::fill(this->stress, this->stress + 6, 0.);
  }  // end of GenericBehaviourFiniteStrainMTestFileGenerator

  void
  GenericBehaviourFiniteStrainMTestFileGenerator::writeBehaviourDeclaration(
      std::ostream& os) const {
#if defined _WIN32 || defined _WIN64 || defined __CYGWIN__
    os << "@Behaviour<generic> '" << this->library << ".dll' '"
       << this->behaviour << "';" << std::endl;
#else
    os << "@Behaviour<generic> '" << this->library << ".so' '"
       << this->behaviour << "';" << std::endl;
#endif
  }  // end of writeBehaviourDeclaration

  void GenericBehaviourFiniteStrainMTestFileGenerator::
      setDeformationGradientTensorAtTheBeginningOfTheTimeStep(
          const MTestFileGeneratorValues& F) {
    this->F0[0] = F[0];
    this->F0[1] = F[1];
    this->F0[2] = F[2];
    if (this->getTensorSize() >= 5u) {
      this->F0[3] = F[3];
      this->F0[4] = F[4];
      if (this->getTensorSize() == 9u) {
        this->F0[5] = F[5];
        this->F0[6] = F[6];
        this->F0[7] = F[7];
        this->F0[8] = F[8];
      }
    }
  }  // end of setDeformationGradientTensorAtTheBeginningOfTheTimeStep

  void GenericBehaviourFiniteStrainMTestFileGenerator::
      setDeformationGradientTensorAtTheEndOfTheTimeStep(
          const MTestFileGeneratorValues& F) {
    this->F1[0] = F[0];
    this->F1[1] = F[1];
    this->F1[2] = F[2];
    if (this->getTensorSize() >= 5u) {
      this->F1[3] = F[3];
      this->F1[4] = F[4];
      if (this->getTensorSize() == 9u) {
        this->F1[5] = F[5];
        this->F1[6] = F[6];
        this->F1[7] = F[7];
        this->F1[8] = F[8];
      }
    }
  }  // end of setDeformationGradientTensorAtTheEndOfTheTimeStep

  void GenericBehaviourFiniteStrainMTestFileGenerator::setStressTensor(
      const MTestFileGeneratorValues& s) {
    s.copy(this->stress, this->getStensorSize());
  }  // end of GenericBehaviourFiniteStrainMTestFileGenerator::setStressTensor

  void GenericBehaviourFiniteStrainMTestFileGenerator::writeGradients(
      std::ostream& os) const {
    const auto& n = this->getDeformationGradientComponentsNames();
    tfel::raise_if(
        this->times.size() != 2,
        "GenericBehaviourFiniteStrainMTestFileGenerator::writeGradients: "
        "invalid number of times");
    const auto t0 = *(this->times.begin());
    const auto t1 = *(this->times.rbegin());
    os << "@Stress {";
    os.precision(14);
    unsigned short i = 0;
    for (i = 0; i != this->getStensorSize();) {
      os << this->stress[i];
      if (++i != this->getStensorSize()) {
        os << ",";
      }
    }
    os << "};\n\n"
       << "@DeformationGradient {";
    i = 0;
    for (auto p = n.begin(); p != n.end(); ++i) {
      os.precision(14);
      os << this->F0[i];
      if (++p != n.end()) {
        os << ",";
      }
    }
    os << "};\n";
    i = 0;
    for (auto p = n.begin(); p != n.end(); ++p, ++i) {
      using tfel::material::ModellingHypothesis;
      // the axial deformation gradient is not an unknown of MTest in
      // plane strain (one) and in plane stress (computed by the behaviour)
      if (((i == 2) &&
           ((this->hypothesis == ModellingHypothesis::PLANESTRAIN) ||
            (this->hypothesis == ModellingHypothesis::PLANESTRESS))) ||
          ((i == 1) &&
           (this->hypothesis ==
            ModellingHypothesis::AXISYMMETRICALGENERALISEDPLANESTRESS))) {
        continue;
      }
      os.precision(14);
      os << "@ImposedDeformationGradient<evolution> '" << *p << "' {" << t0
         << ":" << this->F0[i] << "," << t1 << ":" << this->F1[i] << "};\n";
    }
    os << '\n';
  }  // end of writeGradients

  GenericBehaviourFiniteStrainMTestFileGenerator::
      ~GenericBehaviourFiniteStrainMTestFileGenerator() = default;

}  // end of namespace mfront
