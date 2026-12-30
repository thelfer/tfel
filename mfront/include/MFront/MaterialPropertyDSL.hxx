/*!
 * \file   mfront/include/MFront/MaterialPropertyDSL.hxx
 * \brief
 *
 * \author Thomas Helfer
 * \date 06/06/2007
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_MATERIALPROPERTYDSL_HXX
#define LIB_MATERIALPROPERTYDSL_HXX

#include <set>
#include <string>
#include "MFront/DSLBase.hxx"
#include "MFront/LawFunction.hxx"
#include "MFront/VariableBoundsDescription.hxx"
#include "MFront/MaterialPropertyDescription.hxx"

namespace mfront {

  // forward declaration
  struct AbstractMaterialPropertyInterface;

  /*!
   * \return if the given name is valid
   * \param[in] n: behaviour name
   */
  MFRONT_VISIBILITY_EXPORT bool isValidMaterialPropertyName(const std::string&);

  /*!
   * \brief domain specific language handling material properties
   */
  struct MFRONT_VISIBILITY_EXPORT MaterialPropertyDSL : public DSLBase {
    //! \return the name of the parser
    static std::string getName();
    //! \return a description of the parser
    static std::string getDescription();
    /*!
     * \brief constructor
     *\param[in] opts: options passed to the DSL
     */
    explicit MaterialPropertyDSL(const DSLOptions&);
    //! \return the description of the material property treated by the DSL
    [[nodiscard]] virtual const MaterialPropertyDescription&
    getMaterialPropertyDescription() const;
    //
    [[nodiscard]] DSLTarget getTargetType() const final;
    void overrideByAParameter(const std::string&, const double) final;
    //
    [[nodiscard]] const MaterialKnowledgeDescription&
    getMaterialKnowledgeDescription() const override;
    [[nodiscard]] std::string getMaterialKnowledgeIdentifier() const override;
    [[nodiscard]] std::string getMaterialName() const override;
    [[nodiscard]] std::string getOverridableVariableNameByExternalName(
        const std::string&) const override;
    [[nodiscard]] std::map<std::string, double> getOverridenParameters()
        const override;
    void getKeywordsList(std::vector<std::string>&) const override;
    void setInterfaces(const std::set<std::string>&) override;
    void analyseFile(const std::string&,
                     const std::vector<std::string>& = {},
                     const std::map<std::string, std::string>& = {}) override;
    void analyseString(const std::string&) override;
    void importFile(const std::string&,
                    const std::vector<std::string>&,
                    const std::map<std::string, std::string>&) override;
    void endsInputFileProcessing() override;
    void makeConsistencyChecks() const override;
    //! \brief destructor
    ~MaterialPropertyDSL() override;

   protected:
    //
    typedef void (MaterialPropertyDSL::*MemberFuncPtr)();
    typedef std::map<std::string, MemberFuncPtr> CallBackContainer;
    //
    // this method is declared final to be called safely in constructors
    void reserveName(const std::string&) final;
    //
    [[nodiscard]] DSLOptions buildDSLOptions() const override;
    [[nodiscard]] std::map<std::string, int> getIntegerConstants()
        const override;
    [[nodiscard]] bool useQt() const override;
    void disableQuantitiesUsageIfNotAlreadySet() override;
    void addExternalMFrontFile(const std::string&,
                               const std::vector<std::string>&,
                               const tfel::utilities::DataMap&) override;
    void treatUnknownKeyword() override;
    [[nodiscard]] bool isNameReserved(const std::string&) const override;
    [[nodiscard]] std::string getClassName() const override;
    void addMaterialLaw(const std::string&) override;
    [[nodiscard]] std::shared_ptr<MaterialPropertyDescription>
    handleMaterialPropertyDescription(const std::string&) override;
    void appendToIncludes(const std::string&) override;
    void appendToMembers(const std::string&) override;
    void appendToPrivateCode(const std::string&) override;
    void appendToSources(const std::string&) override;
    void generateOutputFiles() override;
    void addStaticVariableDescription(
        const StaticVariableDescription&) override;
    [[nodiscard]] int getIntegerConstant(const std::string&) const override;
    void setUnitSystem(const std::string_view) override;
    void setNumericType(const std::string_view) override;
    void setMaterial(const std::string&) override;
    void setMaterialKnowledgeIdentifier(const std::string&) override;
    //! \brief method called by the analyseFile and analyseString method
    virtual void analyse();
    /*!
     * \brief add a new interface
     * \param[in] n: interface name
     */
    virtual void addInterface(const std::string&);
    //! \brief treat the `UseQt` keyword
    virtual void treatUseQt();
    //! \brief treat the `@Library` keyword
    virtual void treatLibrary();
    //! \brief treat the `@Output` keyword
    virtual void treatOutput();
    //! \brief treat the `@Input` keyword
    virtual void treatInput();
    //! \brief treat the `@Law` keyword
    virtual void treatLaw();
    //! \brief treat the `@Function` keyword
    virtual void treatFunction();
    //! \brief treat the `@Data` keyword
    virtual void treatData();
    //! \brief auxiliary method to treat constant data
    void treatDataWithoutInput();
    //! \brief auxiliary method to treat data for one input
    void treatDataWithOneInput();
    /*!
     * treat the setGlossaryName and the setEntryName method for
     * inputs or output.
     */
    virtual void treatMethod();
    //! \brief treat the `@Interface` keyword
    virtual void treatInterface();
    //! \brief treat the `@Parameter` keyword
    virtual void treatParameter();
    //! \brief treat the `@Constant` keyword
    virtual void treatConstant();
    //! \brief treat the `@Bounds` keyword
    virtual void treatBounds();
    //! \brief treat the `@PhysicalBounds` keyword
    virtual void treatPhysicalBounds();
    //! \brief perform pedantic checks
    virtual void doPedanticChecks() const;
    //
    void registerNewCallBack(const std::string&, const MemberFuncPtr);
    /*!
     * \brief method that shall be called when all variables are declared.
     *
     * This method overrides variables by parameters
     */
    void finalizeVariablesDeclaration();
    //! \brief description of the material property
    MaterialPropertyDescription md;
    //! \brief overriding parameters
    std::map<std::string, double> overriding_parameters;
    //! \brief list of registred interfaces
    std::map<std::string, std::shared_ptr<AbstractMaterialPropertyInterface>>
        interfaces;
    //! \brief list of resgistred keywords
    std::set<std::string> registredKeyWords;
    //! \brief map of callbacks used during the file interpretation
    CallBackContainer callBacks;
    /*!
     * a temporary object used to store the name of the variable on
     * which a method is called
     */
    std::string currentVar;
  };  // end of class MaterialPropertyDSL

}  // end of namespace mfront

#endif /* LIB_MATERIALPROPERTYDSL_HXX */
