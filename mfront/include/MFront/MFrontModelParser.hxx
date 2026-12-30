/*! 
 * \file  mfront/include/MFront/MFrontModelParser.hxx
 * \brief
 * \author Helfer Thomas
 * \brief 11 jun 2010
 * \copyright Copyright (C) 2006-present CEA, EDF R&D. All rights 
 * reserved. 
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef _LIB_MFRONTMODELPARSER_H_
#define _LIB_MFRONTMODELPARSER_H_ 

#include"MFront/MFrontModelParserBase.hxx"

namespace mfront{

  struct MFrontModelParser
    : public MFrontModelParserBase<MFrontModelParser>
  {

    static std::string
    getName(void);

    static std::string
    getDescription(void);

    virtual void
    treatFile(const std::string&,
	      const std::vector<std::string>&);

    virtual void
    setInterfaces(const std::set<std::string>&);

  }; // end of MFrontModelParser

} // end of namespace mfront

#endif /* _LIB_MFRONTMODELPARSER_H */

