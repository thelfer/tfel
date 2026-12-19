# recent versions of Boost.Python require C++11
if(CMAKE_CXX_STANDARD EQUAL 98)
  set(CMAKE_CXX_STANDARD 11)
endif(CMAKE_CXX_STANDARD EQUAL 98)

add_subdirectory(tfel)
add_subdirectory(std)
