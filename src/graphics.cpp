#include <cstring>
#include "graphics.hpp"
#include "SDL3/SDL_blendmode.h"
#include "SDL3/SDL_error.h"
#include "SDL3/SDL_events.h"
#include "SDL3/SDL_gpu.h"

static static_array<const char*, 3> graphics_state_string = {
   "uninitialized",
   "idle",
   "recording draw commands",
};

static constexpr uint32_t shader_formats_we_have = SDL_GPU_SHADERFORMAT_DXIL;
static constexpr int_index max_sprites = 64;

//TODO: Conert the contents of a png to C++ code.

static std::byte sprite_sheet_pixels[1] = {};
static constexpr std::size_t sprite_sheet_width = 0;
static constexpr std::size_t sprite_sheet_height = 0;
static constexpr std::size_t sprite_sheet_channels = 0;
static constexpr std::size_t sprite_sheet_size = sprite_sheet_width * sprite_sheet_height * sprite_sheet_channels;

struct sprite {
   static_array<float, 4> color;
   static_array<float, 2> sample_size;
   static_array<float, 2> sample_position;
   static_array<float, 2> draw_size;
   static_array<float, 2> draw_position;
   float rotation;
};

static maybe<SDL_GPUShader&> try_load_shader_from_file(
      SDL_GPUDevice* gpu_device, SDL_GPUShaderStage shader_stage, slice<const char> shader_file_name, int32_t sampler_count, int32_t uniform_buffer_count, int32_t storage_buffer_count, int32_t storage_texture_count)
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
         (void)shader_file_name_with_extension.append(slice<const char>(".spv"));
         entry_point = "main";
         target_format = SDL_GPU_SHADERFORMAT_SPIRV;
      }
      else if (possible_formats & SDL_GPU_SHADERFORMAT_MSL) {
         (void)shader_file_name_with_extension.append(slice<const char>(".msl"));
         entry_point = "main0";
         target_format = SDL_GPU_SHADERFORMAT_MSL;
      }
      else if (possible_formats & SDL_GPU_SHADERFORMAT_DXIL) {
         (void)shader_file_name_with_extension.append(slice<const char>(".dxil"));
         entry_point = "main";
         target_format = SDL_GPU_SHADERFORMAT_DXIL;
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

      defer destroy_code([&] { SDL_free(code);   });

      SDL_GPUShaderCreateInfo info{};
      info.code = (uint8_t*)code;
      info.code_size = code_size;
      info.entrypoint = entry_point;
      info.format = target_format;
      info.stage = shader_stage;
      info.num_samplers = sampler_count;
      info.num_uniform_buffers = uniform_buffer_count;
      info.num_storage_buffers = storage_buffer_count;
      info.num_storage_textures = storage_texture_count;

      SDL_GPUShader* shader = SDL_CreateGPUShader(gpu_device, &info);
      if (shader == nullptr) {
         bug("Failed to create shader from file %s", shader_file_name_with_extension.data());
      }

      return maybe<SDL_GPUShader&>(shader);
}

