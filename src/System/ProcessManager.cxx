/*!
 * \file   src/System/ProcessManager.cxx
 * \brief
 * \author Thomas Helfer
 * \date 03/11/2007
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
T * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifdef __CYGWIN__
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#endif /* __CYGWIN__ */

#include <iostream>
#include <stdexcept>
#include <algorithm>
#include <iterator>
#include <cstdlib>
#include <sstream>
#include <cstring>
#include <cassert>
#include <cerrno>
#include <mutex>
#include <csignal>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>

#include "TFEL/Raise.hxx"
#include "TFEL/System/System.hxx"
#include "TFEL/System/SignalManager.hxx"
#include "TFEL/System/ProcessManager.h"
#include "TFEL/System/ProcessManager.hxx"

std::mutex processesAccess;

namespace tfel::system {

  namespace {

    /*!
     * \brief blocks all signals in the calling thread during its lifetime.
     * A thread holding processesAccess must not handle SIGCHLD, since
     * sigChildHandler also locks it.
     */
    struct SignalsBlocker {
      SignalsBlocker() {
        sigset_t nSigSet;
        sigfillset(&nSigSet);
        sigprocmask(SIG_BLOCK, &nSigSet, &(this->oSigSet));
      }
      ~SignalsBlocker() { sigprocmask(SIG_SETMASK, &(this->oSigSet), nullptr); }

     private:
      sigset_t oSigSet;
    };

    /*!
     * \brief creates a pipe whose descriptors are closed on exec, so that
     * they are not inherited by the processes created by other threads.
     * Without pipe2, a short window remains between pipe and fcntl.
     * \param[out] fd: descriptors of the pipe
     * \return 0 on success, -1 on failure
     */
    int createPipe(int fd[2]) {
#ifdef __linux__
      return ::pipe2(fd, O_CLOEXEC);
#else
      // no pipe2 (macOS)
      if (::pipe(fd) == -1) {
        return -1;
      }
      ::fcntl(fd[0], F_SETFD, FD_CLOEXEC);
      ::fcntl(fd[1], F_SETFD, FD_CLOEXEC);
      return 0;
#endif /* __linux__ */
    }  // end of createPipe

  }  // end of namespace

  ProcessManager::Command::~Command() = default;

  ProcessManager::ProcessManager() {
    auto& sm = SignalManager::getSignalManager();
    struct sigaction action;
    auto f = &ProcessManager::sigChildHandler;
    // blocking all signals during treatment of sigChildHandler
    sigfillset(&(action.sa_mask));
    action.sa_flags = 0;
    this->sHandler = sm.registerHandler(SIGCHLD, sigMemFun(*this, f), action);
    this->stopOnSignals(true);
  }  // end of ProcessManager::ProcessManager

  void ProcessManager::stopOnSignals(const bool b) {
    using namespace std;
    auto& sm = SignalManager::getSignalManager();
    if (b == this->shallStopOnSignals) {
      return;
    }
    if (!this->shallStopOnSignals) {
      struct sigaction action;
      this->shallStopOnSignals = true;
      // blocking all signals during treatment of terminateHandler
      sigfillset(&(action.sa_mask));
      action.sa_flags = SA_RESETHAND;
      auto f = &ProcessManager::terminateHandler;
      this->sHandlerSIGBUS =
          sm.registerHandler(SIGBUS, sigMemFun(*this, f), action);
      this->sHandlerSIGSEGV =
          sm.registerHandler(SIGSEGV, sigMemFun(*this, f), action);
      this->sHandlerSIGFPE =
          sm.registerHandler(SIGFPE, sigMemFun(*this, f), action);
      this->sHandlerSIGABRT =
          sm.registerHandler(SIGABRT, sigMemFun(*this, f), action);
      this->sHandlerSIGHUP =
          sm.registerHandler(SIGHUP, sigMemFun(*this, f), action);
      this->sHandlerSIGILL =
          sm.registerHandler(SIGILL, sigMemFun(*this, f), action);
      this->sHandlerSIGTERM =
          sm.registerHandler(SIGTERM, sigMemFun(*this, f), action);
      this->sHandlerSIGINT =
          sm.registerHandler(SIGINT, sigMemFun(*this, f), action);
      this->sHandlerSIGQUIT =
          sm.registerHandler(SIGQUIT, sigMemFun(*this, f), action);
    } else {
      this->shallStopOnSignals = false;
      sm.removeHandler(this->sHandlerSIGBUS);
      sm.removeHandler(this->sHandlerSIGSEGV);
      sm.removeHandler(this->sHandlerSIGFPE);
      sm.removeHandler(this->sHandlerSIGABRT);
      sm.removeHandler(this->sHandlerSIGHUP);
      sm.removeHandler(this->sHandlerSIGILL);
      sm.removeHandler(this->sHandlerSIGTERM);
      sm.removeHandler(this->sHandlerSIGINT);
      sm.removeHandler(this->sHandlerSIGQUIT);
    }
  }  // end of ProcessManager::stopOnSignals

