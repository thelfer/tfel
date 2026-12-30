# Comparisons of the `generic-parallel` interface to the `generic` interface
# for a numeric type which is not `double` (see compare.cxx and the
# `@NumericType` keyword), shared by the tests of all the backends.
#
# usage: sh ../compare-numeric-type.sh mfront configuration_file
#          compare_executable backend numeric_type [options]
#
# The libraries are built in a subdirectory named after the numeric type (see
# build-numeric-type.sh). The options are passed to compare-all.sh.
set -e
directory=$(cd "$(dirname "$0")" && pwd)
mfront=$1
configuration=$2
compare=$(cd "$(dirname "$3")" && pwd)/$(basename "$3")
backend=$4
numeric_type=$5
shift 5
sh "$directory/build-numeric-type.sh" "$mfront" "$configuration" "$numeric_type"
cd "$numeric_type"
sh "$directory/compare-all.sh" "$compare" "$backend" "$@"
