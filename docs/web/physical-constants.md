---
title: List of physical constants
author: Thomas Helfer
date: 10/11/2026
lang: en-EN
link-citations: true
colorlinks: true
figPrefixTemplate: "$$i$$"
tblPrefixTemplate: "$$i$$"
secPrefixTemplate: "$$i$$"
eqnPrefixTemplate: "($$i$$)"
---

\newcommand{\mol}{\mathrm{mol}}

The physical constants are extracted from: <http://physics.nist.gov/cuu/Constants/index.htm>

Their values are subject to compatibility modes: the values which are
used by default are those of the compatibility mode of the current
version, whereas the values of the previous versions remain available in
specific namespaces.
Compatibility modes are described in the page devoted to
[compatibility modes in the `TFEL` libraries](tfel-compatibility-modes.html).

# Values of the physical constants

Version 6.0 provides the following values, where the `6.0.0` column is
the default:

|   Symbol  |       Description         |     Value (`5.2.0`)          |     Value (`6.0.0`)                |        Unit            |
|-----------+---------------------------+------------------------------+------------------------------------+------------------------|
| \(\mu\)   | Atomic mass constant      | \(1.66054\,.10^{-27}\)       | \(1.66053906892\,.10^{-27}\)       | \(kg\)                 |
| \(N_{a}\) | Avogadro constant         | \(6.02214\,.10^{23}\)        | \(6.02214076\,.10^{23}\)           | \(\mol^{-1}\)          |
| \(k_{b}\) | Boltzmann constant        | \(1.38065\,.10^{-23} \)      | \(1.380649\,.10^{-23} \)           | \(J.K^{-1}\)           |
| \(G_{0}\) | Conductance quantum       | \(7.74809\,.10^{-5}\)        | \(7.7480917298636506\,.10^{-5}\)   | \(S\)                  |
| \(e_{0}\) | Electric constant         | \(8.85419\,.10^{-12}\)       | \(8.8541878188\,.10^{-12}\)        | \(F.m^{-1}\)           |
| \(m_{e}\) | Electron mass             | \(9.10938\,.10^{-31} \)      | \(9.1093837139\,.10^{-31} \)       | \(kg\)                 |
| \(eV\)    | Electron volt             | \(1.60218\,.10^{-19}\)       | \(1.602176634\,.10^{-19}\)         | \(J\)                  |
| \(e\)     | Elementary charge         | \(1.60218\,.10^{-19}\)       | \(1.602176634\,.10^{-19}\)         | \(C\)                  |
| \(F\)     | Faraday constant          | \(96485.3\)                  | \(96485.33212331002\)              | \(C.\mol^{-1}\)        |
| \(a\)     | Fine-structure constant   | \(7.29735\,.10^{-3}\)        | \(7.2973525643\,.10^{-3}\)         |                        |
| \(R\)     | Molar gas constant        | \(8.31446\)                  | \(8.31446261815324\)               | \(J.\mol^{-1}.K^{-1}\) |
| \(s\)     | Stefan-Boltzmann constant | \(5.67037\,.10^{-8}\)        | \(5.6703744191844295\,.10^{-8}\)   | \(W.m^{-2}.K^{-4}\)    |

The set of the current version, `6.0.0`, uses the `CODATA` 2022
internationally recommended values with all their published digits. The
constants which are exact since the 2019 revision of the International
System of Units, or which derive from such constants, are given with all
the digits of their `double` representation.

# Versioned values

The `TFEL/PhysicalConstants` library defines one header per version
which introduced a change of those values, which all declare the same
names:

| Version | Header | `PhysicalConstants` class | Constants |
|---|---|---|---|
| `5.2.0` | `TFEL/PhysicalConstants-5.2.0.hxx` | `tfel::v5_2_0::PhysicalConstants` | `tfel::constants::v5_2_0` |
| `6.0.0` | `TFEL/PhysicalConstants-6.0.0.hxx` | `tfel::v6_0_0::PhysicalConstants` | `tfel::constants::v6_0_0` |