  void ProcessManager::closeProcessFiles(const ProcessManager::ProcessId id) {
    using namespace std;
    map<ProcessId, StreamId>::iterator p;
    if ((p = this->inputs.find(id)) != this->inputs.end()) {
      if (::close(p->second) == -1) {
        ostringstream msg;
        msg << "ProcessManager::closeProcessFiles : "
            << "can't close file descriptor " << p->second
            << " associated with process " << id;
        systemCall::throwSystemError(msg.str(), errno);
      }
      this->inputs.erase(p);
    }
    if ((p = this->outputs.find(id)) != this->outputs.end()) {
      if (::close(p->second) == -1) {
        ostringstream msg;
        msg << "ProcessManager::closeProcessFiles : "
            << "can't close file descriptor " << p->second
            << " associated with process " << id;
        systemCall::throwSystemError(msg.str(), errno);
      }
      this->outputs.erase(p);
    }
    if ((p = this->inputFiles.find(id)) != this->inputFiles.end()) {
      if (::close(p->second) == -1) {
        ostringstream msg;
        msg << "ProcessManager::closeProcessFiles : "
            << "can't close file descriptor " << p->second
            << " associated with process " << id;
        systemCall::throwSystemError(msg.str(), errno);
      }
      this->inputFiles.erase(p);
    }
    if ((p = this->outputFiles.find(id)) != this->outputFiles.end()) {
      if (::close(p->second) == -1) {
        ostringstream msg;
        msg << "ProcessManager::closeProcessFiles : "
            << "can't close file descriptor " << p->second
            << " associated with process " << id;
        systemCall::throwSystemError(msg.str(), errno);
      }
      this->outputFiles.erase(p);
    }
  }  // end of ProcessManager::closeProcessFiles

  void ProcessManager::terminateHandler(const int) {
    // treating handled processes
    std::lock_guard<std::mutex> guard(processesAccess);
    auto& sm = SignalManager::getSignalManager();
    sm.removeHandler(this->sHandler);
    for (const auto& p : this->processes) {
      if (p.get() == nullptr) {
        continue;
      }
      if (p->isRunning) {
        // not sendSignal: processesAccess is already locked
        ::kill(p->id, SIGTERM);
        ::waitpid(p->id, nullptr, 0);
        this->closeProcessFiles(p->id);
      }
    }
    std::exit(EXIT_FAILURE);
  }  // end of ProcessManager::terminateHandler

  void ProcessManager::setProcessExitStatus(ProcessManager::Process& p,
                                            const int status) {
    if ((::processManager_wifexited(status)) ||
        (::processManager_wifsignaled(status))) {
      if ((::processManager_wifexited(status))) {
        // process died normally
        p.exitStatus = true;
        p.exitValue = ::processManager_wexitstatus(status);
      } else {
        // process died du to to a signal
        p.exitStatus = false;
        p.exitValue = -1;
      }
      this->closeProcessFiles(p.id);
      p.isRunning = false;
    } else if (!::processManager_wifstopped(status)) {
      std::ostringstream msg;
      msg << "ProcessManager::sigChildHandler : "
          << "unknown status for child " << p.id;
      systemCall::throwSystemError(msg.str(), errno);
    }
  }  // end of ProcessManager::setProcessExitStatus

  void ProcessManager::sigChildHandler(const int) {
    // treating handled processes
    std::lock_guard<std::mutex> guard(processesAccess);
    for (auto& p : this->processes) {
      if (p.get() == nullptr) {
        continue;
      }
      if (p->isRunning) {
        int status;
        int ret = waitpid(p->id, &status, WNOHANG);
        if (ret == p->id) {
          this->setProcessExitStatus(*p, status);
        }
      }
    }
  }  // end of ProcessManager::sigChildHandler

