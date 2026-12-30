/*!
 * \file   mfront/include/MFront/CodeGeneratorUtilities.hxx
 * \brief
 *
 * \author Thomas Helfer
 * \date 23/10/2008
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_MFRONT_CODEGENERATORUTILITIES_HXX
#define LIB_MFRONT_CODEGENERATORUTILITIES_HXX

#include <map>
#include <tuple>
#include <vector>
#include <string>
#include <utility>
#include <string_view>

#include "MFront/MFrontConfig.hxx"
#include "TFEL/Glossary/Forward/Glossary.hxx"
#include "MFront/MaterialKnowledgeType.hxx"

namespace tfel::math {

  // forward declaration
  struct Evaluator;

}  // end of namespace tfel::math

namespace mfront {

  // forward declarations
  struct VariableDescription;
  struct VariableDescriptionContainer;
  struct VariableBoundsDescription;
  struct StaticVariableDescription;
  struct StaticVariableDescriptionContainer;
  struct FileDescription;
  struct MaterialKnowledgeDescription;
  struct MaterialPropertyDescription;
  struct BehaviourDescription;

  /*!
   * \brief export a symbol using the `MFRONT_EXPORT_SYMBOL` macro
   * \param[out] os: output stream
   * \param[in] t: type of the symbol
   * \param[in] n: name of the symbol
   * \param[in] v: value of the symbol
   */
  template <typename ValueType>
  void exportSymbol(std::ostream&,
                    const std::string_view,
                    const std::string_view,
                    const ValueType&);
  /*!
   * \brief export string symbol using the `MFRONT_EXPORT_SYMBOL` macro
   * \param[out] os: output stream
   * \param[in] n: name of the symbol
   */
  MFRONT_VISIBILITY_EXPORT void exportStringSymbol(std::ostream&,
                                                   const std::string_view,
                                                   const std::string_view);
  /*!
   * \brief export string symbol using the `MFRONT_EXPORT_SYMBOL` macro
   * \param[out] os: output stream
   * \param[in] n: name of the symbol
   */
  MFRONT_VISIBILITY_EXPORT void exportUnsignedShortSymbol(
      std::ostream&, const std::string_view, const unsigned short);
  /*!
   * \brief write the name of the variable
   * \param[out] os: output stream
   * \param[in]  n:  name of the law
   * \param[in]  mpd:  material property description
   */
  MFRONT_VISIBILITY_EXPORT void writeVariablesNamesSymbol(
      std::ostream&,
      const std::string_view,
      const mfront::MaterialPropertyDescription&);

  /*!
   * \brief write the bounds
   * \param[out] os: output stream
   * \param[in]  n:  name of the law
   * \param[in]  vn:  name of the variable
   * \param[in]  bt:  type of bounds (physical or not)
   * \param[in]  b:  bound description
   */
  MFRONT_VISIBILITY_EXPORT void writeBoundsSymbol(
      std::ostream&,
      const std::string_view,
      const std::string_view,
      const std::string_view,
      const mfront::VariableBoundsDescription&);
  /*!
   * \brief write the bounds associated with the given variables
   * \param[out] os: output stream
   * \param[in] n:  name of the symbol
   * \param[in] vc:  variables
   */
  MFRONT_VISIBILITY_EXPORT void writeBoundsSymbols(
      std::ostream&,
      const std::string_view,
      const VariableDescriptionContainer&);
  /*!
   * \brief write the physical bounds associated with the given variables
   * \param[out] os: output stream
   * \param[in] n:  name of the symbol
   * \param[in] vc:  variables
   */
  MFRONT_VISIBILITY_EXPORT void writePhysicalBoundsSymbols(
      std::ostream&,
      const std::string_view,
      const VariableDescriptionContainer&);

  /*!
   * \brief write the name of the variable
   * \param[out] os: output stream
   * \param[in]  n:  name of the law
   * \param[in]  mpd:  material property description
   */
  MFRONT_VISIBILITY_EXPORT void writeVariablesBoundsSymbols(
      std::ostream&,
      const std::string_view,
      const mfront::MaterialPropertyDescription&);
  /*!
   * \brief write symbols associated with the file description.
   * \param[out] os: output stream
   * \param[in]  n: entry point name
   * \param[in] fd: file description
   */
  MFRONT_VISIBILITY_EXPORT void writeFileDescriptionSymbols(
      std::ostream&, const std::string_view, const FileDescription&);

  /*!
   * \brief write a symbol associated with the validator.
   * \param[out] os: output stream
   * \param[in]  n: entry point name
   * \param[in] d: description
   */
  MFRONT_VISIBILITY_EXPORT void writeValidatorSymbol(
      std::ostream&,
      const std::string_view,
      const MaterialKnowledgeDescription&);
  /*!
   * \brief write a symbol associated with the compatibility mode.
   * \param[out] os: output stream
   * \param[in]  n: entry point name
   * \param[in] d: description
   */
  MFRONT_VISIBILITY_EXPORT void writeCompatibilityModeSymbol(
      std::ostream&,
      const std::string_view,
      const MaterialKnowledgeDescription&);
  /*!
   * \brief write a symbol associated with the build identifier.
   * \param[out] os: output stream
   * \param[in]  n: entry point name
   * \param[in] d: description
   */
  MFRONT_VISIBILITY_EXPORT void writeBuildIdentifierSymbol(
      std::ostream&,
      const std::string_view,
      const MaterialKnowledgeDescription&);
  /*!
   * \brief write a specific symbol stating that a given name entry
   * point (`C`-like function for example) has been created using
   * `MFront`.
   * \param[out] os: output stream
   * \param[in]  n:  entry point
   * name
   */
  MFRONT_VISIBILITY_EXPORT void writeEntryPointSymbol(std::ostream&,
                                                      const std::string_view);
  /*!
   * \brief write a specific symbol giving the version of `MFront`
   * used to generate the given entry point.
   * \param[out] os: output stream
   * \param[in]  n:  entry point name
   */
  MFRONT_VISIBILITY_EXPORT void writeTFELVersionSymbol(std::ostream&,
                                                       const std::string_view);
  /*!
   * \brief write a specific symbol giving the version of `MFront`
   * used to generate the given entry point.
   * \param[out] os: output stream
   * \param[in]  n:  entry point name
   * \param[in]  d:  description
   */
  MFRONT_VISIBILITY_EXPORT void writeUnitSystemSymbol(
      std::ostream&,
      const std::string_view,
      const MaterialKnowledgeDescription&);
  /*!
   * \brief write a specific symbol giving the numeric type of the arguments
   * and of the results of the given entry point.
   *
   * This symbol is only written if this type is not `double`.
   *
   * \param[out] os: output stream
   * \param[in]  n:  entry point name
   * \param[in]  d:  description
   */
  MFRONT_VISIBILITY_EXPORT void writeNumericTypeSymbol(
      std::ostream&,
      const std::string_view,
      const MaterialKnowledgeDescription&);
  /*!
   * \brief write a specific symbol stating that a given name entry
   * point (`C`-like function for example) has been created using
   * `MFront`.
   * \param[out] os: output stream
   * \param[out] n:  entry point alias
   * \param[out] n2: entry point name
   */
  MFRONT_VISIBILITY_EXPORT void writeEntryPointSymbol(std::ostream&,
                                                      const std::string_view,
                                                      const std::string_view);
  /*!
   * \brief write a specific symbol for the interface of an entry
   * point.
   * \param[out] os: output stream
   * \param[out] n:  entry point alias
   * \param[out] i: entry point name
   */
  MFRONT_VISIBILITY_EXPORT void writeInterfaceSymbol(std::ostream&,
                                                     const std::string_view,
                                                     const std::string_view);
  /*!
   * \brief write a symbol stating that a given entry point is
   * associated to a material law.
   * \param[out] os: output stream
   * \param[out] n: entry point name
   * \param[in]  l: law name
   * name
   */
  MFRONT_VISIBILITY_EXPORT void writeLawSymbol(std::ostream&,
                                               const std::string_view,
                                               const std::string_view);
  /*!
   * \brief write a symbol stating that a given entry point is
   * associated to a material.
   * \param[out] os: output stream
   * \param[out] n: entry point name
   * \param[in]  m:  material name
   * name
   */
  MFRONT_VISIBILITY_EXPORT void writeMaterialSymbol(std::ostream&,
                                                    const std::string_view,
                                                    const std::string_view);
  /*!
   * \brief write the symbol giving the material knowledge type.
   * \param[out] os: output stream
   * \param[in]  n:  entry point
   * \param[in]  t:  material knowledge type
   */
  MFRONT_VISIBILITY_EXPORT void writeMaterialKnowledgeTypeSymbol(
      std::ostream&, const std::string_view, const MaterialKnowledgeType&);

  MFRONT_VISIBILITY_EXPORT void writeMaterialLaws(
      std::ostream&, const std::vector<std::string>&);
  /*!
   * \brief include the implementations of the material laws
   * \param[out] os: output stream
   * \param[in] laws: names of the material laws
   * \param[in] macro: if not empty, the files are only included if this
   * preprocessor macro is defined
   */
  MFRONT_VISIBILITY_EXPORT void writeMaterialLawsImplementationsIncludes(
      std::ostream&,
      const std::vector<std::string>&,
      const std::string_view = "");

  /*!
   * \brief write the declaration of the static variables
   * \param[out] os: output stream
   * \param[in] vc: static variables
   * \param[in] f: name of the `MFront` file
   * \param[in] t: numeric type associated with the `real` type
   */
  MFRONT_VISIBILITY_EXPORT void writeStaticVariables(
      std::ostream&,
      const StaticVariableDescriptionContainer&,
      const std::string_view,
      const std::string_view = "double");
  /*!
   * \brief define the F77_FUNC and F77_FUNC_ macros. We support the
   * GNU (gfortran) and the intel compilers. By default, the GNU
   * fortran naming scheme is used. This can be changed when compiling
   * mfront generated sources by defining the INTEL_FORTRAN_COMPILER
   * flag.
   * \param[out] f   : output file
   *
   * https://en.wikipedia.org/wiki/Name_mangling :
   *
   * Many compilers, including SGI's IRIX compilers, GNU Fortran, and
   * Intel's Fortran compiler (except on Microsoft Windows), convert
   * all identifiers to lower case plus an underscore ("foo_" and
   * "foo_bar_"). On Microsoft Windows, the Intel Fortran compiler
   * defaults to uppercase without an underscore.[2]
   *
   * [2] User and Reference Guide for the Intel Fortran Compiler
   * 15.0, Intel Corporation (2014), Summary of Mixed-Language
   * Issues. Accessed 17 Nov. 2014.
   */
  MFRONT_VISIBILITY_EXPORT void writeF77FUNCMacros(std::ostream&);
  /*!
   * \brief define the MFRONT_SHAREDOBJ macro which contains visibility
   * attributes.
   * \param[out] os: output file
   * \param[in] b: boolean stating if the `MFRONT_COMPILING` macro shall be
   * taken into account.
   */
  MFRONT_VISIBILITY_EXPORT void writeExportDirectives(std::ostream&,
                                                      const bool = true);
  /*!
   * \brief export all symbols related to parameters
   * \param[out] os: output stream
   * \param[out] n: name of the entry point
   * \param[out] parameters: list of parameters
   *
   * This functions calls successively:
   *
   * - `writeParametersDecarationSymbols`
   * - `writeParametersDefaultValuesSymbols`
   * - `writeBoundsSymbols`
   * - `writePhysicalBoundsSymbols`
   */
  MFRONT_VISIBILITY_EXPORT void writeParametersSymbols(
      std::ostream&,
      const std::string_view,
      const MaterialPropertyDescription&);
  /*!
   * \brief export parameters declarations
   * \param[out] os: output stream
   * \param[out] n: name of the entry point
   * \param[out] parameters: list of parameters
   */
  MFRONT_VISIBILITY_EXPORT void writeParametersDeclarationSymbols(
      std::ostream&,
      const std::string_view,
      const VariableDescriptionContainer&);
  /*!
   * \brief export the default values of a set of parameters
   * \param[out] os: output stream
   * \param[out] n: name of the entry point
   * \param[out] parameters: list of parameters
   */
  MFRONT_VISIBILITY_EXPORT void writeParametersDefaultValuesSymbols(
      std::ostream&,
      const std::string_view,
      const VariableDescriptionContainer&);
  /*!
   * \brief write a symbol describing an array of integers
   * \param[out] os: output stream
   * \param[out] n: name of the generated symbol
   * \param[out] values: array of integers
   */
  MFRONT_VISIBILITY_EXPORT
  void exportArrayOfIntegersSymbol(std::ostream&,
                                   const std::string_view,
                                   const std::vector<int>&);
  /*!
   * \brief write a symbol describing an array of strings
   * \param[out] os: output stream
   * \param[in] n: name of the generated symbol
   * \param[in] values: array of strings
   */
  MFRONT_VISIBILITY_EXPORT
  void exportArrayOfStringsSymbol(std::ostream&,
                                  const std::string_view,
                                  const std::vector<std::string>&);
  /*!
   * \param[out] os: output stream
   * \param[in] v: variable description
   * \param[in] n: name of the variable tested. If the variable describes an
   * array of variables, this argument may point to an element of this array.
   * \param[in] space_dimension: string containing the space dimension
   * \param[in] policy: name of the variable holding the policy
   * \param[in] addThis: add "this->" in front of the variables
   * \param[in] checkEndOfTimeStepValue: also check the value at the end of
   * the time step given by the value of the variable plus its increment.
   */
  MFRONT_VISIBILITY_EXPORT
  void writeBoundsChecks(std::ostream&,
                         const VariableDescription&,
                         const std::string_view,
                         const std::string_view,
                         const std::string_view,
                         const bool,
                         const bool);
  /*!
   * \param[out] os: output stream
   * \param[in] v: variable description
   * \param[in] bounds: bounds to be checked
   * \param[in] n: name of the variable tested. If the variable describes an
   * array of variables, this argument may point to an element of this array.
   * \param[in] space_dimension: string containing the space dimension
   * \param[in] policy: name of the variable holding the policy
   * \param[in] addThis: add "this->" in front of the variables
   * \param[in] checkEndOfTimeStepValue: also check the value at the end of
   * the time step given by the value of the variable plus its increment.
   */
  MFRONT_VISIBILITY_EXPORT
  void writeBoundsChecks(std::ostream&,
                         const VariableDescription&,
                         const VariableBoundsDescription&,
                         const std::string_view,
                         const std::string_view,
                         const std::string_view,
                         const bool,
                         const bool);
  /*!
   * \param[out] os: output stream
   * \param[in] v: variable description
   * \param[in] n: name of the variable tested. If the variable describes an
   * array of variables, this argument may point to an element of this array.
   * \param[in] space_dimension: string containing the space dimension
   * \param[in] addThis: add "this->" in front of the variables
   * \param[in] checkEndOfTimeStepValue: also check the value at the end of
   * the time step given by the value of the variable plus its increment.
   */
  MFRONT_VISIBILITY_EXPORT
  void writePhysicalBoundsChecks(std::ostream&,
                                 const VariableDescription&,
                                 const std::string_view,
                                 const std::string_view,
                                 const bool,
                                 const bool);
  /*!
   * \param[out] os: output stream
   * \param[in] v: variable description
   * \param[in] bounds: physical bounds to be checked
   * \param[in] n: name of the variable tested. If the variable describes an
   * array of variables, this argument may point to an element of this array.
   * \param[in] space_dimension: string containing the space dimension
   * \param[in] addThis: add "this->" in front of the variables
   * \param[in] checkEndOfTimeStepValue: also check the value at the end of
   * the time step given by the value of the variable plus its increment.
   */
  MFRONT_VISIBILITY_EXPORT
  void writePhysicalBoundsChecks(std::ostream&,
                                 const VariableDescription&,
                                 const VariableBoundsDescription&,
                                 const std::string_view,
                                 const std::string_view,
                                 const bool,
                                 const bool);
  /*!
   * \brief print a `#line` pragma indicating a line number and a file name
   *
   * \param[os] os: output stream
   * \param[in] ln: line number
   * \param[in] f: file name
   */
  MFRONT_VISIBILITY_EXPORT
  void printLinePragma(std::ostream&, const std::size_t, std::string_view);

  /*!
   * \brief print a `#line` pragma indicating a line number and a file name
   *
   * \param[in] ln: line number
   * \param[in] f: file name
   */
  MFRONT_VISIBILITY_EXPORT std::string printLinePragma(const std::size_t,
                                                       std::string_view);
  /*!
   * \brief declare an alias to the PhysicalConstant class
   * \param[in] os: output stream
   * \param[in] d: material knowledge description
   * \param[in] numeric_type: numeric type
   * \param[in] use_quantities: boolean stating if quantities are used
   */
  MFRONT_VISIBILITY_EXPORT void writePhysicalConstantsAlias(
      std::ostream&,
      const MaterialKnowledgeDescription&,
      std::string_view,
      const bool);
  /*!
   * \return the given formula, in which the physical constants, such as
   * `Cste::R`, are those of the compatibility mode of the material knowledge
   * description.
   * \param[in] d: material knowledge description
   * \param[in] f: formula
   */
  MFRONT_VISIBILITY_EXPORT std::string selectPhysicalConstants(
      const MaterialKnowledgeDescription&, const std::string&);

  /*!
   * \return `true` if the constants added by `MFront` in the generated code use
   * `double` whatever the numeric type, as in Version 5.2.
   *
   * This is the case if the `5.2.0` compatibility mode is used, except if the
   * numeric type is given by the `@NumericType` keyword, which was introduced
   * in Version 6.0. This only affects the results obtained using `float`, for
   * instance with the `abaqusexplicit` interface.
   *
   * \param[in] d: material knowledge description
   */
  [[nodiscard]] MFRONT_VISIBILITY_EXPORT bool usesDoubleConstants(
      const MaterialKnowledgeDescription&);
  /*!
   * \return the strings to be written before and after a constant, or an
   * expression using constants, to convert it to the given type. Those strings
   * are empty if the `usesDoubleConstants` function returns `true`.
   *
   * \param[in] d: material knowledge description
   * \param[in] t: type
   */
  [[nodiscard]] MFRONT_VISIBILITY_EXPORT std::pair<std::string, std::string>
  getNumericTypeConversion(const MaterialKnowledgeDescription&,
                           const std::string_view = "NumericType");
  /*!
   * \return the `C++` translation of a formula used in a behaviour.
   *
   * The constants of the formula use `double`. The arguments of `min` and
   * `max` are converted to the type of an operation between such a constant and
   * the numeric type, except if the `usesDoubleConstants` function returns
   * `true`.
   *
   * \param[in] bd: behaviour description
   * \param[in] e: formula
   * \param[in] m: names of the variables in the generated code
   */
  MFRONT_VISIBILITY_EXPORT std::string getCxxFormula(
      const BehaviourDescription&,
      const tfel::math::Evaluator&,
      const std::map<std::string, std::string>&);
  /*!
   * \return the value of a variable of a formula used in a behaviour: a formula
   * only uses numbers without unit.
   *
   * \param[in] bd: behaviour description
   * \param[in] v: variable or expression, in the generated code
   */
  MFRONT_VISIBILITY_EXPORT std::string getFormulaVariableValue(
      const BehaviourDescription&, const std::string&);

  /*!
   * \brief write the contents of a generated file only if the file does
   * not exist or if its contents differ from the given contents.
   *
   * Several mfront processes may generate the files associated with an
   * external mfront file in the same directory (for instance when
   * several behaviours use the same external mfront file and are
   * compiled in parallel). Rewriting such a file which may be
   * concurrently opened by another process or by the compiler can lead
   * to spurious failures, in particular on Windows, and triggers
   * useless rebuilds. This function avoids both by only writing the
   * file when its contents actually change.
   *
   * \param[in] f: file name
   * \param[in] contents: contents of the file
   * \return true if the file has been written, false if it was
   * up-to-date.
   */
  MFRONT_VISIBILITY_EXPORT bool writeIfDifferentFromExistingFileContent(
      const std::string& f, const std::string& contents);

}  // end of namespace mfront

#include "MFront/CodeGeneratorUtilities.ixx"

#endif /* LIB_MFRONT_CODEGENERATORUTILITIES_HXX */
