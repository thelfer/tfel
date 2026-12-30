---
title: The `generic-parallel` interface for material properties
author: Thomas Helfer
date: 28/04/2026
lang: en-EN
link-citations: true
colorlinks: true
geometry:
  - margin=2cm
papersize: a4
figPrefixTemplate: "$$i$$"
tblPrefixTemplate: "$$i$$"
secPrefixTemplate: "$$i$$"
eqnPrefixTemplate: "($$i$$)"
---

This page describes the `generic-parallel` interface for material
properties.

The `generic-parallel` interface has been designed to be compatible with
current parallel programming models (see the `Backends` section).

# Generated functions

For a material property `S` (the name of the function of the `generic`
interface, `<material>_<law>` or `<law>`), the `generic-parallel`
interface generates two functions, declared by the generated header:

~~~~{.cxx}
// evaluation of the material property on a batch of points
int S_generic_parallel(mfront_gpmp_OutputStatus* const,
                       const mfront_gpmp_BatchData* const);
// analysis of the statistics of an evaluation (see below)
int S_generic_parallel_report(mfront_gpmp_OutputStatus* const,
                              const mfront_gpmp_Statistics* const);
~~~~

Both functions return the status of the output status. The data
structures are declared in
`MFront/GenericParallelMaterialProperty/MaterialProperty.h`, with the
types of the pointers to those functions
(`mfront_gpmp_BatchMaterialPropertyPtr` and `mfront_gpmp_ReportPtr`).
The name of a material property can't contain `_generic_parallel`.

Those functions can be used:

- directly by including the generated headers and linking with the
  generated library.
- indirectly by loading the generated function using system calls like
  `dlopen`/`dlsym` on `Unix` systems or `LoadLibrary`/`GetProcAddress`
  on `Windows`.

In addition, the `generic-parallel` interface also exports:

- the symbols describing the material property exported by the `generic`
  interface (names of the inputs, list of parameters, default values,
  etc.), and the `S_mfront_interface` symbol, equal to `GenericParallel`.
  The library does not contain the function `S` of the `generic`
  interface;
- the `S_generic_parallel_api_version` symbol (an `unsigned short`),
  equal to the `MFRONT_GPMP_API_VERSION` macro (`1`). This symbol tells
  that the library contains the functions of batches of points. It only
  changes with an incompatible change of those functions: a calling code
  must refuse any version it does not know;
- the `S_generic_parallel_backend` symbol, which gives the backend of the
  library (`arcane`, `cuda`, `hip`, `kokkos`, `stlpar` or `sycl`), for
  information;
- the `S_generic_parallel_execution_policy` symbol (a `const char*`),
  which gives the identifier of the execution policy expected by the
  generated function (see below);
- the `S_generic_parallel_memory_space` symbol (a `const char*`), which
  tells where the values and the statuses of the points must be located
  (`host`, `device` or `any`). The statistics must also be readable by the
  host (see below). The name of the backend does not suffice: for
  instance, the `stlpar` backend computes on the host or on a GPU depending
  on the compiler and on the execution policy. This memory space is set
  when the library is compiled (see
  `MFront/GenericParallel/MemorySpace.hxx`);
- a function allowing to modify at runtime the value of the parameters
  of the material property, if modification of parameters is allowed
  (see the `parameters_as_static_variables` DSL option).

## Data of a batch

The data of a batch are given by the `mfront_gpmp_BatchData` structure:

~~~~{.cxx}
typedef struct mfront_gpmp_BatchData {
  mfront_gmp_size_type number_of_points;
  mfront_gpmp_Field output;                 // output values
  const mfront_gpmp_ConstField* arguments;  // array read on the host
  mfront_gmp_size_type number_of_arguments;
  mfront_gmp_OutOfBoundsPolicy out_of_bounds_policy;
  int* statuses;                            // optional, code of each point
  mfront_gpmp_Statistics* statistics;       // optional, see below
  const mfront_gp_AbstractBackendExecutionPolicy* execution_policy;  // see below
} mfront_gpmp_BatchData;
~~~~

The output and each argument are given by a pointer to their first value
(`values`) and by the stride between two points (`point_stride`): the
value at the `i`-th point is `values[i * point_stride]`. A null stride
means that the argument is uniform. The stride of the output can only be
null for a batch of one point. The array of the arguments is read on the
host, and may be null if the material property has no argument. The
`mfront_gmp_OutOfBoundsPolicy` enumeration type is described in the page
dedicated to the [`generic` interface for material
properties](generic-material-property-interface.html). The
`mfront_gmp_real` type is by default an alias to double precision
floating point numbers.

The evaluation at each point is the evaluation of the `generic`
interface: same checks, same status. When several checks fail at a point,
the first check making the evaluation fail is retained, otherwise the
last bound violated with the warning policy, as with the `generic`
interface. At a point where the evaluation fails (status `-1`), the
output is `NaN`. At a point where the result is not finite (status
`-4`), the output is the computed value. If the `statuses` array is
given, the status of each point is written in it: `0`, `1`, `-1` or
`-4`, with the meaning of the status of the `generic` interface. It is
located in the memory space of the library, as the values, and is not
written if an error of the batch is detected before the submission of
the computations.

Contrary to the `generic` interface, `errno` is not used to detect
errors: it is thread-local and does not exist on GPUs. A result which is
not finite (`nan` or infinite) is reported by the status `-4`. The value
of `errno` is restored before returning.

An empty batch is accepted without any check: nothing is read, written
or submitted, and the status is
`0`. The arrays and the execution policy may then be null.

All the backends use a single kernel, which reads the strides at
runtime. A kernel specialized for unit strides gave no measurable gain on
large batches, which are limited by the memory bandwidth, and a few
percent on small batches evaluated sequentially on a CPU.

## Numeric type {#sec:mfront:gpmp:numeric_type}

The structures described above use `double`. If another type is given by
the `@NumericType` keyword, the function of batches is given:

- the `mfront_gpmp_BatchData_float` structure for `float`, which uses the
  `mfront_gpmp_Field_float` and `mfront_gpmp_ConstField_float` structures,
- the `mfront_gpmp_BatchData_long_double` structure for `long double`,
  which is only supported by the `stlpar` backend when the computations are
  made on the host, as most devices do not support this type.

The members of those structures are the ones of `mfront_gpmp_BatchData`.
The statistics are common to all numeric types.

The `S_generic_parallel_api_version` symbol is then equal to the
`MFRONT_GPMP_NUMERIC_TYPE_API_VERSION` macro (`2`), so that a calling code
which only knows `mfront_gpmp_BatchData` refuses the library, and the
`S_numeric_type` symbol gives the name of the numeric type. This symbol is
only defined if the numeric type is not `double`.

The point evaluation and the runtime of the interface are templates on the
numeric type.

## Material properties calling other material properties

A material property may call another one, declared by the `@MaterialLaw`
keyword. On the host, the kernel calls the functions of the
`<name>-mfront.hxx` header, like the other interfaces. Those functions are not
available on the devices. The `mfront` interface thus also generates the
`<name>-mfront-implementation.hxx` header, which gives this material
property as a function template on the numeric type. This template is used
if the kernel is compiled for a device, with the following consequences:

- the result is `NaN` if it is not finite or out of its physical bounds, as
  with the compiled function. `errno` and the exceptions are not available;
- the code given by the `@Includes` keyword of the called material property
  is included in the file of the kernel. The functions defined by this code
  must be `inline` and usable on the device. A function shared by several
  material properties must be defined in a header file;
- the static variables and the constants of the called material property use
  `double` if the numeric type is `float`, as in the compiled function. A
  parameter shall be used if the device does not support `double`;
- a local function which calls this material property must capture it, for
  instance by `[&]`.

## Execution policies and statistics

The `execution_policy` and `statistics` members of the data of the batch
have the same meaning on all the backends:

- `execution_policy`: execution policy of the backend of the library
  (`mfront::generic_parallel::CUDABackendExecutionPolicy`, etc., declared
  in the headers of `MFront/GenericParallel`), or null for the default
  policy of the backend: the default stream for `CUDA` and `HIP`, the
  default instance of the execution space for `Kokkos`. The
  `SYCL` and `Arcane` backends have no default policy: a null policy is
  refused (status `-5`), as a null queue, or a queue not supported by the
  library with `Arcane`. A policy of another backend is refused
  (status `-5`): the identifier of the expected policy is given by the
  `S_generic_parallel_execution_policy` symbol. The generated function
  copies what it needs from the policy, which does not have to outlive
  the call. The C++ parallel algorithms only use the common options of the
  policy. The evaluation is ordered after the
  computations previously submitted to the queue of the policy, which may
  compute the arguments. With the `SYCL` backend, an out-of-order queue
  gives no order between the kernels: an asynchronous evaluation then
  requires an in-order queue (`sycl::property::queue::in_order`), and is
  refused with an out-of-order queue (status `-5`). A synchronous
  evaluation synchronizes an out-of-order queue before the kernel.
- `statistics`: statistics of the evaluation, or null (see below).

The common options of the policies (`BackendExecutionCommonPolicy`) are:

