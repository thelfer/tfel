/*!
 * \file tfel-check/src/PCILogDriver.cxx
 * \brief Implementation of PCLogger Drivers class.
 * \author sb152252
 * \date 31/08/2009
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include <iostream>
#include <stdexcept>
#include <fstream>

#include "TFEL/Raise.hxx"
#include "TFEL/Check/PCILogDriver.hxx"

namespace tfel::check {

  PCILogDriver::PCILogDriver() = default;
  PCILogDriver::PCILogDriver(PCILogDriver&&) noexcept = default;
  PCILogDriver::PCILogDriver(const PCILogDriver&) = default;

  PCILogDriver::PCILogDriver(std::ostream& os) : log_ptr(&os) {}

  PCILogDriver::PCILogDriver(const std::string& f) {
    this->log = std::make_shared<std::ofstream>(f);
    raise_if(!this->log->good(),
             "PCILogDriver::PCILogDriver: "
             "can't open file '" +
                 f + "'");
    this->log_ptr = this->log.get();
  }

  std::ostream& PCILogDriver::getStream() {
    if (this->log_ptr != nullptr) {
      return *(this->log_ptr);
    }
    return std::cout;
  }

  void PCILogDriver::terminate() {}

  PCILogDriver::~PCILogDriver() = default;

}  // end of namespace tfel::check
