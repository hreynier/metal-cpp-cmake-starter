#include <AppKit/AppKit.hpp>
#include <Foundation/Foundation.hpp>
#include <Metal/Metal.hpp>
#include <QuartzCore/CAMetalLayer.hpp>
#include <QuartzCore/QuartzCore.hpp>

#include <GLFW/glfw3.h>
#define GLFW_EXPOSE_NATIVE_COCOA
#include <GLFW/glfw3native.h>

#include <iostream>

// Define a simple struct to pointers to our key metal objects in memory, so we
// can ref and cleanup later
struct AppState {
  MTL::Device *device = nullptr;
  MTL::CommandQueue *commandQueue = nullptr;
  CA::MetalLayer *metalLayer = nullptr;
  GLFWwindow *window = nullptr;
  NS::Window *metalWindow = nullptr;
};

void resizeFrameBuffer(int width, int height, AppState *appState) {
  appState->metalLayer->setDrawableSize(CGSizeMake(width, height));
  std::cout << "Window resized: " << width << "x" << height << std::endl;
}

void frameBufferSizeCallback(GLFWwindow *window, int width, int height) {
  AppState *appState = (AppState *)glfwGetWindowUserPointer(window);
  resizeFrameBuffer(width, height, appState);
};

void errorCallback(int error, const char *description) {
  std::cerr << "GLFW Error: (" << error << "): " << description << std::endl;
}

void init(AppState &appState) {
  appState.device = MTL::CreateSystemDefaultDevice();
  if (!appState.device) {
    std::cerr << "Metal is not supported on this system!" << std::endl;
    exit(EXIT_FAILURE);
  }

  std::cout << "✓ Metal Device: " << appState.device->name()->utf8String()
            << std::endl;

  glfwSetErrorCallback(errorCallback);

  glfwInit();
  glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
  glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
  int wWidth = 800, wHeight = 600;

  appState.window =
      glfwCreateWindow(wWidth, wHeight, "Metal C++ CMake Starter", NULL, NULL);

  if (!appState.window) {
    std::cerr << "Failed to create window!" << std::endl;
    glfwTerminate();
    exit(EXIT_FAILURE);
  }

  std::cout << "Window created successfully (" << wWidth << ", " << wHeight
            << ")" << std::endl;

  glfwSetWindowUserPointer(appState.window, &appState);
  glfwSetFramebufferSizeCallback(appState.window, frameBufferSizeCallback);
  int width, height;
  glfwGetFramebufferSize(appState.window, &width, &height);

  appState.metalWindow =
      reinterpret_cast<NS::Window *>(glfwGetCocoaWindow(appState.window));
  appState.metalLayer = CA::MetalLayer::layer();
  appState.metalLayer->setDevice(appState.device);
  appState.metalLayer->setPixelFormat(MTL::PixelFormatBGRA8Unorm);
  appState.metalLayer->setDrawableSize(CGSizeMake(width, height));
  NS::View *nsview = appState.metalWindow->contentView();
  nsview->setLayer(appState.metalLayer);
  nsview->setWantsLayer(true);
};

void run(AppState &appState) {
  // Main render loop
  double lastTime = glfwGetTime();
  int frameCount = 0;

  while (!glfwWindowShouldClose(appState.window)) {
    glfwPollEvents();

    // Calculate FPS (every second)
    double currentTime = glfwGetTime();
    frameCount++;
    if (currentTime - lastTime >= 1.0) {
      std::cout << "FPS: " << frameCount << std::endl;
      frameCount = 0;
      lastTime = currentTime;
    }
  }

  std::cout << std::endl;
  std::cout << "Shutting down..." << std::endl;
}

void cleanup(AppState &appState) {
  glfwDestroyWindow(appState.window);
  glfwTerminate();
  appState.device->release();
  std::cout << "Cleanup complete. Goodbye!" << std::endl;
}

int main() {
  std::cout << "Hello Metal C++" << std::endl;
  std::cout << "===============" << std::endl;

  AppState appState;

  init(appState);
  run(appState);
  cleanup(appState);

  return 0;
}