window::window() {
   m_state = graphics_state::uninitialized;
   SDL_WindowFlags flags = SDL_WINDOW_FULLSCREEN;
   m_window = SDL_CreateWindow("graphics", 600, 400, flags);
   if (m_window == nullptr) {
      bug("Failed to create window because %s", SDL_GetError());
      return;
   }

   m_gpu_device = SDL_CreateGPUDevice(0, true, "directx");
   if (m_gpu_device == nullptr) {
      bug("Failed to create gpu device because %s", SDL_GetError());
      return;
   }

   bool claimed_window = SDL_ClaimWindowForGPUDevice(m_gpu_device, m_window);
   if (!claimed_window) {
      bug("Failed to claim window for gpu device because %s", SDL_GetError());
      return;
   }

   // Vertex shader loading:
   maybe<SDL_GPUShader&> maybe_vertex_shader = try_load_shader_from_file(m_gpu_device, SDL_GPU_SHADERSTAGE_VERTEX, slice<const char>("vert"), 0, 1, 1, 0);
   if (!maybe_vertex_shader.is_valid()) {
      return;
   }

   SDL_GPUShader& vertex_shader = maybe_vertex_shader.get_value_unsafe();
   defer destroy_vertex_shader([this, &vertex_shader] { SDL_ReleaseGPUShader(m_gpu_device, &vertex_shader); });

   // Fragment shader loading:
   maybe<SDL_GPUShader&> maybe_fragment_shader = try_load_shader_from_file(m_gpu_device, SDL_GPU_SHADERSTAGE_FRAGMENT, slice<const char>("frag"), 1, 0, 0, 0);
   if (!maybe_fragment_shader.is_valid()) {
      return;
   }

   SDL_GPUShader& fragment_shader = maybe_fragment_shader.get_value_unsafe();
   defer destroy_fragment_shader([this, &fragment_shader] { SDL_ReleaseGPUShader(m_gpu_device, &fragment_shader); });

   SDL_GPUColorTargetDescription color_target_description{};
   color_target_description.format = SDL_GetGPUSwapchainTextureFormat(m_gpu_device, m_window);
   color_target_description.blend_state.enable_blend = true;
   color_target_description.blend_state.color_blend_op = SDL_GPU_BLENDOP_ADD;
   color_target_description.blend_state.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
   color_target_description.blend_state.src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
   color_target_description.blend_state.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
   color_target_description.blend_state.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
   color_target_description.blend_state.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;

   SDL_GPUGraphicsPipelineTargetInfo target_info{};
   target_info.num_color_targets = 1;
   target_info.color_target_descriptions = &color_target_description;

   SDL_GPUGraphicsPipelineCreateInfo graphics_pipeline_info{};
   graphics_pipeline_info.target_info = target_info;  
   graphics_pipeline_info.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
   graphics_pipeline_info.vertex_shader = &vertex_shader;
   graphics_pipeline_info.fragment_shader = &fragment_shader;

   m_sprite_pipeline = SDL_CreateGPUGraphicsPipeline(m_gpu_device, &graphics_pipeline_info);
   if (m_sprite_pipeline == nullptr) {
      bug("Failed to create sprite pipeline because %s", SDL_GetError());
      return;
   }

   SDL_GPUTransferBufferCreateInfo transfer_buffer_info{};
   transfer_buffer_info.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
   transfer_buffer_info.size = sizeof(sprite) * max_sprites;

   m_sprite_transfer_buffer = SDL_CreateGPUTransferBuffer(m_gpu_device, &transfer_buffer_info);
   if (m_sprite_transfer_buffer == nullptr) {
      bug("Failed to create sprite transfer buffer because %s", SDL_GetError());
      return;
   }

   SDL_GPUBufferCreateInfo buffer_info{};
   buffer_info.usage = SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ;
   buffer_info.size = sizeof(sprite) * max_sprites;

   m_sprite_buffer = SDL_CreateGPUBuffer(m_gpu_device, &buffer_info);
   if (m_sprite_buffer == nullptr) {
      bug("Failed to create sprite buffer because %s", SDL_GetError());
      return;
   }

   SDL_GPUSamplerCreateInfo sampler_info{};
   sampler_info.min_filter = SDL_GPU_FILTER_NEAREST;
   sampler_info.mag_filter = SDL_GPU_FILTER_NEAREST;
   sampler_info.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_NEAREST;
   sampler_info.address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
   sampler_info.address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
   sampler_info.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;

   m_sampler = SDL_CreateGPUSampler(m_gpu_device, &sampler_info);
   
   {
      SDL_GPUTransferBufferCreateInfo texture_transfer_buffer_create_info{};
      texture_transfer_buffer_create_info.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
      texture_transfer_buffer_create_info.size = sprite_sheet_size;

      SDL_GPUTransferBuffer* texture_transfer_buffer = SDL_CreateGPUTransferBuffer(m_gpu_device, &texture_transfer_buffer_create_info);
      if (texture_transfer_buffer == nullptr) {
         bug("Failed to create texture transfer buffer because %s.", SDL_GetError());
         return;
      }
      defer destroy_texture_transfer_buffer([this, texture_transfer_buffer] { SDL_ReleaseGPUTransferBuffer(m_gpu_device, texture_transfer_buffer); });

      void* mapped_transfer_memory = SDL_MapGPUTransferBuffer(m_gpu_device, texture_transfer_buffer, false);
      std::memcpy(mapped_transfer_memory, sprite_sheet_pixels, sprite_sheet_size);
      SDL_UnmapGPUTransferBuffer(m_gpu_device, texture_transfer_buffer);

      SDL_GPUTextureCreateInfo gpu_texture_info{};
      gpu_texture_info.type = SDL_GPU_TEXTURETYPE_2D;
      gpu_texture_info.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
      gpu_texture_info.width = sprite_sheet_width;
      gpu_texture_info.height = sprite_sheet_height;
      gpu_texture_info.layer_count_or_depth = 1;
      gpu_texture_info.num_levels = 1;
      gpu_texture_info.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;

      m_sprite_sheet = SDL_CreateGPUTexture(m_gpu_device, &gpu_texture_info);
      if (m_sprite_sheet == nullptr) {
         bug("Failed to create gpu texture because %s.", SDL_GetError());
         return;
      }

      SDL_GPUCommandBuffer* command_buffer = SDL_AcquireGPUCommandBuffer(m_gpu_device);

      SDL_GPUCopyPass* copy_pass = SDL_BeginGPUCopyPass(command_buffer);
      SDL_GPUTextureTransferInfo transfer_info{};
      transfer_info.transfer_buffer = texture_transfer_buffer;
      transfer_info.offset = 0;

      SDL_GPUTextureRegion destination_region{};
      destination_region.texture = m_sprite_sheet;
      destination_region.w = sprite_sheet_width;
      destination_region.h = sprite_sheet_height;
      destination_region.d = 1;

      SDL_UploadToGPUTexture(copy_pass, &transfer_info, &destination_region, false);
      SDL_EndGPUCopyPass(copy_pass);

      if (!SDL_SubmitGPUCommandBuffer(command_buffer)) {
         bug("Failed to submit gpu command buffer for copying texture to the gpu because %s", SDL_GetError());
      }
   }

   m_state = graphics_state::idle;
}

