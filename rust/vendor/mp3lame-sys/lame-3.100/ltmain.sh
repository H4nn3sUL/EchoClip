#! /bin/sh
## DO NOT EDIT - This file generated from ./build-aux/ltmain.in
##               by inline-source v2014-01-03.01

# libtool (GNU libtool) 2.4.6
# Provide generalized library-building support services.
# Written by Gordon Matzigkeit <gord@gnu.ai.mit.edu>, 1996

# Copyright (C) 1996-2015 Free Software Foundation, Inc.
# This is free software; see the source for copying conditions.  There is NO
# warranty; not even for MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.

# GNU Libtool is free software; you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation; either version 2 of the License, or
# (at your option) any later version.
#
# As a special exception to the GNU General Public License,
# if you distribute this file as part of a program or library that
# is built using GNU Libtool, you may include this file under the
# same distribution terms that you use for the rest of that program.
#
# GNU Libtool is distributed in the hope that it will be useful, but
# WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
# General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program.  If not, see <http://www.gnu.org/licenses/>.


PROGRAM=libtool
PACKAGE=libtool
VERSION=2.4.6
package_revision=2.4.6


## ------ ##
## Usage. ##
## ------ ##

# Run './libtool --help' for help with using this script from the
# command line.


## ------------------------------- ##
## User overridable command paths. ##
## ------------------------------- ##

# After configure completes, it has a better idea of some of the
# shell tools we need than the defaults used by the functions shared
# with bootstrap, so set those here where they can still be over-
# ridden by the user, but otherwise take precedence.

: ${AUTOCONF="autoconf"}
: ${AUTOMAKE="automake"}


## -------------------------- ##
## Source external libraries. ##
## -------------------------- ##

# Much of our low-level functionality needs to be sourced from external
# libraries, which are installed to $pkgauxdir.

# Set a version string for this script.
scriptversion=2015-01-20.17; # UTC

# General shell script boiler plate, and helper functions.
# Written by Gary V. Vaughan, 2004

# Copyright (C) 2004-2015 Free Software Foundation, Inc.
# This is free software; see the source for copying conditions.  There is NO
# warranty; not even for MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.

# This program is free software; you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation; either version 3 of the License, or
# (at your option) any later version.

# As a special exception to the GNU General Public License, if you distribute
# this file as part of a program or library that is built using GNU Libtool,
# you may include this file under the same distribution terms that you use
# for the rest of that program.

# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNES FOR A PARTICULAR PURPOSE. See the GNU
# General Public License for more details.

# You should have received a copy of the GNU General Public License
# along with this program. If not, see <http://www.gnu.org/licenses/>.

# Please report bugs or propose patches to gary@gnu.org.


## ------ ##
## Usage. ##
## ------ ##

# Evaluate this file near the top of your script to gain access to
# the functions and variables defined here:
#
#   . `echo "$0" | ${SED-sed} 's|[^/]*$||'`/build-aux/funclib.sh
#
# If you need to override any of the default environment variable
# settings, do that before evaluating this file.


## -------------------- ##
## Shell normalisation. ##
## -------------------- ##

# Some shells need a little help to be as Bourne compatible as possible.
# Before doing anything else, make sure all that help has been provided!

DUALCASE=1; export DUALCASE # for MKS sh
if test -n "${ZSH_VERSION+set}" && (emulate sh) >/dev/null 2>&1; then :
  emulate sh
  NULLCMD=:
  # Pre-4.2 versions of Zsh do word splitting on ${1+"$@"}, which
  # is contrary to our usage.  Disable this feature.
  alias -g '${1+"$@"}'='"$@"'
  setopt NO_GLOB_SUBST
else
  case `(set -o) 2>/dev/null` in *posix*) set -o posix ;; esac
fi

# NLS nuisances: We save the old values in case they are required later.
_G_user_locale=
_G_safe_locale=
for _G_var in LANG LANGUAGE LC_ALL LC_CTYPE LC_COLLATE LC_MESSAGES
do
  eval "if test set = \"\${$_G_var+set}\"; then
          save_$_G_var=\$$_G_var
          $_G_var=C
	  export $_G_var
	  _G_user_locale=\"$_G_var=\\\$save_\$_G_var; \$_G_user_locale\"
	  _G_safe_locale=\"$_G_var=C; \$_G_safe_locale\"
	fi"
done

# CDPATH.
(unset CDPATH) >/dev/null 2>&1 && unset CDPATH

# Make sure IFS has a sensible default
sp=' '
nl='
'
IFS="$sp	$nl"

# There are apparently some retarded systems that use ';' as a PATH separator!
if test "${PATH_SEPARATOR+set}" != set; then
  PATH_SEPARATOR=:
  (PATH='/bin;/bin'; FPATH=$PATH; sh -c :) >/dev/null 2>&1 && {
    (PATH='/bin:/bin'; FPATH=$PATH; sh -c :) >/dev/null 2>&1 ||
      PATH_SEPARATOR=';'
  }
fi



## ------------------------- ##
## Locate command utilities. ##
## ------------------------- ##


# func_executable_p FILE
# ----------------------
# Check that FILE is an executable regular file.
func_executable_p ()
{
    test -f "$1" && test -x "$1"
}


# func_path_progs PROGS_LIST CHECK_FUNC [PATH]
# --------------------------------------------
# Search for either a program that responds to --version with output
# containing "GNU", or else returned by CHECK_FUNC otherwise, by
# trying all the directories in PATH with each of the elements of
# PROGS_LIST.
#
# CHECK_FUNC should accept the path to a candidate program, and
# set $func_check_prog_result if it truncates its output less than
# $_G_path_prog_max characters.
func_path_progs ()
{
    _G_progs_list=$1
    _G_check_func=$2
    _G_PATH=${3-"$PATH"}

    _G_path_prog_max=0
    _G_path_prog_found=false
    _G_save_IFS=$IFS; IFS=${PATH_SEPARATOR-:}
    for _G_dir in $_G_PATH; do
      IFS=$_G_save_IFS
      test -z "$_G_dir" && _G_dir=.
      for _G_prog_name in $_G_progs_list; do
        for _exeext in '' .EXE; do
          _G_path_prog=$_G_dir/$_G_prog_name$_exeext
          func_executable_p "$_G_path_prog" || continue
          case `"$_G_path_prog" --version 2>&1` in
            *GNU*) func_path_progs_result=$_G_path_prog _G_path_prog_found=: ;;
            *)     $_G_check_func $_G_path_prog
		   func_path_progs_result=$func_check_prog_result
		   ;;
          esac
          $_G_path_prog_found && break 3
        done
      done
    done
    IFS=$_G_save_IFS
    test -z "$func_path_progs_result" && {
      echo "no acceptable sed could be found in \$PATH" >&2
      exit 1
    }
}


