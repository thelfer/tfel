/*!
 * \file   include/TFEL/Material/MechanicalBehaviourTraits.hxx
 * \brief  This file declares the MechanicalBehaviourTraits template class
 * \author Helfer Thomas
 * \date   10 Aug 2006
 * \copyright Copyright (C) 2006-present CEA, EDF R&D. All rights 
 * reserved. 
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef _LIB_TFEL_MATERIALTRAITS_H_
#define _LIB_TFEL_MATERIALTRAITS_H_ 

namespace tfel{
  
  namespace material {

    /*!
     * \class MechanicalBehaviourTraits
     * \brief Gives information about its Behaviour argument.
     * All behaviour shall specialise this class.
     * \param Behaviour.
     * \author Helfer Thomas
     * \date   10 Aug 2006
     */
    template<class Behaviour>
    struct MechanicalBehaviourTraits{
      /*!
       * Says if the traits class has been specialised 
       */
      static const bool is_defined = false;
      /*!
       * if true, the behaviour must provide a
       * compouteStressFreeExpansion method.
       */
      static const bool hasStressFreeExpansion = false;
      /*!
       * if true, the hasStressFreeExpansion must also be ture.
       */
      static const bool handlesThermalExpansion = false;
      /*!
       * Number of material properties.
       */
      static const unsigned short material_properties_nb = 0;
      /*!
       * Number of external variables.
       */
      static const unsigned short external_variables_nb  = 0;
      /*!
       * Number of internal variables.
       */
      static const unsigned short internal_variables_nb  = 0;
      /*!
       * Says if the Behaviour class uses quantities
       * \see qt.hxx
       */
      static const bool use_quantities = false;
      /*!
       * Says if the Behaviour class is able to compute a consistent
       * tangent operator. More precisely, this must be true if the
       * behaviour is able to compute an approximation of the
       * consistent tangent operator.
       */
      static const bool hasConsistentTangentOperator = false;
      /*!
       * Says if the consistent tangent operator computed by the
       * Behaviour class (if any) is symmetric. If true, we also
       * consider that all the possible stiffness matrix are
       * symmetric.
       */
      static const bool isConsistentTangentOperatorSymmetric = false;
      /*!
       * Says if the Behaviour class is able to compute a prediction
       * operator.
       */
      static const bool hasPredictionOperator = false;
      /*!
       * Says if the Behaviour class is able the compute a Time Step
       * Scaling factor
       */
      static const bool hasTimeStepScalingFactor = false;
    };

  } // end of namespace material

} // end of namespace tfel

#endif /* _LIB_TFEL_MATERIALTRAITS_H */