  ProcessManager::ProcessId ProcessManager::createProcess(
      ProcessManager::Command& cmd) {
    using namespace std;
    int cfd[2];  //< pipe to the child
    int ffd[2];  //< pipe to the father
    pid_t pid;
    sigset_t nSigSet;
    sigset_t oSigSet;
    // creating pipes
    if (createPipe(ffd) == -1) {
      string msg("ProcessManager::createProcess : pipe creation failed");
      systemCall::throwSystemError(msg, errno);
    }
    if (createPipe(cfd) == -1) {
      string msg("ProcessManager::createProcess : pipe creation failed");
      systemCall::throwSystemError(msg, errno);
    }
    // entering a critical section, dont want to be disturbed by signals
    sigfillset(&nSigSet);
    sigprocmask(SIG_BLOCK, &nSigSet, &oSigSet);
    // forking
    pid = fork();
    if (pid == -1) {
      // fork failed
      // closing the pipes
      close(cfd[0]);
      close(cfd[1]);
      close(ffd[0]);
      close(ffd[1]);
      string msg("ProcessManager::createProcess : fork failed");
      systemCall::throwSystemError(msg, errno);
    }
    if (pid == 0) {
      char buf[3];
      ssize_t readChar;
      // the child
      close(ffd[0]);
      close(cfd[1]);
      // we are in the child
      this->cleanUp();
      // restoring the previous signal mask
      sigprocmask(SIG_SETMASK, &oSigSet, nullptr);
      // wait that the father has made its administrative job
      while ((readChar = read(cfd[0], buf, 2u)) == -1) {
        if (errno != EINTR) {
          break;
        }
      }
      assert(readChar == 2);
      try {
        if (!cmd.execute(cfd[0], ffd[1])) {
          exit(EXIT_FAILURE);
        }
      } catch (...) {
        // no exception shall leave the child
        exit(EXIT_FAILURE);
      }
      exit(EXIT_SUCCESS);
    }
    // here we are in the father
    close(ffd[1]);
    close(cfd[0]);
    // registering
    {
      std::lock_guard<std::mutex> guard(processesAccess);
      this->inputs.insert({pid, cfd[1]});
      this->outputs.insert({pid, ffd[0]});
      auto proc = std::make_shared<Process>();
      proc->id = pid;
      proc->isRunning = true;
      this->processes.push_back(proc);
    }
    // registering is made, tell the child
    write(cfd[1], "OK", 2u);
    // the pipe was broken, which means that exec succeed
    sigprocmask(SIG_SETMASK, &oSigSet, nullptr);
    return pid;
  }  // end of ProcessManager::createProcess

