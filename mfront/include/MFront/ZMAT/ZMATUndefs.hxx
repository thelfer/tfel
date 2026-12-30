/*!
 * \file  mfront/include/MFront/ZMAT/ZMATUndefs.hxx
 * \brief
 * \author Thomas Helfer
 * \brief 28 mai 2014
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

// no scope guard here

#ifdef ostream
#undef ostream
#endif /* ostream */
#ifdef ios
#undef ios
#endif /* ios */
#ifdef istream
#undef istream
#endif /* istream */
#ifdef streamsize
#undef streamsize
#endif /* streamsize */
#ifdef streampos
#undef streampos
#endif /* streampos */
#ifdef cout
#undef cout
#endif /* cout */
#ifdef cerr
#undef cerr
#endif /* cerr */
#ifdef verbose
#undef verbose
#endif /* verbose */
#ifdef ExeVerbose
#undef ExeVerbose
#endif /* ExeVerbose */
#ifdef thread_zbase_globals
#undef thread_zbase_globals
#endif /* thread_zbase_globals */
#ifdef DeBuG
#undef DeBuG
#endif /* DeBuG */
#ifdef Clock
#undef Clock
#endif /* Clock */
#ifdef Time
#undef Time
#endif /* Time */
#ifdef Dtime
#undef Dtime
#endif /* Dtime */
#ifdef Time_ini
#undef Time_ini
#endif /* Time_ini */
#ifdef Previous_dtime
#undef Previous_dtime
#endif /* Previous_dtime */
#ifdef LTime
#undef LTime
#endif /* LTime */
#ifdef LDTime
#undef LDTime
#endif /* LDTime */
#ifdef LTime_ini
#undef LTime_ini
#endif /* LTime_ini */
#ifdef LPrevious_dtime
#undef LPrevious_dtime
#endif /* LPrevious_dtime */