- `preserve_stack_size`: if true, the stack size of the threads of the
  device is never modified and a runtime error (status `-7`) is reported
  if it is too small. Otherwise, the `CUDA` and `HIP` backends, the
  `Arcane` backend with a `CUDA` or `HIP` queue and the `Kokkos` backend
  with a `CUDA` or `HIP` execution space increase the stack size if
  the kernel requires it. The other backends increase it if the
  `device_stack_size` option is given.
- `asynchronous`: if true, the function may return before the end of the
  computations (see below). An asynchronous evaluation requires
  statistics (status `-5` otherwise).

If no statistics are given, the function returns once the values are
computed, and the output status reports the result.

Otherwise, on all the backends, the output status only reports the errors
of the batch (statuses `-5`, `-6` and `-7`), and the
`S_generic_parallel_report` function gives the result once the
computations are completed, whether the evaluation is asynchronous or not.
If the `asynchronous` option of the policy is true, the backends with a
queue (`CUDA`, `HIP`, `SYCL`, `Arcane` and `Kokkos`) may return once the
computations are submitted to the queue: the calling code synchronizes its queue before
calling the report function. Otherwise, and always with the C++ parallel
algorithms, the function returns once the computations are completed. The statistics
(`mfront_gpmp_Statistics`) are initialized by
`mfront_gpmp_initializeStatistics`. They must be accessible by the host
and by the device where the computations are performed, for instance in
managed or shared memory if the memory space of the library is `device`:
the kernels update them, and the report function reads them on the host
(the C++ parallel algorithms also merge the statuses of the points in
them on the host). On devices without concurrent access to managed
memory (`cudaDevAttrConcurrentManagedAccess` null, for instance under
Windows), the host must not access managed statistics while kernels run
on the device. With the automatic data
transfers of the `SYCL`
backend, statistics which are not accessible by the device are copied,
as the values, and the evaluation is then synchronous:

~~~~{.cxx}
#include "MFront/GenericParallel/CUDABackendExecutionPolicy.hxx"
// statistics in managed memory
mfront_gpmp_Statistics* statistics = nullptr;
cudaMallocManaged(&statistics, sizeof(mfront_gpmp_Statistics));
mfront_gpmp_initializeStatistics(statistics);
// asynchronous evaluation on a stream
const auto policy = mfront::generic_parallel::makeCUDABackendExecutionPolicy(
    {.common_options = {.asynchronous = true}, .stream = stream});
auto d = mfront_gpmp_BatchData{/* ... */};
d.statistics = statistics;
d.execution_policy = &policy;
// submission of the computations: only the errors of the batch are
// reported here
auto output = mfront_gpmp_OutputStatus{};
Inconel600_YoungModulus_generic_parallel(&output, &d);
// ... other computations submitted to the stream ...
cudaStreamSynchronize(stream);
const auto status =
    Inconel600_YoungModulus_generic_parallel_report(&output, statistics);
~~~~

The report function is only meaningful if the evaluation returned `0`.
An evaluation without statistics calls the same report function on
statistics held by blocks of device memory reused from one call to
another and copied to the host if an event occurred (`CUDA`, `HIP`,
`SYCL`, `Arcane` and `Kokkos` backends), or by a local variable (C++
parallel algorithms, the `Arcane` backend with a `Thread` or `Sequential`
queue and the `Kokkos` backend with an execution space of the host): the
output status is the same.

The statistics give the number of points where the evaluation failed, the
number of points where a bound is violated with the warning policy, and
two keys giving the first point of each kind and the check retained at
this point. The keys are opaque: the minimum of the keys gives the first
point, whatever the order of the computations, and only the report
function of the same library decodes them. A structure of statistics is
used for one material property and one batch. The kernels compute the
status of each point and merge it in the statistics only when an event
occurs: with integer atomic operations (`CUDA`, `HIP`, `SYCL`, `Arcane` and `Kokkos` backends,
the `CUDA` and `HIP` backends first combining the statuses of the points
of a warp), or by a reduction (C++ parallel algorithms). With the atomic
operations, the reporting of the errors costs nothing when the evaluation
succeeds. A reduction combines the statuses of all the points and copies
its result, a few integers, to the host at each call. The members of the
statistics have the type `mfront_gp_atomic_size_type`, an alias of
`unsigned long long`: it is the only 64 bits integer type for which `CUDA`
provides the `atomicAdd` and `atomicMin` functions.

## Output status

The output status (`mfront_gpmp_OutputStatus`) summarizes the evaluation
of the batch. Its `status` member is the error of the batch, if any,
otherwise the status of the first point where the evaluation failed,
otherwise the status of the first point where the result is unreliable,
otherwise `0`. The statuses of the points follow the conventions of the
`generic` interface for material properties:

- `0`: the result has been evaluated at all points;
- `1`: an argument or the result is out of its bounds at some points,
  with the warning policy. The result is evaluated at all points but must
  be used with caution;
- `-1`: an argument or the result is out of its physical bounds, or out
  of its bounds with the strict policy, at some points. The output is
  `NaN` at those points;
- `-4`: the result is not finite (`nan` or infinite) at some points.

The errors of the batch are specific to this interface. Nothing is then
computed:

- `-5`: invalid arguments: no output status (returned value only), no
  data of the batch, no output values, no
  array of arguments or no values for an argument, invalid number of
  arguments, uniform output with several points, more than
  \(2^{48}-1\) points, more blocks of threads than the grid of the device
  can hold with the `CUDA` and `HIP` backends (\(2^{31}-1\) blocks, and
  at most \(2^{32}-1\) threads on AMD devices), an
  execution policy of another backend, or of another execution space with
  `Kokkos`, no execution policy given to the
  `SYCL` or `Arcane` backend, a null queue, a queue of Arccore not
  supported by the library, an asynchronous evaluation without statistics or with
  an out-of-order `SYCL` queue, or no statistics given to the report
  function;
- `-6`: invalid parameters;
- `-7`: runtime error of the backend: allocation, data transfer,
  submission or execution of a kernel, stack size of the threads of the
  device, or exceptions thrown on the host by the runtimes of the backends
  based on C++ programming models (`SYCL`, C++ parallel algorithms,
  `Arcane`, `Kokkos`). No
  exception goes through the
  generated functions: an unexpected exception also gives `-7`.

If the data of the batch are given, the invalid parameters (`-6`) are
reported before the other errors of the batch.

The output status also gives:

- `number_of_failures`: the number of points where the evaluation failed
  (status `-1` or `-4`);
- `first_failure_index`: the index of the first of them, or the maximal
  value of its type. The `generic` interface of the same material
  property, called at this point, gives the detailed error;
- `number_of_unreliable_results`: the number of points where a bound is
  violated with the warning policy;
- `first_unreliable_result_index`: the index of the first of them, or the
  maximal value of its type;
- `bounds_status`: for the statuses `-1` and `1`, the rank of the
  variable of the check retained at the reported point (starting at one,
  the output being after the arguments), negative if the evaluation failed
  (physical bound, or bound with the strict policy), positive otherwise
  (bound with the warning policy), as with the `generic` interface. It is
  null otherwise;
- `msg`: a message describing the reported point (check, index, numbers of
  points). It never gives the values, which the `generic` interface gives
  at this point. Its text is not part of the interface.

The following differences with the `generic` interface are deliberate:
there is no status `-2` (exception) or `-3` (`errno`) at a point (the
kernels do not throw and `errno` does not exist on GPUs), the bounds
status of a point where the result is not finite is null (the `generic`
interface keeps the bounds status of a bound violated with the warning
policy), the message does not give the values, and no `MTest` file is
written when the evaluation fails. The body of a material property must
thus not throw: with the C++ parallel algorithms, an exception leaving
the computation of a point terminates the process (`std::terminate`).

If the runtime checks are disabled (`disable_runtime_checks` DSL option),
as with the `generic` interface, the number of arguments, the parameters,
the bounds and the results are not checked. The checks of the structure
of the batch (pointers, uniform output, number of points, execution
policy) remain: they cost little on the host and avoid invalid
memory accesses. The statuses of the points, if requested, are then null,
and the report function returns `0`.

# Backends

Backends are associated with parallel programming models.

The code generated for a material property only depends on the backend
through the inclusion of the header of its primitive, the expression
building this primitive, the function of the runtime which is called
(`mfront::gpmp::sycl::evaluateBatch` for the `SYCL` backend, which
transfers the fields) and the symbols describing the backend. It holds:

- a function object, declared in an anonymous namespace, which evaluates
  the material property at one point and returns its value and the status
  of the point. Its body is written as for the `generic` interface. The
  parameters, unless they are treated as static variables, are members of
  this function object;
- the report function (`<name>_generic_parallel_report`), which decodes
  the statistics of an evaluation;
- the function of batches (`<name>_generic_parallel`), which checks the
  pointers and the parameters (status `-6`), and calls
  `mfront::gpmp::evaluateBatch` (see
  `MFront/GenericParallelMaterialProperty/Evaluate.hxx`). This function
  checks the data of the batch, and evaluates the material property at
  each point with the primitive of the backend.

