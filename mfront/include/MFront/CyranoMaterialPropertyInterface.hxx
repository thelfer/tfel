/*!
 * \file   mfront/include/MFront/CyranoMaterialPropertyInterface.hxx
 * \brief  This file declares the CyranoMaterialPropertyInterface class
 * \author Thomas Helfer
 * \date 06/05/2008
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_MFRONT_CYRANOMATERIALPROPERTYINTERFACE_HXX
#define LIB_MFRONT_CYRANOMATERIALPROPERTYINTERFACE_HXX

#include "MFront/GenericMaterialPropertyInterfaceBase.hxx"

namespace mfront {

  /*!
   * \brief material properties' interface for EDF' `Cyrano` fuel
   * performance code.
   */
  struct CyranoMaterialPropertyInterface
      : public GenericMaterialPropertyInterfaceBase {
    //! \return the interface name
    [[nodiscard]] static std::string getName();
    //! \brief default constructor
    CyranoMaterialPropertyInterface();
    //! \brief destructor
    ~CyranoMaterialPropertyInterface() override;

   protected:
    [[nodiscard]] TypesDescription getTypesDescription(
        const MaterialPropertyDescription&) const override;
    [[nodiscard]] std::vector<std::string> getInterfaceHeaderFiles()
        const override;
    [[nodiscard]] std::string getInterfaceName() const override;
    [[nodiscard]] std::string getInterfaceNameInCamelCase() const override;
    [[nodiscard]] std::string getInterfaceNameInUpperCase() const override;
    [[nodiscard]] std::string getOutOfBoundsPolicyEnumerationPrefix()
        const override;
  };  // end of CyranoMaterialPropertyInterface

}  // end of namespace mfront

#endif /* LIB_MFRONT_CYRANOMATERIALPROPERTYINTERFACE_HXX */
