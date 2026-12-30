/*!
 * \file   BehaviourIntegrationErrorReport.cxx
 * \brief    
 * \author THOMAS HELFER
 * \date   05 oct. 2015
 * \copyright Copyright (C) 2006-present CEA, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include<vector>
#include<stdexcept>

#include"TFEL/Material/BehaviourIntegrationErrorReport.hxx"

namespace tfel{

  namespace material{

    struct BehaviourIntegrationErrorReportHandler::impl{
      BehaviourIntegrationErrorReport report;
    };
    
    BehaviourIntegrationErrorReportHandler::BehaviourIntegrationErrorReportHandler()
      : imp(new impl)
    {
      if(imp==0){
	throw(std::bad_alloc());
      }
    } // end of BehaviourIntegrationErrorReportHandler::BehaviourIntegrationErrorReportHandler()

    BehaviourIntegrationErrorReportHandler::~BehaviourIntegrationErrorReportHandler()
    {
      delete imp;
    } // end of BehaviourIntegrationErrorReportHandler::~BehaviourIntegrationErrorReportHandler()

    BehaviourIntegrationErrorReport&
    BehaviourIntegrationErrorReportHandler::getBehaviourIntegrationErrorReport()
    {
      return imp->report;
    } // end of BehaviourIntegrationErrorReportHandler::getBehaviourIntegrationErrorReportHandler()
    
  } // end of namespace material

} // end of namespace tfel
