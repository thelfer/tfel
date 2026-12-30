/*! 
 * \file  mfront/include/MFront/MFrontImplicitParserII.hxx
 * \brief
 * \author Helfer Thomas
 * \brief 18 févr. 2013
 * \copyright Copyright (C) 2006-present CEA, EDF R&D. All rights 
 * reserved. 
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef _LIB_MFRONT_MFRONTIMPLICITPARSERII_H_
#define _LIB_MFRONT_MFRONTIMPLICITPARSERII_H_ 

#include"MFront/MFrontImplicitParserBase.hxx"

namespace mfront
{

  /*!
   *
   */
  struct MFrontImplicitParserII
    : public MFrontImplicitParserBase
  {

    MFrontImplicitParserII();

    static std::string 
    getName(void);

    static std::string 
    getDescription(void);

  }; // end of struct MFrontImplicitParserII

} // end of namespace mfront

#endif /* _LIB_MFRONT_MFRONTIMPLICITPARSERII_H */