window::window(window&& other) noexcept {
   // std::memset(&other, 0, sizeof(window));
}

window& window::operator=(window&& other) noexcept {
   // std::memcpy(this, &other, sizeof(window));
   // std::memset(&other, 0, sizeof(window));
   return *this;
}

window::~window() {
   SDL_DestroyWindow(m_window);
   SDL_DestroyGPUDevice(m_gpu_device);
}

bool input::is_key_released(key k) const {
   uint32_t key_index = as<uint32_t>(k);
   uint64_t alternative = 0;
   return !(m_keys_pressed.element_failsafe_use_alternative(key_index / 64, alternative) & (1ull << (key_index & 63)));
}

bool input::is_key_pressed(key k) const {
   uint32_t key_index = as<uint32_t>(k);
   uint64_t alternative = 0;
   return m_keys_pressed.element_failsafe_use_alternative(key_index / 64, alternative) & (1ull << (key_index & 63));
}

bool window::update(input& out_input) const {
   if (m_state == graphics_state::uninitialized) {
      return false;
   }

   SDL_Event e;
   while (SDL_PollEvent(&e)) {
      switch(e.type) {
         case SDL_EVENT_KEY_DOWN: 
         {
            uint32_t key = as<uint32_t>(e.key.key);
            uint64_t alternative = 0;
            out_input.m_keys_pressed.element_failsafe_use_alternative(key / 64, alternative) |= 1ull << (key & 63);
         } break;
         case SDL_EVENT_KEY_UP:
         {
            uint32_t key = as<uint32_t>(e.key.key);
            uint64_t alternative = 0;
            out_input.m_keys_pressed.element_failsafe_use_alternative(key / 64, alternative) &= ~(1ull << (key & 63));
         } break;
      }
   }

   return true;
}

scoped_draw_commands window::start_scoped_draw_commands(float r, float g, float b) {
   if (m_state != graphics_state::idle) {
      bug("Cannot start draw commands because the window is in the wrong state, currently %s", graphics_state_string.element_failsafe_use_alternative(as<int_index>(m_state), "no string representation for the value"));
      return scoped_draw_commands(*this, nullptr, 0);
   }

   m_state = graphics_state::recording_draw_commands;
   return scoped_draw_commands(*this, nullptr, 0);
}

scoped_draw_commands& scoped_draw_commands::draw_sprite() {
   bug("TODO: Implement draw_sprite");
   return *this;
}

scoped_draw_commands::~scoped_draw_commands() {
   assert(false && "TODO: flush draw commands to gpu.");
}

