/*!
 * \file Column.hxx
 *
 *  \date 23/05/2013
 *  \author Remy Petkantchin
 *
 *  \class Column
 *  \brief Treats the columns in files
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_TFELCHECK_COLUMN_HXX
#define LIB_TFELCHECK_COLUMN_HXX

#include <string>
#include <vector>
#include <memory>
#include <cstddef>

#include "TFEL/Check/TFELCheckConfig.hxx"
#include "TFEL/Utilities/CxxTokenizer.hxx"
#include "TFEL/Utilities/TextData.hxx"
#include "TFEL/Check/PCLogger.hxx"

namespace tfel::check {

  struct TFELCHECK_VISIBILITY_EXPORT Column {
    explicit Column(int);
    explicit Column(std::string);
    Column(Column&&) noexcept;
    Column(const Column&);
    Column& operator=(Column&&) noexcept;
    Column& operator=(const Column&);
    /*!
     * \brief returns the name of the column used in file. If name
     *        hasn't been given, returns number instead
     */
    [[nodiscard]] std::string getName() const;
    /*!
     * \brief returns the column values
     */
    [[nodiscard]] const std::vector<double>& getValues();
    /*!
     * \brief clears the values vector
     */
    void clearValues();
    /*!
     * \brief resize the values vector
     */
    void resizeValues(std::vector<double>::size_type size);
    /*!
     * \brief set the value at position i in the values vector
     */
    void setValue(unsigned pos, double value);
    /*!
     * \brief returns the filename
     */
    void setFilename(std::string);
    //! \return the filename
    [[nodiscard]] const std::string& getFilename() const;
    /*!
     * \return the numbers of the lines of the file from which the values
     * were read. This vector is empty if the values were not read in the
     * file, for instance after an interpolation.
     */
    [[nodiscard]] const std::vector<std::size_t>& getLineNumbers() const;
    //! \return the TextData used to create column
    [[nodiscard]] std::shared_ptr<const tfel::utilities::TextData> getData()
        const;
    //! \brief destructor
    virtual ~Column();

   private:
    //! the data from the column
    std::shared_ptr<tfel::utilities::TextData> data;
    //! the values contained in the column
    std::vector<double> values;
    //! the numbers of the lines of the file from which the values were read
    std::vector<std::size_t> lines;
    //! the name of the file which the column was built with
    std::string f;
    /*!
     * the name of the column in the file. It's
     * he number if the name wasn't given at
     * construction
     */
    std::string name;
    //! column number
    unsigned short num;
    //!
    bool byName;
  };

}  // end of namespace tfel::check

#endif /* LIB_TFELCHECK_COLUMN_HXX */