  ProcessManager::ProcessId ProcessManager::createProcess(
      const std::string& directory,
      const std::string& cmd,
      const ProcessManager::StreamId* const in,
      const ProcessManager::StreamId* const out,
      ProcessManager::StreamMap& ins,
      ProcessManager::StreamMap& outs,
      const std::map<std::string, std::string>& e) {
    using namespace std;
    vector<string> tmp;
    char buf[3];
    int cfd[2];  //< pipe to the child
    int ffd[2];  //< pipe to the father
    ssize_t readChar;
    pid_t pid;
    int status;
    vector<string>::const_iterator p;
    char** argv;
    char** p2;
    buf[2] = '\0';
    sigset_t nSigSet;
    sigset_t oSigSet;
    // splitting the argument
    if (cmd.empty()) {
      tfel::raise<SystemError>("ProcessManager::createProcess : empty command");
    }
    istringstream args(cmd);
    copy(istream_iterator<string>(args), istream_iterator<string>(),
         back_inserter(tmp));
    // creating pipes
    if (createPipe(ffd) == -1) {
      string msg("ProcessManager::createProcess : pipe creation failed");
      systemCall::throwSystemError(msg, errno);
    }
    if (createPipe(cfd) == -1) {
      string msg("ProcessManager::createProcess : pipe creation failed");
      systemCall::throwSystemError(msg, errno);
    }
    // entering a critical section, dont want to be disturbed by signals
    sigfillset(&nSigSet);
    sigprocmask(SIG_BLOCK, &nSigSet, &oSigSet);
    // forking
    pid = fork();
    if (pid == -1) {
      // fork failed
      // closing the pipes
      close(cfd[0]);
      close(cfd[1]);
      close(ffd[0]);
      close(ffd[1]);
      string msg("ProcessManager::createProcess : fork failed");
      systemCall::throwSystemError(msg, errno);
    }
    if (pid == 0) {
      // the child
      // we are in the child
      close(ffd[0]);
      close(cfd[1]);
      // makes the pipe to be close on exec
      status = fcntl(ffd[1], F_GETFD);
      status |= FD_CLOEXEC;
      fcntl(ffd[1], F_SETFD, status);
      if (in[0] != -1) {
        dup2(in[0], STDIN_FILENO);
      }
      if (out[0] != -1) {
        dup2(out[1], STDOUT_FILENO);
        dup2(out[1], STDERR_FILENO);
      }
      argv = static_cast<char**>(malloc((tmp.size() + 2) * sizeof(char*)));
      p = tmp.begin();
      p2 = argv;
      while (p != tmp.end()) {
        *p2 = static_cast<char*>(malloc((p->size() + 1) * sizeof(char)));
        strcpy(*p2, p->c_str());
        ++p;
        ++p2;
      }
      *p2 = nullptr;
      // wait that the father has made its administrative job
      while ((readChar = read(cfd[0], buf, 2u)) == -1) {
        if (errno != EINTR) {
          break;
        }
      }
      assert(readChar == 2);
      close(cfd[0]);
      // restoring the previous signal mask
      sigprocmask(SIG_SETMASK, &oSigSet, nullptr);
      // calling the external process
      for (const auto& ev : e) {
        ::setenv(ev.first.c_str(), ev.second.c_str(), 1);
      }
      if ((!directory.empty()) && (::chdir(directory.c_str()) == -1)) {
        // changing directory failed, tells the father
        write(ffd[1], "CD", 2u);
      } else {
        // calling the command
        execvp(argv[0], argv);
        // called failed, tells the father, free memory and quit
        write(ffd[1], "NO", 2u);
      }
      close(ffd[1]);
      p2 = argv;
      while (p2 != argv + tmp.size() + 1) {
        free(*p2);
        ++p2;
      }
      free(argv);
      exit(EXIT_FAILURE);
    }
    // here we are in the father
    close(ffd[1]);
    close(cfd[0]);
    // registering
    {
      std::lock_guard<std::mutex> guard(processesAccess);
      if (in[0] != -1) {
        ins.insert({pid, in[1]});
      }
      if (out[0] != -1) {
        outs.insert({pid, out[0]});
      }
      auto proc = std::make_shared<Process>();
      proc->id = pid;
      proc->isRunning = true;
      this->processes.push_back(proc);
    }
    // registering is made, tell the child
    write(cfd[1], "OK", 2u);
    close(cfd[1]);
    // waiting for the child to do its job
    while ((readChar = read(ffd[0], buf, 2u)) == -1) {
      if (errno != EINTR) {
        break;
      }
    }
    close(ffd[0]);
    if (readChar > 0) {
      // something was in the pipe, which means that exec failed
      if (in[0] != -1) {
        ins.erase(ins.find(pid));
      }
      if (out[0] != -1) {
        outs.erase(outs.find(pid));
      }
      {
        std::lock_guard<std::mutex> guard(processesAccess);
        this->processes.pop_back();
      }
      waitpid(pid, &status, 0);
      sigprocmask(SIG_SETMASK, &oSigSet, nullptr);
      if (string(buf) == "CD") {
        tfel::raise<SystemError>(
            "ProcessManager::createProcess : can't change to directory '" +
            directory + "'");
      }
      string msg("ProcessManager::createProcess : call to execvp failed ");
      msg += "(can't execute command '" + cmd + "')";
      throw(SystemError(msg));
    }
    // the pipe was broken, which means that exec succeed
    // closing the ends of the pipes used by the child (for files, the
    // descriptor is registered and closed with the process)
    if ((in[0] != -1) && (in[0] != in[1])) {
      close(in[0]);
    }
    if ((out[0] != -1) && (out[0] != out[1])) {
      close(out[1]);
    }
    sigprocmask(SIG_SETMASK, &oSigSet, nullptr);
    return pid;
  }  // end of ProcessManager::createProces

