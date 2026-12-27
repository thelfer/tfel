# options to install configuration files
function(install_configuration_file file)
  install(
    FILES ${CMAKE_CURRENT_SOURCE_DIR}/${file}
    DESTINATION ${TFEL_DATAROOTDIR}/mfront/configuration-files
    COMPONENT core)
endfunction(install_configuration_file)

if(_tfel-enable-generic-parallel-cuda-nvcc-configuration)
  install_configuration_file(config-cuda-nvcc.json)
endif(_tfel-enable-generic-parallel-cuda-nvcc-configuration)

if(_tfel-enable-generic-parallel-cuda-clang-configuration)
  install_configuration_file(config-cuda-clang.json)
endif(_tfel-enable-generic-parallel-cuda-clang-configuration)

if(_tfel-enable-generic-parallel-hip-hipcc-configuration)
  install_configuration_file(config-hip-hipcc.json)
endif(_tfel-enable-generic-parallel-hip-hipcc-configuration)

if(_tfel-enable-generic-parallel-hip-clang-configuration)
  if(HIP_PLATFORM STREQUAL "nvidia")
     install_configuration_file(config-hip-clang-nvidia-platform.json)
  endif(HIP_PLATFORM STREQUAL "nvidia")
endif(_tfel-enable-generic-parallel-hip-clang-configuration)

if(_tfel-enable-generic-parallel-stlpar-parunseq-gcc-configuration)
  install_configuration_file(config-stlpar-parunseq-gcc.json)
endif(_tfel-enable-generic-parallel-stlpar-parunseq-gcc-configuration)

if(_tfel-enable-generic-parallel-stlpar-parunseq-clang-configuration)
  install_configuration_file(config-stlpar-parunseq-clang.json)
endif(_tfel-enable-generic-parallel-stlpar-parunseq-clang-configuration)

if(_tfel-enable-generic-parallel-stlpar-parunseq-nvhpc-gpu-configuration)
  install_configuration_file(config-stlpar-parunseq-nvhpc-gpu.json)
endif(_tfel-enable-generic-parallel-stlpar-parunseq-nvhpc-gpu-configuration)

if(_tfel-enable-generic-parallel-stlpar-parunseq-icpx-configuration)
  install_configuration_file(config-stlpar-parunseq-icpx.json)
endif(_tfel-enable-generic-parallel-stlpar-parunseq-icpx-configuration)

if(_tfel-enable-generic-parallel-stlpar-parunseq-icpx-sycl-configuration)
  install_configuration_file(config-stlpar-parunseq-icpx-sycl.json)
endif(_tfel-enable-generic-parallel-stlpar-parunseq-icpx-sycl-configuration)

if(_tfel-enable-generic-parallel-stlpar-parunseq-hipstdpar-configuration)
  install_configuration_file(config-stlpar-parunseq-hipstdpar.json)
endif(_tfel-enable-generic-parallel-stlpar-parunseq-hipstdpar-configuration)

if(_tfel-enable-generic-parallel-stlpar-parunseq-acpp-generic-configuration)
  install_configuration_file(config-stlpar-parunseq-acpp-generic.json)
endif(_tfel-enable-generic-parallel-stlpar-parunseq-acpp-generic-configuration)

if(_tfel-enable-generic-parallel-sycl-default-icpx-configuration)
  install_configuration_file(config-sycl-default-icpx.json)
endif(_tfel-enable-generic-parallel-sycl-default-icpx-configuration)

# the tests of the sycl-gpu-acpp configuration use the configuration files
# of the sycl-default-acpp configuration
if((_tfel-enable-generic-parallel-sycl-default-acpp-configuration) OR
   (_tfel-enable-generic-parallel-sycl-gpu-acpp-configuration))
  install_configuration_file(config-sycl-default-acpp.json)
  install_configuration_file(config-sycl-default-acpp-2.json)
endif()

if(_tfel-enable-generic-parallel-arcane-configuration)
  install_configuration_file(config-arcane.json)
endif(_tfel-enable-generic-parallel-arcane-configuration)

if(_tfel-enable-generic-parallel-kokkos-configuration)
  install_configuration_file(config-kokkos.json)
  install_configuration_file(config-kokkos-host.json)
endif(_tfel-enable-generic-parallel-kokkos-configuration)
