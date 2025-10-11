#include "Foundation/NSString.hpp"
#include "Metal/MTL4LibraryFunctionDescriptor.hpp"
#include "Metal/MTLHeaderBridge.hpp"
#include "Metal/MTLLibrary.hpp"
#include "Metal/MTLPixelFormat.hpp"
#include "Metal/MTLRenderCommandEncoder.hpp"
#include "Metal/MTLRenderPipeline.hpp"
#include "Metal/MTLResource.hpp"
#include <AppKit/AppKit.hpp>
#include <Foundation/Foundation.hpp>
#include <Metal/Metal.hpp>
#include <QuartzCore/CAMetalLayer.hpp>
#include <QuartzCore/QuartzCore.hpp>

#include <GLFW/glfw3.h>
#define GLFW_EXPOSE_NATIVE_COCOA
#include <GLFW/glfw3native.h>

#include <iostream>
#include <simd/simd.h>

// Define a simple struct to pointers to our key metal objects in memory, so we
// can ref and cleanup later
struct AppState {
  GLFWwindow *window = nullptr;
  NS::Window *metalWindow = nullptr;
  CA::MetalLayer *metalLayer = nullptr;
  CA::MetalDrawable *metalDrawable = nullptr;
  MTL::Device *device = nullptr;
  MTL::CommandQueue *commandQueue = nullptr;
  MTL::Library *defaultLibrary = nullptr;
  MTL::CommandQueue *metalCommandQueue = nullptr;
  MTL::RenderPipelineState *metalRenderPipeline = nullptr;
  MTL::CommandBuffer *metalCommandBuffer = nullptr;

  MTL::Buffer *triangleVertexBuffer = nullptr;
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

void initDeviceAndWindow(AppState &appState) {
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

void createTriangle(AppState &appState) {
  simd::float3 triangleVertices[] = {
      {-0.5f, -0.5f, 0.0f}, {0.5f, -0.5f, 0.0f}, {0.0f, 0.5f, 0.0f}};

  appState.triangleVertexBuffer =
      appState.device->newBuffer(triangleVertices, sizeof(triangleVertices),
                                 MTL::ResourceStorageModeShared);
};

void createDefaultLibrary(AppState &appState) {
  // Fetch the precompiled library from the path we defined in CMake
  NS::String *libraryPath =
      NS::String::string("shaders.metallib", NS::UTF8StringEncoding);
  NS::Error *error = nullptr;

  appState.defaultLibrary = appState.device->newLibrary(libraryPath, &error);

  if (!appState.defaultLibrary) {
    std::cerr << "Failed to load default library" << std::endl;
    if (error) {
      std::cerr << "Error loading library: " << error << std::endl;
    }
    exit(EXIT_FAILURE);
  }
  std::cout << "Successfully created metal library! from: "
            << libraryPath->utf8String() << std::endl;
};

void createCommandQueue(AppState &appState) {
  appState.metalCommandQueue = appState.device->newCommandQueue();
}

void createRenderPipeline(AppState &appState) {
  // Extract the vertex & fragment shaders from our default library
  MTL::Function *vertexShader = appState.defaultLibrary->newFunction(
      NS::String::string("vertexShader", NS::ASCIIStringEncoding));
  assert(vertexShader);
  MTL::Function *fragmentShader = appState.defaultLibrary->newFunction(
      NS::String::string("fragmentShader", NS::ASCIIStringEncoding));
  assert(fragmentShader);

  // Create render pipeline descriptor object, to specify and configure how we
  // are setting up our pipeline
  MTL::RenderPipelineDescriptor *renderPipelineDescriptor =
      MTL::RenderPipelineDescriptor::alloc()->init();
  renderPipelineDescriptor->setLabel(
      NS::String::string("Triangle Render Pipeline", NS::ASCIIStringEncoding));
  renderPipelineDescriptor->setVertexFunction(vertexShader);
  renderPipelineDescriptor->setFragmentFunction(fragmentShader);
  MTL::PixelFormat pixelFormat = appState.metalLayer->pixelFormat();
  renderPipelineDescriptor->colorAttachments()->object(0)->setPixelFormat(
      pixelFormat);

  NS::Error *error;
  appState.metalRenderPipeline =
      appState.device->newRenderPipelineState(renderPipelineDescriptor, &error);

  // We've used our descriptor, we can release
  renderPipelineDescriptor->release();
  vertexShader->release();
  fragmentShader->release();
}

void init(AppState &appState) {
  initDeviceAndWindow(appState);

  createTriangle(appState);
  createDefaultLibrary(appState);
  createCommandQueue(appState);
  createRenderPipeline(appState);
};

void encodeRenderCommand(MTL::RenderCommandEncoder *commandEncoder,
                         AppState &appState) {
  commandEncoder->setRenderPipelineState(appState.metalRenderPipeline);
  commandEncoder->setVertexBuffer(appState.triangleVertexBuffer, 0, 0);
  MTL::PrimitiveType primType = MTL::PrimitiveTypeTriangle;
  NS::UInteger vertexStart = 0;
  NS::UInteger vertexEnd = 3;
  commandEncoder->drawPrimitives(primType, vertexStart, vertexEnd);
}

void sendRenderCommand(AppState &appState) {
  appState.metalCommandBuffer = appState.metalCommandQueue->commandBuffer();

  MTL::RenderPassDescriptor *renderPassDescriptor =
      MTL::RenderPassDescriptor::alloc()->init();
  MTL::RenderPassColorAttachmentDescriptor *colorAttachment =
      renderPassDescriptor->colorAttachments()->object(0);
  colorAttachment->setTexture(appState.metalDrawable->texture());
  colorAttachment->setLoadAction(MTL::LoadActionClear);
  colorAttachment->setClearColor(
      MTL::ClearColor(41.0f / 255.0f, 42.0f / 255.0f, 48.0f / 255.0f, 1.0f));
  colorAttachment->setStoreAction(MTL::StoreActionStore);

  MTL::RenderCommandEncoder *commandEncoder =
      appState.metalCommandBuffer->renderCommandEncoder(renderPassDescriptor);
  encodeRenderCommand(commandEncoder, appState);
  commandEncoder->endEncoding();

  appState.metalCommandBuffer->presentDrawable(appState.metalDrawable);
  appState.metalCommandBuffer->commit();
  appState.metalCommandBuffer->waitUntilCompleted();

  renderPassDescriptor->release();
}

void draw(AppState &appState) { sendRenderCommand(appState); }

void run(AppState &appState) {
  // Main render loop
  double lastTime = glfwGetTime();
  int frameCount = 0;

  while (!glfwWindowShouldClose(appState.window)) {
    NS::AutoreleasePool *pool = NS::AutoreleasePool::alloc()->init();
    appState.metalDrawable = appState.metalLayer->nextDrawable();

    draw(appState);

    pool->release();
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
