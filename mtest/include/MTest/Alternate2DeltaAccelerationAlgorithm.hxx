/*!
 * \file  mtest/include/MTest/Alternate2DeltaAccelerationAlgorithm.hxx
 * \brief
 * \author RAMIERE Isabelle
 * \brief 19 mars 2015
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_MTEST_MTEST_MTESTALTERNATE2DELTAACCELERATIONALGORITHM_HXX
#define LIB_MTEST_MTEST_MTESTALTERNATE2DELTAACCELERATIONALGORITHM_HXX

#include "MTest/Config.hxx"
#include "MTest/AccelerationAlgorithm.hxx"

namespace mtest {

  //! \brief This class implements the secant acceleration algorithm.
  struct MTEST_VISIBILITY_EXPORT Alternate2DeltaAccelerationAlgorithm
      : public AccelerationAlgorithm {
    //! \brief default constructor
    Alternate2DeltaAccelerationAlgorithm();
    //
    [[nodiscard]] std::string getName() const override;
    void initialize(const unsigned short) override;
    void setParameter(const std::string&, const std::string&) override;
    void preExecuteTasks() override;
    void execute(tfel::math::vector<real>&,
                 const tfel::math::vector<real>&,
                 const tfel::math::vector<real>&,
                 const real,
                 const real,
                 const unsigned short) override;
    void postExecuteTasks() override;
    //! \brief destructor
    ~Alternate2DeltaAccelerationAlgorithm() override;

   protected:
    tfel::math::vector<real> asa_u0;
    tfel::math::vector<real> asa_u1;
    tfel::math::vector<real> asa_du0;
    tfel::math::vector<real> asa_du1;
    tfel::math::vector<real> asa_d2u;
    tfel::math::vector<real> asa_r0;
    tfel::math::vector<real> asa_r1;
    tfel::math::vector<real> asa_dr0;
    tfel::math::vector<real> asa_dr1;
    tfel::math::vector<real> asa_d2r;
    //! trigger
    int asat;
  };  // end of struct Alternate2DeltaAccelerationAlgorithm

}  // end of namespace mtest

#endif /* LIB_MTEST_MTEST_MTESTALTERNATE2DELTAACCELERATIONALGORITHM_HXX */
