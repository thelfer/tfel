/*!
 * \file   mfront/include/MFront/OpenRadiossInterface.hxx
 * \brief
 * \author Thomas Helfer
 * \date   16 mars 2026
 * \copyright Copyright (C) 2006-2026 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence
 * or the CECILL-A licence. A copy of thoses licences are delivered
 * with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_MFRONT_OPENRADIOSSINTERFACE_HXX
#define LIB_MFRONT_OPENRADIOSSINTERFACE_HXX

#include "MFront/GenericBehaviourInterface.hxx"

namespace mfront {

  /*!
   * Interface dedicated to the OpenRadioss finite element solver
   */
  struct OpenRadiossInterface : public GenericBehaviourInterface {
    //! \return the name of the interface
    static std::string getName();
    //! \brief attribute storing the volumetric correction policy
    //! ('native', the default, or 'behaviour')
    static const char* const volumetricCorrectionPolicy;
    //! \brief attribute storing the user material law number (1..99)
    //! selected by the @OpenRadiossMaterialNumber keyword
    static const char* const materialNumber;
    //! \brief attribute storing the frame policy for orthotropic
    //! behaviours ('legacy', the default, or 'objective'), selected by
    //! the @OpenRadiossFramePolicy keyword
    static const char* const framePolicy;
    //! \brief attribute storing the initial-stiffness policy for
    //! orthotropic behaviours ('native', the default, or 'strict'),
    //! selected by the @OpenRadiossStiffnessPolicy keyword
    static const char* const stiffnessPolicy;
    /*!
     * \brief return the user material law number stored in the
     * behaviour attributes (1 by default)
     * \param[in] bd: behaviour description
     */
    static unsigned short getMaterialNumber(const BehaviourDescription&);
    /*!
     * \brief return the zero-padded two-digit string of the user
     * material law number (e.g. '07' for 7)
     * \param[in] bd: behaviour description
     */
    static std::string getMaterialNumberString(const BehaviourDescription&);
    std::string getInterfaceName() const override;
    std::string getLibraryName(const BehaviourDescription&) const override;
    //
    std::pair<bool, tokens_iterator> treatKeyword(
        BehaviourDescription&,
        const std::string&,
        const std::vector<std::string>&,
        tokens_iterator,
        const tokens_iterator) override;
    std::set<Hypothesis> getModellingHypothesesToBeTreated(
        const BehaviourDescription&) const override;
    void endTreatment(const BehaviourDescription&,
                      const FileDescription&) const override;
    void getTargetsDescription(TargetsDescription&,
                               const BehaviourDescription&) override;
    //! \brief destructor
    ~OpenRadiossInterface() override;
  };
}  // end of namespace mfront

#endif /* LIB_MFRONT_OPENRADIOSSINTERFACE_HXX */
