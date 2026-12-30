/*!
 * \file   mfront/include/MFront/MFrontModelInterfaceProxy.ixx
 * \brief  
 * 
 * \author Helfer Thomas
 * \date   09 nov 2006
 * \copyright Copyright (C) 2006-present CEA, EDF R&D. All rights 
 * reserved. 
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef _LIB_MFRONTMODELINTERFACEPROXY_IXX_
#define _LIB_MFRONTMODELINTERFACEPROXY_IXX_ 

namespace mfront{

  template<typename Interface>
  MFrontModelInterfaceProxy<Interface>::MFrontModelInterfaceProxy()
  {
    typedef MFrontModelInterfaceFactory MBIF;
    MBIF& mbif = MBIF::getMFrontModelInterfaceFactory();
    mbif.registerInterfaceCreator(Interface::getName(),&createInterface);
  }
  
  template<typename Interface>
  MFrontModelVirtualInterface* 
  MFrontModelInterfaceProxy<Interface>::createInterface()
  {
    return new Interface;
  }

} // end of namespace mfront

#endif /* _LIB_MFRONTMODELINTERFACEPROXY_IXX */