  ProcessManager::ProcessId ProcessManager::createProcess(
      const std::string& cmd,
      const std::string& inputFile,
      const std::string& outputFile,
      const std::map<std::string, std::string>& e) {
    return this->createProcess("", cmd, inputFile, outputFile, e);
  }

  ProcessManager::ProcessId ProcessManager::createProcess(
      const std::string& directory,
      const std::string& cmd,
      const std::string& inputFile,
      const std::string& outputFile,
      const std::map<std::string, std::string>& e) {
    using namespace std;
    const bool in = !inputFile.empty();
    const bool out = !outputFile.empty();
    int fdIn[2];
    int fdOut[2];
    fdIn[0] = -1;
    fdIn[1] = -1;
    fdOut[0] = -1;
    fdOut[1] = -1;
    pid_t pid;
    if (in) {
      fdIn[0] = open(inputFile.c_str(), O_RDONLY | O_CLOEXEC);
      if (fdIn[0] == -1) {
        string msg("ProcessManager::createProcess : can't open file ");
        msg += inputFile;
        systemCall::throwSystemError(msg, errno);
      }
      fdIn[1] = fdIn[0];
    }
    if (out) {
      fdOut[0] = open(
          outputFile.c_str(),
          O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC,  //< file open in write mode
          S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH);    //< 0644
      if (fdOut[0] == -1) {
        if (in) {
          close(fdIn[0]);
        }
        string msg("ProcessManager::createProcess : can't open file ");
        msg += outputFile;
        systemCall::throwSystemError(msg, errno);
      }
      fdOut[1] = fdOut[0];
    }
    try {
      pid = this->createProcess(directory, cmd, fdIn, fdOut, this->inputFiles,
                                this->outputFiles, e);
    } catch (...) {
      // something went wrong in createProcess,
      // cleaning up and rethrow
      if (in) {
        close(fdIn[0]);
      }
      if (out) {
        close(fdOut[0]);
      }
      throw;
    }
    return pid;
  }  // end of ProcessManager::createProcess

  ProcessManager::ProcessId ProcessManager::createProcess(
      const std::string& cmd, const ProcessManager::RedirectionType flag) {
    using namespace std;
    int fdIn[2];   //< pipe file descriptor;
    int fdOut[2];  //< pipe file descriptor;
    fdIn[0] = -1;
    fdIn[1] = -1;
    fdOut[0] = -1;
    fdOut[1] = -1;
    pid_t pid = -1;
    if ((flag == StdIn) || (flag == StdInAndOut)) {
      // creating the pipe
      if (createPipe(fdIn) == -1) {
        string msg("ProcessManager::createProcess : pipe failed");
        systemCall::throwSystemError(msg, errno);
      }
    }
    if ((flag == StdOut) || (flag == StdInAndOut)) {
      // creating the pipe
      if (createPipe(fdOut) == -1) {
        // cleaning up a bit
        if ((flag == StdIn) || (flag == StdInAndOut)) {
          close(fdIn[0]);
          close(fdIn[1]);
        }
        string msg("ProcessManager::createProcess : pipe failed");
        systemCall::throwSystemError(msg, errno);
      }
    }
    try {
      pid = this->createProcess("", cmd, fdIn, fdOut, this->inputs,
                                this->outputs);
    } catch (...) {
      // something went wrong in createProcess, cleaning up
      if ((flag == StdIn) || (flag == StdInAndOut)) {
        close(fdIn[0]);
        close(fdIn[1]);
      }
      if ((flag == StdOut) || (flag == StdInAndOut)) {
        close(fdOut[0]);
        close(fdOut[1]);
      }
      throw;
    }
    return pid;
  }  // end of ProcessManager::createProcess

  void ProcessManager::killProcess(const ProcessId pid) {
    auto p = this->findProcess(pid);
    if (p.get() == nullptr) {
      std::ostringstream msg;
      msg << "ProcessManager::killProcess : ";
      msg << "no process associated with pid " << pid;
      throw(SystemError(msg.str()));
    }
    if (p->isRunning) {
      this->sendSignal(pid, SIGKILL);
    }
  }  // end of ProcessManager::killProcess