Each of these headers declares:

- a template class `PhysicalConstants<NumericType, use_quantities>`,
  with the same members, in the namespace `tfel::v<x>_<y>_<z>`,
- a variable template per constant, in the namespace
  `tfel::constants::v<x>_<y>_<z>`. Those variable templates have the
  two template parameters `NumericType`, whose default type is
  `double`, and `use_quantities`, whose default value is `false`.

The header `TFEL/PhysicalConstants.hxx` includes all of them and defines
the aliases giving access to the values of the current version, and to
those of the next major version, without naming a mode explicitly:

| Alias | Values |
|---|---|
| `tfel::PhysicalConstants` | those of the current version, `6.0.0` in Version 6.0 |
| `tfel::constants` | those of the current version, `6.0.0` in Version 6.0 |
| `tfel::future::PhysicalConstants` | those of the next major version |
| `tfel::constants::future` | those of the next major version |

As long as no change of the values is planned for the next major version,
which is the case in Version 6.0, the `future` names give the values of
the current version.

The names without suffix give the values of the `5.2.0` mode in
Version 5.2, which are also those of Version 5.1.

# `C++`

The physical constants are available as constexpr static members of
`tfel::PhysicalConstants` class defined in the
`TFEL/PhysicalConstants.hxx` header.

~~~~{.cxx}
using Cste   = tfel::PhysicalConstants<real>;
const auto R = Cste::R;
~~~~

This class gives the values of the current version of `TFEL`. The values
of a given compatibility mode are available in the namespace
`tfel::v<x>_<y>_<z>`, whereas those of the next major version are
available in the namespace `tfel::future`:

~~~~{.cxx}
const auto R = tfel::v5_2_0::PhysicalConstants<real>::R;
const auto s = tfel::future::PhysicalConstants<real>::s;
~~~~

The same values are accessible through the variable templates of the
`tfel::constants` namespace:

~~~~{.cxx}
constexpr auto R = tfel::constants::R<double>;
constexpr auto s = tfel::constants::v5_2_0::s<double>;
~~~~

The following example shows that the default value of the molar gas
constant and the value of the set of the `5.2.0` mode differ, and how
both are accessed:

~~~~{.cxx}
#include <iostream>
#include <iomanip>
#include "TFEL/PhysicalConstants.hxx"

int main() {
  // the values of the current version
  constexpr auto r = tfel::constants::R<double>;
  // a given compatibility mode
  constexpr auto r520 = tfel::constants::v5_2_0::R<double>;
  constexpr auto r600 = tfel::constants::v6_0_0::R<double>;
  // the values of the next major version
  constexpr auto rf = tfel::constants::future::R<double>;
  std::cout << std::setprecision(17);
  std::cout << r << ' ' << r520 << ' ' << r600 << ' ' << rf << '\n';
}  // end of main
~~~~

Since the `TFEL/PhysicalConstants` library is a header-only library,
only the path to the headers is needed to compile this example:

~~~~{.bash}
$ g++ -std=c++20 $(tfel-config --includes) constants.cxx
$ ./a.out
8.3144626181532395 8.3144600000000004 8.3144626181532395 8.3144626181532395
~~~~

The call to `std::setprecision` is required: `std::cout` prints only six
significant digits by default, which is not enough to distinguish the
values of two compatibility modes.

## Quantities

Quantities are used in the same way, by setting the second template
argument to `true`:

~~~~{.cxx}
constexpr auto s = tfel::constants::future::s<double, true>;
~~~~