# We want to be able to use the functions in this file before configure
# has figured out where the best binaries are kept, which means we have
# to search for them ourselves - except when the results are already set
# where we skip the searches.

# Unless the user overrides by setting SED, search the path for either GNU
# sed, or the sed that truncates its output the least.
test -z "$SED" && {
  _G_sed_script=s/aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa/bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb/
  for _G_i in 1 2 3 4 5 6 7; do
    _G_sed_script=$_G_sed_script$nl$_G_sed_script
  done
  echo "$_G_sed_script" 2>/dev/null | sed 99q >conftest.sed
  _G_sed_script=

  func_check_prog_sed ()
  {
    _G_path_prog=$1

    _G_count=0
    printf 0123456789 >conftest.in
    while :
    do
      cat conftest.in conftest.in >conftest.tmp
      mv conftest.tmp conftest.in
      cp conftest.in conftest.nl
      echo '' >> conftest.nl
      "$_G_path_prog" -f conftest.sed <conftest.nl >conftest.out 2>/dev/null || break
      diff conftest.out conftest.nl >/dev/null 2>&1 || break
      _G_count=`expr $_G_count + 1`
      if test "$_G_count" -gt "$_G_path_prog_max"; then
        # Best one so far, save it but keep looking for a better one
        func_check_prog_result=$_G_path_prog
        _G_path_prog_max=$_G_count
      fi
      # 10*(2^10) chars as input seems more than enough
      test 10 -lt "$_G_count" && break
    done
    rm -f conftest.in conftest.tmp conftest.nl conftest.out
  }

  func_path_progs "sed gsed" func_check_prog_sed $PATH:/usr/xpg4/bin
  rm -f conftest.sed
  SED=$func_path_progs_result
}


# Unless the user overrides by setting GREP, search the path for either GNU
# grep, or the grep that truncates its output the least.
test -z "$GREP" && {
  func_check_prog_grep ()
  {
    _G_path_prog=$1

    _G_count=0
    _G_path_prog_max=0
    printf 0123456789 >conftest.in
    while :
    do
      cat conftest.in conftest.in >conftest.tmp
      mv conftest.tmp conftest.in
      cp conftest.in conftest.nl
      echo 'GREP' >> conftest.nl
      "$_G_path_prog" -e 'GREP$' -e '-(cannot match)-' <conftest.nl >conftest.out 2>/dev/null || break
      diff conftest.out conftest.nl >/dev/null 2>&1 || break
      _G_count=`expr $_G_count + 1`
      if test "$_G_count" -gt "$_G_path_prog_max"; then
        # Best one so far, save it but keep looking for a better one
        func_check_prog_result=$_G_path_prog
        _G_path_prog_max=$_G_count
      fi
      # 10*(2^10) chars as input seems more than enough
      test 10 -lt "$_G_count" && break
    done
    rm -f conftest.in conftest.tmp conftest.nl conftest.out
  }

  func_path_progs "grep ggrep" func_check_prog_grep $PATH:/usr/xpg4/bin
  GREP=$func_path_progs_result
}


## ------------------------------- ##
## User overridable command paths. ##
## ------------------------------- ##

# All uppercase variable names are used for environment variables.  These
# variables can be overridden by the user before calling a script that
# uses them if a suitable command of that name is not already available
# in the command search PATH.

: ${CP="cp -f"}
: ${ECHO="printf %s\n"}
: ${EGREP="$GREP -E"}
: ${FGREP="$GREP -F"}
: ${LN_S="ln -s"}
: ${MAKE="make"}
: ${MKDIR="mkdir"}
: ${MV="mv -f"}
: ${RM="rm -f"}
: ${SHELL="${CONFIG_SHELL-/bin/sh}"}


## -------------------- ##
## Useful sed snippets. ##
## -------------------- ##

sed_dirname='s|/[^/]*$||'
sed_basename='s|^.*/||'

# Sed substitution that helps us do robust quoting.  It backslashifies
# metacharacters that are still active within double-quoted strings.
sed_quote_subst='s|\([`"$\\]\)|\\\1|g'

# Same as above, but do not quote variable references.
sed_double_quote_subst='s/\(["`\\]\)/\\\1/g'

# Sed substitution that turns a string into a regex matching for the
# string literally.
sed_make_literal_regex='s|[].[^$\\*\/]|\\&|g'

# Sed substitution that converts a w32 file name or path
# that contains forward slashes, into one that contains
# (escaped) backslashes.  A very naive implementation.
sed_naive_backslashify='s|\\\\*|\\|g;s|/|\\|g;s|\\|\\\\|g'

# Re-'\' parameter expansions in output of sed_double_quote_subst that
# were '\'-ed in input to the same.  If an odd number of '\' preceded a
# '$' in input to sed_double_quote_subst, that '$' was protected from
# expansion.  Since each input '\' is now two '\'s, look for any number
# of runs of four '\'s followed by two '\'s and then a '$'.  '\' that '$'.
_G_bs='\\'
_G_bs2='\\\\'
_G_bs4='\\\\\\\\'
_G_dollar='\$'
sed_double_backslash="\
  s/$_G_bs4/&\\
/g
  s/^$_G_bs2$_G_dollar/$_G_bs&/
  s/\\([^$_G_bs]\\)$_G_bs2$_G_dollar/\\1$_G_bs2$_G_bs$_G_dollar/g
  s/\n//g"


## ----------------- ##
## Global variables. ##
## ----------------- ##

# Except for the global variables explicitly listed below, the following
# functions in the '^func_' namespace, and the '^require_' namespace
# variables initialised in the 'Resource management' section, sourcing
# this file will not pollute your global namespace with anything
# else. There's no portable way to scope variables in Bourne shell
# though, so actually running these functions will sometimes place
# results into a variable named after the function, and often use
# temporary variables in the '^_G_' namespace. If you are careful to
# avoid using those namespaces casually in your sourcing script, things
# should continue to work as you expect. And, of course, you can freely
# overwrite any of the functions or variables defined here before
# calling anything to customize them.

EXIT_SUCCESS=0
EXIT_FAILURE=1
EXIT_MISMATCH=63  # $? = 63 is used to indicate version mismatch to missing.
EXIT_SKIP=77	  # $? = 77 is used to indicate a skipped test to automake.

# Allow overriding, eg assuming that you follow the convention of
# putting '$debug_cmd' at the start of all your functions, you can get
# bash to show function call trace with:
#
#    debug_cmd='eval echo "${FUNCNAME[0]} $*" >&2' bash your-script-name
debug_cmd=${debug_cmd-":"}
exit_cmd=:

# By convention, finish your script with:
#
#    exit $exit_status
#
# so that you can set exit_status to non-zero if you want to indicate
# something went wrong during execution without actually bailing out at
# the point of failure.
exit_status=$EXIT_SUCCESS

