/*!
 * \file  TargetsDescription.hxx
 * \brief
 * \author Thomas Helfer
 * \date 17/03/2015
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_MFRONT_TARGETSDESCRIPTION_HXX
#define LIB_MFRONT_TARGETSDESCRIPTION_HXX

#include <map>
#include <set>
#include <string>
#include <vector>
#include <iosfwd>
#include <optional>

#include "MFront/MFrontConfig.hxx"
#include "MFront/DSLUtilities.hxx"
#include "MFront/CompatibilityMode.hxx"
#include "MFront/LibraryDescription.hxx"
#include "MFront/ExecutableDescription.hxx"
#include "MFront/SpecificTargetDescription.hxx"

namespace mfront {

  /*!
   * \brief structure containing the results of the analysis of a
   * MFront file. This structure is used to build the compilation
   * rules for the libraries and specific targets defined by MFront
   * interfaces.
   */
  struct MFRONT_VISIBILITY_EXPORT TargetsDescription {
    TargetsDescription();
    TargetsDescription(const TargetsDescription&);
    TargetsDescription(TargetsDescription&&) noexcept;
    ~TargetsDescription();
    /*!
     * \return the library description associated with the given
     * library name or a newly created one if non existed.
     * \param[in] n  : name of the library searched
     * \param[in] pr : library prefix
     * \param[in] s  : library suffix
     * \param[in] t  : library type
     * \note If the the library already exists and the suffix and/or
     * the type does not match, an exception is thrown
     */
    [[nodiscard]] LibraryDescription& getLibrary(
        const std::string&,
        const std::string&,
        const std::string&,
        const LibraryDescription::LibraryType);
    /*!
     * \return the library description associated with the given
     * library name or a newly created one if non existed.
     * \param[in] n : name of the library searched
     * \param[in] p : library prefix
     * \param[in] s : library suffix
     */
    [[nodiscard]] LibraryDescription& getLibrary(const std::string&,
                                                 const std::string&,
                                                 const std::string&);
    /*!
     * \return the library description associated with the given
     * library name or a newly created one if non existed.
     * \param[in] n : name of the library searched
     * \param[in] p : library prefix
     */
    [[nodiscard]] LibraryDescription& getLibrary(const std::string&,
                                                 const std::string&);
    /*!
     * \return the library description associated with the given
     * library name or a newly created one if non existed.
     * \param[in] n : name of the library searched
     */
    [[nodiscard]] LibraryDescription& getLibrary(const std::string&);
    /*!
     * \return the library description associated with the given
     * library name.
     * \param[in] n : name of the library searched
     */
    [[nodiscard]] const LibraryDescription& getLibrary(
        const std::string&) const;
    //! generated headers
    std::vector<std::string> headers;
    //! target system
#if defined __APPLE__
    LibraryDescription::TargetSystem system = LibraryDescription::MACOSX;
#elif (defined _WIN32 || defined _WIN64)
    LibraryDescription::TargetSystem system = LibraryDescription::WINDOWS;
#elif defined __CYGWIN__
    LibraryDescription::TargetSystem system = LibraryDescription::CYGWIN;
#else
    LibraryDescription::TargetSystem system = LibraryDescription::UNIX;
#endif
    //! default library type
    LibraryDescription::LibraryType libraryType =
        LibraryDescription::SHARED_LIBRARY;
    //! list of libraries to be generated
    std::vector<LibraryDescription> libraries;
    /*!
     * \brief compatibility modes of the sources of the libraries.
     *
     * A source is only present if a compatibility mode is declared for the
     * `MFront` file from which it is generated. This mode is passed to
     * `tfel-config` to get the optimisation flags of this source.
     */
    std::map<std::string, CompatibilityMode::Version> compatibility_modes;
    /*!
     * Specific targets and associated dependencies to other targets
     * (for example, mfront generated library) and commands required
     * to build the target.
     *
     * A specific target will define the following Makefile rule:
     * \code{.txt}
     * target : dep1 dep2 src1 src1...
     *    cmd1
     *    cmd2
     *    ....
     * \endcode
     */
    std::map<std::string, SpecificTargetDescription> specific_targets;
  };  // end of struct TargetsDescription

  /*!
   * \return true if the target description describes a library with
   * the given name
   * \param[in] t : target description
   * \param[in] n : library name
   */
  MFRONT_VISIBILITY_EXPORT bool describes(const TargetsDescription&,
                                          const std::string&);
  /*!
   * \brief merge two targets description
   * \param[out] d : destination
   * \param[in]  s : source
   * \param[in]  b : override specific targets and the compatibility modes of
   * the sources already described by the destination
   */
  MFRONT_VISIBILITY_EXPORT void mergeTargetsDescription(
      TargetsDescription&, const TargetsDescription&, const bool);
  /*!
   * \brief replace the compatibility modes of the sources of the libraries of
   * the source description in the destination
   * \param[out] d : destination
   * \param[in]  s : source
   * \param[in]  i : sources whose compatibility mode is not modified
   */
  MFRONT_VISIBILITY_EXPORT void mergeCompatibilityModes(
      TargetsDescription&,
      const TargetsDescription&,
      const std::set<std::string>& = {});
  /*!
   * \return the given sources, sorted by compatibility mode. The sources
   * without compatibility mode are associated with an empty optional.
   * \param[in] t : target description
   * \param[in] s : sources
   */
  [[nodiscard]] MFRONT_VISIBILITY_EXPORT
      std::map<std::optional<CompatibilityMode::Version>,
               std::vector<std::string>>
      sortSourcesByCompatibilityMode(const TargetsDescription&,
                                     const std::vector<std::string>&);
  /*!
   * \brief write a target description to a stream
   * \param[out] os : output stream
   * \param[in]  t  : target description
   */
  MFRONT_VISIBILITY_EXPORT std::ostream& operator<<(std::ostream&,
                                                    const TargetsDescription&);
  /*!
   * \brief read a TargetDescription from a stream created by the
   * CxxTokenizer class
   * \param[in,out] p  : current position in the stream
   * \param[in]     pe : end of the stream
   * \return the target description read.
   * If this function succeed, p points past the last token treated.
   * If this function fails,   p is unchanged.
   */
  template <>
  MFRONT_VISIBILITY_EXPORT TargetsDescription
  read(tfel::utilities::CxxTokenizer::const_iterator&,
       const tfel::utilities::CxxTokenizer::const_iterator);

}  // end of namespace mfront

#endif /* LIB_MFRONT_TARGETSDESCRIPTION_HXX */
