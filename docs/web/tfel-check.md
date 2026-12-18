---
title: Automation of unit-tests of scientific tools using tfel-check
author: Thomas Helfer, Stéphane Bernaud
date: 21/11/2017
lang: en-EN
link-citations: true
colorlinks: true
figPrefixTemplate: "$$i$$"
tblPrefixTemplate: "$$i$$"
secPrefixTemplate: "$$i$$"
eqnPrefixTemplate: "($$i$$)"
---

`tfel-check` is a tool designed to automate unit tests for scientific applications
and provide utilities to compare their outputs against reference results. It is
particularly useful for applications that lack built-in validation capabilities.

# Overview

## Basic usage

The simplest way to use `tfel-check` is to invoke it without arguments:

~~~~{.bash}
$ tfel-check
~~~~

This executes all `.check` files in the current directory and its subdirectories.
The syntax of `.check` files is described in Section @sec:tfel_check:input_files.

To run specific test files, list them explicitly:

~~~~{.bash}
$ tfel-check test1.check test2.check
~~~~

A configuration file can be specified using the `--config` option:

~~~~{.bash}
$ tfel-check --config=test.config
~~~~

Configuration files are described in Section @sec:tfel_check:configuration_files.

Substitution strings can be defined in configuration files or via the command line:

~~~~{.bash}
$ tfel-check --@python@=python3.5
~~~~

This replaces all occurrences of `@python@` with `python3.5`.

## Filtering the tests {#sec:tfel_check:filtering}

The `--filter-by-requirements` option selects the tests whose
requirements match a regular expression:

~~~~{.bash}
$ tfel-check --filter-by-requirements='tfel::material_environment::gpu_runner'
~~~~

The `--filter-by-category` option selects the tests whose categories
match a regular expression:

~~~~{.bash}
$ tfel-check --filter-by-category='fast'
~~~~

The regular expressions, which use the `ECMAScript` syntax, are matched
against the requirements declared with the `@Requires` keyword and the
categories declared with the `@Category` and `@Categories` keywords (see
Section @sec:tfel_check:input_files), using a full match. A test is
selected if at least one of its requirements (respectively, categories)
matches the regular expression. Tests which declare no requirement
(respectively, category) are never selected. When both options are
given, a test is selected only if it satisfies both of them. The
options apply to the tests discovered in the current directory and its
subdirectories, as well as to the tests given explicitly on the command
line.

## Parallelization {#sec:tfel_check:parallelization}

Commands in different `.check` files can be executed in parallel processes.
Commands within a single `.check` file are always run sequentially.

By default, `tfel-check` uses a single process.

### Controlling parallel execution

The `--jobs` (`-j`) option specifies the number of parallel jobs.
If no value is given, `tfel-check` uses the number of available CPU cores.

#### Job limit

If no option is given to `--jobs`, the number of available cores
is used, if the system provide this information.

#### Limit on the number of jobs

By default, this number must be lower than the number of cores
available. This limit can be discarded by
passing `--discard-jobs-limit=true` to `tfel-check`.

#### Limiting the number of processes

The `--maximum-number-of-processes` (`-m`) option specifies the maximum
number of processes that can be used simultaneously. By default, this
maximum is the number of jobs.

Each `.check` file declares the number of processes it uses with the
`@NumberOfProcesses` keyword (1 by default). A task is run only if
running it leads to use no more processes than the maximum number of
processes. Otherwise, another task is selected.

`tfel-check` refuses to launch if a task requires more processes than
the maximum number of processes, unless
`--allow-over-subscription=true` is passed to `tfel-check`. In this
case, such a task is run when no task is running, which may lead to
use more processes than available.

The `--default-number-of-processes` option specifies the default number
of processes used by the tests. It defines the substitution
`@nprocesses@`, so that `--default-number-of-processes=2` is equivalent
to `--@nprocesses@=2`, except that the value must be lower than the
maximum number of processes. This substitution can be used in `.check`
files, for instance to declare the number of processes used by a
parallel command:

~~~~{.cxx}
@Command "mpiexec -np @nprocesses@ ./my_test";
~~~~

#### Ordering the tests with a priority file

The `--priority-file` option reads the a priori duration of the tests
from a file. Each line of this file must contain the path of a `.check`
file, relative to the current directory, followed by the a priori
duration of the test, in seconds:

~~~~{.bash}
./tests/elasticity.check 125.3
./tests/plasticity.check 42.1
~~~~

