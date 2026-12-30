/*!
 * \file   mfront/include/MFront/ExcelMaterialPropertyInternalInterface.hxx
 * \brief  This file declares the ExcelMaterialPropertyInternalInterface class
 * \author Thomas Helfer
 * \date 06/05/2008
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_MFRONT_MFRONTEXCELLAWINTERNALINTERFACE_HXX
#define LIB_MFRONT_MFRONTEXCELLAWINTERNALINTERFACE_HXX

#include <vector>
#include "MFront/CMaterialPropertyInterface.hxx"

namespace mfront {

  /*!
   * An interface used to generate the dll to be called by excel.
   * This interface is called by the Excel interface: the Excel
   * generates a VBA file who refers to the library that is generated
   * by this interface.
   * The only difference between this interface and the `C` interface
   * is the calling convention used by 32 bits windows: the `C`
   * interface uses the `__cdecl` calling convention whereas the
   * `Excel` interface uses the `__stdcall` one.
   */
  struct ExcelMaterialPropertyInternalInterface
      : public CMaterialPropertyInterface {
    /*!
     * \return the name of this interface
     */
    static std::string getName();
    //
    [[nodiscard]] std::vector<std::string> getSupportedNumericTypes()
        const override;
    //! \brief constructor
    ExcelMaterialPropertyInternalInterface();
    /*!
     * \param[out] os:  output file stream
     * \param[in]  mpd: material property description
     */
    void writeInterfaceSymbol(
        std::ostream&, const MaterialPropertyDescription&) const override;
    //! \brief destructor
    ~ExcelMaterialPropertyInternalInterface() override;

   private:
    [[nodiscard]] std::string getCallingConvention() const override;
    /*!
     * \return the name of the generated library
     * \param[in] mpd: material property description
     */
    [[nodiscard]] std::string getGeneratedLibraryName(
        const MaterialPropertyDescription&) const override;
    /*!
     * \brief write the header preprocessor directives
     * \param[in] os:  output stream
     * \param[in] mpd: material property description
     */
    void writeHeaderPreprocessorDirectives(
        std::ostream&, const MaterialPropertyDescription&) const override;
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
  };  // end of MfrontExcelLawInternalInterface

}  // end of namespace mfront

#endif /* LIB_MFRONT_MFRONTEXCELLAWINTERNALINTERFACE_HXX */
