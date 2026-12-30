/*! 
 * \file  mfront/include/MFront/MFrontFileDescription.hxx
 * \brief
 * \author Helfer Thomas
 * \brief 14 jun 2010
 * \copyright Copyright (C) 2006-present CEA, EDF R&D. All rights 
 * reserved. 
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef   _LIB_MFRONT_MFRONTFILEDESCRIPTION_H_
#define   _LIB_MFRONT_MFRONTFILEDESCRIPTION_H_ 

#include<set>
#include<string>

#include"MFront/StaticVariableDescription.hxx"

namespace mfront
{

  /*!
   * this class gathers some information about the MFront file being
   * treatd
   */
  struct MFrontFileDescription
  {
    std::string fileName;    
    std::string authorName;
    std::string date;
    std::string description;
  }; // end of struct MFrontFileDescription

  //! typedef provided
  typedef MFrontFileDescription MFrontGenericData;

} // end of namespace mfront

#endif /* _LIB_MFRONT_MFRONTFILEDESCRIPTION_H */