  void ProcessManager::wait(const ProcessId pid) {
    auto p = this->findProcess(pid);
    if (p.get() == nullptr) {
      std::ostringstream msg;
      msg << "ProcessManager::wait : process " << pid << " is not registred";
      throw(SystemError(msg.str()));
    }
    if (!p->isRunning) {
      return;
    }
    int status;
    auto r = ::waitpid(pid, &status, 0);
    while ((r == -1) && (errno == EINTR)) {
      r = ::waitpid(pid, &status, 0);
    }
    // otherwise, sigChildHandler reaped the child: it has already set
    // its exit status and closed its files
    if (r == pid) {
      this->setProcessExitStatus(*p, status);
    }
  }  // end of ProcessManager::wait

  void ProcessManager::sendSignal(const ProcessId pid, const int signal) {
    auto p = this->findProcess(pid);
    if (p.get() == nullptr) {
      std::ostringstream msg;
      msg << "ProcessManager::sendSignal : process " << pid
          << " is not registred";
      throw(SystemError(msg.str()));
    }
    if (!p->isRunning) {
      std::ostringstream msg;
      msg << "ProcessManager::sendSignal : process " << pid
          << " is not running";
      throw(SystemError(msg.str()));
    }
    if (::kill(pid, signal) == -1) {
      std::ostringstream msg;
      msg << "ProcessManager::sendSignal : sending signal "
          << "to process " << pid << " failed";
      systemCall::throwSystemError(msg.str(), errno);
    }
  }  // end of ProcessManager::sendSignal

  ProcessManager::~ProcessManager() {
    auto& sm = SignalManager::getSignalManager();
    int status;
    sigset_t nSigSet;
    sigset_t oSigSet;
    // blocking all signals
    sigfillset(&nSigSet);
    sigprocmask(SIG_BLOCK, &nSigSet, &oSigSet);
    // killing all remaining processes
    for (const auto& p : this->processes) {
      std::map<ProcessId, StreamId>::iterator p2;
      if (p.get() == nullptr) {
        continue;
      }
      if (p->isRunning) {
        try {
          this->sendSignal(p->id, SIGKILL);
        } catch (SystemError& e) {
          std::cerr << "ProcessManager::~ProcessManager : FIXME "
                    << "sending signal to process " << p->id << " failed ("
                    << e.what() << ").\n";
        }
        if (::waitpid(p->id, &status, 0) == -1) {
          std::cerr << "ProcessManager::~ProcessManager : FIXME "
                    << "waipid for process " << p->id << " failed ("
                    << strerror(errno) << ").\n";
        }
        p2 = this->inputs.find(p->id);
        if (p2 != this->inputs.end()) {
          if (::close(p2->second) == -1) {
            std::cerr << "ProcessManager::~ProcessManager : FIXME "
                      << "can't close file descriptor " << p2->second
                      << " associated with process " << p2->first << " ("
                      << strerror(errno) << ").\n";
          }
        }
        p2 = this->outputs.find(p->id);
        if (p2 != this->outputs.end()) {
          if (::close(p2->second) == -1) {
            std::cerr << "ProcessManager::~ProcessManager : FIXME "
                      << "can't close file descriptor " << p2->second
                      << " associated with process " << p2->first << " ("
                      << strerror(errno) << ").\n";
          }
        }
        p2 = this->inputFiles.find(p->id);
        if (p2 != this->inputFiles.end()) {
          if (::close(p2->second) == -1) {
            std::cerr << "ProcessManager::~ProcessManager : FIXME "
                      << "can't close file descriptor " << p2->second
                      << " associated with process " << p2->first << " ("
                      << strerror(errno) << ").\n";
          }
        }
        p2 = this->outputFiles.find(p->id);
        if (p2 != this->outputFiles.end()) {
          if (::close(p2->second) == -1) {
            std::cerr << "ProcessManager::~ProcessManager : FIXME "
                      << "can't close file descriptor " << p2->second
                      << " associated with process " << p2->first << " ("
                      << strerror(errno) << ").\n";
          }
        }
      }
    }
    // removing the handle
    sm.removeHandler(this->sHandler);
    if (this->shallStopOnSignals) {
      sm.removeHandler(this->sHandlerSIGBUS);
      sm.removeHandler(this->sHandlerSIGTERM);
      sm.removeHandler(this->sHandlerSIGSEGV);
      sm.removeHandler(this->sHandlerSIGFPE);
      sm.removeHandler(this->sHandlerSIGABRT);
      sm.removeHandler(this->sHandlerSIGHUP);
      sm.removeHandler(this->sHandlerSIGILL);
      sm.removeHandler(this->sHandlerSIGINT);
      sm.removeHandler(this->sHandlerSIGQUIT);
    }
    // restoring the previous signal mask
    sigprocmask(SIG_SETMASK, &oSigSet, nullptr);
  }  // end of ProcessManager::~ProcessManager

