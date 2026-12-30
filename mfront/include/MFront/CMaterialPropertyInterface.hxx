/*!
 * \file   mfront/include/MFront/CMaterialPropertyInterface.hxx
 * \brief  This file declares the CMaterialPropertyInterface class
 * \author Thomas Helfer
 * \date 06/05/2008
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_CMATERIALPROPERTYINTERFACE_HXX
#define LIB_CMATERIALPROPERTYINTERFACE_HXX

#include <vector>
#include "MFront/CMaterialPropertyInterfaceBase.hxx"

namespace mfront {

  struct CMaterialPropertyInterface : public CMaterialPropertyInterfaceBase {
    static std::string getName();
    //
    [[nodiscard]] std::vector<std::string> getSupportedNumericTypes()
        const override;

    CMaterialPropertyInterface();
    /*!
     * \param[in] k  : keyword treated
     * \param[in] i:   list of interfaces to which the keyword is restricted
     * \param[in] p  : iterator to the current token
     * \param[in] pe : iterator past the end of the file
     * \return a pair. The first entry is true if the keyword was
     * treated by the interface. The second entry is an iterator after
     * the last token treated.
     */
    std::pair<bool, tokens_iterator> treatKeyword(
        const std::string&,
        const std::vector<std::string>&,
        tokens_iterator,
        const tokens_iterator) override;
    /*!
     * \brief : fill the target descripton
     * \param[out] d   : target description
     * \param[in]  mpd : material property description
     */
    void getTargetsDescription(
        TargetsDescription&, const MaterialPropertyDescription&) const override;
    /*!
     * \param[out] os:  output file stream
     * \param[in]  mpd: material property description
     */
    void writeInterfaceSymbol(
        std::ostream&, const MaterialPropertyDescription&) const override;
    //! destructor
    ~CMaterialPropertyInterface() override;

   protected:
    /*!
     * \return the name of the generated library
     * \param[in] mpd: material property description
     */
    [[nodiscard]] virtual std::string getGeneratedLibraryName(
        const MaterialPropertyDescription&) const;

    void writeBeginHeaderNamespace(std::ostream&) const override;

    void writeEndHeaderNamespace(std::ostream&) const override;

    void writeBeginSrcNamespace(std::ostream&) const override;

    void writeEndSrcNamespace(std::ostream&) const override;
    /*!
     * \param[in] m: material name
     * \param[in] c: class name
     */
    [[nodiscard]] std::string getHeaderFileName(
        const std::string&, const std::string&) const override;
    /*!
     * \param[in] m: material name
     * \param[in] c: class name
     */
    [[nodiscard]] std::string getSrcFileName(const std::string&,
                                             const std::string&) const override;
    /*!
     * \param[in] mpd: material property description
     */
    [[nodiscard]] std::string getFunctionName(
        const MaterialPropertyDescription&) const override;

    /*!
     * \param[in] mpd: material property description
     */
    [[nodiscard]] std::string getCheckBoundsFunctionName(
        const MaterialPropertyDescription&) const override;
    /*!
     * \return true if a check bounds function is required
     */
    [[nodiscard]] bool requiresCheckBoundsFunction() const override;
  };  // end of CMaterialPropertyInterface

}  // end of namespace mfront

#endif /* LIB_CMATERIALPROPERTYINTERFACE_HXX */
