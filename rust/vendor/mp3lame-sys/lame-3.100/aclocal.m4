# generated automatically by aclocal 1.15.1 -*- Autoconf -*-

# Copyright (C) 1996-2017 Free Software Foundation, Inc.

# This file is free software; the Free Software Foundation
# gives unlimited permission to copy and/or distribute it,
# with or without modifications, as long as this notice is preserved.

# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY, to the extent permitted by law; without
# even the implied warranty of MERCHANTABILITY or FITNESS FOR A
# PARTICULAR PURPOSE.

m4_ifndef([AC_CONFIG_MACRO_DIRS], [m4_defun([_AM_CONFIG_MACRO_DIRS], [])m4_defun([AC_CONFIG_MACRO_DIRS], [_AM_CONFIG_MACRO_DIRS($@)])])
m4_ifndef([AC_AUTOCONF_VERSION],
  [m4_copy([m4_PACKAGE_VERSION], [AC_AUTOCONF_VERSION])])dnl
m4_if(m4_defn([AC_AUTOCONF_VERSION]), [2.69],,
[m4_warning([this file was generated for autoconf 2.69.
You have another version of autoconf.  It may work, but is not guaranteed to.
If you have problems, you may need to regenerate the build system entirely.
To do so, use the procedure documented by the package, typically 'autoreconf'.])])

# iconv.m4 serial 19 (gettext-0.18.2)
dnl Copyright (C) 2000-2002, 2007-2014, 2016 Free Software Foundation, Inc.
dnl This file is free software; the Free Software Foundation
dnl gives unlimited permission to copy and/or distribute it,
dnl with or without modifications, as long as this notice is preserved.

dnl From Bruno Haible.

AC_DEFUN([AM_ICONV_LINKFLAGS_BODY],
[
  dnl Prerequisites of AC_LIB_LINKFLAGS_BODY.
  AC_REQUIRE([AC_LIB_PREPARE_PREFIX])
  AC_REQUIRE([AC_LIB_RPATH])

  dnl Search for libiconv and define LIBICONV, LTLIBICONV and INCICONV
  dnl accordingly.
  AC_LIB_LINKFLAGS_BODY([iconv])
])

AC_DEFUN([AM_ICONV_LINK],
[
  dnl Some systems have iconv in libc, some have it in libiconv (OSF/1 and
  dnl those with the standalone portable GNU libiconv installed).
  AC_REQUIRE([AC_CANONICAL_HOST]) dnl for cross-compiles

  dnl Search for libiconv and define LIBICONV, LTLIBICONV and INCICONV
  dnl accordingly.
  AC_REQUIRE([AM_ICONV_LINKFLAGS_BODY])

  dnl Add $INCICONV to CPPFLAGS before performing the following checks,
  dnl because if the user has installed libiconv and not disabled its use
  dnl via --without-libiconv-prefix, he wants to use it. The first
  dnl AC_LINK_IFELSE will then fail, the second AC_LINK_IFELSE will succeed.
  am_save_CPPFLAGS="$CPPFLAGS"
  AC_LIB_APPENDTOVAR([CPPFLAGS], [$INCICONV])

  AC_CACHE_CHECK([for iconv], [am_cv_func_iconv], [
    am_cv_func_iconv="no, consider installing GNU libiconv"
    am_cv_lib_iconv=no
    AC_LINK_IFELSE(
      [AC_LANG_PROGRAM(
         [[
#include <stdlib.h>
#include <iconv.h>
         ]],
         [[iconv_t cd = iconv_open("","");
           iconv(cd,NULL,NULL,NULL,NULL);
           iconv_close(cd);]])],
      [am_cv_func_iconv=yes])
    if test "$am_cv_func_iconv" != yes; then
      am_save_LIBS="$LIBS"
      LIBS="$LIBS $LIBICONV"
      AC_LINK_IFELSE(
        [AC_LANG_PROGRAM(
           [[
#include <stdlib.h>
#include <iconv.h>
           ]],
           [[iconv_t cd = iconv_open("","");
             iconv(cd,NULL,NULL,NULL,NULL);
             iconv_close(cd);]])],
        [am_cv_lib_iconv=yes]
        [am_cv_func_iconv=yes])
      LIBS="$am_save_LIBS"
    fi
  ])
  if test "$am_cv_func_iconv" = yes; then
    AC_CACHE_CHECK([for working iconv], [am_cv_func_iconv_works], [
      dnl This tests against bugs in AIX 5.1, AIX 6.1..7.1, HP-UX 11.11,
      dnl Solaris 10.
      am_save_LIBS="$LIBS"
      if test $am_cv_lib_iconv = yes; then
        LIBS="$LIBS $LIBICONV"
      fi
      am_cv_func_iconv_works=no
      for ac_iconv_const in '' 'const'; do
        AC_RUN_IFELSE(
          [AC_LANG_PROGRAM(
             [[
#include <iconv.h>
#include <string.h>

#ifndef ICONV_CONST
# define ICONV_CONST $ac_iconv_const
#endif
             ]],
             [[int result = 0;
  /* Test against AIX 5.1 bug: Failures are not distinguishable from successful
     returns.  */
  {
    iconv_t cd_utf8_to_88591 = iconv_open ("ISO8859-1", "UTF-8");
    if (cd_utf8_to_88591 != (iconv_t)(-1))
      {
        static ICONV_CONST char input[] = "\342\202\254"; /* EURO SIGN */
        char buf[10];
        ICONV_CONST char *inptr = input;
        size_t inbytesleft = strlen (input);
        char *outptr = buf;
        size_t outbytesleft = sizeof (buf);
        size_t res = iconv (cd_utf8_to_88591,
                            &inptr, &inbytesleft,
                            &outptr, &outbytesleft);
        if (res == 0)
          result |= 1;
        iconv_close (cd_utf8_to_88591);
      }
  }
  /* Test against Solaris 10 bug: Failures are not distinguishable from
     successful returns.  */
  {
    iconv_t cd_ascii_to_88591 = iconv_open ("ISO8859-1", "646");
    if (cd_ascii_to_88591 != (iconv_t)(-1))
      {
        static ICONV_CONST char input[] = "\263";
        char buf[10];
        ICONV_CONST char *inptr = input;
        size_t inbytesleft = strlen (input);
        char *outptr = buf;
        size_t outbytesleft = sizeof (buf);
        size_t res = iconv (cd_ascii_to_88591,
                            &inptr, &inbytesleft,
                            &outptr, &outbytesleft);
        if (res == 0)
          result |= 2;
        iconv_close (cd_ascii_to_88591);
      }
  }
  /* Test against AIX 6.1..7.1 bug: Buffer overrun.  */
  {
    iconv_t cd_88591_to_utf8 = iconv_open ("UTF-8", "ISO-8859-1");
    if (cd_88591_to_utf8 != (iconv_t)(-1))
      {
        static ICONV_CONST char input[] = "\304";
        static char buf[2] = { (char)0xDE, (char)0xAD };
        ICONV_CONST char *inptr = input;
        size_t inbytesleft = 1;
        char *outptr = buf;
        size_t outbytesleft = 1;
        size_t res = iconv (cd_88591_to_utf8,
                            &inptr, &inbytesleft,
                            &outptr, &outbytesleft);
        if (res != (size_t)(-1) || outptr - buf > 1 || buf[1] != (char)0xAD)
          result |= 4;
        iconv_close (cd_88591_to_utf8);
      }
  }
#if 0 /* This bug could be worked around by the caller.  */
  /* Test against HP-UX 11.11 bug: Positive return value instead of 0.  */
  {
    iconv_t cd_88591_to_utf8 = iconv_open ("utf8", "iso88591");
    if (cd_88591_to_utf8 != (iconv_t)(-1))
      {
        static ICONV_CONST char input[] = "\304rger mit b\366sen B\374bchen ohne Augenma\337";
        char buf[50];
        ICONV_CONST char *inptr = input;
        size_t inbytesleft = strlen (input);
        char *outptr = buf;
        size_t outbytesleft = sizeof (buf);
        size_t res = iconv (cd_88591_to_utf8,
                            &inptr, &inbytesleft,
                            &outptr, &outbytesleft);
        if ((int)res > 0)
          result |= 8;
        iconv_close (cd_88591_to_utf8);
      }
  }
#endif
  /* Test against HP-UX 11.11 bug: No converter from EUC-JP to UTF-8 is
     provided.  */
  if (/* Try standardized names.  */
      iconv_open ("UTF-8", "EUC-JP") == (iconv_t)(-1)
      /* Try IRIX, OSF/1 names.  */
      && iconv_open ("UTF-8", "eucJP") == (iconv_t)(-1)
      /* Try AIX names.  */
      && iconv_open ("UTF-8", "IBM-eucJP") == (iconv_t)(-1)
      /* Try HP-UX names.  */
      && iconv_open ("utf8", "eucJP") == (iconv_t)(-1))
    result |= 16;
  return result;
]])],
          [am_cv_func_iconv_works=yes], ,
          [case "$host_os" in
             aix* | hpux*) am_cv_func_iconv_works="guessing no" ;;
             *)            am_cv_func_iconv_works="guessing yes" ;;
           esac])
        test "$am_cv_func_iconv_works" = no || break
      done
      LIBS="$am_save_LIBS"
    ])
    case "$am_cv_func_iconv_works" in
      *no) am_func_iconv=no am_cv_lib_iconv=no ;;
      *)   am_func_iconv=yes ;;
    esac
  else
    am_func_iconv=no am_cv_lib_iconv=no
  fi
  if test "$am_func_iconv" = yes; then
    AC_DEFINE([HAVE_ICONV], [1],
      [Define if you have the iconv() function and it works.])
  fi
  if test "$am_cv_lib_iconv" = yes; then
    AC_MSG_CHECKING([how to link with libiconv])
    AC_MSG_RESULT([$LIBICONV])
  else
    dnl If $LIBICONV didn't lead to a usable library, we don't need $INCICONV
    dnl either.
    CPPFLAGS="$am_save_CPPFLAGS"
    LIBICONV=
    LTLIBICONV=
  fi
  AC_SUBST([LIBICONV])
  AC_SUBST([LTLIBICONV])
])