  ProcessManager::wstream ProcessManager::getInputStream(
      const ProcessManager::ProcessId id) const {
    auto throw_if = [](const bool c, const std::string& msg) {
      raise_if(c, "ProcessManager::getInputStream: " + msg);
    };
    auto p = this->findProcess(id);
    throw_if(p.get() == nullptr,
             "no process associated with pid " + std::to_string(id));
    throw_if(!p->isRunning, "process associated with pid " +
                                std::to_string(id) + " is not running");
    const auto p2 = this->inputs.find(id);
    throw_if(p2 == this->inputs.end(),
             "no stream associated with pid " + std::to_string(id));
    return wstream{p2->second};
  }  // end of ProcessManager::getInputStream

  ProcessManager::rstream ProcessManager::getOutputStream(
      const ProcessManager::ProcessId id) const {
    auto throw_if = [](const bool c, const std::string& msg) {
      raise_if(c, "ProcessManager::getOutputStream: " + msg);
    };
    auto p = this->findProcess(id);
    throw_if(p.get() == nullptr,
             "no process associated with pid " + std::to_string(id));
    throw_if(!p->isRunning,
             "process associated with "
             "pid " +
                 std::to_string(id) + " is not running");
    const auto p2 = this->outputs.find(id);
    throw_if(p2 == this->outputs.end(),
             "no stream associated with pid " + std::to_string(id));
    return rstream{p2->second};
  }  // end of ProcessManager::getOutputStream

  void ProcessManager::execute(const std::string& cmd,
                               const std::string& in,
                               const std::string& out,
                               const std::map<std::string, std::string>& e) {
    this->execute("", cmd, in, out, e);
  }  // end of execute

  void ProcessManager::execute(const std::string& directory,
                               const std::string& cmd,
                               const std::string& in,
                               const std::string& out,
                               const std::map<std::string, std::string>& e) {
    const auto pid = this->createProcess(directory, cmd, in, out, e);
    this->wait(pid);
    auto p = this->findProcess(pid);
    if (p.get() == nullptr) {
      tfel::raise("no process associated with pid " + std::to_string(pid));
    }
    if (!p->exitStatus) {
      tfel::raise<SystemError>("ProcessManager::execute : '" + cmd +
                               "' exited du to a signal");
    }
    if (p->exitValue != EXIT_SUCCESS) {
      std::ostringstream msg;
      msg << "ProcessManager::execute : '" << cmd
          << "' exited abnormally with value " << p->exitValue;
      tfel::raise<SystemError>(msg.str());
    }
  }  // end of ProcessManager::execute

  std::shared_ptr<ProcessManager::Process> ProcessManager::findProcess(
      const ProcessId pid) {
    const SignalsBlocker blocker;
    std::lock_guard<std::mutex> guard(processesAccess);
    auto p = this->processes.rbegin();
    const auto pe = this->processes.rend();
    while (p != pe) {
      if (p->get() != nullptr) {
        if ((*p)->id == pid) {
          return *p;
        }
        ++p;
      }
    }
    return {};
  }  // end of ProcessManager::findProcess

  std::shared_ptr<const ProcessManager::Process> ProcessManager::findProcess(
      const ProcessId pid) const {
    const SignalsBlocker blocker;
    std::lock_guard<std::mutex> guard(processesAccess);
    auto p = this->processes.rbegin();
    const auto pe = this->processes.rend();
    while (p != pe) {
      if (p->get() != nullptr) {
        if ((*p)->id == pid) {
          return *p;
        }
        ++p;
      }
    }
    return {};
  }  // end of ProcessManager::findProcess

  void ProcessManager::cleanUp() {
    // clean up
    this->processes.clear();
    this->inputs.clear();
    this->outputs.clear();
    this->inputFiles.clear();
    this->outputFiles.clear();
  }  // end of ProcessManager::cleanUp

}  // end of namespace tfel::system