The primitive of a backend, declared in `MFront/GenericParallel/GPU.hxx`
(`CUDA` and `HIP`), `MFront/GenericParallel/ParallelSTL.hxx`,
`MFront/GenericParallel/SYCL.hxx`, `MFront/GenericParallel/Arcane.hxx` or
`MFront/GenericParallel/Kokkos.hxx`,
applies a function at the points of a
batch, checks the execution policy, combines the statuses of the points
and reports the statistics (see `MFront/GenericParallel/Batch.hxx`).
These headers are installed with `TFEL`: the rest of the generated code
only depends on the material property.

## `CUDA` backend

### Example of usage

Let `UO2_ShearModulus.mfront` be an implementation of a material
property computing the shear modulus of uranium dioxide, which depends
on the temperature and on the porosity. This file can be compiled as
follows:

~~~~{.bash}
$ mfront --obuild --configuration-file=config-cuda-XXXX.json \
         --interface=generic-parallel UO2_ShearModulus.mfront
The following library has been built :
- libGenericParallelUO2-cuda.so :  UO2_ShearModulus_generic_parallel
~~~~

where the configuration file `config-cuda-XXXX.json` provide the
required information to call a `CUDA` compiler (`nvcc` or `clang++`)
with the appropriate flags. This file may also contain the options
associated with the `CUDA` backend, see below. Depending on the parallel
configurations selected during the `cmake` configuration steps, two
configuration files may be installed: `config-cuda-nvcc.json` and
`config-cuda-clang.json`.

