#include <Foundation/Foundation.hpp>
#include <Metal/Metal.hpp>
#include <iostream>

int main() {
  std::cout << "Hello Metal C++" << std::endl;
  std::cout << "===============" << std::endl;

  // Create a metal device
  MTL::Device *device = MTL::CreateSystemDefaultDevice();

  if (!device) {
    std::cerr << "ERROR: Metal is not supported on this system!" << std::endl;
    return -1;
  }

  std::cout << "Metal device is successful!" << std::endl;

  return 0;
}
