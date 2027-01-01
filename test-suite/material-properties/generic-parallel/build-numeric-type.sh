# Generation and compilation of the libraries compared by the tests of a
# configuration for a numeric type which is not `double` (see
# build-libraries.sh and the `@NumericType` keyword), shared by the tests of
# all the configurations.
#
# usage: sh ../build-numeric-type.sh mfront configuration_file numeric_type
#
# `long double` is written `long-double`, as `tfel-check` splits the commands
# on spaces. The libraries are built in a subdirectory named after the
# numeric type.
set -e
absolute_path() {
  if [ -f "$1" ]; then
    echo "$(cd "$(dirname "$1")" && pwd)/$(basename "$1")"
  else
    echo "$1"
  fi
}
directory=$(cd "$(dirname "$0")" && pwd)
mfront=$(absolute_path "$1")
configuration=$(absolute_path "$2")
numeric_type=$3
mkdir -p "$numeric_type"
cd "$numeric_type"
sh "$directory/build-libraries.sh" "$mfront" "$configuration" \
  "--@NumericType=$(echo "$numeric_type" | tr '-' ' ')"