The class `tfel::PhysicalConstants` and the constants of the current
version can also be used with quantities: `@UseQt` behaviours of
`MFront` do so, as described in the
[quantities section of the `TFEL/Math` documentation](tfel-math.html#sec:tfel_math:quantities).

# `Python`

The physical constants are available as read-only attributes of the
`tfel.PhysicalConstants` class, which gives the values of the current
version of `TFEL`:

~~~~{.python}
>>> from tfel import PhysicalConstants as Cste
>>> print(Cste.Na)
6.02214076e+23
~~~~

The values of a given compatibility mode are available in the submodule
of the same name, whereas those of the next major version are available
in the `future` submodule:

~~~~{.python}
>>> import tfel
>>> tfel.PhysicalConstants.R
8.31446261815324
>>> tfel.v5_2_0.PhysicalConstants.R
8.31446
>>> tfel.v6_0_0.PhysicalConstants.R
8.31446261815324
>>> tfel.future.PhysicalConstants.R
8.31446261815324
~~~~

# `Fortran`

The `Fortran` bindings provide one `Fortran 77` include file and one
`Fortran 95` module per compatibility mode:

- `TFELPHYSICALCONSTANTS-v5_2_0.INC` and `TFEL_PHYSICAL_CONSTANTS_V5_2_0`
  expose the values of the `5.2.0` mode,
- `TFELPHYSICALCONSTANTS-v6_0_0.INC` and `TFEL_PHYSICAL_CONSTANTS_V6_0_0`
  expose the values of the `6.0.0` mode.

The `TFELPHYSICALCONSTANTS.INC` file and the `TFEL_PHYSICAL_CONSTANTS`
module expose the values of the current version of `TFEL`, which are
those of the `6.0.0` mode. The `TFELPHYSICALCONSTANTS-future.INC` file
and the `TFEL_PHYSICAL_CONSTANTS_FUTURE` module expose the values of the
next major version, which are also those of the `6.0.0` mode as long as
no change is planned.

The `Fortran` bindings of the `5.2.0` mode are not affected by the
rounding of the values of the `C++` and `Python` bindings of this mode:
they expose the `CODATA` 2014 values with all their digits, as the
previous versions did.

# Changing the values of the physical constants

The list of the compatibility modes which affect the values of the
physical constants and those values are those of the
`tools/PhysicalConstants/physical_constants.json` file. A development
which changes the values of the physical constants shall proceed as
follows:

1. Declare the new compatibility mode at the end of the list of the
   compatibility modes, which are the first records of the
   `tools/PhysicalConstants/physical_constants.json` file:

   ~~~~{.json}
   {
     mode: "<X>.<Y>.<Z>";
     description: "Compatibility module with version <X>.<Y>.<Z>.";
   }
   ~~~~

   The compatibility modes are declared in increasing order. The values
   of the last compatibility mode are those of the next major version of
   `TFEL`. The values of the current version, which are those given by the
   names without suffix, are those of the mode whose `current` field is
   `true`:

   ~~~~{.json}
   {
     mode: "6.0.0";
     description: "Compatibility module with version 6.0.0.";
     current: true;
   }
   ~~~~

   At most one compatibility mode can follow the mode of the current
   version, and its major version shall be greater, since the values only
   change on major versions. Once the development of this major version
   starts, the `current` field is moved to its mode and the files are
   regenerated as described below: the `C++`, `Python` and `Fortran`
   names without suffix then give the new values.
2. Give the values of the next major version in the `value` field of the
   constants which change, and those of the compatibility mode those
   values replace in the `values` field of the same records:

   ~~~~{.json}
   {
    name: "StefanBoltzmannConstant";
    short_name: "s";
    description: "Stefan-Boltzmann constant";
    unit: "W.m^{-2}.K^{-4}";
    qt_unit:
      [ 1, 0, -3, 0, -4, 0, 0 ];
    value: 5.6703744191844295e-8;
    values:
    [
      {
        mode: "5.2.0";
        value: 5.67037e-8;
      }
    ];
   }
   ~~~~

   A compatibility mode which does not appear in the `values` field uses
   the values of the `value` field. In the `values` field, the optional
   `fortran_value` field gives the value exposed by the `Fortran` bindings
   in a compatibility mode when it differs from the value of this mode.
   As the values of an already published compatibility mode shall never
   change, the values of the modes already published are pinned in the
   `values` field of each constant whose values change:
   without doing so, changing the values of the next major version would
   change those of the published compatibility mode.
3. Regenerate the headers, the `Python` bindings and the page describing
   the library, then copy them to the source tree:

   ~~~~{.shell}
   g++ physical_constants.cxx -o physical_constants \
       `tfel-config --compiler-flags --includes --libs --utilities`
   ./physical_constants
   clang-format -i PhysicalConstants*.hxx PhysicalConstants-python.cxx
   cp PhysicalConstants-<X>.<Y>.<Z>.hxx PhysicalConstants.hxx \
      ../../include/TFEL/
   cp PhysicalConstants-python.cxx \
      ../../bindings/python/tfel/PhysicalConstants.cxx
   cp TFELPHYSICALCONSTANTS*.INC ../../bindings/fortran77/
   cp tfel_physical_constants*.f90 ../../bindings/fortran90/
   cp tfel-physical-constants.md ../../docs/web/
   ~~~~

   One header is generated per compatibility mode, together with the
   `PhysicalConstants.hxx` header, which includes all of those headers
   and redirects the names without suffix to the values of the
   compatibility mode of the current version of `TFEL` and those of the
   `tfel::future` and `tfel::constants::future` namespaces to the values
   of the next major version. One `Fortran 77` include file and one
   `Fortran 95` module are also generated per compatibility mode, together
   with the `TFELPHYSICALCONSTANTS.INC` file and the
   `TFEL_PHYSICAL_CONSTANTS` module, which expose the values of the
   compatibility mode of the current version of `TFEL`, and with the
   `TFELPHYSICALCONSTANTS-future.INC` file and the
   `TFEL_PHYSICAL_CONSTANTS_FUTURE` module, which expose those of the
   next major version. Once formatted by `clang-format`, the
   regenerated files are identical to the committed ones, except for the
   values which have changed: checking those differences is the way of
   checking that no value has been changed by mistake.
4. Install the new header in `include/CMakeLists.txt`:

   ~~~~{.cmake}
   install_header(TFEL PhysicalConstants-<X>.<Y>.<Z>.hxx)
   ~~~~

   The new `Fortran 77` include file and the file of the new `Fortran 95`
   module are added to `bindings/fortran77/CMakeLists.txt` and to
   `bindings/fortran90/CMakeLists.txt`.

5. Describe the new values in the section giving the
   [values of the physical constants](#values-of-the-physical-constants),
   which tabulates the values of each compatibility mode.
6. When the development of the version associated with this mode starts,
   declare the new mode in `MFront`, as described in the
   [corresponding section](mfront-compatibility-modes.html#adding-a-new-compatibility-mode),
   so that `MFront` generates code using the new values. The constants
   used in formulas, such as `Cste::R`, are declared by the `Evaluator`
   class (`src/Math/Evaluator.cxx`) and selected by the
   `selectPhysicalConstants` function of `MFront`.
7. Describe the change in the release notes of the version which
   introduces it and mention the compatibility modes which are
   affected.

The two test models `PhysicalConstants_v5_2_0` and
`PhysicalConstants_v6_0_0` of `MFront`, which return the value of the
Stefan-Boltzmann constant, and the `MTest` files
`physical-constants-5.2.0.mtest` and `physical-constants-6.0.0.mtest`,
which check the value they give, are the reference tests of this
mechanism: a new compatibility mode shall be tested in the same way.

# Known limitations

- The values tabulated in the section giving the
  [values of the physical constants](#values-of-the-physical-constants)
  are described by hand, whereas those of the headers and of the `Python`
  bindings are generated from the
  `tools/PhysicalConstants/physical_constants.json` file: checking that
  those two descriptions agree is done when the values change.

# See also

- [Compatibility modes in the `TFEL` libraries](tfel-compatibility-modes.html)
- [Compatibility modes in `MFront`](mfront-compatibility-modes.html)
- [The `TFEL/PhysicalConstants` library](tfel-physical-constants.html)
- [Coding guidelines](coding-guidelines.html#backward-compatibility)