dnl Define AM_ICONV using AC_DEFUN_ONCE for Autoconf >= 2.64, in order to
dnl avoid warnings like
dnl "warning: AC_REQUIRE: `AM_ICONV' was expanded before it was required".
dnl This is tricky because of the way 'aclocal' is implemented:
dnl - It requires defining an auxiliary macro whose name ends in AC_DEFUN.
dnl   Otherwise aclocal's initial scan pass would miss the macro definition.
dnl - It requires a line break inside the AC_DEFUN_ONCE and AC_DEFUN expansions.
dnl   Otherwise aclocal would emit many "Use of uninitialized value $1"
dnl   warnings.
m4_define([gl_iconv_AC_DEFUN],
  m4_version_prereq([2.64],
    [[AC_DEFUN_ONCE(
        [$1], [$2])]],
    [m4_ifdef([gl_00GNULIB],
       [[AC_DEFUN_ONCE(
           [$1], [$2])]],
       [[AC_DEFUN(
           [$1], [$2])]])]))
gl_iconv_AC_DEFUN([AM_ICONV],
[
  AM_ICONV_LINK
  if test "$am_cv_func_iconv" = yes; then
    AC_MSG_CHECKING([for iconv declaration])
    AC_CACHE_VAL([am_cv_proto_iconv], [
      AC_COMPILE_IFELSE(
        [AC_LANG_PROGRAM(
           [[
#include <stdlib.h>
#include <iconv.h>
extern
#ifdef __cplusplus
"C"
#endif
#if defined(__STDC__) || defined(_MSC_VER) || defined(__cplusplus)
size_t iconv (iconv_t cd, char * *inbuf, size_t *inbytesleft, char * *outbuf, size_t *outbytesleft);
#else
size_t iconv();
#endif
           ]],
           [[]])],
        [am_cv_proto_iconv_arg1=""],
        [am_cv_proto_iconv_arg1="const"])
      am_cv_proto_iconv="extern size_t iconv (iconv_t cd, $am_cv_proto_iconv_arg1 char * *inbuf, size_t *inbytesleft, char * *outbuf, size_t *outbytesleft);"])
    am_cv_proto_iconv=`echo "[$]am_cv_proto_iconv" | tr -s ' ' | sed -e 's/( /(/'`
    AC_MSG_RESULT([
         $am_cv_proto_iconv])
    AC_DEFINE_UNQUOTED([ICONV_CONST], [$am_cv_proto_iconv_arg1],
      [Define as const if the declaration of iconv() needs const.])
    dnl Also substitute ICONV_CONST in the gnulib generated <iconv.h>.
    m4_ifdef([gl_ICONV_H_DEFAULTS],
      [AC_REQUIRE([gl_ICONV_H_DEFAULTS])
       if test -n "$am_cv_proto_iconv_arg1"; then
         ICONV_CONST="const"
       fi
      ])
  fi
])

# lib-ld.m4 serial 6
dnl Copyright (C) 1996-2003, 2009-2016 Free Software Foundation, Inc.
dnl This file is free software; the Free Software Foundation
dnl gives unlimited permission to copy and/or distribute it,
dnl with or without modifications, as long as this notice is preserved.

dnl Subroutines of libtool.m4,
dnl with replacements s/_*LT_PATH/AC_LIB_PROG/ and s/lt_/acl_/ to avoid
dnl collision with libtool.m4.

dnl From libtool-2.4. Sets the variable with_gnu_ld to yes or no.
AC_DEFUN([AC_LIB_PROG_LD_GNU],
[AC_CACHE_CHECK([if the linker ($LD) is GNU ld], [acl_cv_prog_gnu_ld],
[# I'd rather use --version here, but apparently some GNU lds only accept -v.
case `$LD -v 2>&1 </dev/null` in
*GNU* | *'with BFD'*)
  acl_cv_prog_gnu_ld=yes
  ;;
*)
  acl_cv_prog_gnu_ld=no
  ;;
esac])
with_gnu_ld=$acl_cv_prog_gnu_ld
])

