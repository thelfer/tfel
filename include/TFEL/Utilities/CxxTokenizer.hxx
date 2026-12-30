/*!
 * \file   include/TFEL/Utilities/CxxTokenizer.hxx
 * \brief
 *
 * \author Thomas Helfer
 * \date 12/11/2006
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_TFEL_UTILITIES_CXXTOKENIZER_HXX
#define LIB_TFEL_UTILITIES_CXXTOKENIZER_HXX

#include <map>
#include <string>
#include <vector>
#include <iosfwd>
#include <string_view>

#include "TFEL/Config/TFELConfig.hxx"
#include "TFEL/Utilities/Token.hxx"
#include "TFEL/Utilities/CxxTokenizerOptions.hxx"

namespace tfel::utilities {

  /*!
   * \brief class in charge of reading a C++-style file and converting it
   * in tokens.
   *
   * The numeric literals which are read by the tokenizer are those of the
   * `C++11` and `C++14` standards: decimal, binary (`0b1010`) and hexadecimal
   * (`0x1F`) integer literals, with the `u`, `U`, `l`, `L`, `ll`, `LL`, `ul`,
   * `uL`, `llu`, ... suffixes, decimal floating point literals (`1.5`, `1.`,
   * `.5`, `1e5`, `1.5e-3`, ...), with the `f`, `F`, `l` and `L` suffixes,
   * hexadecimal floating point literals (`0x1.8p3`), whose exponent, which is
   * introduced by `p` or `P`, is required, and the suffixes of the user defined
   * literals, which shall begin with an underscore (`1_km`).
   *
   * The digit separators of the `C++14` literals are supported: the value of a
   * number token does not hold them: `@IterMax 1'000;` gives the number token
   * `1000`, whose value is therefore not the substring of the line taken at
   * the offset of this token. The offsets of the tokens remain those of the
   * file, whatever the numbers which precede them, so that a source code can
   * be rewritten from the offsets of its tokens, as the `MFront` interfaces
   * for `Abaqus`, `Aster` and `CalculiX` do.
   *
   * The value of a number token holds the suffixes of the literal whose
   * spelling it is: the token `1'000'000u_km` holds both the `u` suffix, which
   * tells the type of the value of the literal, and the `_km` suffix of the
   * user defined literal. The `readInt`, `readUnsignedInt` and `readDouble`
   * methods read the value of a literal discarding those suffixes, which
   * `extractNumberTypeSuffix` and `extractNumberUserDefinedLiteral` return.
   *
   * Four deviations of `C++` are maintained for the numeric literals, see
   * issue #1460:
   *
   * - the sign of a literal is a part of the token which holds it, so that an
   *   unsigned literal can not be signed: `-2U` is rejected whereas `C++` reads
   *   it as the negation of the `unsigned` literal `2U`,
   *
   * - a number with a leading zero is read as a decimal integer: the octal
   *   literals are not supported, as they are a notorious source of errors and
   *   as the metadata of the `MFront` files use decimal numbers with leading
   *   zeros, as in `@Date 06/07/2015;`,
   *
   * - an identifier which follows a numeric literal is not a part of this
   *   literal, unless it begins with one of the characters which may introduce
   *   a suffix, as the `f` of `2f`, which is rejected. The maximal munch rule
   *   of the preprocessing tokens, which states that a token is the longest
   *   sequence of characters which can build one, is hence not applied as
   *   strictly as `C++` does it: the tokenizer is also used to read free form
   *   texts, as the `@Description` blocks of the `MFront` files, in which a
   *   number is often followed by an identifier, as `5Cr` or `21st`,
   *
   * - the suffixes of the floating point types of `C++23`, as `f32` or `df32`,
   *   and those of the decimal floating point types of the `C` extensions, as
   *   `dd`, are not supported.
   *
   * Several other deviations are maintained for the remaining constructs, which
   * are the punctuators, the character literals, the quoted strings and the
   * preprocessor:
   *
   * - the `..` punctuator, which is the range separator specific to `MFront`,
   *   as in `n=0..10`, is read after the `...` punctuator, the ellipsis of the
   *   variadic arguments, which is the longest sequence of characters which
   *   builds a punctuator at that position. A number followed by a range
   *   separator is rejected since the maximal munch of the grammar builds the
   *   number `1.` first, which the `.` punctuator may not follow, so that
   *   `1..2` gives an error and not the `1`, `..` and `2` tokens,
   *
   * - a character literal holds one character, which is either a character of
   *   the source character set or an escape sequence, as `'\n'`, `'\x41'`,
   *   `'\101'` or `'\u00e9'`: the multi-character character constants, as
   *   `'ab'`, which a `C++` compiler only supports, are rejected since such a
   *   sequence of characters is that of a free form text, as the apostrophe of
   *   `don't`. The value of an escape sequence is not checked against that of
   *   the character type: `'\400'` is out of the range of a `signed char` and
   *   `'\q'` is an unknown escape sequence, which are diagnostics of a
   *   compiler, and both are accepted by the tokenizer,
   *
   * - the escape sequences of a quoted string are neither interpreted nor
   *   checked, contrary to those of a character literal: the only character
   *   which is looked for is that which closes the string, so that `"\users"`
   *   and `"a\x"`, which no compiler accepts, are valid string literals. It
   *   allows the paths of the Windows files, as `"C:\users\jdoe"`, to be read
   *   although they hold no valid escape sequence. The prefix of an encoded
   *   string, as the `u8` of `u8"text"`, and the suffix of a user defined
   *   literal, as the `_km` of `"text"_km`, are read as separate identifier
   *   tokens, whereas `C++` reads a single token: as for the numeric literals,
   *   the value of the string token is that of the characters between the
   *   quotes, whether the literal holds a prefix or a suffix,
   *
   * - the tokenizer reads a line at a time, so that a backslash which ends a
   *   line, that is the line splicing of the preprocessor, does not join the
   * two lines: `a\` followed by `b` gives the `a`, `\` and `b` tokens and not
   * the `ab` identifier. It is the same for the unterminated comments and raw
   *   string literals, which are not errors: the remainder of the line is kept
   *   and the caller checks the state of the tokenizer once the end of the file
   *   is reached, see issue #1395,
   *
   * - a preprocessor directive is introduced by the `#` punctuator followed by
   *   one of the keywords of the preprocessor, as `define` or `include`: a line
   *   directive, as `# 1 "file.mfront"`, which is valid `C++`, is rejected
   * since `1` is not such a keyword. The `#` character is not a separator of
   * the tokenizer, so that `A##_sfx` is a single identifier token and not the
   * token pasting operator between the `A` and `_sfx` identifiers,
   *
   * - the `$` character and the characters of the UTF-8 encoding are accepted
   *   in an identifier, as in `a$b` or `café`, which the `C++` standard does
   *   not allow and a `C++` compiler accepts as an extension, whereas a
   *   universal character name is accepted in a character literal, as
   *   `'\u00e9'`, and rejected in an identifier, so that `h\u00e9l` gives an
   *   error,
   *
   * - the digraphs, as `<:` for `[` or `?:` for `or`, which `g++` accepts at
   *   every language level, and the trigraphs, as `??(` for `[`, which a `C++`
   *   compiler only supports on request, are not supported: they give the
   * tokens of the punctuators they are made of, as the `<` and `:` tokens of
   * `<:`. The value of a token being that of the characters it holds, the `[`
   * token which is the equivalent of `<:` could not be given without
   * translating this text.
   *
   * The punctuators of `C++` are read as a single token, from the longest one
   * to the shortest one, since a preprocessing token is the longest sequence of
   * characters which can build one: `<<=`, `>>=`, `<=>`, `&=`, `^=` and the
   * ellipsis, `...`, are single tokens. The `~` punctuator is a separator, as
   * the
   * `!` and `&` ones are, so that `~y` gives two tokens and not the `~y`
   * identifier. The `##` punctuator of the token pasting operator of the
   * preprocessor is read too, as in `#define SUFFIX(A) A ## _sfx`, see issue
   * #1460.
   *
   * The classification of the characters of a line, which tells those which
   * separate two tokens from those which build an identifier or a number, is
   * that of the `C` locale and not that of the locale of the process: a file
   * gives the same tokens and the same values whatever the locale is, as a
   * `C++` compiler does. The decimal point of a floating point literal is hence
   * always `.`, whereas the locale of the process may require a comma to read a
   * number, as in the French locale, see the documentation of
   * `CxxTokenizer::readDouble` and `tfel::utilities::convert<double>`.
   */
  struct TFELUTILITIES_VISIBILITY_EXPORT CxxTokenizer
      : protected CxxTokenizerOptions {
    //! a simple alias
    using TokensContainer = std::vector<Token>;
    //! a simple alias
    using const_iterator = TokensContainer::const_iterator;
    //! a simple alias
    using size_type = TokensContainer::size_type;
    //! \brief options used to parse an identifier
    struct IsValidIdentifierOptions {
      //! \brief treat `.` as a separator
      bool allowDotCharacter = false;
      //! \brief treat `+` as a separator
      bool allowPlusSign = false;
      //! \brief treat `-` as a separator
      bool allowMinusSign = false;
      // \brief boolean stating if C++ keywords are allowed
      bool allowCxxKeywords = true;
    };
    /*!
     * \return true if the given string is a valid variable name.
     *
     * The characters which are letters and those which are decimal digits are
     * those of the `C` locale and not those of the locale of the process, so
     * that the same string is a valid identifier or not whatever the locale of
     * the process is, see the description of the `CxxTokenizer` class.
     *
     * \param[in] s : variable name
     * \param[in] opts : options
     */
    static bool isValidIdentifier(std::string_view,
                                  const IsValidIdentifierOptions &);
    /*!
     * \return true if the given string is a valid variable name.
     * \param[in] s : variable name
     * \param[in] b : boolean telling if C++ keywords are allowed.
     */
    static bool isValidIdentifier(std::string_view, const bool = true);
    /*!
     * \brief options used to read the value of a number token
     *
     * The value of a number token is the spelling of the literal it holds,
     * whose digit separators are removed and whose suffixes are kept, as
     * `1'000'000u_km`, see the description of the `CxxTokenizer` class. These
     * options tell which suffixes are removed from the spelling before the
     * value of the literal is read: a literal holding a suffix which can not be
     * discarded is rejected.
     */
    struct TFELUTILITIES_VISIBILITY_EXPORT ParseNumberArgument {
      /*!
       * \brief default constructor: the type suffix of the literal and that of
       * a user defined literal are both discarded
       */
      ParseNumberArgument();
      //! \brief discard the suffix of an integer or floating point literal
      bool discard_type_suffix = true;
      //! \brief discard the suffix of a user defined literal
      bool discard_user_defined_literal = true;
    };
    /*!
     * \return the type suffix of the literal which the given number token
     * holds, that is that of an integer literal, as `u`, `l` or `ull`, or that
     * of a floating point literal, as `f` or `L`
     * \param[in] t: token
     * \throw std::runtime_error if the given token is not a number
     *
     * The tokens `3u`, `1l` and `0x10UL` give `u`, `l` and `UL`, those of
     * `1.5f` and `1e5L` give `f` and `L` and those of `3`, `1.5` or
     * `1'000'000_km` give an empty string: the suffix of a user defined literal
     * is not a type suffix, see `extractNumberUserDefinedLiteral`.
     */
    static std::string extractNumberTypeSuffix(const Token &);
    /*!
     * \return the suffix of the given number token if it holds a user defined
     * literal, that is a suffix which starts with an underscore
     * \param[in] t: token
     * \throw std::runtime_error if the given token is not a number
     *
     * The token `1_km` gives `_km`, that of `1'000'000u_km` gives `_km` and
     * those of `1`, `3u` or `1.5e-3f` give an empty string: the suffix of a
     * user defined literal is any sequence of characters which is neither a
     * digit, a digit separator nor a suffix of an integer or floating point
     * literal, which is the way the tokenizer reads such a literal, see issue
     * #1460.
     */
    static std::string extractNumberUserDefinedLiteral(const Token &);
    /*!
     * \brief an helper method throwing an exception if the given
     * iterator is egal to the third argument (which shall point
     * after the last token of the line)
     * \param[in] method : calling method name
     * \param[in] p  : iterator to the current token
     * \param[in] pe : iterator pointing after the last token of the
     * line
     * \throw std::runtime_error if the given iterator is egal to
     * the third argument
     */
    static void checkNotEndOfLine(const std::string &,
                                  const_iterator &,
                                  const const_iterator);
    /*!
     * \brief an helper method throwing an exception if the given
     * iterator is egal to the fourth argument (which shall point
     * after the last token of the line)
     * \param[in] method : calling method name
     * \param[in] error  : error message
     * \param[in] p  : iterator to the current token
     * \param[in] pe : iterator pointing after the last token of the
     * line
     * \throw std::runtime_error if the given iterator is egal to
     * the fourth argument
     */
    static void checkNotEndOfLine(const std::string &,
                                  const std::string &,
                                  const_iterator &,
                                  const const_iterator);
    /*!
     * \brief an helper method throwing an exception if the given
     * iterator is egal to the fourth argument (which shall point
     * after the last token of the line) or if the given token is
     * not equal to the expected value
     * \param[in] method : calling method name
     * \param[in] value  : expected value
     * \param[in] p  : iterator to the current token
     * \param[in] pe : iterator pointing after the last token of the
     * line
     * \throw std::runtime_error if the given iterator is egal to
     * the fourth argument
     */
    static void readSpecifiedToken(const std::string &,
                                   const std::string &,
                                   const_iterator &,
                                   const const_iterator);
    /*!
     * \brief an helper method to extract an unsigned int from the
     * given token
     * \param[in] p  : iterator to the current token
     * \param[in] pe : iterator pointing after the last token of the
     * line
     * \return the extracted value
     * \throw std::runtime_error if the given iterator is egal to
     * the second argument or if the token does not hold the value of
     * an integer literal in the range of the type
     *
     * The value of a decimal, binary or hexadecimal integer literal is read,
     * whatever the suffixes of its spelling: those which tell the type of the
     * literal, as the `ul` of `0x10ul`, and that of a user defined literal, as
     * the `_km` of `1'000'000u_km`, are not a part of its value. A fractional
     * part or an exponent is rejected, even if it does not change the value of
     * the literal, as in `3.0`. The octal literals are not supported, see the
     * description of the `CxxTokenizer` class.
     *
     * \see `readUnsignedInt(const Token &, const ParseNumberArgument &)`
     */
    static unsigned int readUnsignedInt(const_iterator &, const const_iterator);
    /*!
     * \brief read the value of a number token as an integer
     * \param[in] t:    token
     * \param[in] args: how the spelling of the literal is interpreted
     * \return the extracted value
     * \throw std::runtime_error if the given token is not a number, if it holds
     * a literal with a type suffix and `discard_type_suffix` is false, if it
     * holds a user defined literal and `discard_user_defined_literal` is false
     * or if the value of the literal can not be read
     *
     * The value of a decimal, binary or hexadecimal integer literal is read, as
     * `3u`, `0b1'000` or `0x10ul`. A fractional part or an exponent is
     * rejected, even if it does not change the value of the literal, as in
     * `3.0`. The octal literals are not supported, see the description of the
     * `CxxTokenizer` class.
     */
    static int readInt(const Token &,
                       const ParseNumberArgument & = ParseNumberArgument{});
    /*!
     * \brief read the value of a number token as an unsigned integer
     * \param[in] t:    token
     * \param[in] args: how the spelling of the literal is interpreted
     * \return the extracted value
     * \throw std::runtime_error if the given token is not a number, if it holds
     * a literal with a type suffix and `discard_type_suffix` is false, if it
     * holds a user defined literal and `discard_user_defined_literal` is false
     * or if the value of the literal can not be read
     *
     * The value of a decimal, binary or hexadecimal integer literal is read, as
     * `3u`, `0b1'000` or `0x10ul`. A fractional part or an exponent is
     * rejected, even if it does not change the value of the literal, as in
     * `3.0`. The octal literals are not supported, see the description of the
     * `CxxTokenizer` class.
     */
    static unsigned int readUnsignedInt(
        const Token &, const ParseNumberArgument & = ParseNumberArgument{});
    /*!
     * \brief read the value of a number token as a floating point number
     * \param[in] t:    token
     * \param[in] args: how the spelling of the literal is interpreted
     * \return the extracted value
     * \throw std::runtime_error if the given token is not a number, if it holds
     * a literal with a type suffix and `discard_type_suffix` is false, if it
     * holds a user defined literal and `discard_user_defined_literal` is false
     * or if the value of the literal can not be read
     *
     * The value of a decimal or hexadecimal floating point literal is read, as
     * `1.5f`, `1e5L` or `0x1.8p3`, and that of an integer literal, with the
     * radix which its base prefix introduces, as `3`, `3u`, `0b101` or `0x10`.
     * The digit separators of the literal are ignored, see the description of
     * the `CxxTokenizer` class. The value is read in the `C` locale: the
     * decimal point of a floating point literal is always `.`, whatever the
     * locale of the process is, see `tfel::utilities::convert<double>`.
     */
    static double readDouble(
        const Token &, const ParseNumberArgument & = ParseNumberArgument{});
    /*!
     * \brief an helper method to extract a string from the
     * given token
     * \param[in] p  : iterator to the current token
     * \param[in] pe : iterator pointing after the last token of the
     * line
     * \return the extracted value
     * \throw std::runtime_error if the given iterator is egal to
     * the second argument or if the given token is not a string
     */
    static std::string readString(const_iterator &, const const_iterator);
    /*!
     * \brief an helper method to extract a set of values from the
     * given as an array
     * \param[in] method : calling method name
     * \param[in]  p  : iterator to the current token
     * \param[in]  pe : iterator pointing after the last token of the
     * line
     * \throw std::runtime_error if the given iterator is egal to
     * the second argument or if the given token is not a string
     */
    static std::vector<std::string> readArray(const std::string &,
                                              const_iterator &,
                                              const const_iterator);
    /*!
     * \brief an helper method to extract a set of values from the
     * given as an array
     * \param[in] method : calling method name
     * \param[out] v  : the extracted array
     * \param[in]  p  : iterator to the current token
     * \param[in]  pe : iterator pointing after the last token of the
     * line
     * \throw std::runtime_error if the given iterator is egal to
     * the second argument or if the given token is not a string
     */
    static void readArray(const std::string &,
                          std::vector<std::string> &,
                          const_iterator &,
                          const const_iterator);
    /*!
     * \brief extract a list of token
     * \param[in]  m  : calling method name (used for error message)
     * \param[in]  db : beginning delimiter
     * \param[in]  de : end delimiter
     * \param[in]  p  : iterator to the current token
     * \param[in]  pe : iterator pointing after the last token of the
     * line
     */
    static std::vector<Token> readList(const std::string &,
                                       const std::string &,
                                       const std::string &,
                                       const_iterator &,
                                       const const_iterator);
    /*!
     * \brief extract a list of token
     * \param[out] l  : list read
     * \param[in]  m  : calling method name (used for error message)
     * \param[in]  db : beginning delimiter
     * \param[in]  de : end delimiter
     * \param[in]  p  : iterator to the current token
     * \param[in]  pe : iterator pointing after the last token of the
     * line
     */
    static void readList(std::vector<Token> &,
                         const std::string &,
                         const std::string &,
                         const std::string &,
                         const_iterator &,
                         const const_iterator);
    /*!
     * \brief an helper method to extract a set of values from the
     * given as an array
     * \param[out] v  : the extracted array
     * \param[in]  p  : iterator to the current token
     * \param[in]  pe : iterator pointing after the last token of the
     * line
     * \throw std::runtime_error if the given iterator is egal to
     * the second argument or if the given token is not a string
     */
    static std::vector<std::string> readStringArray(const_iterator &,
                                                    const const_iterator);
    /*!
     * \brief an helper method to extract a double from the given
     * token
     * \param[in] p  : iterator to the current token
     * \param[in] pe : iterator pointing after the last token of the
     * line
     * \return the extracted value
     * \throw std::runtime_error if the given iterator is egal to
     * the second argument or if the token does not hold the value of
     * a number which can be read as a floating point number
     *
     * The value of a decimal or hexadecimal floating point literal is read,
     * whatever the suffixes of its spelling, as `1.5`, `1e5L` or `0x1p3f`, and
     * that of an integer literal, with the radix which its base prefix
     * introduces, as `3`, `1l` or `0b101`. The digit separators and the
     * suffixes of the literal are not a part of its value, as if the default
     * options of `ParseNumberArgument` were used.
     *
     * \see `readDouble(const Token &, const ParseNumberArgument &)`
     */
    static double readDouble(const_iterator &, const const_iterator);
    /*!
     * \brief an helper method to extract a int from the given
     * token
     * \param[in] p  : iterator to the current token
     * \param[in] pe : iterator pointing after the last token of the
     * line
     * \return the extracted value
     * \throw std::runtime_error if the given iterator is egal to
     * the second argument or if the token does not hold the value of
     * an integer literal in the range of the type
     *
     * The value of a decimal, binary or hexadecimal integer literal is read,
     * whatever the suffixes of its spelling: those which tell the type of the
     * literal, as the `ul` of `0x10ul`, and that of a user defined literal, as
     * the `_km` of `1'000'000u_km`, are not a part of its value. A fractional
     * part or an exponent is rejected, even if it does not change the value of
     * the literal, as in `3.0`. The octal literals are not supported, see the
     * description of the `CxxTokenizer` class.
     *
     * \see `readInt(const Token &, const ParseNumberArgument &)`
     */
    static int readInt(const_iterator &, const const_iterator);
    //! \brief default constructor
    CxxTokenizer();
    /*!
     * \brief constructor with options
     * \param[in] o: options
     */
    explicit CxxTokenizer(const CxxTokenizerOptions &);
    /*!
     * \brief constructor from a file
     * \param[in] f : file name
     */
    explicit CxxTokenizer(const std::string &);
    /*!
     * \brief constructor from a file
     * \param[in] f : file name
     * \param[in] o: options
     */
    CxxTokenizer(const std::string &, const CxxTokenizerOptions &);
    /*!
     * \brief import the specified tokens
     * \param[in] p : iterator to the first token
     * \param[in] pe : iterator past the last token
     */
    template <typename InputIterator>
    void import(const InputIterator, const InputIterator);
    /*!
     * \brief analyse the string given
     * all previous tokens are erased
     *
     * The line numbers of the tokens of the string start at the first line:
     * tokenizing a file with several calls to this method, a call per line,
     * gives the same tokens as tokenizing its whole contents with a single
     * call, but the lines of those tokens are those of the line the call is
     * given. A caller who wants to keep the line numbering of a file shall use
     * the parseStream method, which takes the current line number as an
     * argument.
     *
     * \param[in] s : string to be parsed
     */
    void parseString(const std::string &);
    /*!
     * \brief import the specified file
     * \param[in] f : file name
     */
    void openFile(const std::string &);
    /*!
     * \brief print the stored tokens to the specified stream
     * \param[out] out : output stream
     */
    void printFileTokens(std::ostream &) const;
    /*!
     * \brief assume that a C-style comment was opened at the
     * beginning of the processing.
     * This is usefull when parsing a file line by line
     * \param[in] b: boolean
     */
    void setCStyleCommentOpened(const bool);
    /*!
     * \return is a C-style comment is opened at the
     * the end of the processing.
     * This is usefull when parsing a file line by line
     *
     * A `C` style comment may span several lines: a comment which is not
     * closed on the line where it opens does not make the tokenizer throw.
     * The state of the tokenizer is left open and the lines which follow are
     * gathered in the value of the comment token until the comment is closed,
     * which is what allows tokenizing a file line by line. A file which ends
     * inside a comment is thus accepted, on the contrary to a quoted string or
     * to a character literal which are rejected when they are not closed in
     * their line: the caller is responsible for checking the state of the
     * tokenizer when the end of the file is reached, as this method does. See
     * issue #1395.
     */
    [[nodiscard]] bool isCStyleCommentOpened() const;
    /*!
     * \brief assume that a raw string was opened at the
     * beginning of the processing.
     *
     * This is usefull when parsing a file line by line
     *
     * \param[in] b: boolean
     *
     * \note the raw string delimiter is set empty.
     */
    void setRawStringOpened(const bool);
    /*!
     * \brief set the raw string deliminter. This
     * assume that a raw string was opened at the
     * beginning of the processing, i.e. sets
     * the `rawStringOpened` boolean to true.
     *
     * \param[in] d: new delimiter
     *
     * \note the raw string delimiter is set empty.
     */
    void setRawStringDelimiter(std::string_view);
    /*!
     * \return is a raw string is opened at the
     * the end of the processing.
     * This is usefull when parsing a file line by line
     *
     * The raw string literals behave as the `C` style comments: a literal
     * which is not closed when the end of the contents is reached does not
     * make the tokenizer throw and leaves the state of the tokenizer open. A
     * file which ends inside a raw string literal is thus accepted: the caller
     * is responsible for checking the state of the tokenizer when the end of
     * the file is reached, as this method does, `getCurrentRawStringDelimiter`
     * giving the delimiter of the opened literal. See issue #1395.
     */
    [[nodiscard]] bool isRawStringOpened() const;
    /*!
     * \return the current raw string delimiter.
     * This is usefull when parsing a file line by line
     */
    [[nodiscard]] std::string getCurrentRawStringDelimiter() const noexcept;
    /*!
     * \brief remove all comment tokens
     *
     * The values of the removed comments of the kind Token::Comment are
     * gathered in the comments data member: a line may hold several such
     * comments, which are gathered in the order they appear in the line,
     * separated by a space character.
     */
    void stripComments();
    /*!
     * \brief clear the object
     */
    void clear();
    /*!
     * \brief set if char tokens shall be treated as string tokens
     * \param[in] b : boolean telling if char tokens shall be
     * treated as string tokens
     */
    void treatCharAsString(const bool);
    /*!
     * \brief set if the comment boundaries must be left in the
     * resulting tokens.
     * \param[in] b : boolean telling if char tokens shall be
     * treated as string tokens
     */
    void keepCommentBoundaries(const bool);
    /*!
     * \brief set if '.' shall be treated as as sperator
     * \param[in] b : boolean telling if '.' shall be treated as as
     * sperator
     */
    void treatDotAsSeparator(const bool);
    /*!
     * \brief set if '+' shall be treated as as sperator
     * \param[in] b : boolean telling if '+' shall be treated as as
     * separator
     */
    void treatPlusAsSeparator(const bool);
    /*!
     * \brief set if '-' shall be treated as as sperator
     * \param[in] b : boolean telling if '-' shall be treated as as
     * separator
     */
    void treatMinusAsSeparator(const bool);
    /*!
     * \brief set if successive strings shall be merged
     * \param[in] b : boolean
     */
    void mergeStrings(const bool);
    /*!
     * \brief set if tokens shall be split to extract numbers
     * \param[in] b : boolean telling numbers shall be extracted
     * from tokens
     */
    void extractNumbers(const bool);
    /*!
     * \brief add a new separator
     * \param[in] s: separator
     */
    void addSeparator(const std::string &);
    /*!
     * \brief apply the given substitutions by calling `replace_all` on the
     * values hold by the standard and string tokens.
     *
     * \param[in] substitutions: list of substitutions
     */
    void substitute(const std::map<std::string, std::string> &);
    //! \return true if the token list is empty
    [[nodiscard]] bool empty() const;
    //! \return an iterator to the first token
    [[nodiscard]] const_iterator begin() const;
    //! \return an iterator past the last token
    [[nodiscard]] const_iterator end() const;
    //! \return an iterator to the first token
    [[nodiscard]] const_iterator cbegin() const;
    //! \return an iterator past the last token
    [[nodiscard]] const_iterator cend() const;
    /*!
     * \return the ith token
     * \param[in] i : index
     * \throw an exception if i>=this->size()
     */
    [[nodiscard]] const Token &operator[](const size_type) const;
    //! \return the number of token
    [[nodiscard]] size_type size() const;
    //! \brief destructor
    virtual ~CxxTokenizer();

   protected:
    [[nodiscard]] static bool isValidFunctionIdentifier(const std::string &,
                                                        const bool = true);
    /*!
     * \brief tokenize the lines of a stream
     *
     * The lines are tokenized from the current position of the stream and n is
     * increased by the number of lines which have been tokenized. The last line
     * of a stream may not be terminated by an end of line character: such a
     * line is tokenized as the others. On the contrary, an end of line
     * character at the very end of a stream does not introduce an additional
     * empty line, so that tokenizing a stream gives the same tokens as
     * tokenizing its contents line by line, up to the line numbers, which are
     * those of the stream.
     *
     * \param[in]     in:   input stream
     * \param[in,out] n:    line number
     * \param[in]     from: origin of the stream
     */
    virtual void parseStream(std::istream &,
                             Token::size_type &,
                             const std::string &);
    /*!
     * \param[in] l:    line
     * \param[in] n:    line number
     * \param[in] from: origin of the stream
     */
    virtual void splitLine(const std::string &, const Token::size_type);

    virtual void parseChar(Token::size_type &,
                           std::string::const_iterator &,
                           const std::string::const_iterator,
                           const Token::size_type);
    virtual void parseString(Token::size_type &,
                             std::string::const_iterator &,
                             const std::string::const_iterator,
                             const Token::size_type,
                             const char);
    virtual void parseCComment(Token::size_type &,
                               std::string::const_iterator &,
                               const std::string::const_iterator,
                               const Token::size_type);
    virtual void parseCxxComment(Token::size_type &,
                                 std::string::const_iterator &,
                                 const std::string::const_iterator,
                                 const Token::size_type);
    virtual void try_join(Token::size_type &,
                          std::string::const_iterator &,
                          const std::string::const_iterator,
                          const Token::size_type,
                          const char);
    virtual void try_join(Token::size_type &,
                          std::string::const_iterator &,
                          const std::string::const_iterator,
                          const Token::size_type,
                          const char,
                          const char);
    /*!
     * \brief read a number
     *
     * The digit separators of the `C++14` integer literals are removed from
     * the value of the token: `1'000` gives the value `1000`, see the
     * description of the class.
     *
     * \param[in,out] o:  offset in the line
     * \param[in,out] p:  iterator to the current character
     * \param[in]     pe: iterator past the end of the line
     * \param[in]     n:  line number
     */
    virtual void parseNumber(Token::size_type &,
                             std::string::const_iterator &,
                             const std::string::const_iterator,
                             const Token::size_type);
    virtual void parsePreprocessorDirective(Token::size_type &,
                                            std::string::const_iterator &,
                                            const std::string::const_iterator,
                                            const std::string::const_iterator,
                                            const Token::size_type);
    virtual void parseStandardLine(Token::size_type &,
                                   std::string::const_iterator &,
                                   const std::string::const_iterator,
                                   const std::string::const_iterator,
                                   const Token::size_type);
    /*!
     * \brief read the contents of a raw string literal, which starts at the
     * current iterator, past the opening `R"delim(` prefix
     *
     * The value of the token holds the whole literal, from the `R` delimiter
     * to the closing `"` included, as for a quoted string, and its offset is
     * that of the `R`, see issue #1390. The opening prefix is restored from the
     * delimiter of the literal, which the caller has read and kept in
     * `currentRawStringDelimiter`.
     *
     * \param[in,out] o:  current offset in line
     * \param[in,out] p:  current iterator
     * \param[in]     pe: iterator past the last character in the line
     * \param[in]     n:  current line number
     * \param[in]     ro: offset of the `R` which opens the literal
     */
    virtual void parseRawString(Token::size_type &,
                                std::string::const_iterator &,
                                const std::string::const_iterator,
                                const Token::size_type,
                                const Token::size_type);
    std::vector<std::string> additional_separators;
    //! list of tokens read
    TokensContainer tokens;
    /*!
     * \brief store the comments which have been removed by the stripComments
     * method. The key of the map is the line a comment starts on and the value
     * is the values of the comments of this line, in the order they appear in
     * the line, separated by a space character.
     *
     * The empty comments, that is a `//` comment or a `C` style comment whose
     * contents is empty, bring nothing and are then not stored: a line whose
     * only comment is empty gives no entry in this map.
     */
    std::map<Token::size_type, std::string> comments;
    /*!
     * \brief if true, a cStyle comment what opened when the last line
     * treatment was finised
     */
    bool cStyleCommentOpened = false;
    /*!
     * if true, a cStyle comment what opened when the last line
     * treatment was finised
     */
    bool rawStringOpened = false;
    //! \brief name of the current delimiter for a raw string
    std::string currentRawStringDelimiter;

  };  // end of struct CxxTokenizer

}  // end of namespace tfel::utilities

#include "TFEL/Utilities/CxxTokenizer.ixx"

#endif /* LIB_TFEL_UTILITIES_CXXTOKENIZER_HXX */