# Work around backward compatibility issue on IRIX 6.5. On IRIX 6.4+, sh
# is ksh but when the shell is invoked as "sh" and the current value of
# the _XPG environment variable is not equal to 1 (one), the special
# positional parameter $0, within a function call, is the name of the
# function.
progpath=$0

# The name of this program.
progname=`$ECHO "$progpath" |$SED "$sed_basename"`

# Make sure we have an absolute progpath for reexecution:
case $progpath in
  [\\/]*|[A-Za-z]:\\*) ;;
  *[\\/]*)
     progdir=`$ECHO "$progpath" |$SED "$sed_dirname"`
     progdir=`cd "$progdir" && pwd`
     progpath=$progdir/$progname
     ;;
  *)
     _G_IFS=$IFS
     IFS=${PATH_SEPARATOR-:}
     for progdir in $PATH; do
       IFS=$_G_IFS
       test -x "$progdir/$progname" && break
     done
     IFS=$_G_IFS
     test -n "$progdir" || progdir=`pwd`
     progpath=$progdir/$progname
     ;;
esac


## ----------------- ##
## Standard options. ##
## ----------------- ##

# The following options affect the operation of the functions defined
# below, and should be set appropriately depending on run-time para-
# meters passed on the command line.

opt_dry_run=false
opt_quiet=false
opt_verbose=false

# Categories 'all' and 'none' are always available.  Append any others
# you will pass as the first argument to func_warning from your own
# code.
warning_categories=

# By default, display warnings according to 'opt_warning_types'.  Set
# 'warning_func'  to ':' to elide all warnings, or func_fatal_error to
# treat the next displayed warning as a fatal error.
warning_func=func_warn_and_continue

# Set to 'all' to display all warnings, 'none' to suppress all
# warnings, or a space delimited list of some subset of
# 'warning_categories' to display only the listed warnings.
opt_warning_types=all


## -------------------- ##
## Resource management. ##
## -------------------- ##

# This section contains definitions for functions that each ensure a
# particular resource (a file, or a non-empty configuration variable for
# example) is available, and if appropriate to extract default values
# from pertinent package files. Call them using their associated
# 'require_*' variable to ensure that they are executed, at most, once.
#
# It's entirely deliberate that calling these functions can set
# variables that don't obey the namespace limitations obeyed by the rest
# of this file, in order that that they be as useful as possible to
# callers.


# require_term_colors
# -------------------
# Allow display of bold text on terminals that support it.
require_term_colors=func_require_term_colors
func_require_term_colors ()
{
    $debug_cmd

    test -t 1 && {
      # COLORTERM and USE_ANSI_COLORS environment variables take
      # precedence, because most terminfo databases neglect to describe
      # whether color sequences are supported.
      test -n "${COLORTERM+set}" && : ${USE_ANSI_COLORS="1"}

      if test 1 = "$USE_ANSI_COLORS"; then
        # Standard ANSI escape sequences
        tc_reset='[0m'
        tc_bold='[1m';   tc_standout='[7m'
        tc_red='[31m';   tc_green='[32m'
        tc_blue='[34m';  tc_cyan='[36m'
      else
        # Otherwise trust the terminfo database after all.
        test -n "`tput sgr0 2>/dev/null`" && {
          tc_reset=`tput sgr0`
          test -n "`tput bold 2>/dev/null`" && tc_bold=`tput bold`
          tc_standout=$tc_bold
          test -n "`tput smso 2>/dev/null`" && tc_standout=`tput smso`
          test -n "`tput setaf 1 2>/dev/null`" && tc_red=`tput setaf 1`
          test -n "`tput setaf 2 2>/dev/null`" && tc_green=`tput setaf 2`
          test -n "`tput setaf 4 2>/dev/null`" && tc_blue=`tput setaf 4`
          test -n "`tput setaf 5 2>/dev/null`" && tc_cyan=`tput setaf 5`
        }
      fi
    }

    require_term_colors=:
}


## ----------------- ##
## Function library. ##
## ----------------- ##

# This section contains a variety of useful functions to call in your
# scripts. Take note of the portable wrappers for features provided by
# some modern shells, which will fall back to slower equivalents on
# less featureful shells.


# func_append VAR VALUE
# ---------------------
# Append VALUE onto the existing contents of VAR.

  # We should try to minimise forks, especially on Windows where they are
  # unreasonably slow, so skip the feature probes when bash or zsh are
  # being used:
  if test set = "${BASH_VERSION+set}${ZSH_VERSION+set}"; then
    : ${_G_HAVE_ARITH_OP="yes"}
    : ${_G_HAVE_XSI_OPS="yes"}
    # The += operator was introduced in bash 3.1
    case $BASH_VERSION in
      [12].* | 3.0 | 3.0*) ;;
      *)
        : ${_G_HAVE_PLUSEQ_OP="yes"}
        ;;
    esac
  fi

  # _G_HAVE_PLUSEQ_OP
  # Can be empty, in which case the shell is probed, "yes" if += is
  # useable or anything else if it does not work.
  test -z "$_G_HAVE_PLUSEQ_OP" \
    && (eval 'x=a; x+=" b"; test "a b" = "$x"') 2>/dev/null \
    && _G_HAVE_PLUSEQ_OP=yes

if test yes = "$_G_HAVE_PLUSEQ_OP"
then
  # This is an XSI compatible shell, allowing a faster implementation...
  eval 'func_append ()
  {
    $debug_cmd

    eval "$1+=\$2"
  }'
else
  # ...otherwise fall back to using expr, which is often a shell builtin.
  func_append ()
  {
    $debug_cmd

    eval "$1=\$$1\$2"
  }
fi


# func_append_quoted VAR VALUE
# ----------------------------
# Quote VALUE and append to the end of shell variable VAR, separated
# by a space.
if test yes = "$_G_HAVE_PLUSEQ_OP"; then
  eval 'func_append_quoted ()
  {
    $debug_cmd

    func_quote_for_eval "$2"
    eval "$1+=\\ \$func_quote_for_eval_result"
  }'
else
  func_append_quoted ()
  {
    $debug_cmd

    func_quote_for_eval "$2"
    eval "$1=\$$1\\ \$func_quote_for_eval_result"
  }
fi


# func_append_uniq VAR VALUE
# --------------------------
# Append unique VALUE onto the existing contents of VAR, assuming
# entries are delimited by the first character of VALUE.  For example:
#
#   func_append_uniq options " --another-option option-argument"
#
# will only append to $options if " --another-option option-argument "
# is not already present somewhere in $options already (note spaces at
# each end implied by leading space in second argument).
func_append_uniq ()
{
    $debug_cmd

    eval _G_current_value='`$ECHO $'$1'`'
    _G_delim=`expr "$2" : '\(.\)'`

    case $_G_delim$_G_current_value$_G_delim in
      *"$2$_G_delim"*) ;;
      *) func_append "$@" ;;
    esac
}


