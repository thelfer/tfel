/*!
 * \file   tests/FSAlgorithms/test_FSalgorithm2.cxx
 * \brief  
 * 
 * \author Helfer Thomas
 * \date   15 aoû 2006
 * \copyright Copyright (C) 2006-present CEA, EDF R&D. All rights 
 * reserved. 
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifdef NDEBUG
#undef NDEBUG
#endif

#include<iostream>
#include<iterator>
#include<cassert>
#include<cstdlib>
#include<vector>

#include"TFEL/FSAlgorithm/FSAlgorithm.hxx"

int main(void)
{
  using namespace std;
  using namespace tfel::fsalgo;

  vector<unsigned short> v(10);
  vector<unsigned short> v2(10);
  vector<unsigned short>::size_type i;

  tfel::fsalgo::iota<10u>::exe(v.begin(),0);
  tfel::fsalgo::copy<10u>::exe(v.begin(),v2.begin());
  for(i=0;i!=10;++i){
    assert(v2[i]==i);
  }
    
  return EXIT_SUCCESS;
}
