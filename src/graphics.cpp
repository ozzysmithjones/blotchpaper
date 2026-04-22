#include <cstring>
#include "graphics.hpp"
#include "SDL3/SDL_error.h"
#include "SDL3/SDL_gpu.h"

static const char* graphics_state_string[] = {
   "uninitialized",
   "idle",
   "recording draw commands",
};

static constexpr uint32_t shader_formats_we_have = SDL_GPU_SHADERFORMAT_DXIL;

static maybe<SDL_GPUShader&> try_load_shader_from_file(
      SDL_GPUDevice* gpu_device, SDL_GPUShaderStage shader_stage, slice<char> shader_file_name, int32_t sampler_count, int32_t uniform_buffer_count, int32_t storage_buffer_count, int32_t storage_texture_count)
       {

      uint32_t supported_formats = SDL_GetGPUShaderFormats(gpu_device);
      uint32_t possible_formats = supported_formats & shader_formats_we_have;

      if (possible_formats == 0) {
         bug("gpu does not support any of the shader formats that we have.");
         return nullptr;
      }

      uint32_t target_format = 0;
      const char* entry_point;
      capped_array<char, 256> shader_file_name_with_extension;
      (void)shader_file_name_with_extension.append(shader_file_name);

      if (possible_formats & SDL_GPU_SHADERFORMAT_SPIRV) {
         (void)shader_file_name_with_extension.append(".spv");
         entry_point = "main";
      }
      else if (possible_formats & SDL_GPU_SHADERFORMAT_MSL) {
         (void)shader_file_name_with_extension.append(".msl");
         entry_point = "main0";
      }
      else if (possible_formats & SDL_GPU_SHADERFORMAT_DXIL) {
         (void)shader_file_name_with_extension.append(".dxil");
         entry_point = "main";
      }
      else {
         bug("The gpu does not support any of the shader formats that we have.");
         return nullptr;
      }

      if (!shader_file_name_with_extension.append('\0')) {
         return nullptr;
      }

      size_t code_size;
      void* code = SDL_LoadFile(shader_file_name_with_extension.data(), &code_size);
      if (code == nullptr) {
         bug("Failed to open shader file: %s", shader_file_name_with_extension.data());
         return nullptr;
      }

cleanup:
      SDL_free(code);
      return nullptr;
}

window::window() {
   state = graphics_state::uninitialized;
   SDL_WindowFlags flags = SDL_WINDOW_FULLSCREEN;
   window_handle = SDL_CreateWindow("graphics", 600, 400, flags);
   if (window_handle == nullptr) {
      bug("Failed to create window because %s", SDL_GetError());
      return;
   }

   gpu_device = SDL_CreateGPUDevice(0, true, "directx");
   if (gpu_device == nullptr) {
      bug("Failed to create gpu device because %s", SDL_GetError());
      return;
   }

   bool claimed_window = SDL_ClaimWindowForGPUDevice(gpu_device, window_handle);
   if (!claimed_window) {
      bug("Failed to claim window for gpu device because %s", SDL_GetError());
      return;
   }

   bug("TODO: finish setting up window constructor");
   state = graphics_state::idle;
}

window::window(window&& other) noexcept {
   std::memcpy(this, &other, sizeof(window));
   std::memset(&other, 0, sizeof(window));
}

window& window::operator=(window&& other) noexcept {
   std::memcpy(this, &other, sizeof(window));
   std::memset(&other, 0, sizeof(window));
   return *this;
}

window::~window() {
   SDL_DestroyWindow(window_handle);
   SDL_DestroyGPUDevice(gpu_device);
}

bool window::update() const {
   if (state == graphics_state::uninitialized) {
      return false;
   }

   return true;
}

scoped_draw_commands window::start_scoped_draw_commands(float r, float g, float b) {
   if (state != graphics_state::idle) {
      bug("Cannot start draw commands because the window is in the wrong state, currently %s", graphics_state_string[as<int_index>(state)]);
      return scoped_draw_commands(*this, nullptr, 0);
   }

   bug("TODO: Finish start_scoped draw commands");
   state = graphics_state::recording_draw_commands;
   return scoped_draw_commands(*this, nullptr, 0);
}

scoped_draw_commands& scoped_draw_commands::draw_sprite() {
   bug("TODO: Implement draw_sprite");
   return *this;
}

scoped_draw_commands::~scoped_draw_commands() {
   assert(false && "TODO: flush draw commands to gpu.");
}

