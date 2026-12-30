/*! 
 * \file  mfront/mtest/MTestCastemEvolution.cxx
 * \brief
 * \author Helfer Thomas
 * \brief 14 avril 2013
 * \copyright Copyright (C) 2006-present CEA, EDF R&D. All rights 
 * reserved. 
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include<stdexcept>

#include"MFront/MTestCastemEvolution.hxx"

namespace mfront{

  MTestCastemEvolution::MTestCastemEvolution(const std::string& l,
					     const std::string& fn,
					     const tfel::utilities::shared_ptr<std::map<std::string,
											tfel::utilities::shared_ptr<MTestEvolution> > >& evm_)
    : evm(evm_)
  {
    using namespace tfel::system;
    typedef ExternalLibraryManager ELM;
    ELM& elm = ELM::getExternalLibraryManager();
    this->f = elm.getCastemFunction(l,fn);
    if(elm.getCastemFunctionNumberOfVariables(l,fn)!=0u){
      elm.getCastemFunctionVariables(this->vnames,l,fn);
      this->args.resize(this->vnames.size());
    }
  } // end of MTestCastemEvolution::MTestCastemEvolution

  real
  MTestCastemEvolution::operator()(const real t) const
  {
    using namespace std;
    using namespace tfel::utilities;
    using tfel::utilities::shared_ptr;
    vector<string>::size_type i;
    for(i=0;i!=this->vnames.size();++i){
      map<string,shared_ptr<MTestEvolution> >::const_iterator pev;
      pev = evm->find(vnames[i]);
      if(pev==evm->end()){
	string msg("MTestCastemEvolution::operator() : ");
	msg += "can't evaluate argument '"+vnames[i]+"'";
	throw(runtime_error(msg));
      } else {
	const MTestEvolution& ev = *(pev->second);
	args[i] = ev(t);
      }
    }
    return this->f(&args[0]);
  } // end of MTestCastemEvolution::operator()

  bool
  MTestCastemEvolution::isConstant(void) const
  {
    using namespace std;
    using namespace tfel::utilities;
    using tfel::utilities::shared_ptr;
    vector<string>::size_type i;
    for(i=0;i!=this->vnames.size();++i){
      map<string,shared_ptr<MTestEvolution> >::const_iterator pev;
      pev = evm->find(vnames[i]);
      if(pev==evm->end()){
	string msg("MTestCastemEvolution::operator() : ");
	msg += "can't evaluate argument '"+vnames[i]+"'";
	throw(runtime_error(msg));
      } else {
	const MTestEvolution& ev = *(pev->second);
	if(!ev.isConstant()){
	  return false;
	}
      }
    }
    return true;
  } // end of MTestCastemEvolution::isConstant

  void  MTestCastemEvolution::setValue(const real,
					 const real)
  {
    using namespace std;
    string msg("MTestCastemEvolution::setValue : "
	       "this method does not makes sense for castem evolution");
    throw(runtime_error(msg));
  }
  
  MTestCastemEvolution::~MTestCastemEvolution()
  {} // end of MTestCastemEvolution::~MTestCastemEvolution

}