# func_arith TERM...
# ------------------
# Set func_arith_result to the result of evaluating TERMs.
  test -z "$_G_HAVE_ARITH_OP" \
    && (eval 'test 2 = $(( 1 + 1 ))') 2>/dev/null \
    && _G_HAVE_ARITH_OP=yes

if test yes = "$_G_HAVE_ARITH_OP"; then
  eval 'func_arith ()
  {
    $debug_cmd

    func_arith_result=$(( $* ))
  }'
else
  func_arith ()
  {
    $debug_cmd

    func_arith_result=`expr "$@"`
  }
fi


# func_basename FILE
# ------------------
# Set func_basename_result to FILE with everything up to and including
# the last / stripped.
if test yes = "$_G_HAVE_XSI_OPS"; then
  # If this shell supports suffix pattern removal, then use it to avoid
  # forking. Hide the definitions single quotes in case the shell chokes
  # on unsupported syntax...
  _b='func_basename_result=${1##*/}'
  _d='case $1 in
        */*) func_dirname_result=${1%/*}$2 ;;
        *  ) func_dirname_result=$3        ;;
      esac'

else
  # ...otherwise fall back to using sed.
  _b='func_basename_result=`$ECHO "$1" |$SED "$sed_basename"`'
  _d='func_dirname_result=`$ECHO "$1"  |$SED "$sed_dirname"`
      if test "X$func_dirname_result" = "X$1"; then
        func_dirname_result=$3
      else
        func_append func_dirname_result "$2"
      fi'
fi

eval 'func_basename ()
{
    $debug_cmd

    '"$_b"'
}'


# func_dirname FILE APPEND NONDIR_REPLACEMENT
# -------------------------------------------
# Compute the dirname of FILE.  If nonempty, add APPEND to the result,
# otherwise set result to NONDIR_REPLACEMENT.
eval 'func_dirname ()
{
    $debug_cmd

    '"$_d"'
}'


# func_dirname_and_basename FILE APPEND NONDIR_REPLACEMENT
# --------------------------------------------------------
# Perform func_basename and func_dirname in a single function
# call:
#   dirname:  Compute the dirname of FILE.  If nonempty,
#             add APPEND to the result, otherwise set result
#             to NONDIR_REPLACEMENT.
#             value returned in "$func_dirname_result"
#   basename: Compute filename of FILE.
#             value retuned in "$func_basename_result"
# For efficiency, we do not delegate to the functions above but instead
# duplicate the functionality here.
eval 'func_dirname_and_basename ()
{
    $debug_cmd

    '"$_b"'
    '"$_d"'
}'


# func_echo ARG...
# ----------------
# Echo program name prefixed message.
func_echo ()
{
    $debug_cmd

    _G_message=$*

    func_echo_IFS=$IFS
    IFS=$nl
    for _G_line in $_G_message; do
      IFS=$func_echo_IFS
      $ECHO "$progname: $_G_line"
    done
    IFS=$func_echo_IFS
}


# func_echo_all ARG...
# --------------------
# Invoke $ECHO with all args, space-separated.
func_echo_all ()
{
    $ECHO "$*"
}


# func_echo_infix_1 INFIX ARG...
# --------------------�N;￾�z{���q�^￿�"F�GWE�&�F�"���GWF������W�B"p��f����W��BFW��E�FGW0�Р��bFW7B�"F6�����Ɩ'F�Ff��Ɨ�U��Ɩ'F�#�F�Vࠖ6��������G6�Ɩ'F��#�"F6�����Ɩ'F�Ff��Ɨ�U��Ɩ'F��G6�Ɩ'F��%�F6������� �f���bFW7B�"Ff��Ɨ�U��Ɩ'F�#�F�Vࠖf��Ɨ�U�����G6�Ɩ'F��#�"Ff��Ɨ�U��Ɩ'F��G6�Ɩ'F��%�Ff��Ɨ�U���� �f���6����#Тf��Ɨ�U�#Т�bFW7B�"G'V�F��"#�F�Vࠖ�bFW7B�"GW&�'F�#�F�Vࠒ2vR6���6WBF�R'V�F��"ࠒ'F�Р�f�F�"��GW&�'F��F�gV��V�'F�"FF�#� ��F�P��6����#�G'V�F��#�"G'F��G'V�F��%� ��f����bFW7B�"Ff��Ɨ�U�W&�'F�#�F�Vࠒ2vR6���6WBF�R'V�F��"ࠒ'F�Р�f�F�"��Ff��Ɨ�U�W&�'F��F�gV��V�'F�"FF�#� ��F�P��f��Ɨ�U�#�G'V�F��#�"G'F��G'V�F��%� ��f��f����bFW7B�W2�"F��7F�#�F�Vࠒ2vRF�wB�VBF�7&VFRw&W"67&�BࠖƖ�6����6����"F6�������F6����F���2&W�6RF�R�GWBf��7V6�f�6F��ࠖƖ�6����DT4��"FƖ�6���"�E4TBw2T�EUDRr"F�GWB"rVrv ��2FV�FRF�R�B�GWBf��ࠒF�E�'��V��E$�F�GW@��2Ɩ�F�RW�V7WF&��W��@��gV�����f�"FƖ�6���"vW��BC�����bFW7B�"G�FƖ�6�2#�F�VࠒgV���F��f��"F�GWB ���FƖ�6�3�gV��6���"G�FƖ�6�2"�E4TB�w2T�EUDRr"F�GWB"rVrr�w2TD���EUDRr"FgV���F��f���W7V�"rVrv ��gV���V7WFU��2"G�FƖ�6�2"vW��BC���f����W��BDU��E�T44U50�f���66RF�&F6�U�7F���f7E�7F���&VƖ�����2f7B��F�F���2�B7W�FV@��Ɩ�6����6����"F6�������F6����F���&VƖ�6����f��Ɨ�U�"Ff��Ɨ�U����Ff��Ɨ�U�F����gV��&�r'F��2�Ff��F�2�BƖ�RV�7F�VB6�&VBƖ'&&�W2 ��gV��&�r"rF�GWBrv��&R&VƖ�BGW&����F�F�� ������ǖW2���Ɩ�6����f��Ɨ�U�"F6�������Ff��Ɨ�U�F���&VƖ�6����DT4��"F6����"F6�������F6����F�"�E4TBw2T�EUDU�&�F�"�Ff��Vrv �������򐠒Ɩ�6����6����"F6�������F6����F���&VƖ�6����f��Ɨ�U�"Ff��Ɨ�U����Ff��Ɨ�U�F��������VVF�72���Ɩ�6����f��Ɨ�U�"F6�������Ff��Ɨ�U�F���&VƖ�6���Т���W60��2&W�6RF�R�GWBf��7V6�f�6F���Ɩ�6����DT4��"FƖ�6���"�E4TBw2T�EUDRr"F�GWE�&�F�"��GWF��"rVrv ��2FV�FRF�R�B�GWBf��2�F�E�'��V��E$�F�GWBF�GWE�&�F�"��GWF��F�GWE�&�F�"�B��GWF����gV�����f�"FƖ�6���"vW��BC����bFW7B�"G�FƖ�6�2#�F�VࠖgV���F��f��"F�GWE�&�F�"��GWF�� ���FƖ�6�3�gV��6���"G�FƖ�6�2"�E4TB�w2T�EUDRr"F�GWE�&�F�"��GWF��"rVrr�w2TD���EUDRr"FgV���F��f���W7V�"rVrv ��gV���V7WFU��2"G�FƖ�6�2"vW��BC��f���2�r7&VFRF�Rw&W"67&�B�gV��W&&�R&7&VF��F�GWB ��2V�RF�R&VƖ�6���f�6������bFW7B�"G&VƖ�6���#�F�Vࠒ2&W6W'fR�f&�&�2F�B��ffV7B6���"&V�f����f�f"��Gf&�&�5�fVE���VƖ泲F��bWf�FW7Bע���Gf"�6WG�#�F�Vࠒ&VƖ�6�����FW7Bע���Gf"�6WG�"�F���WBGf"��Gf#ӲW��BGf#�ӲӲG&VƖ�6��� ��VƖbWf�f%��S�BGf#�FW7Bע"Gf%��R#�F�Vࠒ&VƖ�6����Gf#ӲW��BGf#�G&VƖ�6��� ��V�P��gV��V�U���f�"Gf%��R ��&VƖ�6����Gf#�gV��V�U���f�&W7V��W��BGf#�G&VƖ�6��� ��f���F�P��&VƖ�6�����6BvF�G&VƖ�6���� ��&VƖ�6����DT4��"G&VƖ�6���"�E4TB"G6VE�V�U�V'7B& �f���2�ǒ7GV��F�F���2�b�B��G'�'V��FR�F�E�'��V�����2v��"v��F���F�R67&�B�2&��'��b�B�0��2��R7Vff���6�vR7G&��B�b�W&Rࠖ66RF�GWB�ࠒ���R�gV��G&���rrr��Rr"F�GWB ���GWC�gV��G&����W7V�����W60��2FW7Bf�7�wv��&V6W6R�f��r���RW�FV���0��66RF��B�ࠒ�7�wv�⢐��W�VW�C�W�P��gV��G&���rrr��Rr"F�GWF�� ���GWF���gV��G&����W7V�������W�VW�C�����W60��66RF��B�ࠒ�7�wv����֖�r����gV���&�����6V��"F�GWB""""����GWE���gV��6V���W7V����GWE�F��gV���&���W7V���7w&W'6�&6S��GWE�F����F�"�B��GWE�����7w&W#��GWE�F���GWE����P��E$�F7w&W'6�&6RF7w&W ��G&"E$�F7w&W'6�&6RF7w&W#�W��BDU��E���$R""P���gV��֗E�w&W&W�U�&2�F7w&W'6�&6P���2F�Rw&W"W�V7WF&��2'V��W6��F�RF��B6���"���2&V6W6R�B6�F��F��BF�2�f��2��b7&�2Р�26��Ɩ���B�Ɩ�RF�RF&vWBW�V7WF&���7B&P��2W�V7WFVB�F�RF��B�V�W"�V��F��V��&���ࠒF�E�'��V�����D�42D�4d�u2�F7w&W"F7w&W'6�&6P��E5E$�F7w&W ��Р��2�r�7&VFRF�Rw&W"67&�Bf�gV���&6RW6S���gV��Gw&W%�7&�F��F7w&W ��E$�FgV��Gw&W%�7&�F���W7V���G&"E$�FgV��Gw&W%�7&�F���W7V��W��BDU��E���$R""P��F�E�'��V�����2�FS�F��267&�Bv���B&RW�V7WFVB�6�F��B6��Bࠒ�bFW7B'�F'V��"�'�F��B#�F�Vࠐ�F7w&W"���V��7&�B�FgV��Gw&W%�7&�F���W7V���V�P���gV��֗E�&W"��FgV��Gw&W%�7&�F���W7V���f���Р���������E$�F�GW@��G&"E$�F�GWC�W��BDU��E���$R""P���gV��֗E�&W"��F�GW@��6��B��F�GW@������W60�ТW��BDU��E�T44U50����W60��26VR�bvR�VBF�'V����B�6���VB&6��fR�f��FƖ"��F�FƖ'3�F�66RF'V����'F��Ɩ'2��6�fV��R����F��3�FƖ&��5�fRG7������ ��FFƖ'3�6�fV��P��'V����'F��Ɩ'3�������GV�����F��3�Ɩ&��5�fP��FFƖ'3��E��fV��P��'V����'F��Ɩ'3�����������F��3�F�E�WƖ'2F���5�&�V7G2 ��G&V�BbbFW7B�"G7������"���bbgV��V��F��2"G7������ ��FFƖ'3��E��fV��P�����W60���bFW7B�"FFFƖ'2#�F�VࠖvV����GWE�&�F�"���GWF��׀��gV��V�vV�&FVB"FvV�� ���gV���G&7E�&6��fW2FvV��FFFƖ'0��gV��V��F��2"FgV���G&7E�&6��fW5�W7V� �f���2F�V6�6�����F�R&6��fR6���2��bFW7B�"F�E�&6��fU�&��Wu��2"bbFW7B�W2�"F'V����'F��Ɩ'2#�F�Vࠖ6�3��E�&6��fU�&��Wu��0�V�P���2FB���V7G2g&�&V�FVB6�fV��RƖ'&&�W0���bFW7B�"FF�&Vf��2#�F�VࠒvV����GWE�&�F�"���GWF��׀��gV��V�vV�&FVB"FvV�� ���gV���G&7E�&6��fW2FvV��FF�&Vf��0��gV��V��F��2"FgV���G&7E�&6��fW5�W7V� ��f����2���FV��2�F�2F�&RV��VB��&6��fW2�vR�fP��2F�f�7&VF��&6��fW2v�F�GWƖ6FR&6V��2�bvP��2֖v�B�fRF�W�G&7BF�V�gFW'v&G2�R��v�V�7&VF����27FF�2&6��fR�B�6�fV��RƖ'&'���v�V�Ɩ涖���2F�RV��&WG��Ɩ'F��&6��fR����F�W"�7W'&V�ǐ��2�B7W�FVB'�Ɩ'F�ࠖ�b�f�����F�F��0��F�gV��6V��"F�� ��DT4��"FgV��6V���W7V� ��F�R�6�B�6�B�2�FWb�V�#���F�Vࠒ���V�P��V6��&6����6V�7FVB��V7Bf��2F�f�&6V��6�fƖ7G2����vV����GWE�&�F�"���GWF��׀��gV��V�vV�&FVB"FvV�� ��gV���F�%�"FvV�� ��6fU����3��F��0���F��3Р�6��W#���f�����G6fU����0��F�gV��6V��"F�� ����&6S�gV��6V���W7V���66R"F�F��2"�ࠒ""��F��3�����������"F��&6R"����v�����F𠐒2��R7W&RvRF�wB�6���W&�FR��F�B�𠐒2�W&�2ࠐ��v���BF6��W"���&6P���gV��&�F�F6��W"����6��W#�gV��&�F��W7V����66R"F�F��2"�ࠐ�����"F�v��"����������bFW7B�"FvV����v��#�F�V�'&V��f������W60��F�P��gV�����f�&�F��FvV����v���7F��FvV����v�� ��gV��V��F��2"FvV����v�� ��������gV��V��F��2"F��"����W60��F�P��f���gV���F��f��"F�FƖ""gV���fW'E����7�5��s3 ��F���FƖ#�gV���F��f���W7V���Wf�6�3�"F�E�&6��fU��5����gV��V�"F6�2 ����FgV��V�&W7V����bFW7B"F���B"F�����V��FW7B"F�����V��R��F�Vࠒ6�3��E�&6��fU��0��VƖbFW7B�"F&6��fW%��7E�V2#�F�VࠒgV��W&&�R'W6��6���f��&6��fRƖ涖�����f�����F�F��0��F�gV���F��f��"F�� ��DT4��"FgV���F��f���W7V� ��F�R�F�GWE�&�F�"�Ɩ&����&6���gV���F��f��"F�GWE�&�F�"�Ɩ&����&6� ���F��3�F&6��fW%��7E�V2FgV���F��f���W7V� ��6�3��E�&6��fU��0��V�P��2F�R6���Ɩ��2F���F�Ɩ����R7FW�Ɩ���'G0��gV��W&&�R'W6���V6Wv�6R&6��fRƖ涖�����6fU���#�$�� ��$��#Ӡ����Ɨ7CР�6�6E��3Р�6fU����3��F��0���F��3Р�2�2F�W&R&WGFW"v��f����F�R�7B��V7B��F�RƗ7C�f�����G6fU����0��F��7E���������F�P��Wf�FW7E��3�"F�E�&6��fU��5���gV��V�"GFW7E��2 �����gV��V�&W7V�����F����f�����G6fU����0��F�gV��V�"F�� ��gV��&�F�F���FgV��V�&W7V�����FgV��&�F��W7V���gV��V���Ɨ7B"F�� ���bFW7B"F���B"F�����V��F�Vࠒ���V�P��2F�R&�R6���6���&RW6VB&Vf�R�BvWG2F������F��3���Ɨ7@���bFW7B"F��"�"F�7E����#�F�Vࠐ�$��#�6fU��� ��f���FW7Bע"F6�6E��2"�6�6E��3�6�6E��7ࠒWf�6�6E��3�%�6�6E��2F�E�&6��fU��5�����Ɨ7CР���F����f���F�P��$��#�6fU��� ���F��3���Ɨ7@���bFW7Bע"F�F��2#�F�VࠒWf�6�3�%�6�6E��5���V�P��Wf�6�3�%�6�6E��7�F�E�&6��fU��5���f���f��f��gV���V7WFU��2"F6�2"vW��BC��F�P��FW7B�"FvV�&FVB"bb��gV�����f�"G�$�"FvV�&FVB ��2�r7&VFRF�RƖ'F��&6��fR�66RF�GWB�������E��'&'�ТFW7B�W2�"F'V������'2"bb�E��'&'��Ɩ&���Ɩ&W�@�gV��W&&�R&7&VF��F�GWB ��2&W6W'fR�f&�&�2F�B��ffV7B6���"&V�f���f�f"��Gf&�&�5�fVE���VƖ泲F𠖖bWf�FW7Bע���Gf"�6WG�#�F�Vࠒ&VƖ�6�����FW7Bע���Gf"�6WG�"�F���WBGf"��Gf#ӲW��BGf#�ӲӲG&VƖ�6��� ��VƖbWf�f%��S�BGf#�FW7Bע"Gf%��R#�F�Vࠒ&VƖ�6����Gf#ӲW��BGf#�G&VƖ�6��� ��V�P��gV��V�U���f�"Gf%��R ��&VƖ�6����Gf#�gV��V�U���f�&W7V��W��BGf#�G&VƖ�6��� ��f��F�P�2V�RF�RƖ�6���f�6�����&VƖ�6�����6BvF�E4�T��G&�F��G&W6W'fU�&w2��FS�VƖ�FƖ'F��&w2��E�&Vf����$� �&VƖ�6����DT4��"G&VƖ�6���"�E4TB"G6VE�V�U�V'7B& ��bFW7B�W2�"F�&F6�U�WF�F�2#�F�Vࠗ&VƖ�6���Тf���2�ǒ7&VFRF�R�GWB�b�BG'�'V��F�E�'��V�����f���F�VB����W3�F��bFW7B�W2�"F��F�VB#�F�Vࠒ�bFW7Bע"F��F���&F�"#�F�Vࠒ'&V���f����GWC��GWE�&�F�"���GWF��֐��2&W�6R�V�7F�VBƖ'F��Ɩ'&&�W2v�F�F�R��F�VB�W0���vFWV�V����'3Р�f�FWƖ"��FFWV�V����'3�F�66RFFWƖ"�ࠒ������gV��6V��"FFWƖ" ������gV��6V���W7V����gV��W6�fU��7&�B"FFWƖ" ���Wf�Ɩ&F�#�E4TB��w2�Ɩ&F�#����B��rFgV��W6�fU��7&�E�W7V� ���FW7Bע"FƖ&F�""bb����gV��F�W'&�"rFFWƖ"r�2�BfƖBƖ'F��&6��fR ���gV��V��vFWV�V����'2"G����7&�C���FƖ&F�"��� �������������gV��G&����rr"FFWƖ" ���gV��W�6U��7&�B"FgV��G&����W7V� ���gV��V��vFWV�V����'2"�FgV��W�6U��7&�E�W7V� �������������gV��G&����rr"FFWƖ" ���gV��W�6U��7&�B"FgV��G&����W7V� ���gV��V��vFWV�V����'2"�FgV��W�6U��7&�E�W7V� ���������gV��V��vFWV�V����'2"FFWƖ""����W60��F�P��FWV�V����'3��vFWV�V����'0���vF���3Р��f�Ɩ"��FF���3�F�66RFƖ"�ࠒ�����gV��6V��"FƖ" ������gV��6V���W7V����Wf�Ɩ&F�#�E4TB��w2�Ɩ&F�#����B��rFƖ& ���FW7Bע"FƖ&F�""bb����gV��F�W'&�"rFƖ"r�2�BfƖBƖ'F��&6��fR ���gV��V��vF���2"G����7&�C���FƖ&F�"��� ���������gV��V��vF���2"FƖ""����W60��F�P��F���3��vF���0���vF�&Vf��3Р�f�Ɩ"��FF�&Vf��3�F�66RFƖ"�ࠒ������2�ǒ72&V�V�Bf��2F�F�R6WVF�&6��fR�f����2WfV�V�Ɩ涖�v�F�F�R�F�BƖ��B��bvP���2F�F�B�VG�Ɩ�F�R&V�V�B��V7G2F�&V7Fǒ��𠐒2F�RƖ'&'�����gV��6V��"FƖ" ������gV��6V���W7V����Wf�Ɩ&F�#�E4TB��w2�Ɩ&F�#����B��rFƖ& ���FW7Bע"FƖ&F�""bb����gV��F�W'&�"rFƖ"r�2�BfƖBƖ'F��&6��fR ���gV��V��vF�&Vf��2"G����7&�C���FƖ&F�"��� �������W60��F�P��F�&Vf��3��vF�&Vf��0��V�P���vF���3Р�f�Ɩ"��FF���3�F�66RFƖ"�ࠐ�������զץӥ�����'3�Ɩ"�������'3�vF"�Ɩ""����W60��gV��V��vF���2"F'2 ��F�P��F���3��vF���0���vF�&Vf��3Р�f�Ɩ"��FF�&Vf��3�F�66RFƖ"�ࠐ�������զץӥ�����'3�Ɩ"�������'3�vF"�Ɩ""����W60��gV��V��vF�&Vf��2"F'2 ��F�P��F�&Vf��3��vF�&Vf��0��f���E$�F�GW@��2�6RF����6�&V7B��F��f�7�wv�ࠒ2��f7B��Bv��&R�R�bvR6��W6RF��26�Rf��F&vW@��27�7FV�F�B6�B�&B��RƖ'&'�F�2���F�V�"W�V7WF&�0��2�F�B�fR�6�&VBƖ'&'�F�f&�&���WV�V��D����2'WB�BGW&��BvR6�BV6�ǒFWFW&֖�F�Bg&���V7F����2Ɩ'F��f&�&�2�6�vR�fRF��&B��RF�R�2F�v��6��@��2ƖW2�W&S�BF�R����F�B���Ff��F�BW6RF�RP��2��V7Bf��Bv�F�D�f��2�6VRF�R��6���BF�RF����2FW7G2����"�Bf�gV�FWF��ࠒFF���F����66RF��B��GWB���F�VB��GV��F���ࠒ�7�wv�����ǖW2�������֖�r�¦��ǖW2�������6Vv62�¦��ǖW2��������2�b����"&wV��v27WƖVB��6RF�RF�F�W&Rࠒ�bFW7B�"F&���"#�F�Vࠐ�gV��V�F�fU�F�"F��F���&F�"""F&���" ���FF���gV��V�F�fU�F��W7V��F����V�P���2��W'v�6Rf�&6���WW&�7F�2ࠐ�FF����&��FF����f�������W60��DT4���F�GWB%��2F�GWF���Ɩ'F��Ɩ'&'�f���2vV�&FVB'�E$�$��t�E4�tR�EdU%4���0�2�6RD��BFV�FRF��2f���2�B�2�6W76'�f�Ɩ涖�F�RƖ'&'�ࠢ2F�R��F�BvR6�F�V������GFF��p��2��2�F��2Ɩ'&'���'&'���3�FƖ'&'���2p��2F�R���F�R7FF�2&6��fR����'&'��F�E��'&'�p��2Ɩ�"f�w2F�B6��v���FWV�V����'2খ�&�FVE���%��w3�F�u��W&�FVE���%��w2p��2Ɩ'&&�W2F�BF��2�RFWV�2W��WV�V����'3�FFWV�V����'2p��2��2�FF�F���vV�Ɩ'&&�W2&��FVB'�F��2Ɩ'&'��vV���'&'���3�GvV���'2p��2fW'6������F��f�FƖ&���W'&V��7W'&V��vS�vP�&Wf�6���&Wf�6����2�2F��2��VG���F�VBƖ'&'��7F�VC���F�V@��26���vRv&�&�B�F&�ƗG�v�V�Ɩ涖�v��B��V�3�����FƖ�F�GV���2f��2F�F�V�F�&V�V��V�rFF���2p�F�&V�V�rFF�&Vf��2p��2F�&V7F��F�BF��2Ɩ'&'��VG2F�&R��F�VB�㠦Ɩ&F�#�F��F���&F�"r ���bFW7B�ǖW2�"F��F�VB��VE�VƖ��F�VࠒDT4���F�GWB%��&VƖ�6����"G&VƖ�6���� ��f���F�P�Р�2F�7����2Ɩ�6�F�BF�RƖ'F��&6��fR6�&Rf����2���%$%��D�&Vf�RF�R&�&��2��F�VB�gV�����f�r�6B"F�GWE�&�F�""bbE$�"F�GWF��"bbD��"���GWF��""F�GWF��"�rvW��BC�����W60�W��BDU��E�T44U50�Р��bFW7BƖ��"F�E��R"�FW7B&VƖ��"F�E��R#�F�V�gV���U���G��"D'Цf����2gV���U��7F�&r��V���U��7F������FFV'Vu����$�F��@�f��3Т&��6S��P�W��E�FGW3���2F��2f&�&�FV�2w&W"67&�G2�W7BF�6WBf&�&�2&F�W �2F��'V���F�V�"&�&��Ɩ'F����F��v�3��v�0��f�&p�F�66RF&r����gV��V�$�"F&r#�&��6SӢ���Ң�gV��V�$�"F&r"�����gV��V�f��2"F&r"���W60�F�P��FW7Bע"E$�bb��gV��F��V�'���7B7V6�g��$�&�&���&��'3Р�f�f����Ff��3�F�gV���&��"Ff��""""��F�#�gV���&���W7V���bFW7B��"FF�"#�F�Vࠖ��#���F� �V�P����#�F�"���F� �f��gV��6V��"Ff�� ����gV��6V���W7V��FW7BV�7F��"F�E��R"bb��#�F� ��2&V��W"��"f�&V�f��FW"�&V��6&VgV�F�f�GWƖ6FW0��bFW7B6���"F�E��R#�F�Vࠖ66R"G&��'2"�ࠒ�"F��""��������gV��V�&��'2"F��""����W60�f���2F�wBW'&��bF�Rf��F�6�BW��7B�&��v2W6VB��b�FW7B�"Ff��#���FWb�V�#�����FW7Bւ"Ff��#���FWb�V�#����FW7B�"Ff��#�F�Vࠓ��VƖbFW7B�"Ff��#�F�VࠖW��E�FGW3���6�F��P�VƖbG&��6S�F�Vࠖ6�F��P�f���&���3�f����66RF���������2�6�&ǒƖ'F��&6��fR�6�fW&�g��Bࠖ�bgV��Ɩ%�"Ff��#�F�VࠒgV���&6RFF�"������2FV�FRF�RƖ'F��Ɩ'&&�W2�7����ࠒf����FƖ'&'���3�F�gV��V�&���2"F��"����F�P��FW7B�"F�E��'&'�"bbgV��V�&���2"F��"��E��'&'� ���66RF�E��R�ࠒ6�␠�66R"FƖ'&'���2"�ࠒ�"FF��"��������FW7B�"FF��"bbgV��V�&���2"F��"�F��"����W60��FW7B�"FƖ&F�""bbgV��V�&���2"F��"���F��"����֒ ������V�7F�����bFW7B�"FƖ'&'���2#�F�Vࠒ2F�V6�6�����F�R�GV�7F�6���2ࠒgV���V7WFU��2"G�GV�7F���2"rG&��6R�W��E�FGW3�p��f�����bFW7B�"F�E��'&'�#�F�Vࠒ2F�V6�6�����F�R�E��GV�7F�6���2ࠒgV���V7WFU��2"F�E��GV�7F���2"rG&��6R�W��E�FGW3�p��f���2d����6���&V��F�F�R&W7B&V���r6�&VBƖ'&'�ࠒ����W60��f���������򐠒2�6�&ǒƖ'F����V7B�6�fW&�g��Bࠖ�bgV��Ɩ%�"Ff��#�F�Vࠠ�2&VBF�R��f����gV���&6RFF�"������2FB�2��V7BF�F�RƗ7B�f��2F�&V�fRࠒ�bFW7B�"G�5�&�V7B"bbFW7B���"G�5�&�V7B#�F�VࠒgV��V�&���2"FF�"��5�&�V7B ��f����2FB���2��V7BF�F�RƗ7B�f��2F�&V�fRࠒ�bFW7B�"F���5�&�V7B"bbFW7B���"F���5�&�V7B#�F�VࠒgV��V�&���2"FF�"����5�&�V7B ��f���f������������bFW7B6���"F�E��R#�F�Vࠒ�W�V�������66RFf���ࠒ���R���gV��G&���rrr��Rr"Ff�� ��f���gV��G&����W7V���gV��G&���rrr��Rr"F�� ���W�V���gV��G&����W7V���2Ff��v�F���R�2�VG�&VV�FFVBF�&���2���2FBFf��v�F��B��P��gV��V�&���2"Ff�� ������W60��2F�FW7BF�6VR�bF��2�2Ɩ'F��&�&����bgV��Gw&W%�"Ff��#�F�Vࠒ�bgV��Gw&W%��V7WF&��"Ff��#�F�VࠒgV��Gw&W%�7&�F��"Ff�� ��&VƖ�6���Р�gV���&6RFgV��Gw&W%�7&�F���W7V���gV��V�&���2"FgV��Gw&W%�7&�F���W7V� ��V�P��&VƖ�6���Р�gV���&6RFF�"��W�V����f����2�FRF��7F��6�F����R�b�Bv2��Ff����v������22F�2F�RfW'6���Ff��F�Bv2FFVB���G&���0��gV��V�&���2"F��"���F��"��������W�B ���bFW7B�W2�"Ff7E�7F�"bbFW7B�"G&VƖ�6���#�F�VࠒgV��V�&���2"F��"�B��� ��f����bFW7B%�F�W�V��"�%�F��#�F�VࠒgV��V�&���2"F��"�B��W�V��� ��f���f���f������W60�gV�����f�"E$�G&���2"vW��E�FGW3�p�F�P��2G'�F�&V�fRF�RF��F�"w2��F�RF�&V7F��W2v�W&RvRFV�FVBf��0�f�F�"��G&��'3�F��bFW7B�"FF�"#�F�VࠖgV�����f�'&��"FF�"�FWb�V�#� �f��F�P��W��BFW��E�FGW0�Р��bFW7BV�7F��"F�E��R"�FW7B6���"F�E��R#�F�V�gV���U��7F�G��"D'Цf���FW7Bע"F�E��R"bb���V��vV�&�5���gV��F��V�'���7B7V6�g��DR �Р�FW7Bע"FW�V5��"bb��gV��F��V�&��ƖB�W&F���FRrF�E��Rr ���bFW7B�"FW�V5��#�F�V�Wf�W�V2"FW�V5�� �W��BDU��E���$P�f���W��BFW��E�FGW0���2F�RDw2&V�r&RFVf��B7V6�F�BvR�fW"vWB���6�GVF���2v�W&RvRF�6&�&�����2�Ɩ'&&�W2�v�fV�6�fƖ7F���26��W2�vRv�f�7FF�2Ɩ'&'��F�B�2F�R�7B�F&���26��RvR6�BFV�v�WF�W"6�&VBƖ'&&�W2vW&RF�6&�B&V6W6P�2F�RW6W"6�VBf�F�B�&V6W6RF�R�Ff��F�6�B7W�@�2F�V�F��2�2'F�7V�&ǒ���F�����&V6W6RvRF�w@�27W�B�f��&��7FF�2�6�&VBƖ'&&�W2V�&�BBF�R6��2F���F�B�Ff��6�vRFVfV�F�6�&VB���6�f�wW&F����bF�6&���&VBFr�2v�fV�vRv�f�&6�F�7FF�2����26�f�wW&F���'WBvRv��fW"v�g&�7FF�2���F�6�&VB���ࠢ2222$Tt��Ĕ%D��Dr4�d�s�F�6&���&V@�'V����'F��Ɩ'3��V������'3זW0�2222T�Ĕ%D��Dr4�d�s�F�6&���&V@��2222$Tt��Ĕ%D��Dr4�d�s�F�6&��FF�0�'V������'3�66RF'V����'F��Ɩ'2���W2�V6�������V6���W3��W66 �2222T�Ĕ%D��Dr4�d�s�F�6&��FF�0��2�6�f&�&�3��2�FS�6�V��7&�@�26�֖�V�F��� �2V��￿