dnl From libtool-2.4. Sets the variable LD.
AC_DEFUN([AC_LIB_PROG_LD],
[AC_REQUIRE([AC_PROG_CC])dnl
AC_REQUIRE([AC_CANONICAL_HOST])dnl

AC_ARG_WITH([gnu-ld],
    [AS_HELP_STRING([--with-gnu-ld],
        [assume the C compiler uses GNU ld [default=no]])],
    [test "$withval" = no || with_gnu_ld=yes],
    [with_gnu_ld=no])dnl

# Prepare PATH_SEPARATOR.
# The user is always right.
if test "${PATH_SEPARATOR+set}" != set; then
  # Determine PATH_SEPARATOR by trying to find /bin/sh in a PATH which
  # contains only /bin. Note that ksh looks also at the FPATH variable,
  # so we have to set that as well for the test.
  PATH_SEPARATOR=:
  (PATH='/bin;/bin'; FPATH=$PATH; sh -c :) >/dev/null 2>&1 \
    && { (PATH='/bin:/bin'; FPATH=$PATH; sh -c :) >/dev/null 2>&1 \
           || PATH_SEPARATOR=';'
       }
fi

ac_prog=ld
if test "$GCC" = yes; then
  # Check if gcc -print-prog-name=ld gives a path.
  AC_MSG_CHECKING([for ld used by $CC])
  case $host in
  *-*-mingw*)
    # gcc leaves a trailing carriage return which upsets mingw
    ac_prog=`($CC -print-prog-name=ld) 2>&5 | tr -d '\015'` ;;
  *)
    ac_prog=`($CC -print-prog-name=ld) 2>&5` ;;
  esac
  case $ac_prog in
    # Accept absolute paths.
    [[\\/]]* | ?:[[\\/]]*)
      re_direlt='/[[^/]][[^/]]*/\.\./'
      # Canonicalize the pathname of ld
      ac_prog=`echo "$ac_prog"| sed 's%\\\\%/%g'`
      while echo "$ac_prog" | grep "$re_direlt" > /dev/null 2>&1; do
        ac_prog=`echo $ac_prog| sed "s%$re_direlt%/%"`
      done
      test -z "$LD" && LD="$ac_prog"
      ;;
  "")
    # If it fails, then pretend we aren't using GCC.
    ac_prog=ld
    ;;
  *)
    # If it is relative, then search for the first ld in PATH.
    with_gnu_ld=unknown
    ;;
  esac
elif test "$with_gnu_ld" = yes; then
  AC_MSG_CHECKING([for GNU ld])
else
  AC_MSG_CHECKING([for non-GNU ld])
fi
AC_CACHE_VAL([acl_cv_path_LD],
[if test -z "$LD"; then
  acl_save_ifs="$IFS"; IFS=$PATH_SEPARATOR
  for ac_dir in $PATH; do
    IFS="$acl_save_ifs"
    test -z "$ac_dir" && ac_dir=.
    if test -f "$ac_dir/$ac_prog" || test -f "$ac_dir/$ac_prog$ac_exeext"; then
      acl_cv_path_LD="$ac_dir/$ac_prog"
      # Check to see if the program is GNU ld.  I'd rather use --version,
      # but apparently some variants of GNU ld only accept -v.
      # Break only if it was the GNU/non-GNU ld that we prefer.
      case `"$acl_cv_path_LD" -v 2>&1 </dev/null` in
      *GNU* | *'with BFD'*)
        test "$with_gnu_ld" != no && break
        ;;
      *)
        test "$with_gnu_ld" != yes && break
        ;;
      esac
    fi
  done
  IFS="$acl_save_ifs"
else
  acl_cv_path_LD="$LD" # Let the user override the test with a path.
fi])
LD="$acl_cv_path_LD"
if test -n "$LD"; then
  AC_MSG_RESULT([$LD])
else
  AC_MSG_RESULT([no])
fi
test -z "$LD" && AC_MSG_ERROR([no acceptable ld found in \$PATH])
AC_LIB_PROG_LD_GNU
])

# lib-link.m4 serial 26 (gettext-0.18.2)
dnl Copyright (C) 2001-2016 Free Software Foundation, Inc.
dnl This file is free software; the Free Software Foundation
dnl gives unlimited permission to copy and/or distribute it,
dnl with or without modifications, as long as this notice is preserved.

dnl From Bruno Haible.

AC_PREREQ([2.54])

dnl AC_LIB_LINKFLAGS(name [, dependencies]) searches for libname and
dnl the libraries corresponding to explicit and implicit dependencies.
dnl Sets and AC_SUBSTs the LIB${NAME} and LTLIB${NAME} variables and
dnl augments the CPPFLAGS variable.
dnl Sets and AC_SUBSTs the LIB${NAME}_PREFIX variable to nonempty if libname
dnl was found in ${LIB${NAME}_PREFIX}/$acl_libdirstem.
AC_DEFUN([AC_LIB_LINKFLAGS],
[
  AC_REQUIRE([AC_LIB_PREPARE_PREFIX])
  AC_REQUIRE([AC_LIB_RPATH])
  pushdef([Name],[m4_translit([$1],[./+-], [____])])
  pushdef([NAME],[m4_translit([$1],[abcdefghijklmnopqrstuvwxyz./+-],
                                   [ABCDEFGHIJKLMNOPQRSTUVWXYZ____])])
  AC_CACHE_CHECK([how to link with lib[]$1], [ac_cv_lib[]Name[]_libs], [
    AC_LIB_LINKFLAGS_BODY([$1], [$2])
    ac_cv_lib[]Name[]_libs="$LIB[]NAME"
    ac_cv_lib[]Name[]_ltlibs="$LTLIB[]NAME"
    ac_cv_lib[]Name[]_cppflags="$INC[]NAME"
    ac_cv_lib[]Name[]_prefix="$LIB[]NAME[]_PREFIX"
  ])
  LIB[]NAME="$ac_cv_lib[]Name[]_libs"
  LTLIB[]NAME="$ac_cv_lib[]Name[]_ltlibs"
  INC[]NAME="$ac_cv_lib[]Name[]_cppflags"
  LIB[]NAME[]_PREFIX="$ac_cv_lib[]Name[]_prefix"
  AC_LIB_APPENDTOVAR([CPPFLAGS], [$INC]NAME)
  AC_SUBST([LIB]NAME)
  AC_SUBST([LTLIB]NAME)
  AC_SUBST([LIB]NAME[_PREFIX])
  dnl Also set HAVE_LIB[]NAME so that AC_LIB_HAVE_LINKFLAGS can reuse the
  dnl results of this search when this library appears as a dependency.
  HAVE_LIB[]NAME=yes
  popdef([NAME])
  popdef([Name])
])

