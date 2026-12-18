# Runs a command, read again by the shell.
#
# usage: sh ../run-command.sh command
#
# `tfel-check` splits its commands at the blanks: an argument holding a
# blank, quoted for the shell, would be given in several pieces (see the
# flags of the `kokkos` configuration).
eval "$*"
