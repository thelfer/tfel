The `@LinearSystemSolver` keyword is used to select the linear system
solver. It is followed by the name of the solver. Currently, two solvers
are supported:

- `Default`. This uses the solvers provided natively by the `TFEL/Math`
  library. As implied by its name, this solver is used by default.
- `TDLS` (or equivalently `TinyDeviceCallableLinearSolver`). See
  <https://trsxvz.github.io/TDLS/main/getting_started.html> for details. If
  `TFEL` is not compiled with support for the `TDLS` library, selecting
  this solver falls back to the `Default` solver and a warning is
  reported. The parameters of the `TDLS` solver are checked, but not
  used. The `safe` option disables this warning, as in
  `@LinearSystemSolver<safe> TDLS;`.

The name of the solver can optionally be followed by a dictionary
allowing to parametrize the solver.

## Supported Parameters

### Parameters of the `Default` Linear Solver

The following option is supported:

- `simultaneous_substitutions`: expected values are either `true` or
  `false`. This option affects the `getPartialJacobianInvert` function
  object, which is available in the `@TangentOperator` code block and
  used by several bricks. The blocks of the inverse of the jacobian
  matrix that it returns are the solutions of linear systems whose
  right-hand sides are the first columns of the identity matrix. If
  `true` (the default), they are solved by a single substitution whose
  right-hand side is a matrix. If `false`, each of those linear systems
  is solved by its own substitution. The operations performed on each
  column are the same in both cases.

### Parameters of the `TDLS` Linear Solver

The following options are supported:

- `tile_size`: the matrix is processed as a grid of `tile_size x
  tile_size` register tiles. This is the main performance axis of the
  solvers. Tune it per system dimension. The `tile_size` can be a
  strictly positive integer or a string. If `tile_size` is a string, it
  is interpreted as an integer formula whose variables can be any integer
  constant (see the `@IntegerConstant` keyword), `N`, `TVectorSize`,
  `StensorSize` or `TensorSize`. This formula must evaluate to a
  strictly positive integer for all hypotheses supported by the
  behaviour.
- `schedule`: expected values are either `left_looking` (or equivalently
  `left`, `left-looking` or `LeftLooking`) or `right_looking` (or
  equivalently `right`, `right-looking` or `RightLooking`). This
  parameter defines the elimination schedule of the tiled factorization.
- `out_of_tile_search_strategy`: expected values are either
  `first_acceptable` (or equivalently `first-acceptable` or
  `FirstAcceptable`) or `full_scan` (or equivalently `full-scan` or
  `FullScan`). With `first_acceptable`, the search below the tile stops
  at the first candidate whose corrected magnitude reaches the
  out-of-tile search threshold. With `full_scan`, all the rows below
  the tile are scanned and the best corrected candidate wins.
- `unroll_inner_loop`: expected values are either `forced` (or
  equivalently `Forced` or `true`), `compiler_choice` (or equivalently
  `compiler-choice`, `CompilerChoice` or `false`) or `forbidden` (or
  equivalently `Forbidden`). With `forced`, loops indexing register tiles
  carry a forced-unroll pragma, the guard that keeps tiles in registers
  on GPU backends, where a rolled loop indexes the tile dynamically and
  demotes it to slow local memory. With `compiler_choice`, no unroll
  pragma anywhere, for faster compiles, GPU performance not guaranteed.
  With `forbidden`, those loops carry a pragma that forbids the
  unrolling, where the compiler has one, for tests and measurements. This
  option requires a version of `TDLS` later than 0.3.0.
- `out_of_tile_search_threshold`: acceptable-pivot threshold of the
  out-of-tile search. An in-tile pivot candidate whose magnitude reaches
  this value is accepted without looking outside the tile; below it, the
  search extends to the rows under the tile (out-of-tile pivoting) and
  the best candidate wins.
- `relative_pivot_threshold`: relative threshold of the pivot choice
  inside the diagonal tile, in `]0, 1]`. The row in place keeps the
  pivot when its magnitude reaches both this fraction of the largest
  in-tile candidate and the out-of-tile search threshold; otherwise the
  largest in-tile candidate wins. This threshold governs the in-tile
  choice only: the out-of-tile search keeps its absolute threshold. A
  value of `1` takes the largest in-tile candidate. This option requires
  a version of `TDLS` later than 0.2.0.
- `singular_pivot_threshold`: the factorization is declared singular
  when even the best candidate of the out-of-tile recovery stays below
  this threshold. This option must be set together with the
  `out_of_tile_search_threshold` option and must not exceed it.
- `out_of_tile_search_diagnostics`: expected values are either `true`
  or `false`. If `true`, an integer member `mfront_tdls_oot_count`,
  readable in user code blocks, reports the number of out-of-tile
  searches of the last linear solve. If `false` (the default), the
  generated code is unchanged.
- `simultaneous_substitutions`: expected values are either `true` or
  `false`. This option has the same meaning as for the `Default` linear
  solver. If `true` (the default), the blocks of the inverse of the
  jacobian matrix returned by the `getPartialJacobianInvert` function
  object are computed by a single call to the `substitute_canonical`
  function of the `TDLS` library, which solves the linear systems whose
  right-hand sides are the first columns of the identity matrix. If
  `false`, each column of those blocks is computed by its own
  substitution.

If a parameter is not defined, the default values are inherited from the
`TiledLUppConfig` class defined by the `TDLS` library. See the
[API reference](https://trsxvz.github.io/TDLS/api/index.html) for
details. At the time of writing this documentation, those default values
are:

- `4` for `tile_size` (`3` up to `TDLS` 0.3.0)
- `right_looking` for `schedule`
- `first_acceptable` for `out_of_tile_search_strategy`
- `forced` for `unroll_inner_loop`
- `1e-10` for `out_of_tile_search_threshold` (or `1e-4` for single
  precision)
- `0.1` for `relative_pivot_threshold` (`TDLS` 0.2.0 takes the largest
  in-tile candidate, as a threshold of `1`)
- `std::numeric_limits<double>::min()` for `singular_pivot_threshold`
  (or `std::numeric_limits<float>::min()` for single precision)

## Examples

~~~~ {#LinearSystemSolver .cpp}
@LinearSystemSolver Default{
  simultaneous_substitutions: false
};
~~~~

~~~~ {#LinearSystemSolver .cpp}
@LinearSystemSolver TDLS{
  tile_size: 4,
  unroll_inner_loop: false
};
~~~~

~~~~ {#LinearSystemSolver .cpp}
@LinearSystemSolver TDLS{
  tile_size: "StensorSize"
};
~~~~