The following code shows how to call the function
`UO2_ShearModulus_generic_parallel`. In this example, the porosity is
assumed to be uniform and has thus a stride equal to zero. For the sake of simplicity, memory allocation on
the host and on the device are handled by the [Thrust
library](https://developer.nvidia.com/thrust).

~~~~{.cxx}
thrust::host_vector<double> G;
thrust::host_vector<double> T = {300, 500, 300, 800};
thrust::host_vector<double> f = {0.1};

thrust::device_vector<double> d_T(T);
thrust::device_vector<double> d_f(f);
thrust::device_vector<double> d_G(T.size());

const auto args = std::array<mfront_gpmp_ConstField, 2u>{
    mfront_gpmp_ConstField{.values = thrust::raw_pointer_cast(d_T.data()),
                           .point_stride = 1},
    mfront_gpmp_ConstField{.values = thrust::raw_pointer_cast(d_f.data()),
                           .point_stride = 0}};
const auto d = mfront_gpmp_BatchData{
    .number_of_points = 4,
    .output = mfront_gpmp_Field{.values = thrust::raw_pointer_cast(d_G.data()),
                                .point_stride = 1},
    .arguments = args.data(),
    .number_of_arguments = args.size(),
    .out_of_bounds_policy = GENERIC_MATERIALPROPERTY_NONE_POLICY};
auto output = mfront_gpmp_OutputStatus{};
const auto status = UO2_ShearModulus_generic_parallel(&output, &d);
G = d_G;
~~~~

The following remarks can be made:

- the user is responsible for consistently passing pointers to memory
  allocated on the device to the `UO2_ShearModulus_generic_parallel`
  function, including
  uniform values. Shared memory can also be used.
- The [Thrust library](https://developer.nvidia.com/thrust) is not used
  by the `CUDA` backend. It is only used in the example for simplicity.
- The functions generated by the `CUDA` backend and the presented
  example can be compiled with both `nvcc` and `clang++`.

#### Example of configuration file for `nvcc`

The following configuration file exemplifies how to use the `nvcc`
compiler to build the source code generated by the `CUDA` backend

~~~~{.json}
compilation_options : {
  cuda : {
    compiler: "/usr/local/cuda-12.8/bin/nvcc",
    compilation_flags: {"-std=c++20 -diag-suppress 20012",
       "--expt-relaxed-constexpr", "-Xcompiler -fPIC"},
    optimisation_flags: "-O3"
  }
}
~~~~

#### Example of configuration file for `clang++`

The following configuration file exemplifies how to use the `clang++`
compiler to build the source code generated by the `CUDA` backend:

~~~~{.json}
compilation_options : {
  cuda : {
    compiler: "clang++",
    compilation_flags: {"-std=c++20",
      "-x cuda  --cuda-compile-host-device --cuda-gpu-arch=sm_86",
      "--cuda-path=/usr/local/cuda-12.8/ -fPIC -DPIC"},
    optimisation_flags: "-O3 -march=native"
  }
},
linking_options: {
  linker_flags: "-L/usr/local/cuda-12.8/lib64 -lcudart -ldl -lrt -pthread"
}
~~~~

The `cuda-clang` configuration delivered with `TFEL` uses `-O3`, the GPU
architectures given by `CMAKE_CUDA_ARCHITECTURES` (by default,
`--cuda-gpu-arch=native`, see below), and the `CUDA` toolkit given by
the `TFEL_CLANG_CUDA_PATH` variable of `cmake` (see the
[`TFEL/Config` page](tfel-config.html)): a version of `clang` only
supports the versions of `CUDA` released before it. The library
directory of this toolkit is given as a run path.

### Options

The only option available is `number_of_threads_per_block`, the number
of threads per block. By default, the value used is \(128\) (\(64\) in
the configuration files delivered with `TFEL`). This number is rounded up
at runtime to a multiple of the number of threads per warp, which is
typically \(32\) or \(64\). Typical values are thus \(64\), \(128\)
and \(256\).

### Internal details

The function object evaluating the material property at the points of a
batch, which holds the pointers to the arguments and to the output and
their strides, is passed by value to the kernel, as a kernel parameter,
which `CUDA` stores in constant memory.

If the material property exposes parameters, those are stored in a global
variable on the host (the CPU). For efficiency, the values of the
parameters are copied in the function object evaluating the material
property at one point, and thus passed by value to the kernel. This
mechanism allows to keep the flexibility provided by parameters: this
flexibility is required to perform sensitivity analyses, uncertainty
propagation studies or perform a new identification. Note that parameters'
handling can still be disabled by setting the
`parameters_as_static_variables` DSL option to `true`.

The errors are reported in the statistics of the evaluation. Each thread
computes the status of its point. The statuses of the points of a warp are
combined, and the statistics are only accessed, with integer atomic
operations, if an event occurs in the warp, minimizing the cost of error
handling. Without statistics given by the calling code, the statistics are
held by a block of device memory taken from a pool of blocks allocated at
the first call on a device and reused by the following calls (see
`mfront::generic_parallel::StatusBlockPool`), so that no memory is
allocated per call. Each generated function has its own pool. Between two
calls, the statistics of a block hold their neutral value. The first
thread recording an event sets a flag in pinned host memory (see
`mfront::generic_parallel::StatisticsBlock`), which is the only store of a
call to the memory of the host. The statistics are only copied to the host
if this flag is set, and are then reset by the next call using the block,
by a copy performed before its computations: the host never accesses
them. The `HIP` backend handles the errors in the same way. The `SYCL`
backend also holds the statistics in a block of device memory taken from a
pool, but updates them point by point. A `SYCL` device which does not
support the host allocations of the unified shared memory can't set the
flag: its statistics are reset and copied to the host at each call. Those
blocks are never freed. The C++ parallel algorithms merge the statuses of
the points by a reduction.

Before launching a kernel, the stack size of the threads is increased if
the kernel requires it (see the `preserve_stack_size` option of the
execution policies).

On output, the user knows the number of points where the evaluation
failed and the first of them. For instance, the `UO2_ShearModulus`
function may report that the temperature is negative at two points, the
first one being the point 12. For material properties, errors are
associated with violation of bounds and physical bounds, and with
invalid results. Those tests are disabled by setting the
`disable_runtime_checks` DSL option to `true`. Note that this option also
disables other checks performed on the host (notably regarding the
number of arguments passed).

## `HIP` backend

The `HIP` backend is similar to the `CUDA` backend.

### Example of usage

~~~~{.cxx}
auto E = createManagedData(4);
const auto T = createManagedData({300, 500, 300, 800});
const auto args = std::array<mfront_gpmp_ConstField, 1u>{
    mfront_gpmp_ConstField{.values = T.get(), .point_stride = 1}};
const auto d = mfront_gpmp_BatchData{
    .number_of_points = 4,
    .output = mfront_gpmp_Field{.values = E.get(), .point_stride = 1},
    .arguments = args.data(),
    .number_of_arguments = args.size(),
    .out_of_bounds_policy = GENERIC_MATERIALPROPERTY_NONE_POLICY};
auto output = mfront_gpmp_OutputStatus{};
Inconel600_YoungModulus_generic_parallel(&output, &d);
~~~~

where `createManagedData` is a simple wrapper around `hipMallocManaged`
returning an `std::unique_ptr` for RAII.

The `hip-hipcc` and `hip-clang` configurations delivered with `TFEL`
give the directory of the runtime they link as a run path. On the NVIDIA
platform, this is the library directory of the `CUDA` toolkit given to
`clang++` (`hip-clang`) or found by `cmake` (`hip-hipcc`: `hipcc` must
use this toolkit). On the AMD platform (`hip-hipcc` only), this is the
directory of the runtime of the `HIP` package found by `cmake`. It is
also given as a link directory, since `hipcc` may first search the
default ones, which may hold another `HIP` runtime. For the same reason,
the include directory of this package is given as a system directory.

## Parallel STL backend (`stlpar`)

### Example of usage

Let `UO2_ShearModulus.mfront` be an implementation of a material
property computing the shear modulus of uranium dioxide, which depends
on the temperature and on the porosity. This file can be compiled as
follows:

~~~~{.bash}
$ mfront --obuild --configuration-file=config-stlpar-parunseq-gcc.json \
         --interface=generic-parallel UO2_ShearModulus.mfront
The following library has been built :
- libGenericParallelUO2-stlpar.so :  UO2_ShearModulus_generic_parallel
~~~~

where the configuration file `config-stlpar-parunseq-gcc.json` provide the required
information to compile the generated source files and also selects the
execution policy to be used (see below).

~~~~{.cxx}
auto G = std::vector<double>(4);
const auto T = std::vector<double>{300, 500, 300, 800};
const auto f = std::vector<double>{0.1};
const auto args = std::array<mfront_gpmp_ConstField, 2u>{
    mfront_gpmp_ConstField{.values = T.data(), .point_stride = 1},
    mfront_gpmp_ConstField{.values = f.data(), .point_stride = 0}};
const auto d = mfront_gpmp_BatchData{
    .number_of_points = 4,
    .output = mfront_gpmp_Field{.values = G.data(), .point_stride = 1},
    .arguments = args.data(),
    .number_of_arguments = args.size(),
    .out_of_bounds_policy = GENERIC_MATERIALPROPERTY_NONE_POLICY};
auto output = mfront_gpmp_OutputStatus{};
UO2_ShearModulus_generic_parallel(&output, &d);
~~~~

#### Example of configuration file for `g++`

The following configuration file exemplifies how to use the `g++`
compiler to build the source code generated by the `stlpar` backend:

~~~~{.json}
interfaces_options: {
  generic-parallel: {
    backend: {stlpar: {execution_policy: "parallel_unsequenced_policy"}}
  }
},
compilation_options : {
  cxx : {
    compiler: "g++",
    compilation_flags: "-std=c++20",
    optimisation_flags: "-O3 -march=native"
  }
},
linking_options : {
  linker_flags : "-ltbb -Wl,-z,nodelete"
}
~~~~

The library is marked as never unloaded (`-Wl,-z,nodelete`): unloading
TBB while its threads are alive crashes the process. The configurations
delivered with `TFEL` replace `-ltbb` by the flags of the TBB found by
`cmake` (see the [`TFEL/Config` page](tfel-config.html)).

#### Example of configuration file for `nvc++`

The following configuration file exemplifies how to use NVIDIA's `nvc++`
compiler to build the source code generated by the `stlpar` backend and
execute the computation of the material property on the device:

~~~~{.json}
interfaces_options: {
  generic-parallel: {
    backend: {stlpar: {execution_policy: "parallel_unsequenced_policy"}}
  }
},
compilation_options : {
  cxx : {
    compiler: "nvc++",
    compilation_flags: "-stdpar=gpu -std=c++20",
    optimisation_flags: "-O3 -march=native"
  }
},
linking_options : {
  linker_flags: "-stdpar=gpu"
}
~~~~

Those options are the ones of the `stlpar-parunseq-nvhpc-gpu`
configuration, which also gives the GPU architectures set by
`CMAKE_CUDA_ARCHITECTURES`, if any (see below).

#### Offloading to other GPUs {#sec:mfront:gpmp:stlpar:offload}

The parallel algorithms can also be offloaded by the following compilers,
whose flags are given by the configurations delivered with `TFEL`:

- `clang++ --hipstdpar`, the compiler of ROCm, for AMD GPUs
  (`stlpar-parunseq-hipstdpar`);
- `icpx -fsycl`, for the default `SYCL` device, for instance an Intel GPU
  (`stlpar-parunseq-icpx-sycl`). The algorithms are the ones of oneDPL,
  whose version 2022.9 is required;
- `acpp --acpp-stdpar`, for the default `SYCL` device, for instance an AMD,
  Intel or NVIDIA GPU (`stlpar-parunseq-acpp-generic`).

With the default execution policy, the memory space of the libraries built
by those compilers is `device`: the arrays must be accessible by the device.
The calling code can be compiled by any compiler, and allocates them:

- in the memory of the device, or in managed or shared memory: `hipMalloc`
  or `hipMallocManaged`, `sycl::malloc_device` or `sycl::malloc_shared`
  (with the default context of the default device), or the memory of the
  runtime used by `acpp` (for instance `cudaMalloc`);
- in the ordinary memory of the host (`std::vector`) if the device accesses
  it. For an AMD GPU, this access requires the support of page faults by
  the GPU (XNACK), which must be enabled (`HSA_XNACK=1`). A library built
  without specifying this feature in the GPU architecture (`gfx90a`, and
  not `gfx90a:xnack+`) can be used in both cases.

By default, those compilers can also replace the memory allocations of the
code that they compile, so that `std::vector` is accessible by the device.
The configurations of `TFEL` do not use this feature, since a library whose
allocations are replaced may crash if the calling code is not compiled with
the same options:

- `--hipstdpar-interpose-alloc` is not given to `clang++`;
- `--acpp-stdpar-system-usm` disables this replacement with `acpp`, and
  `--acpp-stdpar-unconditional-offload` ensures that the computations are
  always performed on the device, where the arrays are;
- oneDPL is called directly, rather than by the `-fsycl-pstl-offload` option
  of `icpx`, which has no option to disable this replacement.

The calling code may use this feature for its own arrays.

### Options

Two options are available:

- `execution_policy`, which can have one of the following values:
  - `sequenced_policy` (or `seq`)
  - `unsequenced_policy` (or `unseq`)
  - `parallel_policy` (or `par`)
  - `parallel_unsequenced_policy` (or `par_unseq`, default)
- `device_stack_size`: minimal stack size, in bytes, of the threads of the
  GPU when the computations are offloaded by `nvc++ -stdpar=gpu`.

The exact meaning of those policies are implementations defined and may
depend on compiler flags used. See [this
page](https://en.cppreference.com/w/cpp/algorithm/execution_policy_tag_t)
for details.

### Notes

- `sequenced_policy` denotes a standard sequential loop.
- `unsequenced_policy` seems generally associated to vectorization.
- `parallel_policy` and `parallel_unsequenced_policy` generally rely on
  a multithreading approach. This note applies to the current
  implementations provided by the `Visual Studio`, `gcc`, `clang++` or
  `icpx` compilers and the standard libraries they rely on.
- `nvc++` and `acpp` offload the computations with the `parallel_policy`
  and `parallel_unsequenced_policy` policies, `clang++ --hipstdpar` and
  `icpx -fsycl` only with `parallel_unsequenced_policy`. With the other
  policies, the computations are performed on the host, and the memory
  space of the library is `host`.
- The compiler flag `-stdpar=gpu` provided by the `nvhpc` compiler has
  two effects:
  - all memory allocations made by standard containers (including
    `std::vector`) are managed: eventual memory transfers between the
    host (the CPU) and the device (the GPU) are done transparently.
  - the parallel algorithms are executed on the device (the GPU).
- `libstdc++` implements the parallel STL algorithms on the top of the
  Threading Building Blocks library and requires an explicit link to
  this library. It only uses this library if the compiler finds its
  headers: otherwise, those algorithms are executed sequentially. The
  configurations linking TBB mark the library as never unloaded
  (`-Wl,-z,nodelete`).

## `SYCL` backend

[`SYCL`](https://khronos.org/sycl) is an open cross-platform abstraction
layer that enables code for heterogeneous and offload processors. `SYCL`
allows mixing code on CPUs (leveraging multithreading), GPUs and
accelerators.

The `SYCL` backend has been tested with the following compilers:
Intel's `icpx` and AdaptiveCpp's `acpp`.

### Example of usage

~~~~{.cxx}
//! \brief type of the memory allocator
using usm_allocator_type =
    sycl::usm_allocator<double, sycl::usm::alloc::host>;
//! \brief a simple alias for a vectors
using usm_vector = std::vector<double, usm_allocator_type>;
//
auto output = mfront_gpmp_OutputStatus{};
//
auto Q = sycl::queue{sycl::gpu_selector_v};
auto usm_allocator = usm_allocator_type{Q};
//
auto E = usm_vector(4 * 3, Q);
const auto T = usm_vector({300, -300, 500, -500, 300, -300, 800, -800}, Q);
//
auto d_E = to_device(E, Q); // function transferring data to the device
auto d_T = to_device(T, Q);
//
// execution policy (see MFront/GenericParallel/SyclBackendExecutionPolicy.hxx)
const auto policy = mfront::generic_parallel::makeSyclBackendExecutionPolicy(Q);
// strided argument and output
const auto args = std::array<mfront_gpmp_ConstField, 1u>{
    mfront_gpmp_ConstField{.values = d_T.get(), .point_stride = 2}};
const auto d = mfront_gpmp_BatchData{
    .number_of_points = 4,
    .output = mfront_gpmp_Field{.values = d_E.get(), .point_stride = 3},
    .arguments = args.data(),
    .number_of_arguments = args.size(),
    .out_of_bounds_policy = GENERIC_MATERIALPROPERTY_NONE_POLICY,
    .statuses = nullptr,
    .statistics = nullptr,
    .execution_policy = &policy};
Inconel600_YoungModulus_generic_parallel(&output, &d);
~~~~

### Queue

`SYCL` has no default queue: the queue must be given by the execution
policy (`SyclBackendExecutionPolicy`), which is required. It gives the
device and the context of the unified shared memory of the calling code.
An asynchronous evaluation requires an in-order queue
(`sycl::property::queue::in_order`). With an out-of-order queue, a
synchronous evaluation waits for the computations already submitted to
the queue before the kernel is launched.

### Backend options

This backend has two options:

- `data_transfer_policy` (see below);
- `device_stack_size`: minimal stack size, in bytes, of the threads of an
  NVIDIA GPU used through the `CUDA` runtime of AdaptiveCpp.

#### Data transfer policy

Two policies regarding data transfer between host and device are
available:

- `automatic` (or `auto`, default): the arrays which are not accessible
  by the device are copied in device memory: the arguments, the output,
  the statuses of the points and the statistics. An array is accessible if
  it is allocated by `SYCL` (unified shared memory of any kind: device,
  shared or host) or if the device is the host. The output is copied in
  both directions, so that the values between two values of a strided
  output are kept. The output, the statuses and the statistics are copied
  back once the kernel is completed: the evaluation is then synchronous
  if an array is copied (see `MFront/GenericParallel/SYCLDeviceCopies.hxx`).
- `none`: this policy assumes that the data are accessible by the device.

The errors of the kernels of a synchronous evaluation are delivered to
the asynchronous handler of the queue (`sycl::event::wait_and_throw`):
they are reported with the status `-7` if this handler
throws them, as the handlers of most calling codes do.

> **Providing data on the device**
> 
> Data copy in `SYCL` are asynchronous operations. The generated
> functions submit their commands after the commands previously submitted
> to the given queue: an in-order queue orders them, and the generated
> functions wait for the end of the commands previously submitted to an
> out-of-order queue. If the data are provided by commands submitted to
> another queue, the user is responsible for ensuring that the data are
> effectively copied before calling `MFront`'s generated functions.

## `Arcane` backend

[`Arcane`](https://github.com/arcaneframework/framework) is a framework
for numerical simulation codes. Its core component, Arccore, provides an
accelerator API: loops launched on queues
(`Arcane::Accelerator::RunQueue`) whose execution policy is `CUDA`,
`HIP` or `SYCL`, as chosen when Arccore is built, or `Thread` and
`Sequential` on the host. The loops of a `Thread` queue are only
executed in parallel if the runtime of Arccore is initialized with
several threads, which requires an Arccore built with TBB
(`ARCCORE_ENABLE_TBB`).

The `Arcane` backend evaluates the material property with a command of
the accelerator API of Arccore (`RUNCOMMAND_LOOP1`) on the queue of the
calling code, so that the material property is evaluated on the device
and in the memory already used by this code.

The `Arcane` backend requires Arcane 4.2.5.0 or later, which provides
Arccore 2.9.0. Arccore must be built as shared libraries, with `CUDA`,
`HIP` or `SYCL`, or without accelerator. The backend has been tested
with Arccore built with `CUDA` (`clang++` 20 and `nvcc`, with `CUDA`
12.9), with `HIP` on the AMD platform (`clang++` of ROCm 10.1) and on
the NVIDIA platform (`nvcc` of `CUDA` 12.9, with `HIP` 7.2), with `SYCL`
(AdaptiveCpp 25.10), and without accelerator (`g++` 14).

### Example of usage

~~~~{.bash}
$ mfront --obuild --configuration-file=config-arcane.json \
         --interface=generic-parallel Inconel600_YoungModulus.mfront
~~~~

The source files are `C++` files (`.cxx` files), as with the `stlpar`
and `sycl` backends. They are compiled by the compiler that built
Arccore, depending on its accelerator mode: its `CUDA` compiler
(`clang++` or `nvcc`), its `HIP` compiler (`clang++` on the AMD platform,
`nvcc` on the NVIDIA platform) or its `SYCL` compiler, or, if Arccore is
built without accelerator, by the `C++` compiler of `TFEL`, and linked
with the shared libraries of Arccore
(see the `config-arcane.json` configuration file and the substitutions
related to Arcane of [`tfel-config`](tfel-config.html)).

~~~~{.cxx}
#include "MFront/GenericParallel/ArcaneBackendExecutionPolicy.hxx"
// queue of the calling code, created from its runner
// (`Arcane::Accelerator::Runner`)
auto queue = Arcane::Accelerator::makeQueue(runner);
// execution policy (see
// MFront/GenericParallel/ArcaneBackendExecutionPolicy.hxx)
const auto policy =
    mfront::generic_parallel::makeArcaneBackendExecutionPolicy(queue);
// temperatures and output accessible by the device of the queue, for
// instance in the unified memory of Arccore
const auto args = std::array<mfront_gpmp_ConstField, 1u>{
    mfront_gpmp_ConstField{.values = T, .point_stride = 1}};
const auto d = mfront_gpmp_BatchData{
    .number_of_points = 4,
    .output = mfront_gpmp_Field{.values = E, .point_stride = 1},
    .arguments = args.data(),
    .number_of_arguments = args.size(),
    .out_of_bounds_policy = GENERIC_MATERIALPROPERTY_NONE_POLICY,
    .statuses = nullptr,
    .statistics = nullptr,
    .execution_policy = &policy};
auto output = mfront_gpmp_OutputStatus{};
Inconel600_YoungModulus_generic_parallel(&output, &d);
~~~~

### Queue

The queue must be given by the execution policy
(`ArcaneBackendExecutionPolicy`), which is required: the backend has no
default policy. The execution policy of the queue (`CUDA`, `HIP`,
`SYCL`, `Thread` or `Sequential`) is selected at runtime: a library
compiled for `CUDA` accepts the `CUDA`, `Thread` and `Sequential` queues,
and likewise for `HIP` and `SYCL`. A library compiled with an Arccore
built without accelerator accepts the `Thread` and `Sequential` queues.
The arguments and the output must be
accessible by the device of the queue, and the memory space of the
library is `device`.

The commands are launched asynchronously, whatever the asynchronous
state of the queue: a synchronous evaluation waits for the completion of
the commands of the queue (`barrier`). The queue has a reference
semantics: it must not be used by another thread during the call. With a
`CUDA` or `HIP` queue, the device of the queue is made the current device
of the calling thread during the call, and the stack size of its threads
is increased if the kernel requires it. The statuses of the points are
merged with the atomic operations of Arccore. Without statistics given
by the calling code, the statistics are held, on an accelerator, by a
block of a pool allocated in the memory of the device of the queue and in
the pinned memory of Arccore, and kept until the end of the process, and,
with the `Thread` and `Sequential` queues, by a local variable.

### Backend options

This backend has no option.

## `Kokkos` backend

[`Kokkos`](https://kokkos.org) is a programming model for performance
portability. Its loops (`Kokkos::parallel_for`) run in an execution space
(`Kokkos::Cuda`, `Kokkos::HIP`, `Kokkos::OpenMP`, `Kokkos::Serial`, etc.),
as chosen when Kokkos is built, on arrays allocated in the memory space of
this execution space.

The `Kokkos` backend evaluates the material property with
`Kokkos::parallel_for` on an instance of an execution space of the
calling code, so that the material property is evaluated on the device
and in the memory already used by this code.

The `Kokkos` backend requires Kokkos 5.0 or later, built as a shared
library: the calling code and the generated libraries share the same
instance of Kokkos. The supported builds of Kokkos are the ones of Kokkos
5.3: the backends and the options that Kokkos has removed between its
versions 5.0 and 5.3 are refused, whatever the version of Kokkos
(`OpenMPTarget` backend, `Kokkos_ENABLE_IMPL_VIEW_LEGACY` and
`Kokkos_ENABLE_DEPRECATED_CODE_4` options, the latter being required by
`Kokkos_ENABLE_CUDA_UVM`). Two backends of Kokkos 5.3 are also refused:

- the `OpenACC` backend: the atomic operations of Kokkos are then the
  ones of `OpenACC`, on the threads of the host too, and updates of the
  statistics are lost in the loops of `Kokkos::OpenMP` (Kokkos 5.3.1
  built by `nvc++` 25.11, the only compiler that Kokkos 5.3 supports for
  this backend),
- the `NextSilicon` backend: Kokkos does not then declare
  `Kokkos::SharedHostPinnedSpace`, in which the blocks of statistics are
  allocated.

These builds are refused when `TFEL` is configured and when the
generated sources are compiled.

The `kokkos` configuration also refuses Kokkos built with `CUDA` or
`HIP` as a language of `cmake`
(`Kokkos_ENABLE_COMPILE_AS_CMAKE_LANGUAGE`): Kokkos then leaves the
choice of the compiler of this language to the project using it, and
does not give it.

The backend has been tested on Linux with all the releases of Kokkos
from 5.0.0 to 5.3.1 and with its development branch (December 2026):

- built for the host only by `g++` 14 (all these versions), and, for
  Kokkos 5.3.1, by `g++` 12 and 13, `clang++` 20, `nvc++` 25.11 and
  `icpx` 2026.1, with `Serial` only, with `Threads` or `HPX` in place of
  `OpenMP`, in `C++23` and `C++26`, with its `C++20` modules, in debug
  mode, with `hwloc` or `libquadmath`, with an external `mdspan` or an
  external `desul`, without the code deprecated in Kokkos 5, and, by
  `clang++` 20, with the `OpenMP` flags of the `clang++` compiler of
  Apple (`-Xclang -fopenmp`) and an `OpenMP` runtime in a separate
  directory,
- built with `CUDA` by `nvcc` (`CUDA` 13.0; Kokkos 5.0.2, 5.1.1, 5.2.2,
  5.3.0, 5.3.1 and the development branch), `nvcc_wrapper` or the
  compiler of the host code (`g++` or `nvc++`) being given as the
  compiler of Kokkos, and, for Kokkos 5.3.1, with `CUDA` 12.9, with the
  unified memory, with `Threads` in place of `OpenMP`, and with `CUDA`
  and `C++` as languages of `cmake`
  (`Kokkos_ENABLE_MULTIPLE_CMAKE_LANGUAGES`),
- built with `CUDA` by `clang++` 20 (`CUDA` 12.9; Kokkos 5.0.2, 5.3.1
  and the development branch),
- built with `HIP` on the AMD platform (`clang++` of ROCm 10.1; Kokkos
  5.0.2, 5.1.1, 5.3.1 and the development branch),
- built with `SYCL` (Kokkos 5.1.1, 5.2.2, 5.3.1 and the development
  branch) by `icpx` 2026.1, the kernels of `Kokkos::SYCL` running on the
  `OpenCL` device of the processor, and by the open-source `DPC++`
  compiler, these kernels running on an NVIDIA GPU or on an AMD GPU
  (Kokkos 5.0.2 is not built with `SYCL` by these compilers),
- built with `SYCL` by `icpx` 2026.1 for an Intel GPU (Kokkos 5.3.1,
  `Kokkos_ARCH_INTEL_GEN` and `Kokkos_ARCH_INTEL_PVC`): the generated
  sources and the tests are compiled and linked, ahead of time by the
  offline compiler of Intel with `Kokkos_ARCH_INTEL_PVC`, but are not
  run, for lack of such a GPU,
- installed by Trilinos 17.3.0 (Kokkos 5.2.2), for the host only and
  with `CUDA`,
- not installed, found in its build directory (Kokkos 5.3.1), for the
  host only and with `CUDA`: the path of `nvcc_wrapper` is then given by
  `Kokkos_NVCC_WRAPPER`,
- installed with the path of a compiler which does not exist, as the
  Kokkos of Homebrew (Kokkos 5.3.1, for the host only).

`TFEL` was built by `g++` 14, and by `clang++` 20 with Kokkos 5.3.1
built for the host only, with `CUDA` by `nvcc`, with `HIP` and with
`SYCL`.

The backend has not been run on macOS. The cases specific to this
system (`OpenMP` flags and runtime of the `clang++` compiler of Apple,
Kokkos of Homebrew, run path of the generated libraries) were reproduced
on Linux.

The execution spaces tested are `Kokkos::Cuda`, `Kokkos::HIP`,
`Kokkos::SYCL`, `Kokkos::OpenMP`, `Kokkos::Threads`,
`Kokkos::Experimental::HPX` and `Kokkos::Serial`.

### Example of usage

~~~~{.bash}
$ mfront --obuild --configuration-file=config-kokkos.json \
         --interface=generic-parallel Inconel600_YoungModulus.mfront
~~~~

The source files are `C++` files (`.cxx` files), as with the `arcane`
backend. They are compiled with the compiler and the flags used to build
Kokkos (for instance `nvcc_wrapper` if Kokkos is built with `CUDA`) and
linked with Kokkos (see the `config-kokkos.json` and
`config-kokkos-host.json` configuration files and the substitutions
related to Kokkos of [`tfel-config`](tfel-config.html)).

~~~~{.cxx}
#include "MFront/GenericParallel/KokkosBackendExecutionPolicy.hxx"
// Kokkos is initialized by the calling code. The temperatures and the
// output are in the memory space of the execution space
auto T = Kokkos::View<double*>("T", 4);
auto E = Kokkos::View<double*>("E", 4);
// instance of the execution space used by the calling code
using ExecutionSpace = Kokkos::DefaultExecutionSpace;
const auto space = ExecutionSpace{};
// execution policy holding this instance (see
// MFront/GenericParallel/KokkosBackendExecutionPolicy.hxx)
const auto policy =
    mfront::generic_parallel::makeKokkosBackendExecutionPolicy(
        mfront::generic_parallel::KokkosBackendExecutionOptions<
            ExecutionSpace>{.execution_space = space});
const auto args = std::array<mfront_gpmp_ConstField, 1u>{
    mfront_gpmp_ConstField{.values = T.data(), .point_stride = 1}};
const auto d = mfront_gpmp_BatchData{
    .number_of_points = 4,
    .output = mfront_gpmp_Field{.values = E.data(), .point_stride = 1},
    .arguments = args.data(),
    .number_of_arguments = args.size(),
    .out_of_bounds_policy = GENERIC_MATERIALPROPERTY_NONE_POLICY,
    .statuses = nullptr,
    .statistics = nullptr,
    .execution_policy = &policy};
auto output = mfront_gpmp_OutputStatus{};
Inconel600_YoungModulus_generic_parallel(&output, &d);
~~~~

### Execution space

The execution space is selected by the `execution_space` option of the
backend when the library is generated. The supported execution spaces are
the ones which access the memory of the host (`Kokkos::OpenMP`,
`Kokkos::Serial`, etc.), `Kokkos::Cuda`, `Kokkos::HIP` and
`Kokkos::SYCL`: another execution space is an error when the generated
sources are compiled. The arguments
and the output must be accessible by the execution space: the memory
space of the library is `host` if the execution space accesses the memory
of the host, and `device` otherwise.

The execution policy
(`KokkosBackendExecutionPolicy<ExecutionSpace>`) holds an instance of
this execution space. The default policy uses its default instance. The
identifier of the policy is made of `kokkos:` and of the name of the
execution space (`kokkos:Cuda`, `kokkos:OpenMP`, etc.): a policy of
another execution space is refused.

Kokkos must be initialized by the calling code: otherwise, a runtime
error (status `-7`) is reported. This error is also reported if the
calling code has initialized another instance of Kokkos, for instance if
it is linked with a static library of Kokkos: the calling code must be
linked with the shared library of Kokkos used by the generated library.

A synchronous evaluation waits for the
completion of the kernels of the instance of the execution space
(`fence`). With a `CUDA` or `HIP` execution space, the device of the
instance is made the current device of the calling thread, as Kokkos
does, and the stack size of its threads is increased if the kernel
requires it. With a `SYCL` execution space, the stack size of the
threads of the device is not modified. The statuses of the points are
merged with the atomic operations of Kokkos. Without statistics given by
the calling code, the statistics are held, with a `CUDA`, `HIP` or
`SYCL` execution space, by a block of a pool allocated in the memory of
the device of the instance and in the pinned memory of the host
(`Kokkos::SharedHostPinnedSpace`), and kept until the end of the
process, and, with an execution space of the host, by a local variable.
The blocks of a `SYCL` execution space are the ones of the device and of
the context of the queue of the instance. As with the `SYCL` backend, a
`SYCL` device which does not support the host allocations of the unified
shared memory can't signal its events: the statistics are then reset and
copied back at each call.

### Backend options

- `execution_space`: execution space, `Kokkos::DefaultExecutionSpace` by
  default (`Kokkos::DefaultHostExecutionSpace` in the
  `config-kokkos-host.json` configuration file). The execution space is
  written in the generated code: it must be the name of a type, made of
  identifiers separated by `::`.

# Tests

Unlike other material property interfaces, the tests for the
`generic-parallel` interface are performed in the installation directory.
This allows to test various configurations that may use various `C++`
compilers, a feature unsupported by the `cmake` build system.

The list of configurations tested must be specified by defining a list
named `generic-parallel-configurations` when invoking `cmake` as follows:

~~~~
cmake -Dgeneric-parallel-configurations="cuda-nvcc;cuda-clang"
~~~~

The same list selects the configuration files installed with `TFEL`.

Each configuration runs:

- the tests of the semantics of the generated functions shared by all the
  backends whose arrays are accessible by the host
  (`test-suite/material-properties/generic-parallel/tests.hxx`): statuses
  of the points, failures and unreliable results in the same batch,
  invalid results, errors of the batch, uniform and strided values,
  report function, execution policies (identifier exported by the
  library, policy of another backend, asynchronous evaluation without
  statistics, synchronous evaluation with statistics);
- the tests specific to the backend (execution policies and queues,
  asynchronous evaluations, stack size of the threads of the device,
  memory of the device);
- the comparison of the evaluation on batches of points with the
  evaluation of the `generic` interface at each point (`compare.cxx`):
  values, statuses of the points and summary, for the three out of bounds
  policies, contiguous, strided and uniform values, and synchronous and
  asynchronous evaluations. Both libraries are compiled by the tested
  configuration. The values are compared exactly when the computations
  are performed on the host by a compiler which neither contracts nor
  reorders the floating point operations by default (`g++`, `clang++`,
  `acpp` on the host), and
  up to a relative tolerance of \(10^{-13}\) otherwise (`icpx`, `arcane`
  and `kokkos` configurations, whose compiler is the one of the library,
  and computations on a device). The comparisons include a material property with bounds and
  physical bounds on two arguments and on its output
  (`BoundsOrderTest.mfront`), which checks the retained check, and a
  material property calling another one
  (`CalledMaterialPropertyTest.mfront`). They are also made using `float`,
  and using `long double` by the `stlpar-parunseq-gcc` configuration
  (`compare-numeric-type.sh`).

The tests of the configurations which evaluate the material properties on
the GPUs (`cuda-nvcc`, `cuda-clang`, `hip-hipcc`, `hip-clang` on the
NVIDIA platform, `sycl-gpu-acpp`, `stlpar-parunseq-nvhpc-gpu` and
`stlpar-parunseq-hipstdpar`) are run only if the execution of the tests on the GPUs is enabled, which is the
case by default: the `cmake` option `enable-tests-execution-on-gpus` is
set to `ON`. Its state is reported to `tfel-check` by the components
`tfel::material_environment::gpu_runner` (`ON`) and `tfel::material_environment::no_gpu_runner` (`OFF`). The tests which evaluate
the material properties on the GPUs declare the `tfel::material_environment::gpu_runner` component:
they are skipped when the option is set to `OFF`, as on the machines
without GPU, such as the ones of the continuous integration. Each of
these configurations also delivers a test of the compilation of its tests
(`test-compile-only.check`), which declares the `tfel::material_environment::no_gpu_runner` component:
the generated libraries and the test programs are compiled, but not run.
The two tests of a configuration being exclusive, they are stored in the
same directory.

The following tests configurations are currently supported:

- `cuda-nvcc`: compilation of `CUDA` files using the `nvcc` compiler.
- `cuda-clang`: compilation of `CUDA` files using the `clang++`
  compiler.
- `hip-hipcc`: compilation of `HIP` files using the `hipcc` compiler.
- `hip-clang`: compilation of `HIP` files using the `clang++` compiler,
  only on the NVIDIA platform (`HIP_PLATFORM=nvidia`). On the AMD
  platform, this configuration installs no configuration file and
  declares no test, but `HIP` and `clang++` are still required.
- `stlpar-parunseq-gcc`, `stlpar-parunseq-clang`, `stlpar-parunseq-icpx`:
  parallel algorithms of the standard library with the `par_unseq`
  execution policy on the threads of the host (`g++`, `clang++` and `icpx`
  with TBB).
- `stlpar-parunseq-nvhpc-gpu`: parallel algorithms offloaded to an NVIDIA
  GPU by `nvc++ -stdpar=gpu`.
- `stlpar-parunseq-hipstdpar`: parallel algorithms offloaded to an AMD GPU
  by the `clang++` compiler of ROCm (`--hipstdpar`).
- `stlpar-parunseq-icpx-sycl`: parallel algorithms offloaded by `icpx` and
  oneDPL to the default `SYCL` device, which may be the CPU.
- `stlpar-parunseq-acpp-generic`: parallel algorithms offloaded by `acpp`
  to its default device, which may be the CPU, using the `generic` target.
- `sycl-default-icpx`: compilation of `SYCL` files using the `icpx` compiler.
- `sycl-default-acpp`: compilation of `SYCL` files using the `acpp`
  compiler on the CPU.
- `sycl-gpu-acpp`: compilation of `SYCL` files using the `acpp`
  compiler on the GPU using the `generic` target.
- `arcane`: compilation by the compiler that built Arccore (its `CUDA`,
  `HIP` or `SYCL` compiler, depending on its accelerator mode, or the
  `C++` compiler of `TFEL` if Arccore is built without accelerator),
  tests with a queue of this accelerator, if any, a `Thread` queue and a
  `Sequential` queue. Only the tests with the queue of the accelerator
  require a device, and only the ones with a `Thread` queue, which is
  the default one without accelerator, require an Arccore built with
  TBB.
- `kokkos`: compilation with the compiler and the flags used to build
  Kokkos, tests with the default execution space and with the default
  execution space of the host.

### Notes

For configurations based on HIP, the variable `HIP_PLATFORM` must be
passed to `cmake` or defined in the environment. The value of this variable
must be either `nvidia` or `amd`. If `HIP_PLATFORM` is `nvidia`, the
`CUDA` platform must be available. The value of `HIP_PLATFORM` is cached,
so that a reconfiguration does not depend on the environment. The
`arcane` configuration does not require `HIP_PLATFORM`: its `HIP`
platform is the one of Arccore (see below). The
`stlpar-parunseq-hipstdpar` configuration does not require it either, and
only supports the `amd` platform.

The `C++` compiler of `TFEL` used by some configurations (`arcane`
without accelerator, `kokkos` with `nvcc_wrapper`, and the ones calling
`g++`, `clang++`, `icpx` or `nvc++` if `TFEL` is built by that compiler)
is the one given by the `TFEL_CXX_COMPILER` variable of `cmake` (by
default, `CMAKE_CXX_COMPILER`). Its default include directories are left
out of the flags of the `hip-hipcc` and `arcane` configurations, and of
the `kokkos` configuration with `nvcc_wrapper` (see below). Another path
to this compiler must be given if `CMAKE_CXX_COMPILER` only works in the
build environment, as with the compiler wrappers of Spack. The other
compilers (`TFEL_GXX_COMPILER`, `TFEL_CLANGXX_COMPILER`,
`TFEL_ICPX_COMPILER`, `TFEL_NVHPC_COMPILER`, `TFEL_ACPP_COMPILER`,
`TFEL_HIPSTDPAR_COMPILER` and `TFEL_HIPCC_COMPILER`), unless they are given, are searched for by the
`find_program` function of `cmake`, in particular in `PATH`, where such
an environment may also put compiler wrappers: the paths of the real
compilers must then be given too.

When `nvcc` is called by the `cuda-nvcc` configuration, by `hipcc` on
the NVIDIA platform or by the `arcane` configuration, its host compiler
is given by the `CMAKE_CUDA_HOST_COMPILER` variable of `cmake` or, by
default, by the `CUDAHOSTCXX` environment variable, which the `cuda`
package of Spack defines for its dependents. When it is given by this
environment variable, its path is cached. For the `arcane` configuration
with `HIP` on the NVIDIA platform, those variables are
`CMAKE_HIP_HOST_COMPILER` and `HIPHOSTCXX`, as for the codes built on
Arccore. The host compiler is given to `nvcc` with `-ccbin`, for the
compilation and for the link. The `cuda-nvcc` and `hip-hipcc`
configurations append it to the compiler (`TFEL_NVCC_FLAGS` and
`TFEL_HIPCC_NVCC_FLAGS`): the `MFRONT_CUDA_COMPILER` and
`MFRONT_HIP_COMPILER` environment variables, which replace the compiler
of a configuration file, then also replace the flags appended to this
compiler (`-ccbin` and the GPU architectures, see below), which they
must then give themselves. Another configuration file combined with
those files must give the same compiler, with the same flags, or no
compiler. Without a host compiler, `nvcc` uses its default one when the
generated sources are compiled: the one given by the `NVCC_CCBIN`
environment variable with recent versions of `nvcc`, or the one found in
`PATH`. The `kokkos` configuration gives the `C++` compiler of `TFEL` as
host compiler to `nvcc_wrapper`.

The GPU architectures of the `cuda-nvcc` and `cuda-clang`
configurations, of the `hip-hipcc` and `hip-clang` configurations on the
NVIDIA platform, and of the `stlpar-parunseq-nvhpc-gpu` configuration,
are given by the `CMAKE_CUDA_ARCHITECTURES` variable of `cmake`. The
ones of the `hip-hipcc` configuration on the AMD platform and of the
`stlpar-parunseq-hipstdpar` configuration are given by
`CMAKE_HIP_ARCHITECTURES`. They follow the format of `cmake`, and are
translated for `nvcc`, `clang++` and `hipcc` as for the `arcane`
configuration, which reads its own variable
(`TFEL_ARCANE_GPU_ARCHITECTURES`, see below). For NVIDIA GPUs, as with
`cmake`, `native`, `all` and `all-major` are only accepted alone.
`clang++` does not support `all`, `all-major` and `-virtual`. `nvc++`
does not support `-virtual`: the libraries that it links only contain
the code of the devices. It does not support the specific features
either: `90a` and `100f` give the code of `90` and `100`, which runs on
the same devices. As for the `CUDA` language of `cmake`,
`CMAKE_CUDA_ARCHITECTURES` is by default given by the `CUDAARCHS`
environment variable, whose value is then cached. Without these
variables, or if they are false (for instance `OFF`), `nvcc`, `nvc++`
and `hipcc` use their default architectures, and `clang++` targets the
GPUs of the machine (`--cuda-gpu-arch=native`, or `--offload-arch=native`
for the `stlpar-parunseq-hipstdpar` configuration): the architectures
must thus be given on a machine without GPU, even if the tests are only
compiled. With `cuda-nvcc`, and with `hip-hipcc` on the NVIDIA platform,
the architectures are appended to the compiler, as the host compiler is. The other configurations give
them in their compilation flags, and also in their linker flags for
`stlpar-parunseq-nvhpc-gpu` and `stlpar-parunseq-hipstdpar`.

For the `stlpar-parunseq-hipstdpar` configuration, the `HIP` and rocThrust
packages are found by `find_package`: the installation directory of ROCm
may be given by `CMAKE_PREFIX_PATH`. The compiler is by default the
`clang++` compiler of this installation, or `amdclang++`: another one may
be given by `TFEL_HIPSTDPAR_COMPILER`. For the `stlpar-parunseq-icpx-sycl`
configuration, the installation directory of oneDPL may be given by
`oneDPL_ROOT`, passed to `cmake` or defined in the environment, or by the
`DPL_ROOT` environment variable, which oneAPI defines.

For all the `stlpar` configurations, except `stlpar-parunseq-nvhpc-gpu`,
TBB is found by its `cmake`
configuration file (`TBBConfig.cmake`): its installation directory may
be given by `TBB_ROOT`, passed to `cmake` or defined in the environment.
The generated sources are compiled and linked with the usage
requirements of the `TBB::tbb` imported target, which must be a shared
library, as for the `kokkos` configuration (see below).

For the `arcane` configuration, Arccore is searched in `Arccore_ROOT`,
passed to `cmake` or defined in the environment. Its accelerator mode is
read in its configuration header. The generated sources are compiled as
the codes built on Arccore are by default, with the settings of the
build of Arccore, read in its `cmake` configuration file.

- Without accelerator, Arccore gives no compiler to the codes built on
  it, which use their own: the compiler is the `C++` compiler of `TFEL`.
  Another one may be given by `TFEL_ARCANE_HOST_COMPILER`.
- With `CUDA`, the compiler is the one that built Arccore (`clang++` or
  `nvcc`): another one may be given by `TFEL_ARCANE_CUDA_COMPILER`. With
  `clang++`, the `CUDA` toolkit is by default the one used to build
  Arccore: another one may be given by `CUDAToolkit_ROOT`, or by
  `TFEL_CLANG_CUDA_PATH`, as for the `cuda-clang` configuration.
- With `HIP`, the compiler is the one that built Arccore (`clang++` on
  the AMD platform, `nvcc` on the NVIDIA platform): another one may be
  given by `TFEL_ARCANE_HIP_COMPILER`. It is called directly, without
  `hipcc`, so that the compilation does not depend on the environment
  variables read by `hipcc`. The `HIP` platform is the one of Arccore:
  `HIP_PLATFORM` need not be defined, and another value is an error. The
  `HIP` package is by default the one of the installation of `HIP` used
  to build Arccore: another one may be given by `CMAKE_PREFIX_PATH`.
  On the AMD platform, the prefix of this package is given to `clang++`
  (`--hip-path`, except with old versions of `HIP`), which may otherwise
  use another installation of `HIP`. The directory of its runtime is
  given as by the `hip-hipcc` configuration.
- With `nvcc` (`CUDA`, and `HIP` on the NVIDIA platform), the `CUDA`
  toolkit is the one of this compiler: `CUDAToolkit_ROOT` need not be
  defined, and another toolkit is an error.
- With `CUDA` and `HIP`, the code is compiled for the GPU architectures
  given by `TFEL_ARCANE_GPU_ARCHITECTURES`, in the format of the
  `CMAKE_CUDA_ARCHITECTURES` and `CMAKE_HIP_ARCHITECTURES` variables of
  `cmake` (for instance `90`, or `gfx90a` on the AMD platform). On
  NVIDIA GPUs, `90` also gives the intermediate code, which a more
  recent GPU compiles when the library is loaded, and `90-real` the code
  of this architecture only. By default, those architectures are the
  ones used to build Arccore. A false value (for instance `OFF`) gives,
  as for the other configurations, the default architectures of `nvcc`,
  and the GPUs of the machine with `clang++`.
- With `SYCL`, the compiler (`acpp` or `icpx`) and the flags of the
  `SYCL` sources are the ones of Arccore: others may be given by
  `TFEL_ARCANE_SYCL_COMPILER` and `TFEL_ARCANE_SYCL_FLAGS`.

For the `kokkos` configuration, Kokkos is found by `find_package`: its
installation directory is given by `Kokkos_ROOT`, passed to `cmake` or
defined in the environment. The generated sources are compiled as a code
using Kokkos is: by the compiler of Kokkos, with the usage requirements
that `cmake` reads in its imported target (compile options, compile
definitions, include directories, link options and libraries of Kokkos
and of the libraries it links, for instance the `HIP` runtime, `HPX` or
an external `mdspan`). The requirements which depend on the target using
Kokkos or on its configuration are ignored. As `cmake` does, the include
directories are given as system directories, and the implicit
directories of the compiler are not given. The ones given by the
`CPATH`, `CPLUS_INCLUDE_PATH`, `LIBRARY_PATH`, `CXXFLAGS` and `LDFLAGS`
environment variables when `cmake` is run are kept, since they are not
implicit outside of this environment. The implicit directories are read
without these variables and without the flags of `TFEL` (for instance
`CMAKE_CXX_FLAGS` or a toolchain file): `cmake` stops if the compiler
does not work without them. They are read in the same way for the
compilers of the `stlpar` configurations using TBB, and for the `C++`
compiler of `TFEL` by the `hip-hipcc`, `hip-clang` and `arcane`
configurations. The header of an OpenMP runtime found through
these variables is not given: such a runtime must be given by
`OpenMP_ROOT`. The libraries are linked by
their paths: a library of the same name, for instance another library of
Kokkos, is not found in the directory of another library. This path is
the one of the symbolic link without version number, if any (for
instance `libkokkoscore.so`), which an update of Kokkos keeps. The
directory of the `HIP` runtime is given as by the `hip-hipcc`
configuration. On macOS, the library directory of `TFEL` is not given as
a run path: `mfront` adds it to the libraries it builds. An option which
holds a blank is quoted, so that the shell reads it as one argument (for
instance the device that Kokkos gives to the offline compiler of Intel
for its GPUs).
The generated sources are compiled with the `C++` standard of `TFEL`,
which may be lower than the one used to build Kokkos.

- If Kokkos is built by `nvcc`, the compiler is the `nvcc_wrapper`
  installed with Kokkos, to which Kokkos redirects the codes using it
  (another one may be given by `Kokkos_NVCC_WRAPPER`), whether
  `nvcc_wrapper` or the compiler of the host code was given as the
  compiler of Kokkos. Otherwise, the compiler is the one that built
  Kokkos.
- Kokkos may give the path of a compiler which does not exist: Kokkos
  built on another machine, or installed by Homebrew, whose formula
  removes the directory of its compiler wrappers from this path. The
  compiler is then searched by its name: the one found must be of the
  kind of the one that built Kokkos (`Kokkos_CXX_COMPILER_ID`). Its path
  may also be given by `Kokkos_CXX_COMPILER_PATH`.
- With `CUDA`, the toolkit is the one used to build Kokkos:
  `CUDAToolkit_ROOT` need not be defined, and another toolkit is an
  error.
- `nvcc_wrapper` calls the `nvcc` compiler of the `CUDA_ROOT` environment
  variable or, by default, of the `PATH`. As for any code built on
  Kokkos, it must be the one of the toolkit used to build Kokkos when the
  generated sources are compiled.
- With `nvcc_wrapper`, the `-expt-relaxed-constexpr` flag of `nvcc` is
  added, as for the `cuda-nvcc` configuration: Kokkos only gives it if it
  is built with `Kokkos_ENABLE_CUDA_CONSTEXPR`.
- If Kokkos is built with `OpenMP`, the `OpenMP` flags, and the include
  directories and the libraries of the `OpenMP` runtime, are the ones
  that `cmake` gives for the compiler of Kokkos, which may not be the
  compiler of `TFEL` (the ones of the compiler of `TFEL` with
  `nvcc_wrapper`, which is given this compiler as host compiler). The
  runtime may be a separate library, which the flags do not link, as
  with the `clang++` compiler of Apple. For a compiler which is not the
  one of `TFEL`, it is searched in the locations given to `cmake` by
  `OpenMP_ROOT` and `CMAKE_PREFIX_PATH`. On macOS, a compiler of
  `/usr/bin` and the compiler of the toolchain that it launches are the
  same compiler.
- The sources of `TFEL` are compiled as without this configuration:
  Kokkos neither redirects their compilation to its compiler nor disables
  the extensions of the `C++` language.
- Kokkos 4, Kokkos built as a static library, with `CUDA` or `HIP` as a
  language of `cmake`, with its `OpenACC` or `NextSilicon` backend, or
  with a backend or an option that Kokkos 5.3 has removed, is refused.
