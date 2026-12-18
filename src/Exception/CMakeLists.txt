set(TFELException_SRC TFELException.cxx ContractViolation.cxx)
tfel_library(TFELException ${TFELException_SRC})
target_include_directories(TFELException
   PUBLIC 
   $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
   $<INSTALL_INTERFACE:${TFEL_INCLUDEDIR}>)
if(enable-static)
   target_include_directories(TFELException-static
   PUBLIC 
   $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
   $<INSTALL_INTERFACE:${TFEL_INCLUDEDIR}>)
endif(enable-static)