Among the tests which fit in the remaining number of processes, the
test with the longest a priori duration is run first. This file may
have been generated on another machine, the ordering of the tests being
the one which matters. The tests which are not listed in the file and
the files which do not exist are reported by warnings. The tests which
are not listed in the file are run with the lowest priority. If no
priority file is given, the tests are run in the order they are
discovered.

The `--generate-priority-file` option generates a priority file from
the current execution. Each line of the generated file contains the
path of a `.check` file, relative to the current directory, followed
by the measured duration of the test, in seconds. The tests are sorted
by decreasing duration:

~~~~{.bash}
$ tfel-check --generate-priority-file=tfel-check.times
~~~~

### Caution

Ensure that parallel execution is safe for your test suite:

- Jobs must not exhaust available memory.
- Jobs must not concurrently access shared resources (e.g., files, directories).

For example, running two `.check` files that invoke `mfront` to build shared
libraries in the same directory may cause race conditions, as both processes
could write to `src/` or `include/` simultaneously.

Similarly, improper use of `@CleanDirectories` or `@CleanFiles` may delete
data required by other `.check` files.

### Terminal output synchronization

By default, terminal output is **not synchronized**, meaning that individual
steps (command execution, comparisons, etc.) are displayed immediately.

To synchronize output, use `--synchronize-terminal-output=true`.
This buffers each job's output and displays it only after the job completes.

### Displaying the execution with a text user interface

The `--tui` option enables a text user interface (ncurses) which displays
the execution of the tests (false by default). Only the status of the
tests and of the commands is colored with the standard colors of the
terminal:

- pending: white;
- running: cyan;
- success: green;
- failure: red;
- skipped: yellow.

The background of the selected test is changed to make it stand out.

The first line of the interface displays a progress bar based on the
number of terminated tests as well as the percentage of terminated
tests. The second line displays the number of processes used by the
running tests, the elapsed time and, when the `--priority-file` option
is used, an estimation of the remaining time. This estimation is
computed from the a priori durations of the tests: the ratio between
the measured durations and the a priori durations of the terminated
tests is applied to the sum of the a priori durations of the remaining
tests.

The commands of a test are hidden by default. They can be displayed by
selecting the test and pressing the `enter` or `space` key. The keys
`up` and `down` (or `k` and `j`) move the selection, the keys `pageup`
and `pagedown` move it by one page and the `q` key quits the interface.
Quitting the interface does not cancel the execution of the tests: the
results are stored in `tfel-check.log` and in the `*.checklog` files
and a summary is displayed when the execution terminates.

This option is discarded if ncurses is not available or if the standard
output is not a terminal (for example in the CI).

## A first example

Consider the following simple `.check` file:

~~~~{.cxx}
@Requires {"tfel::madnex","mfront::python"};
@Command "@python@ OverridableImplementation.py";
@Command "mfront-query --author --material=A316LN --behaviour=Plasticity_SRMA2022 Plasticity.madnex"{
  expected_output : "John Mac Enroe"
};
~~~~

- The `@Requires` keyword lists required components (`tfel::madnex` and
  `mfront::python`). If these are unavailable, tests are skipped.
  Components can be defined in configuration files (see Section @sec:tfel_check:configuration_files).
  Default components are listed in Section @sec:tfel_check:default_components.

- The `@Command` keyword executes a command. The `@python@` syntax is a
  substitution string that must be defined (e.g., via `--@python@=python3.5`).

- The second `@Command` includes a test that validates the command's output
  against the expected string `"John Mac Enroe"`.

To run this file:

~~~~{.bash}
$ tfel-check --@python@=python3.5 madnex.check
entering directory '/tmp/madnex'
* beginning of test './madnex.check'
** Exec-1 python3.5 OverridableImplementation.py                       [SUCCESS]
** Exec-2 mfront-query --author --material=A316LN --behaviour=Plast... [SUCCESS]
* end of test './madnex.check'                                         [SUCCESS]
======
~~~~

This generates the following files:

- `tfel-check.log`: Global log file in the invocation directory.
- `madnex.checklog`: Summary of command executions and tests for `madnex.check`.
- `madnex-Exec-1.out`, `madnex-Exec-2.out`: Output and execution time for each command.
- `TEST-madnex.xml`: JUnit-compatible XML file for integration with [Jenkins](https://www.jenkins.io/).

If requirements are unmet, tests are skipped:

~~~~{.bash}
$ tfel-check
entering directory '/tmp/madnex'
* beginning of test './madnex.check'
** Exec-1 @python@ OverridableImplementation.py                        [SKIPPED]
** Exec-2 mfront-query --author --material=A316LN --behaviour=Plast... [SKIPPED]
* end of test './madnex.check'                                         [SUCCESS]
======
~~~~

Command failures are reported as follows:

~~~~{.bash}
$ tfel-check --@python@=python2.7
entering directory '/tmp/madnex'
* beginning of test './madnex.check'
** Exec-1 toto OverridableImplementation.py                            [ FAILED]
** Exec-2 mfront-query --author --material=A316LN --behaviour=Plast... [ FAILED]
* end of test './madnex.check'                                         [ FAILED]
======
~~~~

## A more complex example

Consider a tensile test simulated with the `Cast3M` finite element solver.
An `MFront` file defines the material behaviour, and the simulation generates
a result file (`ImplicitSimoMieheElastoPlasticityUniaxialTesting-castem.res`)
containing the stress evolution along the tensile axis over time.

The `ImplicitSimoMieheElastoPlasticity.check` file:

~~~~{.cxx}
@Requires {"Cast3M", "mfront::behaviour::castem_interface"};
@Command "mfront --obuild --interface=castem ImplicitSimoMieheElastoPlasticity.mfront";
@Command "@castem@ ImplicitSimoMieheElastoPlasticityUniaxialTesting.dgibi";

@Precision 100; // absolute tolerance: 100 Pa
@Test "ImplicitSimoMieheElastoPlasticityUniaxialTesting-castem.ref"
      "ImplicitSimoMieheElastoPlasticityUniaxialTesting-castem.res" 2;
~~~~

- The `@Requires` keyword ensures `Cast3M` and its `MFront` interface are available.
- The first `@Command` compiles the behaviour.
- The second `@Command` runs the `Cast3M` simulation, using the `@castem@` substitution.
- `@Precision 100` sets an absolute tolerance of 100 Pa for comparisons.
- The `@Test` keyword compares the second column of the reference and result files.

A configuration file (`castem.config`) defines the substitution:

~~~~{.cxx}
components : {"Cast3M"};
substitutions : {"castem": "castem2019_PLEIADES"};
~~~~

Run the test with:

~~~~{.bash}
$ tfel-check --config=castem.config
entering directory '/tmp/tfel-check'
* beginning of test './ImplicitSimoMieheElastoPlasticity.check'
** Exec-1 mfront --obuild --interface=castem ImplicitSimoMieheElast... [SUCCESS]
** Exec-2 castem2019_PLEIADES ImplicitSimoMieheElastoPlasticityUnia... [SUCCESS]
** Compare-1 'ImplicitSimoMieheElastoPlasticityUniaxialTesting-cast... [SUCCESS]
* end of test './ImplicitSimoMieheElastoPlasticity.check'              [SUCCESS]
~~~~

## Command failure handling

By default, `tfel-check` ignores command failures if at least one test is defined.
This accounts for cases where a command produces correct results but exits with a
non-zero status.

Use `--discard-commands-failure` to control this behaviour:

~~~~{.bash}
$ tfel-check --discard-commands-failure=false
entering directory '/tmp/tests'
* beginning of test './test.check'
** Exec-1 ./main                                                       [ FAILED]
** Compare-1 'results.res' and 'results.res', column '1'               [SUCCESS]
* end of test './test.check'                                           [ FAILED]
======
$ tfel-check --discard-commands-failure=true
entering directory '/tmp/tests'
* beginning of test './test.check'
** Exec-1 ./main                                                       [ FAILED]
** Compare-1 'results.res' and 'results.res', column '1'               [SUCCESS]
* end of test './test.check'                                           [SUCCESS]
====== 
~~~~

# Description of the input files{#sec:tfel_check:input_files}

`.check` files describe tests and comparisons using a set of keywords.

## List of available keywords

### The `@Requires` keyword

The `@Requires` keyword lists the components required to run the tests in the file.
If any component is unavailable, all tests in the file are skipped.

### The `@Category` keyword

The `@Category` keyword declares a category of the tests in the file:

~~~~{.cxx}
@Category "fast";
~~~~

### The `@Categories` keyword

The `@Categories` keyword lists several categories of the tests in the
file:

~~~~{.cxx}
@Categories {"fast", "nightly"};
~~~~

The categories declared with these two keywords are used by the
`--filter-by-category` option to select the tests to be run (see
Section @sec:tfel_check:filtering). They have no effect on the
execution of the tests.

### The `@NumberOfProcesses` keyword

The `@NumberOfProcesses` keyword declares the number of processes used by
the tests in the file (1 by default):

~~~~{.cxx}
@NumberOfProcesses 4;
~~~~

This information is used by `tfel-check` to limit the number of processes
used simultaneously. See Section @sec:tfel_check:parallelization.

### The `@Environment` keyword

The `@Environment` keyword defines environment variables for commands:

~~~~{.cxx}
@Environment {"VAR1": "value1", "VAR2": "value2"};
~~~~

If a variable is already defined, in the environment of `tfel-check`
or earlier in the test file, the value is prepended to it, separated by
`:`, as for search paths (`PATH`, `LD_LIBRARY_PATH`, etc.).

### The `@Command` keyword

The `@Command` keyword executes a command. It supports the following options:

- `expected_output`: Expected output as a string (single line) or an array of strings (multiline).
  The test fails if the actual output differs.
- `expected_numerical_output`: Tests numerical output. Requires a map with:
  - `value`: Expected numerical value.
  - `criterion_value`: Tolerance for the comparison.
- `empty_output`: Boolean. If `true`, the output of the command must be
  empty. If `false`, it must not be empty.
- `output_validation_regex`: Regular expression to validate the command output.
  The output is concatenated into a single string for validation.
- `shall_fail`: Boolean. If `true`, the command must fail for the test to pass.
  If an output check (`expected_output`, `expected_numerical_output`,
  `empty_output`, `output_validation_regex`) is also given, it is applied
  to the output of the failed command, so that the test also checks the
  reason of the failure.
- `timeout`: Integer. Maximum allowed duration in seconds.

Example:

~~~~{.cxx}
@Command "echo 42" {
  expected_output: "42"
};
@Command "./my_script" {
  shall_fail: true
};
@Command "sleep 10"{
 timeout: 1
};
~~~~

### The `@Precision` keyword

The `@Precision` keyword sets the tolerance(s) for value comparisons.

- For `Absolute`, `Relative`, or `Area` comparisons: a single value.
- For `RelativeAndAbsolute` or `Mixed` comparisons: two values (relative and absolute).

Example:

~~~~{.cxx}
@Precision 1.e-6;       // single precision for Absolute/Relative
@Precision 1.e-3 1.;    // relative and absolute precision for Mixed
~~~~

`@Precision` with one value keeps the second value of a previous
`@Precision`. A warning is written in the log file of the test (`.checklog`)
when a `RelativeAndAbsolute` or `Mixed` comparison uses this second value.

### The `@Test` keyword

The `@Test` keyword compares two files (reference and current results).

Syntax:

~~~~{.cxx}
@Test <reference_file> <results_file> <columns>;
~~~~

- `reference_file`: Path to the file containing reference values.
- `results_file`: Path to the file containing current results.
- `columns`: List of column numbers or names to compare. At least one
  column is required. Each column defines a separate test.

The order of the files matters:

- with an interpolation (see the `@Interpolation` keyword), the values
  of the second file are interpolated at the abscissas of the first one,
- the `AllowLessResults` option allows the second file to have fewer
  values than the first one,
- the `Area` comparison is normalized by the values of the first file,
- the relative tolerance of the `Mixed` comparison is scaled by the
  values of the second file.

Columns can be designated by their names only if the first line of the
file gives the names of the columns. This line must not start with `#`:
a line starting with `#` is a comment. A column can also be given by a
formula of column numbers, such as `'$2*1.e-6'`.

Examples:

~~~~{.cxx}
@Test 'reference.res' 'results.res' 2;        // compare column 2
@Test 'reference.res' 'results.res' 'B';     // compare column named 'B'
@Test 'reference.res' 'results.res' 1 3 5;   // compare columns 1, 3, and 5
@Test 'reference.res' 'results.res' 'A' 'B'; // compare columns named 'A' and 'B'
~~~~

Different columns can be compared with the following syntax:

~~~~{.cxx}
// compare column 2 of 'reference.res' with column 3 of 'results.res'
@Test {'reference.res' : 2} {'results.res' : 3};
~~~~

### The `@TestType` keyword

The `@TestType` keyword defines the comparison method for values.
Available types:

- `Absolute`: Absolute difference between values must be ≤ precision.
- `Relative`: Relative difference between values must be ≤ precision.
- `RelativeAndAbsolute`: Combines relative and absolute criteria. Requires two precision values.
- `Mixed`: Mixed relative/absolute comparison. Requires two precision values.
- `Area`: Integral of the absolute difference between the two curves,
  normalized by the maximum absolute value of the reference. Requires a
  single precision value. See Section @sec:tfel_check:area_comparison.
- `L2`: Same as `Area`, with the L2 norm of the difference instead of
  the integral of its absolute value. See Section
  @sec:tfel_check:l2_comparison.

For all types, a NaN value makes the test fail.

Example:

~~~~{.cxx}
@TestType Absolute;
@Precision 1.e-6;
@Test 'reference.res' 'results.res' 1;

@TestType RelativeAndAbsolute;
@Precision 1.e-3 1.e-6; // relative and absolute tolerances
@Test 'reference.res' 'results.res' 2;
~~~~

### The `@Interpolation` keyword

The `@Interpolation` keyword specifies how the values of the results are
interpolated at the abscissas of the reference. This is useful when the
reference and result files have different abscissa values (e.g., time
steps).

Available interpolation methods:

- `None`: No interpolation. The values are compared line by line: both
  files must have the same number of values. If a column is given with
  `using`, the abscissas of both files must be the same. Otherwise, they
  are not checked.
- `Linear`: Linear interpolation between reference points.
- `Spline`: Cubic spline interpolation.
- `LocalSpline`: Local spline interpolation (avoids global smoothness constraints).

The `using` clause specifies the column to use as the interpolation abscissa.

If the results have at least as many distinct abscissas as the
reference, they are interpolated at the abscissas of the reference.
Otherwise, the `AllowLessResults` option is required, and the values of
the reference are interpolated at the abscissas of the results. In both
cases, the results must reach the bounds of the abscissas of the
reference: results stopping early make the test fail.

No extrapolation is made: the abscissas of the interpolated file must
cover the abscissas at which it is evaluated, otherwise the test fails.
Both files must have values. The abscissas are sorted and, if an
abscissa appears more than once in a file, only its first point is
used.

Examples:

~~~~{.cxx}
@Interpolation Linear using 'time';
@Interpolation Spline using 'tps' AllowLessResults;
@Interpolation LocalSpline using 'x';
~~~~

#### Interpolation for integration

For `Area` and `L2` comparisons, the interpolation and the abscissa
column used for the integration are given by the `@TestType` keyword:

~~~~{.cxx}
@TestType <Area|L2> interpolation <None|Linear|Spline|LocalSpline> using <column>;
~~~~

For example:

~~~~{.cxx}
@TestType Area interpolation Linear using 'time';
@Precision 1.e-2;
@Test 'reference.res' 'results.res' 'y';
~~~~

This interpolation is independent of the one given by the
`@Interpolation` keyword. See Section @sec:tfel_check:area_comparison.

### The `@CleanFiles` keyword

The `@CleanFiles` keyword lists the files generated by the tests in the
file, relative to the directory containing the test file:

~~~~{.cxx}
@CleanFiles {"results.res", "results.vtk"};
~~~~

These files are removed after the execution of the tests, in case of
success or in case of failure, depending on the `--clean-up` and
`--discard-clean-up-on-failure` options.

### The `@CleanDirectories` keyword

The `@CleanDirectories` keyword lists the directories generated by the
tests in the file, relative to the directory containing the test file:

~~~~{.cxx}
@CleanDirectories {"src", "include"};
~~~~

These directories are removed after the execution of the tests, in case
of success or in case of failure, depending on the `--clean-up` and
`--discard-clean-up-on-failure` options.

# Comparing values between files

`tfel-check` provides powerful tools to compare numerical results against reference data.
This section details the available comparison types, interpolation methods, and precision settings.

## Comparison types {#sec:tfel_check:comparison_types}

The `@TestType` keyword defines how values are compared. Each type has specific use cases:

### Absolute comparison

Checks if the absolute difference between corresponding values is within the specified precision.

~~~~{.cxx}
@TestType Absolute;
@Precision 1.e-6;
@Test 'reference.res' 'results.res' 1;
~~~~

**Use case**: Suitable for quantities with a known absolute tolerance (e.g., stress in Pa).

### Relative comparison

Checks if the relative difference between corresponding values is within the specified precision.

~~~~{.cxx}
@TestType Relative;
@Precision 1.e-3; // 0.1% tolerance
@Test 'reference.res' 'results.res' 1;
~~~~

**Use case**: Ideal for quantities where relative accuracy matters (e.g., normalized values).

### Relative and Absolute comparison

Combines both criteria: the test passes if **either** the relative **or** the absolute difference is within tolerance.

~~~~{.cxx}
@TestType RelativeAndAbsolute;
@Precision 1.e-3 1.e-6; // relative and absolute tolerances
@Test 'reference.res' 'results.res' 1;
~~~~

**Use case**: Flexible comparison for quantities that may have small absolute values (where relative comparison fails) or large values (where absolute comparison is too strict).

### Mixed comparison

Combines both tolerances: the test passes if
\(\left|a-b\right| \leq p_{r}\,\left|b\right| + p_{a}\), where \(a\)
and \(b\) are the values of the first and second files, and \(p_{r}\)
and \(p_{a}\) the relative and absolute precisions.

~~~~{.cxx}
@TestType Mixed;
@Precision 1.e-3 1.e-6; // relative and absolute tolerances
@Test 'reference.res' 'results.res' 1;
~~~~

**Use case**: Tolerance with a relative part and an absolute part, the
latter being useful for values close to zero.

### Area comparison {#sec:tfel_check:area_comparison}

Computes the area between the two curves, i.e. the integral of the
absolute value of their difference, normalized by the maximum absolute
value of the reference:

\[
e = \frac{1}{\max_{i}\left|y^{\mathrm{ref}}_{i}\right|}\int\left|y^{\mathrm{ref}}\left(x\right)-y^{\mathrm{res}}\left(x\right)\right|\,\mathrm{d}x
\]

where \(x\) is the abscissa column given after the `using` keyword.
The test succeeds if \(e\) is lower than the precision. This error is
a normalized \(L^{1}\) norm of the difference.

The integral is computed by the trapezoidal rule on the union of the
abscissas of both files. Each curve is evaluated:

- at its own abscissas, with its own values,
- between them, with the chosen interpolation,
- outside its range, with its first or last value.

Abscissas are sorted. If an abscissa appears more than once in a file,
only its first point is used. At least two distinct abscissas are
required. With the `None` interpolation, both files must have the same
abscissas.

If all the values of the reference are null, the area is not normalized.

The error \(e\) has the unit of the abscissa: it is the product of the
length of the range of the abscissas and the mean deviation relative to
the maximum of the reference. For example, for a test lasting 100 s, a
precision of 1 corresponds to a mean deviation of 1 % of the maximum of
the reference.

~~~~{.cxx}
@TestType Area interpolation Linear using 'time';
@Precision 1; // time range of 100 s: mean deviation of 1 %
@Test 'reference.res' 'results.res' 'stress';
~~~~

**Use case**: Global comparison of two curves, possibly sampled
differently, when local differences (for instance a slight time shift
of a sharp transition) are acceptable.

### L2 comparison {#sec:tfel_check:l2_comparison}

Same as the `Area` comparison, with the L2 norm of the difference
between the two curves:

\[
e = \frac{1}{\max_{i}\left|y^{\mathrm{ref}}_{i}\right|}\sqrt{\int\left(y^{\mathrm{ref}}\left(x\right)-y^{\mathrm{res}}\left(x\right)\right)^{2}\,\mathrm{d}x}
\]

The integral is computed by the trapezoidal rule on the same points as
for the `Area` comparison, with the same rules. The error \(e\) has the
unit of the square root of the abscissa.

~~~~{.cxx}
@TestType L2 interpolation Linear using 'time';
@Precision 1.e-2;
@Test 'reference.res' 'results.res' 'stress';
~~~~

**Use case**: Same as the `Area` comparison, with more weight given to
large local differences.

## Interpolation methods {#sec:tfel_check:interpolation_methods}

Interpolation is required when the abscissa values (e.g., time, strain) in the result and reference files do not match.
The `@Interpolation` keyword specifies how the values of one file are
interpolated at the abscissas of the other one.

### No interpolation

No interpolation is performed. The values are compared line by line, so
both files must have the same number of values. If a column is given
with `using`, the abscissas of both files must be the same, up to a
relative tolerance of \(10^{-10}\). Otherwise, the abscissas are not
checked.

~~~~{.cxx}
@Interpolation None using 'time'; // the times must be the same
@Test 'reference.res' 'results.res' 'stress';
~~~~

**Use case**: Fastest method when both files use identical abscissa values.

### Linear interpolation

Linear interpolation between reference points.

~~~~{.cxx}
@Interpolation Linear using 'time';
@Test 'reference.res' 'results.res' 'stress';
~~~~

**Use case**: Simple and robust for most smooth data.

### Spline interpolation

Cubic spline interpolation for smooth curves.

~~~~{.cxx}
@Interpolation Spline using 'strain';
@Test 'reference.res' 'results.res' 'stress';
~~~~

**Use case**: High-quality interpolation for smooth data with continuous second derivatives.

### Local Spline interpolation

Local spline interpolation avoids global smoothness constraints, making it more robust for noisy or non-smooth data.

~~~~{.cxx}
@Interpolation LocalSpline using 'time' AllowLessResults;
@Test 'reference.res' 'results.res' 'stress';
~~~~

**Use case**: Preferred for data with sharp transitions or when the result file has fewer points than the reference.

### Allowing fewer results

The `AllowLessResults` option allows the result file to have fewer data points than the reference file.
This is useful when the simulation uses adaptive time-stepping or when reference data is highly resolved.
The results must still reach the bounds of the abscissas of the reference.

~~~~{.cxx}
@Interpolation Linear using 'time' AllowLessResults;
@Test 'reference.res' 'results.res' 1;
~~~~

## Multi-column comparisons

Multiple columns can be compared in a single `@Test` directive by listing their indices or names.

~~~~{.cxx}
@TestType Absolute;
@Precision 1.e-6;
@Test 'reference.res' 'results.res' 1 2 3;       // compare columns 1, 2, and 3
@Test 'reference.res' 'results.res' 'A' 'B';    // compare columns named 'A' and 'B'
~~~~

**Note**: All specified columns are compared using the same `@TestType` and `@Precision`.

## Practical examples

### Example 1: Simple absolute comparison

Compare the second column of two files with an absolute tolerance of 1e-6:

~~~~{.cxx}
@TestType Absolute;
@Precision 1.e-6;
@Test 'reference.res' 'results.res' 2;
~~~~

### Example 2: Relative comparison with interpolation

Compare stress-strain curves where the strain values (column 1) differ between files:

~~~~{.cxx}
@TestType Relative;
@Precision 1.e-3;
@Interpolation Spline using 1;
@Test 'reference.res' 'results.res' 2;
~~~~

### Example 3: Mixed comparison with local spline

Strict comparison of temperature evolution with local spline interpolation:

~~~~{.cxx}
@TestType Mixed;
@Precision 1.e-4 1.e-6; // relative and absolute tolerances
@Interpolation LocalSpline using 'time' AllowLessResults;
@Test 'reference.res' 'results.res' 'temperature';
~~~~

### Example 4: Area comparison of force-displacement curves

Compare two force-displacement curves sampled differently:

~~~~{.cxx}
@TestType Area interpolation Linear using 'displacement';
// displacement in mm, range of 2 mm: mean deviation of 0.5 % of the
// maximum force
@Precision 1.e-2;
@Test 'reference.res' 'results.res' 'force';
~~~~

### Example 5: Multi-column comparison with different precisions

Compare multiple columns with different precisions (requires separate `@Test` directives):

~~~~{.cxx}
@TestType Absolute;
@Precision 1.e-3;
@Test 'reference.res' 'results.res' 'stress';

@TestType Relative;
@Precision 1.e-4;
@Test 'reference.res' 'results.res' 'strain';
~~~~

# Description of the configuration files{#sec:tfel_check:configuration_files}

Configuration files define:

- Substitution strings (e.g., `@python@` → `python3.5`).
- Available components (e.g., `Cast3M`, `tfel::madnex`).
- Environment variables.

The syntax is JSON-inspired:

~~~~{.cxx}
components: {"Cast3M", "tfel::madnex"};
substitutions: {"python": "python3.5", "castem": "castem2019"};
environment_variables: {"CXXFLAGS": "-Wall", "OMP_NUM_THREADS": "4"};
~~~~

## Defining environment variables in configuration files

The `environment_variables` section defines a map of environment variables:

~~~~{.cxx}
environment_variables: {"CXXFLAGS": "-Wall", "MPI_ROOT": "/path/to/mpi"};
~~~~

### Caution

- Environment variables can only be defined **once** across all configuration files.
- If an environment variable is defined in both a configuration file and a test file
  (via `@Environment`), the test file's definition takes precedence.
- Unlike the `@Environment` keyword, the values given in configuration files are
  used as given: they are not prepended to the value of the variable in the
  environment of `tfel-check`.

# Default components {#sec:tfel_check:default_components}

`tfel-check` automatically defines components based on the enabled features:

- If `TFEL`'s Python bindings are enabled: `tfel::python` and `mfront::python`.
- If `madnex` support is enabled: `tfel::madnex`.
- The operating system on which `tfel-check` runs: `tfel::operating_system::linux`,
  `tfel::operating_system::macos`, `tfel::operating_system::windows` or
  `tfel::operating_system::freebsd`. No component is declared on the other
  operating systems.
- For each `MFront` material property interface: `mfront::material_property::<name>_interface`.
- For each `MFront` behaviour interface: `mfront::behaviour::<name>_interface`.
- For each `MFront` model interface: `mfront::model::<name>_interface`.

A test can require the component of the operating system with the
`@Requires` keyword so that it is only run on the given operating system,
see Section @sec:tfel_check:input_files.

To list all default components, use:

~~~~{.bash}
$ tfel-check --list-default-components
- tfel::python
- mfront::python
- tfel::madnex
- tfel::operating_system::linux
- mfront::material_property::C++_interface
- mfront::material_property::c_interface
- mfront::behaviour::generic_interface
- mfront::model::mfront_interface
...
~~~~

# Automatic declaration of substitutions

`tfel-check` automatically declares substitutions for `TFEL` executables:

- `@mfront@`
- `@mfront-query@`
- `@mtest@`
- `@mfront-doc@`
- `@mfm-test-generator@`

If Python bindings are enabled, `@python@` is also declared.

These default substitutions are applied **after** reading configuration files
and command-line arguments, so they can be overridden by the user.

# Command line arguments

For a full list of command-line options, run:

~~~~{.bash}
$ tfel-check --help
~~~~

## Summary of options

The options whose value is noted `<boolean>` require the value `true`
or `false` after an equal sign, for example
`--discard-jobs-limit=true`: they are rejected without value.

| Option | Description |
|--------|-------------|
| `--allow-over-subscription=<boolean>` | allow the maximum number of processes to be exceeded. Tests requiring more processes than the maximum number of processes are rejected by default (default: `false`). |
| `--clean-up=<boolean>` | clean generated files and directories listed by the `@CleanFiles` and `@CleanDirectories` keywords in case of success (default: `true`). |
| `--discard-clean-up-on-failure=<boolean>` | don't clean generated files and directories listed by the `@CleanFiles` and `@CleanDirectories` keywords in case of failure (default: `true`). |
| `--config, -c` | Add a configuration file. |
| `--discard-commands-failure=<boolean>` | Ignore command failures if comparisons pass (default: `true`). If no comparisons are defined, failures are never ignored. |
| `--discard-jobs-limit=<boolean>` | Disable the limit on parallel jobs (default: `false`). |
| `--default-number-of-processes` | Default number of processes used by the tests. Defines the substitution `@nprocesses@`, so that `--default-number-of-processes=2` is equivalent to `--@nprocesses@=2`. The value must be lower than the maximum number of processes. |
| `--filter-by-requirements` | Select the tests whose requirements match the given regular expression. The regular expression, which uses the `ECMAScript` syntax, is matched against each requirement declared with the `@Requires` keyword, using a full match. A test is selected if at least one of its requirements matches the regular expression. Tests which declare no requirement are never selected. |
| `--filter-by-category` | Select the tests whose categories match the given regular expression. The regular expression, which uses the `ECMAScript` syntax, is matched against each category declared with the `@Category` and `@Categories` keywords, using a full match. A test is selected if at least one of its categories matches the regular expression. Tests which declare no category are never selected. |
| `--generate-priority-file` | Generate a priority file from the current execution. Each line of the generated file contains the path of a `.check` file, relative to the current directory, followed by the measured duration of the test, in seconds. |
| `--help, -h` | Display help message. |
| `--jobs, -j` | Number of parallel jobs (default: 1; number of CPU cores if no value is given). Without value, `-j` must be the last argument or be followed by another option: `tfel-check -j a.check` reads `a.check` as the number of jobs, whereas `tfel-check --jobs a.check` and `tfel-check a.check -j` use the number of CPU cores. |
| `--maximum-number-of-processes, -m` | Maximum number of processes that can be used simultaneously (number of jobs by default). |
| `--list-default-components` | List all default components. |
| `--list-default-substitutions` | List all default substitutions. |
| `--no-terminate-handler` | Don't set a terminate handler. |
| `--priority-file` | Read the a priori duration of the tests from the given file. Each line of the file must contain the path of a `.check` file, relative to the current directory, followed by the a priori duration of the test, in seconds. Among the tests which fit in the remaining number of processes, the test with the longest a priori duration is run first. |
| `--synchronize-terminal-output=<boolean>` | Synchronize terminal output in parallel (default: `false`). |
| `--tui=<boolean>` | Use a text user interface (ncurses) to display the execution of the tests (default: `false`). This option is discarded if ncurses is not available or if the standard output is not a terminal. |
| `--use-terminal-colors=<boolean>` | Use terminal colors for output (default: `true`). |
| `--version, -v` | Display version information. |

## Usage examples

Run all `.check` files in the current directory:

~~~~{.bash}
$ tfel-check
~~~~

Run specific files with 4 parallel jobs:

~~~~{.bash}
$ tfel-check -j 4 test1.check test2.check
~~~~

List default components:

~~~~{.bash}
$ tfel-check --list-default-components
~~~~

Run the tests whose categories match a regular expression:

~~~~{.bash}
$ tfel-check --filter-by-category='fast'
~~~~

Override a substitution and enable terminal colors:

~~~~{.bash}
$ tfel-check --@python@=python3.10 --use-terminal-colors=true
~~~~
