/*!
 * \file  mfront/src/MFrontLock.cxx
 * \brief
 * \author Thomas Helfer
 * \brief 15 nov 2009
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include <stdexcept>
#include <sstream>

#if !(defined _WIN32 || defined _WIN64 || defined __CYGWIN__)
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/file.h>
#include <fcntl.h>
#include <unistd.h>
#endif

#include "TFEL/Raise.hxx"
#include "TFEL/System/System.hxx"
#include "MFront/MFrontLogStream.hxx"
#include "MFront/MFrontLock.hxx"

namespace mfront {

  MFrontLock& MFrontLock::getMFrontLock() {
    static MFrontLock lock;
    return lock;
  }  // end of MFrontLock::getMFrontLock

  MFrontLock::MFrontLock() : count(0) {
#if defined _WIN32 || defined _WIN64 || defined __CYGWIN__
    this->ghMutex = CreateMutex(nullptr,    // default security attributes
                                FALSE,      // initially not owned
                                "mfront");  // named mutex
    tfel::raise_if(this->ghMutex == nullptr,
                   "MFrontLock::MFrontLock: "
                   "semaphore creation failed");
#else
    // lock file shared by all the processes of the user. The lock is
    // released by the system when the process holding it terminates.
    std::ostringstream fn;
    fn << "/tmp/mfront-" << ::geteuid() << ".lock";
    this->fd = ::open(fn.str().c_str(), O_RDWR | O_CREAT | O_CLOEXEC,
                      S_IRUSR | S_IWUSR);
    tfel::raise_if(this->fd == -1,
                   "MFrontLock::MFrontLock: "
                   "lock file creation failed");
#endif
  }  // end of MFrontLock::MFrontLock()

  void MFrontLock::lock() {
    if (this->count++ != 0) {
      // the lock is reentrant: only the outermost acquisition acts
      return;
    }
    if (getVerboseMode() >= VERBOSE_LEVEL2) {
      getLogStream() << "MFrontLock::lock: "
                     << "trying to lock semaphore\n";
    }
#if defined _WIN32 || defined _WIN64 || defined __CYGWIN__
    DWORD dwWaitResult;
    dwWaitResult = ::WaitForSingleObject(this->ghMutex,  // handle to mutex
                                         INFINITE);      // no time-out interval
    tfel::raise_if(dwWaitResult == WAIT_ABANDONED,
                   "MFrontLock::MFrontLock: "
                   "semaphore can't be aquired");
#else
    tfel::raise_if(::flock(this->fd, LOCK_EX) == -1,
                   "MFrontLock::lock: "
                   "lock can't be acquired");
#endif
  }  // end of MFrontLock::lock()

  void MFrontLock::unlock() {
    if (this->count == 0) {
      return;
    }
    if (--(this->count) != 0) {
      // the lock is reentrant: only the outermost release acts
      return;
    }
    if (getVerboseMode() >= VERBOSE_LEVEL2) {
      getLogStream() << "MFrontLock::unlock: "
                     << "unlocking semaphore\n";
    }
#if defined _WIN32 || defined _WIN64 || defined __CYGWIN__
    ::ReleaseMutex(this->ghMutex);
#else
    ::flock(this->fd, LOCK_UN);
#endif
  }  // end of MFrontLock::unlock()

  MFrontLock::~MFrontLock() {
    this->unlock();
  }  // end of MFrontLock::~MFrontLock()

  MFrontLockGuard::MFrontLockGuard() {
    MFrontLock::getMFrontLock().lock();
  }  // end of MFrontLockGuard::MFrontLockGuard

  MFrontLockGuard::~MFrontLockGuard() {
    MFrontLock::getMFrontLock().unlock();
  }  // end of MFrontLockGuard::~MFrontLockGuard

}  // end of namespace mfront