dnl AC_LIB_HAVE_LINKFLAGS(name, dependencies, includes, testcode, [missing-message])
dnl searches for libname and the libraries corresponding to explicit and
dnl implicit dependencies, together with the specified include files and
dnl the ability to compile and link the specified testcode. The missing-message
dnl defaults to 'no' and may contain additional hints for the user.
dnl If found, it sets and AC_SUBSTs HAVE_LIB${NAME}=yes and the LIB${NAME}
dnl and LTLIB${NAME} variables and augments the CPPFLAGS variable, and
dnl #defines HAVE_LIB${NAME} to 1. Otherwise, it sets and AC_SUBSTs
dnl HAVE_LIB${NAME}=no and LIB${NAME} and LTLIB${NAME} to empty.
dnl Sets and AC_SUBSTs the LIB${NAME}_PREFIX variable to nonempty if libname
dnl was found in ${LIB${NAME}_PREFIX}/$acl_libdirstem.
AC_DEFUN([AC_LIB_HAVE_LINKFLAGS],
[
  AC_REQUIRE([AC_LIB_PREPARE_PREFIX])
  AC_REQUIRE([AC_LIB_RPATH])
  pushdef([Name],[m4_translit([$1],[./+-], [____])])
  pushdef([NAME],[m4_translit([$1],[abcdefghijklmnopqrstuvwxyz./+-],
                                   [ABCDEFGHIJKLMNOPQRSTUVWXYZ____])])

  dnl Search for lib[]Name and define LIB[]NAME, LTLIB[]NAME and INC[]NAME
  dnl accordingly.
  AC_LIB_LINKFLAGS_BODY([$1], [$2])

  dnl Add $INC[]NAME to CPPFLAGS before performing the following checks,
  dnl because if the user has installed lib[]Name and not disabled its use
  dnl via --without-lib[]Name-prefix, he wants to use it.
  ac_save_CPPFLAGS="$CPPFLAGS"
  AC_LIB_APPENDTOVAR([CPPFLAGS], [$INC]NAME)

  AC_CACHE_CHECK([for lib[]$1], [ac_cv_lib[]Name], [
    ac_save_LIBS="$LIBS"
    dnl If $LIB[]NAME contains some -l options, add it to the end of LIBS,
    dnl because these -l options might require -L options that are present in
    dnl LIBS. -l options benefit only from the -L options listed before it.
    dnl Otherwise, add it to the front of LIBS, because it may be a static
    dnl library that depends on another static library that is present in LIBS.
    dnl Static libraries benefit only from the static libraries listed after
    dnl it.
    case " $LIB[]NAME" in
      *" -l"*) LIBS="$LIBS $LIB[]NAME" ;;
      *)       LIBS="$LIB[]NAME $LIBS" ;;
    esac
    AC_LINK_IFELSE(
      [AC_LANG_PROGRAM([[$3]], [[$4]])],
      [ac_cv_lib[]Name=yes],
      [ac_cv_lib[]Name='m4_if([$5], [], [no], [[$5]])'])
    LIBS="$ac_save_LIBS"
  ])
  if test "$ac_cv_lib[]Name" = yes; then
    HAVE_LIB[]NAME=yes
    AC_DEFINE([HAVE_LIB]NAME, 1, [Define if you have the lib][$1 library.])
    AC_MSG_CHECKING([how to link with lib[]$1])
    AC_MSG_RESULT([$LIB[]NAME])
  else
    HAVE_LIB[]NAME=no
    dnl If $LIB[]NAME didn't lead to a usable library, we don't need
    dnl $INC[]NAME either.
    CPPFLAGS="$ac_save_CPPFLAGS"
    LIB[]NAME=
    LTLIB[]NAME=
    LIB[]NAME[]_PREFIX=
  fi
  AC_SUBST([HAVE_LIB]NAME)
  AC_SUBST([LIB]NAME)
  AC_SUBST([LTLIB]NAME)
  AC_SUBST([LIB]NAME[_PREFIX])
  popdef([NAME])
  popdef([Name])
])

dnl Determine the platform dependent parameters needed to use rpath:
dnl   acl_libext,
dnl   acl_shlibext,
dnl   acl_libname_spec,
dnl   acl_library_names_spec,
dnl   acl_hardcode_libdir_flag_spec,
dnl   acl_hardcode_libdir_separator,
dnl   acl_hardcode_direct,
dnl   acl_hardcode_minus_L.
AC_DEFUN([AC_LIB_RPATH],
[
  dnl Tell automake >= 1.10 to complain if config.rpath is missing.
  m4_ifdef([AC_REQUIRE_AUX_FILE], [AC_REQUIRE_AUX_FILE([config.rpath])])
  AC_REQUIRE([AC_PROG_CC])                dnl we use $CC, $GCC, $LDFLAGS
  AC_REQUIRE([AC_LIB_PROG_LD])            dnl we use $LD, $with_gnu_ld
  AC_REQUIRE([AC_CANONICAL_HOST])         dnl we use $host
  AC_REQUIRE([AC_CONFIG_AUX_DIR_DEFAULT]) dnl we use $ac_aux_dir
  AC_CACHE_CHECK([for shared library run path origin], [acl_cv_rpath], [
    CC="$CC" GCC="$GCC" LDFLAGS="$LDFLAGS" LD="$LD" with_gnu_ld="$with_gnu_ld" \
    ${CONFIG_SHELL-/bin/sh} "$ac_aux_dir/config.rpath" "$host" > conftest.sh
    . ./conftest.sh
    rm -f ./conftest.sh
    acl_cv_rpath=done
  ])
  wl="$acl_cv_wl"
  acl_libext="$acl_cv_libext"
  acl_shlibext="$acl_cv_shlibext"
  acl_libname_spec="$acl_cv_libname_spec"
  acl_library_names_spec="$acl_cv_library_names_spec"
  acl_hardcode_libdir_flag_spec="$acl_cv_hardcode_libdir_flag_spec"
  acl_hardcode_libdir_separator="$acl_cv_hardcode_libdir_separator"
  acl_hardcode_direct="$acl_cv_hardcode_direct"
  acl_hardcode_minus_L="$acl_cv_hardcode_minus_L"
  dnl Determine whether the user wants rpath handling at all.
  AC_ARG_ENABLE([rpath],
    [  --disable-rpath         do not hardcode runtime library paths],
    :, enable_rpath=yes)
])

dnl AC_LIB_FROMPACKAGE(name, package)
dnl declares that libname comes from the given package. The configure file
dnl will then not have a --with-libname-prefix option but a
dnl --with-package-prefix option. Several libraries can come from the same
dnl package. This declaration must occur before an AC_LIB_LINKFLAGS or similar
dnl macro call that searches for libname.
AC_DEFUN([AC_LIB_FROMPACKAGE],
[
  pushdef([NAME],[m4_translit([$1],[abcdefghijklmnopqrstuvwxyz./+-],
                                   [ABCDEFGHIJKLMNOPQRSTUVWXYZ____])])
  define([acl_frompackage_]NAME, [$2])
  popdef([NAME])
  pushdef([PACK],[$2])
  pushdef([PACKUP],[m4_translit(PACK,[abcdefghijklmnopqrstuvwxyz./+-],
                                     [ABCDEFGHIJKLMNOPQRSTUVWXYZ____])])
  define([acl_libsinpackage_]PACKUP,
    m4_ifdef([acl_libsinpackage_]PACKUP, [m4_defn([acl_libsinpackage_]PACKUP)[, ]],)[lib$1])
  popdef([PACKUP])
  popdef([PACK])
])

