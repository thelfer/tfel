/*!
 * \file   ProcessManager.h
 * \brief  
 * 
 * \author Helfer Thomas
 * \date   09 nov 2007
 * \copyright Copyright (C) 2006-present CEA, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef _LIB_TFEL_PROCESSMANAGER_H_
#define _LIB_TFEL_PROCESSMANAGER_H_ 

#ifdef	__cplusplus
extern "C" {
#endif /* __cplusplus */
  
  int
  processManager_wifsignaled(int);
  
  int
  processManager_wifstopped(int);
  
  int
  processManager_wifexited(int);
  
  int
  processManager_wexitstatus(int);
  
  int
  processManager_wtermsig(int);
  
  int
  processManager_wcoredump(int);

#ifdef	__cplusplus
}
#endif /* __cplusplus */

#endif  /* !PROCESSMANAGER_H_ */
