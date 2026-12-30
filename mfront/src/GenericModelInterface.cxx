/*!
 * \file   mfront/src/GenericModelInterface.cxx
 * \brief
 * \author Thomas Helfer
 * \date 28/04/2022
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include <fstream>
#include <algorithm>
#include "TFEL/Raise.hxx"
#include "TFEL/Config/GetInstallPath.hxx"
#include "TFEL/System/System.hxx"
#include "TFEL/Material/ModellingHypothesis.hxx"
#include "MFront/MFrontDebugMode.hxx"
#include "MFront/CodeGeneratorUtilities.hxx"
#include "MFront/FileDescription.hxx"
#include "MFront/SupportedTypes.hxx"
#include "MFront/VariableDescription.hxx"
#include "MFront/TargetsDescription.hxx"
#include "MFront/GenericBehaviourSymbolsGenerator.hxx"
#include "MFront/GenericBehaviourInterface.hxx"
#include "MFront/GenericModelInterface.hxx"

namespace mfront {

  static bool isRealParameter(const VariableDescription& p) {
    return (p.type == "double") || (p.isScalar());
  }  // end of isRealParameter

  static bool hasRealParameters(const ModelDescription& md) {
    if (areParametersTreatedAsStaticVariables(md)) {
      return false;
    }
    for (const auto& p : md.parameters) {
      if (isRealParameter(p)) {
        return true;
      }
    }
    return false;
  }  // end of hasRealParameters

  static std::string getHeaderGuard(const ModelDescription& md) {
    auto header = std::string{"LIB_GENERICMODEL_"};
    if (!md.library.empty()) {
      header += "_";
      header += makeUpperCase(md.library);
    }
    if (!md.material.empty()) {
      header += "_";
      header += makeUpperCase(md.material);
    }
    header += "_";
    header += makeUpperCase(md.className);
    header += "_HXX";
    return header;
  }  // end of getHeaderGuard

  static bool useQuantities(const ModelDescription& md) {
    return md.use_qt.has_value() ? *(md.use_qt) : false;
  }  // end of useQuantities

  /*!
   * \brief write the aliases of the scalar types
   * \param[out] os: output stream
   * \param[in] md: model description
   * \param[in] t: numeric type. If this type is `NumericType`, the aliases are
   * written in a class which is a template on a parameter having this name.
   */
  static void writeScalarStandardTypedefs(std::ostream& os,
                                          const ModelDescription& md,
                                          const std::string& t) {
    const auto use_qt = useQuantities(md) ? "true" : "false";
    os << "[[maybe_unused]] static constexpr auto use_qt = " << use_qt << ";\n";
    if (t != "NumericType") {
      os << "using NumericType [[maybe_unused]] = " << t << ";\n";
    }
    for (const auto& a : getScalarTypeAliases()) {
      os << "using " << a << " [[maybe_unused]] = typename "
         << "tfel::config::ScalarTypes<" << t << ", " << use_qt << ">::" << a
         << ";\n";
    }
  }  // end of writeScalarStandardTypedefs

  GenericModelInterface::GenericModelInterface() = default;

  std::string GenericModelInterface::getLibraryName(
      const ModelDescription& md) const {
    if (md.library.empty()) {
      if (!md.material.empty()) {
        return md.material + "-generic";
      } else {
        return "Model";
      }
    }
    return md.library + "-generic";
  }  // end of getLibraryName

  std::string GenericModelInterface::getName() {
    return "generic";
  }  // end of getName

  void GenericModelInterface::setOptions(const DataMap& opts) {
    if (!opts.empty()) {
      tfel::raise("no options expected for interface '" + this->getName() +
                  "'");
    }
  }  // end of setOptions

  std::vector<std::string> GenericModelInterface::getSupportedNumericTypes()
      const {
    return {"float", "double", "long double"};
  }  // end of getSupportedNumericTypes

  std::pair<bool, GenericModelInterface::tokens_iterator>
  GenericModelInterface::treatKeyword(const std::string& k,
                                      const std::vector<std::string>& i,
                                      tokens_iterator current,
                                      const tokens_iterator) {
    tfel::raise_if(
        (std::find(i.begin(), i.end(), "generic") != i.end()) ||
            (std::find(i.begin(), i.end(), "Generic") != i.end()),
        "GenericModelInterface::treatKeyword: unsupported keyword '" + k + "'");
    return {false, current};
  }  // end of treatKeyword

  void GenericModelInterface::declareReservedNames(std::set<std::string>&) {
  }  // end of declareReservedNames

  void GenericModelInterface::writeOutputFiles(const FileDescription& fd,
                                               const ModelDescription& md) {
    this->writeHeaderFile(fd, md);
    this->writeSourceFile(fd, md);
  }  // end of writeOutputFiles

  void GenericModelInterface::writeHeaderFile(const FileDescription& fd,
                                              const ModelDescription& md) {
    using tfel::material::ModellingHypothesis;
    auto raise = [](const std::string& m) {
      tfel::raise("GenericModelInterface::writeHeaderFile: " + m);
    };
    tfel::system::systemCall::mkdir("include/MFront");
    tfel::system::systemCall::mkdir("include/MFront/GenericModel");
    const auto name = md.library + md.className;
    const auto header = name + "-generic.hxx";
    std::ofstream os("include/MFront/GenericModel/" + header);
    if (!os) {
      raise("could not open file '" + header + "'");
    }
    os << "/*!\n"
       << " * \\file   " << header << '\n'
       << " * \\brief  This file declares the generic interface for the "
       << md.className << " model\n"
       << " * \\author " << fd.authorName << '\n'
       << " * \\date " << fd.date << '\n'
       << " */\n\n";

    const auto hg = getHeaderGuard(md);
    os << "#ifndef " << hg << "\n"
       << "#define " << hg << "\n\n"
       << "#include\"TFEL/Config/TFELConfig.hxx\"\n"
       << "#include\"MFront/GenericBehaviour/BehaviourData.h\"\n\n";

    writeExportDirectives(os, false);

    os << "#ifdef __cplusplus\n"
       << "extern \"C\"{\n"
       << "#endif /* __cplusplus */\n\n";

    GenericBehaviourInterface bi;
    bi.writeSetOutOfBoundsPolicyFunctionDeclaration(os, name);

    if ((hasRealParameters(md)) &&
        (!areParametersTreatedAsStaticVariables(md))) {
      os << "/*!\n"
         << " * \\brief function allowing to modify the parameters of the "
         << name << " model\n"
         << " * \\param[in] n: name of the parameter\n"
         << " * \\param[in] v: value of the parameter\n"
         << " */\n"
         << "MFRONT_SHAREDOBJ int\n"
         << name << "_setParameter(const char *const, const double);\n\n";
    }

    for (const auto& h : ModellingHypothesis::getModellingHypotheses()) {
      const auto f = name + "_" + ModellingHypothesis::toString(h);
      os << "/*!\n"
         << " * \\brief function implementing the " << name << " model for the "
         << ModellingHypothesis::toString(h) << " modelling hypothesis\n"
         << " * \\param[in,out] d: material data\n"
         << " */\n"
         << "MFRONT_SHAREDOBJ int " << f << "(mfront_gb_BehaviourData"
         << getStructureSuffix(md) << "* const);\n\n";
    }

    os << "#ifdef __cplusplus\n"
       << "}\n"
       << "#endif /* __cplusplus */\n\n"
       << "#endif /* " << hg << " */\n";

  }  // end of writeHeaderFile

  void GenericModelInterface::writeSourceFile(const FileDescription& fd,
                                              const ModelDescription& md) {
    using tfel::material::ModellingHypothesis;
    constexpr auto uh = ModellingHypothesis::UNDEFINEDHYPOTHESIS;
    auto raise = [](const std::string& m) {
      tfel::raise("GenericModelInterface::writeSourceFile: " + m);
    };
    auto getVariablePosition = [&raise](const auto& variables, const auto& n) {
      const auto pv = std::find_if(
          variables.begin(), variables.end(), [&n, &raise](const auto o) {
            if (o.getTypeFlag() != SupportedTypes::SCALAR) {
              raise("unsupported type for variable " + o.name);
            }
            return o.name == n;
          });
      if (pv == variables.end()) {
        raise("variable " + n + " not found");
      }
      return pv - variables.begin();
    };  // end of getVariablePosition
    const auto name = md.library + md.className;
    const auto header = name + "-generic.hxx";
    const auto src = name + "-generic.cxx";
    const auto cn = md.className + "RealParametersInitializer";
    std::ofstream os("src/" + src);
    os.precision(14);
    if (!os) {
      raise("could not open file '" + src + "'");
    }
    os << "/*!\n"
       << " * \\file   " << src << '\n'
       << " * \\brief  This file declares the generic interface for the "
       << md.className << " model\n"
       << " * \\author " << fd.authorName << '\n'
       << " * \\date " << fd.date << '\n'
       << " */\n\n"
       << "#include <cmath>\n"
       << "#include <cerrno>\n"
       << "#include <locale>\n"
       << "#include <string>\n"
       << "#include <vector>\n"
       << "#include <cstring>\n"
       << "#include <fstream>\n"
       << "#include <sstream>\n"
       << "#include <iostream>\n"
       << "#include \"TFEL/Raise.hxx\"\n"
       << "#include \"TFEL/PhysicalConstants.hxx\"\n"
       << "#include \"TFEL/Config/TFELTypes.hxx\"\n"
       << "#include \"TFEL/Math/Array/View.hxx\"\n"
       << "#include\"TFEL/Math/General/DerivativeType.hxx\"\n";
    if (useQuantities(md)) {
      os << "#include \"TFEL/Math/qt.hxx\"\n";
    }
    os << "#include \"TFEL/Material/BoundsCheck.hxx\"\n";
    os << "#include \"MFront/GenericBehaviour/Integrate.hxx\"\n\n"
       << "#include \"MFront/GenericModel/" << header << "\"\n\n";
    //
    if (!md.includes.empty()) {
      os << md.includes << "\n\n";
    }
    //
    const auto mhs = ModellingHypothesis::getModellingHypotheses();
    const auto hypotheses =
        std::set<ModellingHypothesis::Hypothesis>{mhs.begin(), mhs.end()};
    const auto bd = convertToBehaviourDescription(md);
    GenericBehaviourSymbolsGenerator sg;
    GenericBehaviourInterface bi;
    sg.generateGeneralSymbols(os, bi, bd, fd, hypotheses, name);
    os << '\n';
    sg.generateSymbols(os, bi, bd, fd, name, uh);
    //
    bi.writeGetOutOfBoundsPolicyFunctionImplementation(os, bd, name);
    //
    if (!md.sources.empty()) {
      os << md.sources << "\n\n";
    }
    //
    const auto has_constructor =
        (!md.constantMaterialProperties.empty()) || (hasRealParameters(md));
    //
    // the classes are local to the library: two libraries defining a
    // model of the same name must not share their parameters
    os << "namespace mfront::gm{\n\n"
       << "namespace {\n\n";
    //
    if ((hasRealParameters(md)) &&
        (!areParametersTreatedAsStaticVariables(md))) {
      // as for the behaviours, the values of the parameters are stored using
      // `double`, whatever the numeric type
      os << "struct " << cn << "{\n";
      writeScalarStandardTypedefs(os, md, "double");
      os << '\n';
      os << "//! \\return the unique instance of the " << cn << " class\n"
         << "static " << cn << "& get(){\n"
         << "static " << cn << " parameters;\n"
         << "return parameters;\n"
         << "}\n\n";
      //
      for (const auto& p : md.parameters) {
        if (!isRealParameter(p)) {
          continue;
        }
        os << p.type << " " << p.name << " = " << p.type << "{"
           << p.getAttribute<double>(VariableDescription::defaultValue)
           << "};\n";
      }
      os << "private:\n";
      writeRealParametersInitializerConstructor(os, md, cn);
      os << "};\n\n";
    }
    //
    const auto data_type = "mfront_gb_BehaviourData" + getStructureSuffix(md);
    os << "template <typename NumericType>\n"
       << "struct " << md.className << "{\n\n";
    writeScalarStandardTypedefs(os, md, "NumericType");
    os << '\n';
    // the type of the data is deduced from the argument
    const auto template_header = std::string{
        "template <mfront::gb::BehaviourDataConcept<NumericType> "
        "BehaviourDataType>\n"};
    if (has_constructor) {
      if (!md.constantMaterialProperties.empty()) {
        os << template_header;
      }
      os << md.className << "(";
      if (!md.constantMaterialProperties.empty()) {
        os << "const BehaviourDataType& mfront_model_data";
      }
      os << ")\n:";
      auto first = true;
      for (const auto& mp : md.constantMaterialProperties) {
        os << (first ? "" : ",\n");
        os << mp.name << "(mfront_model_data.s1.material_properties["
           << getVariablePosition(md.constantMaterialProperties, mp.name)
           << "])";
        first = false;
      }
      for (const auto& p : md.parameters) {
        // parameters treated as static variables are not members
        if ((!isRealParameter(p)) || (!hasRealParameters(md))) {
          continue;
        }
        os << (first ? "" : ",\n");
        os << p.name << "(" << p.type << "(tfel::math::base_type_cast(" << cn
           << "::get()." << p.name << ")))";
        first = false;
      }
      os << "\n"
         << "{}\n\n";
    }
    for (const auto& f : md.functions) {
      os << template_header << "void execute_" << f.name
         << "(BehaviourDataType& mfront_model_data) const{\n";
      os << "using namespace std;\n"
         << "using namespace tfel::math;\n"
         << "using namespace tfel::material;\n";
      writeMaterialLaws(os, md.materialLaws);
      writePhysicalConstantsAlias(os, md, "NumericType", useQuantities(md));
      os << "[[maybe_unused]] const auto policy = ::" << name
         << "_getOutOfBoundsPolicy();\n";
      if (f.useTimeIncrement) {
        os << "const auto dt = time{mfront_model_data.dt};\n";
      }
      for (const auto& mv : f.modifiedVariables) {
        const auto& v = md.outputs.getVariable(mv);
        const auto pos = getVariablePosition(md.outputs, mv);
        os << "auto " << v.name << " = " << v.type
           << "{mfront_model_data.s0.internal_state_variables[" << pos
           << "]};\n";
      }
      for (const auto& mv : f.usedVariables) {
        const auto [n, vdepth] = md.decomposeVariableName(mv);
        const auto [v, type, pos] = [&md, &getVariablePosition, n = n]()
            -> std::tuple<VariableDescription, std::string, std::ptrdiff_t> {
          if (md.outputs.contains(n)) {
            const auto vpos = getVariablePosition(md.outputs, n);
            return {md.outputs.getVariable(n), "internal", vpos};
          }
          const auto vpos = getVariablePosition(md.inputs, n);
          return {md.inputs.getVariable(n), "external", vpos};
        }();
        if (vdepth > 1) {
          raise("unsupported depth");
        }
        if (vdepth == 1) {
          os << "const auto " << v.name << "_1 = " << v.type
             << "{mfront_model_data.s0." << type << "_state_variables[" << pos
             << "]};\n";
        } else {
          os << "const auto " << v.name << " = " << v.type
             << "{mfront_model_data.s1." << type << "_state_variables[" << pos
             << "]};\n";
        }
      }
      auto write_physical_bounds = [&os, &raise](const VariableDescription& v,
                                                 const std::string& n,
                                                 const unsigned short vdepth) {
        if (!v.hasPhysicalBounds()) {
          return;
        }
        if (!v.isScalar()) {
          raise("error while treating physical bounds of variable '" + v.name +
                "' (only scalar variable are supported)");
        }
        // the variable is checked under the name it is declared with
        const auto vn = (vdepth == 1u) ? n + "_1" : n;
        writePhysicalBoundsChecks(os, v, vn, "1u", false, false);
      };
      if (!areRuntimeChecksDisabled(md)) {
        for (const auto& mv : f.usedVariables) {
          const auto [n, vdepth] = md.decomposeVariableName(mv);
          if (md.outputs.contains(n)) {
            const auto& v = md.outputs.getVariable(n);
            write_physical_bounds(v, v.name, vdepth);
          }
          if (md.inputs.contains(n)) {
            const auto& v = md.inputs.getVariable(n);
            write_physical_bounds(v, v.name, vdepth);
          }
        }
        for (const auto& p : md.parameters) {
          write_physical_bounds(p, p.name, 0u);
        }
      }
      //
      auto write_bounds = [&os, &raise](const VariableDescription& v,
                                        const std::string& n,
                                        const unsigned short vdepth) {
        if (!v.hasBounds()) {
          return;
        }
        if (!v.isScalar()) {
          raise("error while treating bounds of variable '" + v.name +
                "' (only scalar variable are supported)");
        }
        // the variable is checked under the name it is declared with
        const auto vn = (vdepth == 1u) ? n + "_1" : n;
        writeBoundsChecks(os, v, vn, "1u", "policy", false, false);
      };
      if (!areRuntimeChecksDisabled(md)) {
        for (const auto& mv : f.usedVariables) {
          const auto [n, vdepth] = md.decomposeVariableName(mv);
          if (md.outputs.contains(n)) {
            const auto& v = md.outputs.getVariable(n);
            write_bounds(v, v.name, vdepth);
          }
          if (md.inputs.contains(n)) {
            const auto& v = md.inputs.getVariable(n);
            write_bounds(v, v.name, vdepth);
          }
        }
        for (const auto& p : md.parameters) {
          write_bounds(p, p.name, 0u);
        }
      }
      //
      os << f.body << '\n';
      // bounds of the outputs computed by the function
      if (!areRuntimeChecksDisabled(md)) {
        for (const auto& mv : f.modifiedVariables) {
          const auto& v = md.outputs.getVariable(mv);
          write_physical_bounds(v, v.name, 0u);
          write_bounds(v, v.name, 0u);
        }
      }
      for (const auto& mv : f.modifiedVariables) {
        const auto [n, vdepth] = md.decomposeVariableName(mv);
        const auto& v = md.outputs.getVariable(mv);
        const auto pos = getVariablePosition(md.outputs, mv);
        os << "tfel::math::map<" << v.type
           << ">(mfront_model_data.s1.internal_state_variables[" << pos
           << "]) = " << v.name << ";\n";
        static_cast<void>(vdepth);
      }
      os << "} // end of execute_" << f.name << "\n\n";
    }
    os << "private:\n";
    if (!md.members.empty()) {
      os << md.members << "\n\n";
    }
    if (!md.privateCode.empty()) {
      os << md.privateCode << "\n\n";
    }
    // material properties
    for (const auto& mp : md.constantMaterialProperties) {
      if (!getDebugMode()) {
        printLinePragma(os, mp.lineNumber, fd.fileName);
      }
      os << "const " << mp.type << " " << mp.name << ";\n";
    }
    // parameters
    for (const auto& p : md.parameters) {
      if (!getDebugMode()) {
        printLinePragma(os, p.lineNumber, fd.fileName);
      }
      if ((isRealParameter(p)) &&
          (!areParametersTreatedAsStaticVariables(md))) {
        os << "const " << p.type << " " << p.name << ";\n";
        continue;
      }
      if (p.type == "string") {
        os << "const std::string " << p.name << " = "
           << p.getAttribute<std::string>(VariableDescription::defaultValue);
      } else if (isRealParameter(p)) {
        os << "static constexpr auto " << p.name << " = " << p.type << "("
           << p.getAttribute<double>(VariableDescription::defaultValue) << ")";
      } else if (p.type == "bool") {
        os << "static constexpr " << p.type << " " << p.name << " = "
           << p.getAttribute<bool>(VariableDescription::defaultValue);
      } else {
        raise("parameter type '" + p.type + "' is not supported.\n");
      }
      os << ";\n";
    }
    // static variables
    for (const auto& v : md.staticVars) {
      if (!getDebugMode()) {
        printLinePragma(os, v.lineNumber, fd.fileName);
      }
      // an explicit conversion is required by quantities. The narrowing
      // conversions are only allowed for the real types
      const auto is_scalar = SupportedTypes::isScalarType(v.type);
      os << "static constexpr auto " << v.name << " = " << v.type
         << (is_scalar ? "(" : "{") << v.value << (is_scalar ? ")" : "}")
         << ";\n";
    }
    os << "}; // end of struct " << md.className << "\n\n";
    //

    os << "template <typename BehaviourDataType>\n"
       << "static int " << name << "_implementation(BehaviourDataType& d){\n"
       << "using NumericType = mfront::gb::numeric_type<BehaviourDataType>;\n";
    os << "try{\n";
    if (!md.constantMaterialProperties.empty()) {
      os << "const " << md.className << "<NumericType> m(d);\n";
    } else {
      os << "const " << md.className << "<NumericType> m;\n";
    }
    for (const auto& f : md.functions) {
      os << "m.execute_" << f.name << "(d);\n";
    }
    os << "} catch(...){\n"
       << "mfront::gb::reportFailureByException(d);\n"
       << "*(d.rdt) = 0.1;\n"
       << "return -1;"
       << "}\n"
       << "return 1;\n"
       << "}\n\n";
    os << "} // end of anonymous namespace\n\n"
       << "} // end of namespace mfront::gm\n\n";
    //
    bi.writeSetOutOfBoundsPolicyFunctionImplementation(os, bd, name);
    //
    if ((hasRealParameters(md)) &&
        (!areParametersTreatedAsStaticVariables(md))) {
      os << "MFRONT_SHAREDOBJ int\n"
         << name << "_setParameter(const char *const n, const double v){\n";
      writeScalarStandardTypedefs(os, md, "double");
      // reading the parameters' file may fail
      os << "try{\n"
         << "auto& parameters = mfront::gm::" << cn << "::get();\n";
      auto first = true;
      for (const auto& p : md.parameters) {
        if (!isRealParameter(p)) {
          continue;
        }
        const auto en = p.getExternalName();
        os << (first ? "if" : "} else if")  //
           << "(std::strcmp(\"" << en << "\", n) == 0){\n"
           << "parameters." << p.name << " = " << p.type << "{v};\n"
           << "return 1;\n";
        first = false;
      }
      os << "}\n"
         << "} catch(...){\n"
         << "return 0;\n"
         << "}\n"
         << "return 0;\n"
         << "} // end of " << name << "_setParameter\n\n";
    }
    //
    for (const auto& h : ModellingHypothesis::getModellingHypotheses()) {
      const auto fct = name + "_" + ModellingHypothesis::toString(h);
      os << "int " << fct << "(" << data_type << "* const d){\n"
         << "return mfront::gm::" << name << "_implementation(*d);\n"
         << "}\n\n";
    }
  }  // end of writeSourceFile

  void GenericModelInterface::getTargetsDescription(
      TargetsDescription& td, const ModelDescription& md) {
    using tfel::material::ModellingHypothesis;
    const auto lib = this->getLibraryName(md);
    const auto name = md.library + md.className;
    const auto tfel_config = tfel::getTFELConfigExecutableName();
    auto& l = td.getLibrary(lib);
    insert_if(l.sources, name + "-generic.cxx");
    td.headers.push_back("MFront/GenericModel/" + name + "-generic.hxx");
    insert_if(l.link_directories,
              "$(shell " + tfel_config + " --library-path)");
    insert_if(l.link_libraries, "$(shell " + tfel_config +
                                    " --library-dependency "
                                    "--material --mfront-profiling)");
    for (const auto& h : ModellingHypothesis::getModellingHypotheses()) {
      insert_if(l.epts, name + "_" + ModellingHypothesis::toString(h));
    }
  }  // end of getTargetsDescription

  GenericModelInterface::~GenericModelInterface() = default;

}  // end of namespace mfront
