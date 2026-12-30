/*!
 * \file   mfront/include/MFront/MFrontModelInterfaceProxy.hxx
 * \brief  
 * \author Helfer Thomas
 * \date   09 nov 2006
 * \copyright Copyright (C) 2006-present CEA, EDF R&D. All rights 
 * reserved. 
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef _LIB_MFRONTMODELINTERFACEPROXY_HXX_
#define _LIB_MFRONTMODELINTERFACEPROXY_HXX_ 

#include<string>

#include"MFront/MFrontModelInterfaceFactory.hxx"
#include"MFront/MFrontModelVirtualInterface.hxx"

namespace mfront{

  template<typename Interface>
  struct MFrontModelInterfaceProxy
  {
    MFrontModelInterfaceProxy();

    static MFrontModelVirtualInterface* createInterface();
  };

} // end of namespace mfront

#include"MFront/MFrontModelInterfaceProxy.ixx"

#endif /* _LIB_MFRONTMODELINTERFACEPROXY_HXX */
