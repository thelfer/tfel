/*!
 * \file   AbaqusInterfaceBase.hxx
 * \brief
 * \author Thomas Helfer
 * \date 17/03/2016
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_MFRONT_ABAQUSINTERFACEBASE_HXX
#define LIB_MFRONT_ABAQUSINTERFACEBASE_HXX

#include <string>
#include <iosfwd>

#include "MFront/UMATInterfaceBase.hxx"

namespace mfront {

  /*!
   * \brief base class for the interfaces to:
   * - the Abaqus Standard finite element solver (see `AbaqusInterface`)
   * - the Abaqus Explicit finite element solver (see `AbaqusExplicitInterface`)
   */
  struct AbaqusInterfaceBase : public UMATInterfaceBase {
    /*!
     * \return the name of the attribute storing the finite strain strategy
     * selected for the given interface
     * \param[in] i: name of the interface, as returned by `getInterfaceName`
     *
     * \note the `abaqus` and `abaqusexplicit` interfaces may be used in the
     * same call to `mfront`: each interface stores its own options.
     */
    [[nodiscard]] static std::string getFiniteStrainStrategyAttributeName(
        const std::string&);
    /*!
     * \return the name of the attribute storing the orthotropy management
     * policy selected for the given interface
     * \param[in] i: name of the interface, as returned by `getInterfaceName`
     */
    [[nodiscard]] static std::string getOrthotropyManagementPolicyAttributeName(
        const std::string&);
    /*!
     * \param[in] bd: behaviour description
     * \param[in] fs: finite strain strategy
     *
     * This method is used to see if the given finite strain strategy
     * can be used with this behaviour:
     * - the behaviour must be strain based.
     * - if a strain measure is defined, the finite strain strategy
     *   must match this choice.
     */
    static void checkFiniteStrainStrategyDefinitionConsistency(
        const BehaviourDescription&, const std::string&);
    /*!
     * \param[in] i: name of the interface
     * \param[in] bd: behaviour description.
     *
     * If a strain measure and a finite strain strategy are defined,
     * this method checks they are compatible.
     */
    static void checkFiniteStrainStrategyDefinitionConsistency(
        const std::string&, const BehaviourDescription&);
    /*!
     * \brief check if the behaviour has been associated to a strain
     * measure or if a finite strain strategy has been defined.
     * \param[in] i: name of the interface
     * \param[in] bd: behaviour description.
     */
    [[nodiscard]] static bool hasFiniteStrainStrategy(
        const std::string&, const BehaviourDescription&);
    /*!
     * \brief check if the behaviour has been associated to a strain
     * measure or if a finite strain strategy has been defined.
     * \param[in] i: name of the interface
     * \param[in] bd: behaviour description.
     */
    [[nodiscard]] static std::string getFiniteStrainStrategy(
        const std::string&, const BehaviourDescription&);
    /*!
     * \brief check if the orthotropy management policy defined is
     * consistent with the behaviour.
     * \param[in] i: name of the interface
     * \param[in] bd: behaviour description.
     */
    static void checkOrthotropyManagementPolicyConsistency(
        const std::string&, const BehaviourDescription&);
    /*!
     * \param[in] i: name of the interface
     * \param[in] bd: behaviour description.
     */
    [[nodiscard]] static bool hasOrthotropyManagementPolicy(
        const std::string&, const BehaviourDescription&);
    /*!
     * \param[in] i: name of the interface
     * \param[in] bd: behaviour description.
     */
    [[nodiscard]] static std::string getOrthotropyManagementPolicy(
        const std::string&, const BehaviourDescription&);
    //! \brief destructor
    ~AbaqusInterfaceBase() override;

   protected:
    //
    void writeMTestFileGeneratorSetModellingHypothesis(
        std::ostream&) const override;
    [[nodiscard]] std::string getLibraryName(
        const BehaviourDescription&) const override;
    [[nodiscard]] std::string getFunctionNameBasis(
        const std::string&) const override;
    /*!
     * \brief return the state variable offset used for variables used
     * internally by the abaqus interface
     * \param[in] mb: behaviour description
     * \param[in] h:  modelling hypothesis
     */
    [[nodiscard]] virtual unsigned short getStateVariablesOffset(
        const BehaviourDescription&, const Hypothesis) const;
    //! \return the list of supported keywords
    [[nodiscard]] virtual std::vector<std::string> getCommonKeywords() const;
    /*!
     * \param[in,out] bd: behaviour description
     * \param[in] k  : keyword treated
     * \param[in] p  : iterator to the current token
     * \param[in] pe : iterator past the end of the file
     * \return a pair. The first entry is true if the keyword was
     * treated by the interface. The second entry is an iterator after
     * the last token treated.
     */
    [[nodiscard]] virtual std::pair<bool, tokens_iterator> treatCommonKeywords(
        BehaviourDescription&,
        const std::string&,
        tokens_iterator,
        const tokens_iterator);
    /*!
     * \brief write a  specialisation of the AbaqusTraits class
     * \param[in] out : ouptut file
     * \param[in] mb  : behaviour description
     * \param[in] h   : modelling hypothesis
     */
    virtual void writeAbaqusBehaviourTraits(std::ostream&,
                                            const BehaviourDescription&,
                                            const Hypothesis) const;
    /*!
     * \return the name of the function generated by the interface
     * \param[in] n: name of the behaviour as defined by interface
     *               (generally taking into account the material
     *               and the behaviour name)
     * \param[in] h: modelling hypothesis
     */
    [[nodiscard]] virtual std::string getFunctionNameForHypothesis(
        const std::string&, const Hypothesis) const;
    /*!
     * \return the list of modelling hypotheses treated by the interface
     * \param[in] mb : behaviour description
     */
    [[nodiscard]] std::set<Hypothesis> getModellingHypothesesToBeTreated(
        const BehaviourDescription&) const override;
    /*!
     * \return the input file example
     * \param[in] mb: behaviour description
     * \param[in] fd: file description
     * \param[in] b: if true, write the example for
     * Abaqus-Standard. If false, write the example for
     * Abaqus-Explicit
     */
    virtual void writeInputFileExample(const BehaviourDescription&,
                                       const FileDescription&,
                                       const bool) const;

    virtual void writeDepvar(std::ostream&,
                             int&,
                             const Hypothesis&,
                             const VariableDescription&,
                             const std::string&) const;
  };  // end of struct AbaqusInterfaceBase

}  // end of namespace mfront

#endif /* LIB_MFRONT_ABAQUSINTERFACEBASE_HXX */