dnl AC_LIB_LINKFLAGS_BODY(name [, dependencies]) searches for libname and
dnl the libraries corresponding to explicit and implicit dependencies.
dnl Sets the LIB${NAME}, LTLIB${NAME} and INC${NAME} variables.
dnl Also, sets the LIB${NAME}_PREFIX variable to nonempty if libname was found
dnl in ${LIB${NAME}_PREFIX}/$acl_libdirstem.
AC_DEFUN([AC_LIB_LINKFLAGS_BODY],
[
  AC_REQUIRE([AC_LIB_PREPARE_MULTILIB])
  pushdef([NAME],[m4_translit([$1],[abcdefghijklmnopqrstuvwxyz./+-],
                                   [ABCDEFGHIJKLMNOPQRSTUVWXYZ____])])
  pushdef([PACK],[m4_ifdef([acl_frompackage_]NAME, [acl_frompackage_]NAME, lib[$1])])
  pushdef([PACKUP],[m4_translit(PACK,[abcdefghijklmnopqrstuvwxyz./+-],
                                     [ABCDEFGHIJKLMNOPQRSTUVWXYZ____])])
  pushdef([PACKLIBS],[m4_ifdef([acl_frompackage_]NAME, [acl_libsinpackage_]PACKUP, lib[$1])])
  dnl Autoconf >= 2.61 supports dots in --with options.
  pushdef([P_A_C_K],[m4_if(m4_version_compare(m4_defn([m4_PACKAGE_VERSION]),[2.61]),[-1],[m4_translit(PACK,[.],[_])],PACK)])
  dnl By default, look in $includedir and $libdi￿���￾�z{���q�^￿��vRv�F�&R&�F���RF�B77V�F�����"��Vf���2&V6�W2�6�W6R�vw&W76�fR&�RF�6�V6�F�BF�RW6vRvRv��0�27GV��7W�FVB&��F�Rv��"F��66WF&�FVw&VR�6VRWF��R'Vr3�#��F���R��77VR�&Rf�6�&��6W6RF�R'V���6�f�wW&RF�&R&�FV@�2'�FVfV��bF�Rw&�&�&���W6RF�6�B�F6��"W�V7FF��3�F�P�2W6W"6�7F���W'&�FRF��2F��v�খb&��bb&��"bb&��c�F�V���V�P�6B�"�tT�p��2����"w&�&�&�6VV�V�&�F�'V�v�F��Bf���W&�27V6�f�V@��F�R6���Ɩ��WfV�v�V�F�Rr�r�F���2&W6V��F��2�26�G&'��F�F�R&V�f��"��7B&�&�&��BF�W&R���B6�f�֖�v�F��F�RW6������7F�&C�ƇGG��W7F��&�'Vw2�WB��Wr����C#ࠥ�6RFV�'Vr�WF��Tv��&r&�B��"7�7FV����F��F�Rf�P����"ED���W'&��6�&ǒ�GWB&Vf�RF��2�76vR�F��0�6��V�W2��&�RgWGW&RWF��RfW'6��2ࠤT���bFW7B�"D44UE�dU$����$�$���'�W2#�F�V�V6��t6�f�wW&F��v��&�VVB���6��R���fR6WBF�Rr� �V6��t44UE�dU$����$�$�f&�&�F�'�W2"r� �V6��� �V�P�6B�"�tT�p�&�F��F�R6�f�wW&F��&�W72�F�V�W&R��F�R�F�6R�F�R�77VRࠥ��6�F���B���F�t�6�WWF��F�vWB�w&������F���F�B&V�fW2&�W&Ǔ�ƇGG��wwr���&r��Gv&R��WWF���ࠤ�b��v�F�6��FRF�R6�f�wW&F��&�W72W6����"&���F�0�w&����W��BF�RV��&���f&�&�44UE�dU$����$�$ЧF�'�W2"��&R�V�6�f�wW&RࠤT��5�4u�%$�����"w&�&�&��2&B�6�'����f��f��F�F�RG&�Ɩ��vƖ���F��2�7&�2FVf�����2FVƖ&W&FR�f��F�&6�v&B6�F�&�ƗG��F���G&�Ɩ�vF�r�G��6���0�F�gFW"F�R����UD��R���F���6VRWF��R'Vr3c�C����F�������u�5����%��TU�BrV&ǒF��&��G2W�����F��@�F�FBF�R6�F�F���&�v�B�W&R�2�5����%��TU�B��&RgW'F�W �F����B'�WF��b�'V���6�V�6�F�F���7FFV���E�Vf�����5����%��TU�E����Vfⅵ�5����%��TU�Eҕ���&��FR����4���%��TU�EҕҐ��2v�V�6�f�r�FGW2vV�&FW2�VFW"�vR�7BWFFRF�R7F�ւf���F��2f��&W6�FW2��F�R6�F�&V7F��2F�R6�f�r�VFW �2F�B�2vV�&FVB�F�R7F�f��2&R��W&VBF��fRF�ffW&V���2ࠢ2WF��b6�2�5��4�d�u�DU%���v�V�FVf��B���F�P�2��v�W&R6�f�r�FGW27&VFW2F�R�VFW'2�6�vR6�vV�&FP�2�"7F�f��2F�W&R�5�TeTⅵ�5��4�d�u�DU%�����26�WFRCw2��W���F6�f�u�FW'2��&s����7F������f����VFW"��F6�f�u�FW'2��F�66RE���VFW"��E��&r�E��&s����'&V���������7F�����W�"E��7F��������W60�F�P�V6��'F��7F�f�E��&r"�5��$����"E��&r%Җ�F�օ����7F����Ґ��26��&�v�B�2�#�rg&VR6�Gv&Rf��F�������2F��2f���2g&VR6�Gv&S�F�Rg&VR6�Gv&Rf��F���2v�fW2V��֗FVBW&֗76��F�6����"F�7G&�'WFR�B��2v�F��v�F��B�F�f�6F��2�2��2F��2�F�6R�2&W6W'fVBࠢ2�$��5D����2����������2FVf��F��F����5�TeTⅴ�$��5D������5�UT�$R���U���%���ҖF���bFW7B�"G���F����6WG���6WC�F�V�66RF�W���"��������������F������4�T��rF�W���"�7F���r"��������F������4�T��F�W���"�7F��� �W60�f��5�T%5B����F���ҕҐ��26��&�v�B�2�#2�rg&VR6�Gv&Rf��F�������2F��2f���2g&VR6�Gv&S�F�Rg&VR6�Gv&Rf��F���2v�fW2V��֗FVBW&֗76��F�6����"F�7G&�'WFR�B��2v�F��v�F��B�F�f�6F��2�2��2F��2�F�6R�2&W6W'fVBࠢ26�V6�v�WF�W"F�RV�W&ǖ��f����7FV�7W�G2f����0�2v�F��F��F��f���F�R���F�6�B�5�TeTⅴ�4UE�TD�������&��b�7B#�FWb�V��ֶF�"�7B#�FWb�V���bFW7B��7C�F�V���VF������V�P���VF������f��&��"�7B#�FWb�V��5�T%5B����VF����ҕҐ��2FB�V�&������"��R�F��F�6�f�wW&R�Ң�WF��bҢТ2g&������W&����26��&�v�B�2���b�rg&VR6�Gv&Rf��F�������2F��2f���2g&VR6�Gv&S�F�Rg&VR6�Gv&Rf��F���2v�fW2V��֗FVBW&֗76��F�6����"F�7G&�'WFR�B��2v�F��v�F��B�F�f�6F��2�2��2F��2�F�6R�2&W6W'fVBࠢ2������%��R��DTdT���UҐ�2������������������26�G&������"�V6�f�2�F��2���Vf��2�FVfV��2F�F�6&�F�V�V�W72vV�&�r�276VBƗFW&���f�7��WG'��vF�6&�r��&R76VB2vV�����F�RW6W �26��W'&�FRF�RFVfV�v�F�F�R�V�&����6&�7v�F6��5�TeTⅴ������%��U�����6R���VfV���C��F�6&�Ғ���V�&�����Vf����������%�F�W%��F�6&�ҕ���F�6&�����Vf����������%�F�W%��V�&�ҕ�����Vf����������%�F�W%��V�&�Ґ���&ⅷ7�����V��V7FVB&wV��F��gD�����%��S�CҕҐ�5�4u��T4�����v�WF�W"F�V�&������"�V6�f�2�F��2���Vf��5Ґ�F������"��Rw2FVfV��2vF�6&�rV�W72vV�&�r�276V@�5�$u��$��������"��U���5���E$������������%�F�W%������"��U��������%�F�W%���R'V�2�FWV�V��W2�BW6VgV����6�WF��26�gW6���F�F�R67V���F�W%ҕ���U4U�����%��S�V�&�f����U4U�����%��S����������%�F�W"��V�&�������W5Ғ��5�4u�U5T���EU4U�����%��UҐ��4�D�D��������%��U��FW7BEU4U�����%��R��W5Ґ����������%��U�%TP�5�T%5B�����ҖF��Т���26�V6�F�6VR��v��RrG&VG2���FW2�Ң�WF��bҢР�26��&�v�B�2�#�rg&VR6�Gv&Rf��F�������2F��2f���2g&VR6�Gv&S�F�Rg&VR6�Gv&Rf��F���2v�fW2V��֗FVBW&֗76��F�6����"F�7G&�'WFR�B��2v�F��v�F��B�F�f�6F��2�2��2F��2�F�6R�2&W6W'fVBࠢ2���U�4�DR���2��������Т26�V6�F�6VR����RG&VG2���FW2�5�TeTⅴ���U�4�DU������S����R��WЦ6B�6�f���tT�p�������V6��F��2�2F�R���F&vW@����������T��2�bvRF�wBf������FRF�&V7F�fR��W7B6����BF�R6�R�5�4u��T4�����f�7G������FRW6VB'�F���UҐ���6�FS�2 ���V�SХ��&W7V���P�2f�'7BG'�t���R7G�����FR�6��&���FR6�f��"�6�f��2�v�&R����2�FF�F����GWBg&�v��Rr�6RF���R��6�f�#��Wb�V���2���F�U�����F&vWB�����6�FS֖��FP���V�SТ��&W7V�������W60�2�rG'�%4B��R7G�����FRখbFW7B"F��6�FR"�"2#�F�V�V6��r�6�FR&6�f��"r�6�f��66RF���R��6�f�#��Wb�V���2���F�U�����F&vWB�����6�FS����FP���V�S�� ���&W7V��4@����W60�f��5�T%5B����6�FUҐ�5�T%5B����V�UҐ�5�4u�U5T���E��&W7V�Ґ�&��6�f��6�f��Ґ��2f�RF�RW��7FV�R�&�&�F�Bt������'2W6R�Ң�WF��bҢР�26��&�v�B�2���r�rg&VR6�Gv&Rf��F�������2F��2f���2g&VR6�Gv&S�F�Rg&VR6�Gv&Rf��F���2v�fW2V��֗FVBW&֗76��F�6����"F�7G&�'WFR�B��2v�F��v�F��B�F�f�6F��2�2��2F��2�F�6R�2&W6W'fVBࠢ2�ԕ54���$�����$�$Ґ�2����������������5�TeTⅴ�ԕ54���$����5�UT�$R���ԕ54���5�T���C��C�G��֗76���V�C"'Ф5�T%5B�C�Ґ��2�ԕ54���5�T�����������2FVf��ԕ54���b�BFVf��B6�f"�FW7B�b�B�2�FW&�V�Vv���b�B�2�6WB�֗76���V�F�W6R�B���W'v�6R�F��F����5�TeTⅴ�ԕ54���5�T����5�UT�$R���U���%���ҖF��5�UT�$U�U������֗76��ҖF���bFW7B�"G�ԕ54���6WG���6WC�F�V�66RF�W���"������������ԕ54�����4�T���F�W���"��76���"������ԕ54�����4�T��F�W���"��76��"���W60�f��2W6RWf�F�W��E4�T���bWf�"Dԕ54����2��v�GvV�v�B#�F�V��֗76���V�"Dԕ54�� �V�P��֗76���V��5�4u�$ⅲv֗76��r67&�B�2F��B�֗76��Ґ�f��Ґ��2�V�W"gV�F��2f��F����Ɩ��Ң�WF��bҢР�26��&�v�B�2�#�rg&VR6�Gv&Rf��F�������2F��2f���2g&VR6�Gv&S�F�Rg&VR6�Gv&Rf��F���2v�fW2V��֗FVBW&֗76��F�6����"F�7G&�'WFR�B��2v�F��v�F��B�F�f�6F��2�2��2F��2�F�6R�2&W6W'fVBࠢ2������D�������2�����������Ф5�TeTⅵ������D���������D�����G7V'7B�C����פգӕ�����Ґ��2��4UE�D�������2�����������26WB�F�����&W6V�ǒF�B�ǒ��FVf��rf�rf�F��2�F���5�TeTⅵ��4UE�D�������Vf���������D����CҒ��ҕҐ��2��4UE�D��2��D��2��2�������������2�D��2�276R�W&FVBƗ7B�WF��R�F��2�5�TeTⅵ��4UE�D��5������V6�������F����C����4UE�D������F���ҕҐ��2���e�D����D����b�UB���b���UEҐ�2���������������������Т2W�V7WFR�b�UB�b�D���26WB��b���UB��W'v�6R�5�TeTⅵ���e�D�������6WB�������D����CҒ��C%��C5ҕҐ��26��&�v�B�2�����rg&VR6�Gv&Rf��F�������2F��2f���2g&VR6�Gv&S�F�Rg&VR6�Gv&Rf��F���2v�fW2V��֗FVBW&֗76��F�6����"F�7G&�'WFR�B��2v�F��v�F��B�F�f�6F��2�2��2F��2�F�6R�2&W6W'fVBࠢ2��$��5���2�������Т2Ɩ�R5�$��5���'WB6��VBf�WF��R�vR&Ww&�FR5�$��0�2F�WF�F�6��6�F��2�5�TeTⅵ��$��5�����5�UT�$R���U���%���ҖF��5�UT�$U�U������6���ҖF��5���U4���5ҖF��5�4�U��T4����v�WF�W"D42V�W'7F�2���F�WF�W%����7e�&��5�����5����eDU5B��5���$�$҅�ҕҐ�2��R7W&R�Bv��2&��v�F�D42�v�F�6���62�2f��v��5�$��5���vRF�F�RFW7BGv�6R&V6W6R6�P�26���'2&VgW6RF��W'w&�FR�W��7F���f��v�F����2F��v�F�W�v��7&VFR�R��7e�&��5��זW0�f�����#�F��b�%T��r��D42�6�gFW7B�5��B�6�gFW7C"�5�&�W�EҒ��bbFW7B�6�gFW7C"�5�&�W�C�F�V���V�P��7e�&��5����'&V��f��F�P�&��6�R6�gFW7B��V�WB��Ґ��bFW7B"F�7e�&��5��"��W3�F�V�2�6��6���"�6��W'&�FRv�F�F�R67&�B�2d�����B�2w&�rF�&Ww&�FR42�2'WB�bvRF�wBF�V�vRvWB���G&�&���R6�B��F�W"�2��W"�W&�f��v��&RF��fRWF��RW6R��2��F��266R��2�F�V�vR6��6WB��3���F��&6F�"�������42� �43�F�W���"����D42 �f��5������5ҕҐ��2f�&6�v&B6�F�&�ƗG��5�TeT��4R���$��5����5�UT�$R��5�$��5ҕҐ��26��&�v�B�2�#�rg&VR6�Gv&Rf��F�������2F��2f���2g&VR6�Gv&S�F�Rg&VR6�Gv&Rf��F���2v�fW2V��֗FVBW&֗76��F�6����"F�7G&�'WFR�B��2v�F��v�F��B�F�f�6F��2�2��2F��2�F�6R�2&W6W'fVBࠢ2�%T��r�4�����2���������Т2'V�4����6fRF�RW��B7FGW2��5�FGW2���r�B��F��2�2&VV�FFVBg&�WF��bw2�5�T��r�7&���5�TeTⅴ�%T��u����V6��"F5�S�DĔ���C"�5�U54tU���@��C��5�U54tU���B#�5�U54tU���@�5�FGW3��V6��"F5�S�DĔ������F5�FGW2"�5�U54tU���@��W��BF5�FGW2������26�V6�F���R7W&RF�BF�R'V��V��&����26��Ң�WF��bҢР�26��&�v�B�2���b�rg&VR6�Gv&Rf��F�������2F��2f���2g&VR6�Gv&S�F�Rg&VR6�Gv&Rf��F���2v�fW2V��֗FVBW&֗76��F�6����"F�7G&�'WFR�B��2v�F��v�F��B�F�f�6F��2�2��2F��2�F�6R�2&W6W'fVBࠢ2�4����T4��2�������Ф5�TeTⅴ�4����T4����5�4u��T4�����v�WF�W"'V��V��&����26�Ґ�2&V�V7BV�fR6�&7FW'2��G7&6F�"�F�R'6�WFRv����F�&V7F���2���66WB76R�F"�ǒ��F�R�GFW"�����p�66RvF������������F������5�4u�%$���V�fR'6�WFRv����F�&V7F����ғ���W60�66RG7&6F�"������������F���������5�4u�%$���V�fR7&6F�"f�S�rG7&6F�"uғ���W60��2F�w6WBr��7V'6�V�6�vRF�wB6�&&W"F�R7W'&V�6�V�w0�2&wV��2��7BG'��f�'7B��66R6�f�wW&R�27GV���27���泲6�R7�7FV���vV�&Bv�2v�F�F�R�BF���7�����2�Vrg&VT%4B&WGW&�F�R�BF���F�R7����26�F��p�2F�&V7F���খb����5��C��f��G'���#�F�V6��'F��7F��6�C�F��5��B"�6�gFW7B����6WB���B"G7&6F�"��f�wW&R"6�gFW7B���#��Wb�V� ��bFW7B"E����%�#�F�Vࠒ2�F�F�Bv��ࠗ6WB���"G7&6F�"��f�wW&R"6�gFW7B��� �f���bFW7B"E����%�G7&6F�"��f�wW&R6�gFW7B���"���bbFW7B"E����%�6�gFW7B���G7&6F�"��f�wW&R#�F�Vࠠ�2�b��F�W"�F6�VB�F�V�vR�fR'&����F��26��Vࠒ2�b�f���F�R�4�d�u��T��2&6���B��&�G2��2'&���Ɩ2g&�F�RV��&����F��2�27GV����2�V�B�7V6�7�7FV�6���B&R6�6�FW&VB'6�"ࠔ5�4u�%$�����V'2F�f����R7W&RF�W&R�2�B'&��Ɩ2����"V��&���Ґ�f���bFW7B"E�%��6�gFW7B����FW7BF�G'��#�F�V�'&V��f��2�W7B��66R�6�W���5��CזW0�F�P�FW7B"E�%��6�gFW7B������F�V�2����V�P�5�4u�%$����vǒ7&VFVBf���2�FW"F��F�7G&�'WFVBf��2�6�V6���"7�7FV�6�6�Ґ�f��5�4u�U5T����W5Ґ�2�bvRF�F�B6�W�vR7F���VBF�V�W&RF��7F�2�6�f�r�FGW2��2vV�&FVBf��2&R7G&�7Fǒ�vW"��6�W��CЦ�bw&Ww6�C��r6�gFW7B����FWb�V�#��F�V��6�W�`��6�W��C��f��5��d�u����5�$R���5�4u��T4�����F�BvV�&FVBf��2&R�vW"F��6�f�wW&UҐ��bFW7B�"F�6�W��B#�F�V�2��FRv&�w2&�B&WW6VB�G2�v�BF�6�W��B#�FWb�V��f��5�4u�U5T���F�UҕҐ�&��6�gFW7B����Ґ��26��&�v�B�2�#��rg&VR6�Gv&Rf��F�������2F��2f���2g&VR6�Gv&S�F�Rg&VR6�Gv&Rf��F���2v�fW2V��֗FVBW&֗76��F�6����"F�7G&�'WFR�B��2v�F��v�F��B�F�f�6F��2�2��2F��2�F�6R�2&W6W'fVBࠢ2�4����T�2��DTdT�Ґ�2��������������2V�&��72fW&&�R'V��'V�3�v�F�F�RFVfV�6WBF�DTdT��2�'�W2"&V���72fW&&�R�&�"�V�G�&V��fW&&�R��5�TeTⅴ�4����T�5���5�$u��$���6����V�5��F��5���E$������V�&������V�5����72fW&&�R'V���GWB�V��&��Rc�"�Ґ�5���E$������F�6&������V�5���fW&&�R'V���GWB�V��&��Rc�"�ҖF��Ґ�66RFV�&������V�2��S������W2��DTdT��U$$��E��������DTdT��U$$��E��������DTdT��U$$��E��E���C���W5����ғ���W60�F��F�fWrv��Rr�����F��2�R����F�����E7FW��F�F��B7W�B�7FVBf&�&�W����2��6VRWF��R'Vr3��#��'Vr3#3r����S����R��WФ5�4�U��T4���v�WF�W"F���R7W�G2�7FVBf&�&�5����7e��U�W�E�W7FVE�&�&�5����b5�4�򅵲uE%TS��$"B�b���$#��P�$#�'VP�c��������B�E%TR����������u���F���R���FWb�V�#��F�V��7e��U�W�E�W7FVE�&�&�3זW0�V�P��7e��U�W�E�W7FVE�&�&�3���Ґ��bFW7BF�7e��U�W�E�W7FVE�&�&�2��W3�F�V�F�W6��rEbr��FVB�rB�b�r'&V�2�$����R��c�B�b�p��DTdT���B��DTdT��U$$��E��p�V�P��c��DTdT��U$$��E���DTdT����DTdT��U$$��E��f��5�T%5B���eҖF���5T%5E����R���eҖF��5�T%5B���DTdT��ҖF���5T%5E����R���DTdT��ҖF��5�T%5B���DTdT��U$$��E�ҖF���$4�4�4����5�T%5B���$4�4�4�ҖF����5T%5E����R���$4�4�4�ҖF��Ґ��26��&�v�B�2�#�rg&VR6�Gv&Rf��F�������2F��2f���2g&VR6�Gv&S�F�Rg&VR6�Gv&Rf��F���2v�fW2V��֗FVBW&֗76��F�6����"F�7G&�'WFR�B��2v�F��v�F��B�F�f�6F��2�2��2F��2�F�6R�2&W6W'fVBࠢ2�$��5D��E$� �2����������Т2�R�77VRv�F�fV��v��F�r�WfV�t���2F�B��6�@�27V6�g�F�R&�&�W6VBF�7G&�&��&�W2�F��2�2W7V6����2��r��7&�2���Ɩ�V��&���2�v�W&RF�R'V��w27G&� �2�2V���VǒF����F�R��Bw2&��&�W2�f�GV�FVǒ��F���v�����5E$�$�f&�&��6�vP�2��2W6R��F�����&��R��F��G&�"�����Ɨ�P�25E$�$�v�F�F�Rf�R�F�R5E$�f&�&��6WB'�F�RW6W"��5�TeTⅴ�$��5D��E$����5�UT�$R���$��5D���ҖF��2��F�VB&��&�W2&RW7V��7G&�VBW6��w7G&�rv�V�F�RW6W �2'V�&��R��F��G&�"���WfW"w7G&�r֖v�B�B&RF�R&�v�@�2F��F�W6R��7&�2����F��V��&���2�F�W&Vf�RWF��P�2v�����F�Ru5E$�rV��&���f&�&�F��W''V�F��2&�&��F�F�wBFW7Bf�F7&�5���Ɩ���W2�&V6W6R�B֖v�B&Rv��&RrখbFW7B"F7&�5���Ɩ�"���F�V�5��T4����5E$���7G&�����f����D��E$��$�$�%����F������ �5�T%5B����D��E$��$�$��Ґ��26��&�v�B�2�#b�rg&VR6�Gv&Rf��F�������2F��2f���2g&VR6�Gv&S�F�Rg&VR6�Gv&Rf��F���2v�fW2V��֗FVBW&֗76��F�6����"F�7G&�'WFR�B��2v�F��v�F��B�F�f�6F��2�2��2F��2�F�6R�2&W6W'fVBࠢ2��5T%5E����R�d$�$���2�������������Т2&WfV�WF��Rg&��GWGF��d$�$��d$�$�����Vf����F��2�7&��2G&6VB'�WF��R�5�TeTⅵ��5T%5E����UҐ��2�5T%5E����R�d$�$���2��������������2V&Ɩ26�7FW"���5T%5E����R�5�TeTⅴ�5T%5E����U����5T%5E����R�D�Ґ��26�V6���F�7&VFRF&&��Ң�WF��bҢР�26��&�v�B�2�#B�rg&VR6�Gv&Rf��F�������2F��2f���2g&VR6�Gv&S�F�Rg&VR6�Gv&Rf��F���2v�fW2V��֗FVBW&֗76��F�6����"F�7G&�'WFR�B��2v�F��v�F��B�F�f�6F��2�2��2F��2�F�6R�2&W6W'fVBࠢ2��$��"�d��B��2�����������26�V6���F�7&VFRF&&���f��Bd��B�d��B6���&R�R�wcrr�wW7F"r��w�r��27V'7F�GWFRf&�&�B���"�F�B�26����2w&�F��F�7FF�Bd��B�&&�6�F��rF�RF�&V7F���2GF&F�"�F&F�#��&V7F��bbB���"��&W7V�� �0�27V'7F�GWFRf&�&�B����"�F�BW�G&7B7V6��2F&&�&VBg&�7FF���2B����"��&W7V�� �0�5�TeTⅵ��$��%���2��2FVf���"f�&6�v&B6�F�&�ƗG���W2��Bw27F��W6V@�2��F�Rv���҂vR6���f��&�W"v�F�FW&V6FR�B��5�T%5B���%��rBG�D"�'�Ґ��2vRv����W"���v��F��2F�7&VFRF"&6��fRV����Rv��2��F���v�F"����C��W7F%�����%Ғ�7����p������C��cu�����#�BG�D"�'�6���"BGF&F�""r���#�BG�D"�'��b�������6R��C���W7F%���2F�R������wW7F"rf��B�2FVf��Bv�F�f��VB���Rf�V�2�2F�W&R�2�F&ǒ#&�G2Ɩ֗Bf�F�RT�B�F�Rt�B���f7B��2F�Rw�rWF�ƗG�6����&�vvW"T�B��B�6VRWF��R'Vr3�3C0�2�'Vr33S���������C��sS2%��������C������@�2F�RET�B�Dt�Bf&�&�2&R�B�F&��6�vR�VBF�&W6�@�2F�F�R�����FVB�B��WF�ƗG��W'&�2��F�Rv�Br6�0�2&V�r&RFVf��VǒV��V7FVB�6���F�RW6W'2F�6VRF�VТ2�F�B�2�f�7FFW'"&VF�&V7F�����V�C��B��V6��V�����v�C��B��V6��V����5�4u��T4�����v�WF�W"T�BrF�V�Br�27W�FVB'�W7F"f��EҐ��bFW7BF�V�B�RF�����C�F�V�5�4u�U5T����W5Ґ�V�P�5�4u�U5T����Ґ���F����P�f��5�4u��T4�����v�WF�W"t�BrF�v�Br�27W�FVB'�W7F"f��EҐ��bFW7BF�v�B�RF�����C�F�V�5�4u�U5T����W5Ґ�V�P�5�4u�U5T����Ґ���F����P�f���������������F�V���F"f��EҕҐ��5�4u��T4�������F�7&VFRCF"&6��fUҐ��2v��VBWfV��bvR�fRF�Rf�R�VG�66�VB�vRF�6�&V6W6RvP�2�VBF�6WBF�Rf�W2f�F�Rv��"r�v���"rf&�&�2���F�����7e�&��%����F��Р�f���F����E��F���F�66RE��F����v�F"��f���F"��F"v�F"wF#�F��%T��r��E��F"�fW'6��Ғbb'&V��F�P���#�E��F"�f��C�E���C����������CҒ��b�"r"BGF&F�""p���%�"E��F"�f��C�E���C����������CҒ��b�"r"GF&F�""p����#�E��F"׆b��������"��2�7B6��t�F#��b�BF�2�B7W�B�f��C��BF�6�B7&VFP�2W7F"F&&�V�F�W"��F"�fW'6����FWb�V�#�bb6�F��P���#�F"6�b�"BGF&F�""p���%�wF"6�b�"GF&F�""p����#�F"�b����������#���ׂC�"BGF&F�""p���%�w��ׂC�"GF&F�""p����#���p����7����#�f��"BGF&F�""�&���7���ԂC�p���%�vf��"GF&F�""�&���7���ԂC�p����#�7��֒ԂC�p����������#��P���%�f�P����#��P����W60��2�bF�Rf�Rv266�VB�7F��r�vR�W7Bv�VBF��fR�� �2����"6WB�FW7B�"G��7e�&��%��bb'&V���2F"��"GV��F�&V7F����7F��bF�R6���v��2�&��b6�gFW7B�� �ֶF�"6�gFW7B�� �V6��w&W��6�gFW7B��"�����%T��r��F&F�#��gFW7B��"bbWf�F��%���gFW7B�%Ґ�&��b6�gFW7B�� ��bFW7B�6�gFW7B�#�F�V��%T��r��F���"��gFW7B�%Ґ��%T��r��6B6�gFW7B��"���Ґ�w&Ww&W�6�gFW7B��"����FWb�V�#�bb'&V��f��F�P�&��b6�gFW7B�� ��5�4�U���7e�&��%����7e�&��%����F����5�4u�U5T���F�7e�&��%�ҕҐ��5�T%5B����%Ґ�5�T%5B�����%Ґ�Ғ2��$�� ����6�FR��6���FR�EҐ￿